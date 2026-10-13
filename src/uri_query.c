/* 
	При декодировании опций CoAP возникает разбиение. Разделителями выступают метки {Номер опции, длина}.
	При дельта-кодировании последовательность опций опции с тем же номером кодируются нулем. 
	Длина строки не может превышать 255. Коды 14 и 15 не применяются.

В результате декодирования опций, длины строк оказываются в позиции [-1].

*/
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <ctype.h>
#include "glib.h"
#include "json.h"
#include "iot_objects.h"

typedef struct _JsonNode QueryNode_t;

/*! \brief декодирование типа string */
static inline unsigned _strlen(const uint8_t* pdu){	return pdu[-1]; }
static inline char*    _get_string(uint8_t* pdu, unsigned length){
	pdu[-1] = length;
	return pdu;
}
static inline uint8_t* _value_to_str(uint8_t* pdu){ return pdu; }
/*! \brief простое декодирование длины строки 


	\return указатель на следующий фрагмент или NULL 
 */
static uint8_t* _key_value_next(uint8_t* query){
	query += _strlen(query);
	// где-то может не сработает, см опции CoAP
	if (query[0]>13) return NULL;
	if (*query++ == 13) // выбор формата упаковки 0L или 0D LLLL 
		*query++ += 13; // 0..255
	return query;
}
/*! \brief перебор параметров запроса 
	\param delim -- разделитель
	\param length -- длина ключа
	\return указатель на строку - значение или NULL
 */
static uint8_t* _key_value_string(uint8_t* s, uint8_t delim, int* length){
	unsigned offs= 0;
	unsigned len = _strlen(s);
	while (s[offs]!=delim && offs<len) offs++;
	*length = offs;
	if(offs==len) return NULL;
	offs++;
	return _get_string(s+offs, len-offs);// вместо символа '=' вписывается длина строки-значения ключа
//	return s+offs;// вместо символа '=' вписывается длина строки-значения ключа
}
static uint32_t _strtoxl(char* s){
	uint32_t v = 0;
	while (isxdigit(s[0])){
		uint8_t c = (s[0]>'9')? (s[0]|0x20)-'a'+10:s[0]-'0';
		v = (v<<4) | c;
		s++;
	}
	return v;
}
static uint32_t _strtoul(uint8_t* s, uint8_t** e){
	uint32_t v = 0;
	while (isdigit(s[0])){
		uint8_t c = s[0]-'0';
		v = (v*10) + c;
		s++;
	}
	if (e)*e = s;
	return v;
}
static uint8_t* _strtosdnv(uint8_t* sdnv, char* s, int len){
	uint32_t v = 0;
	int offs =0;
	while (offs<len && isdigit(s[0])){
		uint8_t c = s[0]-'0';
		v = (v*10) + c;
		s++;
	}
	while (v){
		*sdnv++ = (v>0x7F)?(v&0x7F)|0x80: v;
		v>>=7;
	}
	return sdnv;
}
static uint32_t _strtol (char* s){
	uint32_t v = 0;
	if (s[0]=='-') v=~v, s++;
	while (isdigit(s[0])){
		uint8_t c = s[0]-'0';
		v = (v*10) + c;
		s++;
	}
	return v;
}
/*! \brief Поиск идентификатора в отсортированном массиве 
	\return индекс в таблице имен или (-1)
 */
static int _bsearch(const uint8_t* key, int klen,  const uint8_t *base[], int num){
	register int l = 0, u = num, mid;
	while (l < u) {
		mid = (l + u)>>1;
		register int result = __builtin_strncmp(key, base[mid], klen);//cmp(key, p);
		if (result < 0)
			u = mid;
		else {
			if (result==0) return mid;
			l = mid+1;
		}
	}
	return (-1);// не найден
}
/* CoAP/query: длина в s[-1], split '@', bsearch object_type_names.
 * Не object_oid_from_len (там C-строка + rt_keys be32). Не сливать. */
static uint32_t _value_to_oid  (uint8_t* s){
	int tlen=0;
	uint8_t * ino = _key_value_string(s, '@', &tlen);
	uint32_t  tag = _bsearch(s, tlen, object_type_names, OBJECT_TYPE_COUNT);
	uint32_t   id = (ino==NULL)? ~0u: _strtoul(ino, NULL);
	return OID(tag, id);
}
/*! Разбивает строку с разделителями на последовательность строк с длинами */
static uint64_t _value_tstr_seq (uint8_t* s, int len, uint8_t delim){
	uint64_t u;
	uint8_t* sdnv = (uint8_t*)&u;
	int offs=0;
	while (offs<len){
		if (s[offs]==delim){
			sdnv = _strtosdnv(sdnv, s, offs);
			offs++;
			s+= offs, len -= offs;
			offs=0;
		} else
			offs++;
	}
	return u;
}


/*!
	\see OCF Resource Type Specification <https://openconnectivity.org/developer/specifications/>

	_(di)  -- идентификатор устройства
	_(id)  -- идентификатор запроса
	_(if)  -- описание (выбор) интерфейса 
	_(ins) -- серийный номер ресурса, уникальный на устройстве для ресурсов данного типа
	_(link)-- 
	_(n)   -- имя ресурса уникальное в коллекции
	_(ns)  -- пространсво имен
	_(precision), 
	_(range) -- массив из двух значений
	_(rt)  -- тип ресурса 
	_(step)-- шаг
	_(sz)  -- ожидаемый максимальный размер данных, если ожидается менее MTU то не указывается
	_(token)
	_(units)
*/
typedef struct _LinkAttr Link_Attr_t;
struct _LinkAttr {
	uint8_t type:4;// поддерживаются расширенные типы
	uint8_t rw	:2;
} __attribute__((packed));
#define _(s) #s
const uint8_t* query_keys[LINK_ATTR_COUNT] = {LINK_ATTR_NS};
#undef  _
#define _(s) _LINK_ATTR_##s
static  Link_Attr_t link_attr [LINK_ATTR_COUNT]= {
[_(di)] = {.type = _TYPE_UINT},
[_(id)] = {.type = _TYPE_UINT},
[_(if)] = {.type = _TYPE_TSTR},
[_(ins)]= {.type = _TYPE_BSTR},
[_(method)] = {.type = _TYPE_TSTR},
[_(n) ] = {.type = _TYPE_TSTR},
[_(oid)]= {.type = _TYPE_OID},
[_(params)] = {.type = _TYPE_TSTR},
//[_(range)]={.type= _TYPE_SINT|_TYPE_ARRAY},
[_(rt) ]= {.type = _TYPE_OID},
//[_(step)]={.type = _TYPE_SINT},
[_(sz)] = {.type = _TYPE_UINT},
[_(token)] = {.type = _TYPE_BSTR},
[_(units)] = {.type = _TYPE_TSTR},
};

/*! \brief Разбор строки запроса uri_query
	\return возвращает список параметров запроса 

	\note json_free_antistatic(response);
 */
static GSList* _uri_query_attr(uint8_t* query, bool CoAP){
	GSList  * attr = NULL;// список attr
	int klen = 0;
	//uint8_t* query  = ctx.uri_query;
	while (query!=NULL && query[-1]!=0xFF){
		uint8_t* key = query;
		uint8_t* value = _key_value_string(query, '=', &klen); // портит формат
		printf(" - attr %-.*s=%-.*s\n", klen, key, _strlen(value), value);
		int key_idx = _bsearch(key, klen, query_keys, LINK_ATTR_COUNT);
		if (key_idx>=0){// есть несколько вариантов string, uint, sint, oid, uuid, range...
			QueryNode_t* node = json_new(link_attr[key_idx].type);
			node->tag_id = key_idx;
			switch(link_attr[key_idx].type&0xF){
			case _TYPE_UINT: node->value.u = _strtoul(value, NULL);	 	break;
			case _TYPE_SINT: node->value.i = _strtol (value);	 	break;
			case _TYPE_OID : node->value.u = _value_to_oid(value);	
				//printf("OID=%08X,\n",  node->value.u);
			break;
			case _TYPE_TSTR: 
				node->value.s = _value_to_str(value);
				break;
			case _TYPE_BSTR: 
				break;
			case _TYPE_TSTR|_TYPE_ARRAY: 
				node->value.s = _value_to_str(value);
				if (0) {
					_value_tstr_seq(value, _strlen(value),',');
				}
				break;
			default: break;
			}
			attr = g_slist_append(attr, node);
		} else 
			printf(" - (%d): unknown attr %-.*s = %-.*s .. fial\n", __LINE__, klen, key, _strlen(value), value);
		if (CoAP)
			query = _key_value_next(query);
		else// HTTP uri-query
			query += _strlen(query)+1; 
	}
	return attr;
}
GSList* uri_query_attr(uint8_t* query){
	return _uri_query_attr(query, 0);
}
GSList* uri_query_attr_CoAP(uint8_t* query){
	return _uri_query_attr(query, 1);
}
/*! \brief Разбить строку на фрагменты, разделённые `&`, и приписать длины.
 *
 *  В позиции query[-1] стоит символ `?` или разделитель `&` —
 *  они заменяются на длину следующего фрагмента.
 *  Последний фрагмент заканчивается `0xFF`.
 *
 *  Используется для первичного разбора query-string HTTP GET-запроса.
 *
 *  Пример:
 *    вход:  "?rt=oic.wk.d&if=oic.if.baseline"
 *    после: [len]rt=oic.wk.d [len]if=oic.if.baseline 0xFF
 */
uint8_t* uri_query_split(uint8_t* query)
{
	const uint8_t delim = '&';
	uint8_t ch;
	if (query[0]=='?') query++;
	do{
		uint8_t* s = query;
		ch = *s++;
		while(ch!='\0'&& ch!=delim) ch = *s++;
		query[-1] = s-query-1;
		query = s;
	} while(ch==delim);
	query[-1] = 0xFF;
	return NULL;
}


/*! \brief Освободить структуру разбора запроса */
void uri_query_free(GSList* attr) 
{
    GSList * list = attr;
    while (list){
        QueryNode_t* node = (QueryNode_t*)list->data;
        g_slice_free(QueryNode_t, node); list->data = NULL;
        list = list->next;
    }
    g_slist_free(attr);
}
uint8_t* uri_query_debug(GSList*  attr){
	printf("attr debug:\n");
	while (attr){
		QueryNode_t* node = (QueryNode_t*) attr->data;
		if(node){
			printf(" - %s: ", query_keys[node->tag_id]);
			switch(node->type&0xF) {// базовые типы
			case _TYPE_UINT: printf("%"PRIu64" ", node->value.u); break;
			case _TYPE_SINT: printf("%"PRId64" ", node->value.i); break;
			case _TYPE_OID : 
				if (RT(node->value.u) < OBJECT_TYPE_COUNT)
					printf("%s@%"PRIu64" ", object_type_names[RT(node->value.u)], INS(node->value.u)); 
				break;
			case _TYPE_UINT|_TYPE_ARRAY: 
				printf("`%-.*s` ", _strlen(node->value.s), node->value.s); 
				break;
			case _TYPE_TSTR|_TYPE_ARRAY: 
				printf("`%-.*s` ", _strlen(node->value.s), node->value.s); 
				break;
			case _TYPE_TSTR: printf("`%-.*s` ", _strlen(node->value.s), node->value.s); 
				break;
			default: break;
			}
			printf("\n");
		}
		attr = attr->next;
	}
}
