/*! */
#ifndef JSON_H
#define JSON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <glib.h>

#if 0 // определено в r3_asn.h
/* типы как их понимает BACNet и R3 базовый тип 4 бита.  Типы кодируются через основные типы 
и дополнительные признаки размера (ll)
+-----------+--------+--------+-----------+
| Length ll | uint   | sint   | float     |
+===========+========+========+===========+
| 0         | uint8  | sint8  | binary16  |
+-----------+--------+--------+-----------+
| 1         | uint16 | sint16 | binary32  |
+-----------+--------+--------+-----------+
| 2         | uint32 | sint32 | binary64  |
+-----------+--------+--------+-----------+
| 3         | uint64 | sint64 | binary128 |
+-----------+--------+--------+-----------+
		Table 1: Length Values 
+-------+-------------------------------------------------------+
| Field | Use                                                   |
+=======+=======================================================+
| 0b010 | the constant bits 0, 1, 0                             |
+-------+-------------------------------------------------------+
| f(2)  | 0 for integer, 1 for float                            |
+-------+-------------------------------------------------------+
| s(0)  | 0 for float or unsigned integer, 1 for signed integer |
+-------+-------------------------------------------------------+
| e     | 0 for big endian, 1 for little endian                 |
+-------+-------------------------------------------------------+
| ll    | A number for the length (Table 1).                    |
+-------+-------------------------------------------------------+
		Table 2: Bit Fields in the Low 8 Bits of the Tag
*/
enum _ASN_TYPE {// типы для внутреннего представления
ASN_TYPE_NULL		=0,
ASN_TYPE_BOOLEAN	=1,// 1:signed содержит только знак
ASN_TYPE_UNSIGNED	=2,// 2:unsigned number
ASN_TYPE_INTEGER	=3,// 1:signed + 2:number
ASN_TYPE_REAL		=4,// 5:float 
ASN_TYPE_DOUBLE		=5,// кодируется через float+ll
ASN_TYPE_OCTETS		=6,
ASN_TYPE_STRING		=7,
ASN_TYPE_BIT_STRING	=8,// битовые упакованные типы
ASN_TYPE_ENUMERATED	=9,//
ASN_TYPE_DATE		=10,
ASN_TYPE_TIME		=11,
ASN_TYPE_OID		=12,// =0xC

ASN_TYPE_CHOICE	=13,	// =0xD тип не используется в протоколе
ASN_TYPE_ANY	=14,	// =0xE тип не используется в протоколе
ASN_TYPE_UDEF	=15,	// =0xF не определенный тип
};
#define ASN_CONTEXT(n) (((n)<<4)|0x08) // контекстный тип в протоколе BACnet
#endif

//#define OBJECT_ID_MASK  0x3FFFFF // 22 бита на идентификатор
#define UNDEFINED       0x3FFFFF
enum {// базовые типы данных, перечень должен быть общий для object.h json и IR -- внутреннее представление. 
    JSON_NULL=0,
    JSON_BOOL=1,
	JSON_UINT=2,
    JSON_INT =3,
    JSON_FLOAT=5,
    JSON_STRING=7,

//	JSON_ENUM  =9,
    JSON_OID   	=12,// идентификатор объекта
	JSON_CHOICE	=13,// выбор типа формата данных по идентификатору
	JSON_ANY 	=14,// используется в схемах
    JSON_OBJECT =15,// конструктивный тип CBOR_MAP
    JSON_ARRAY  =8, // Массив может быть типизованный, флаг JSON_ARRAY комбинируется с базовым типом
//	JSON_CONST =128,
};
#if  defined(__LP64__) || defined(__LLP64__) || defined(__ILP64__)
#elif !defined(__ILP32__) && (__SIZEOF_POINTER__ == 4) && (__SIZEOF_LONG__ == 4)
#define __ILP32__
#endif

typedef struct _JsonNode JsonNode;
typedef struct _JsonSchema JsonSchema;		 // статическая схема
typedef struct _JsonSchemaBin JsonSchemaBin; // бинарная скомпилированная схема

JsonNode* json_schema_select(GSList* list, const char *ref);

struct _JsonNode {
//	struct _JsonNode * next;// переделать всё чтобы избавиться от GSList
    int type;// основной тип
    GQuark tag_id;
    union {
#if 0// defined(__ILP32__) 
        float f;
        uint32_t u;
        int32_t i;
#else
        double f;
        uint64_t u;
        int64_t i;
#endif
        char* s;
        void* ref;
         bool b; // bool
        GSList* list;// переделать в child
		//struct _JsonNode * child;
    } value;
};
// \sa struct _ObjectProperty
struct _JsonSchema {
	const char* tag;    //!< может быть другой способ кодирования, при котором не используется имя
	uint16_t offset;	//!< смещение данных относительно начала структуры offsetof
    uint8_t type;		//!< тип содержимого по классификации
	//! флаги {oneOf, anyOf, allOf, not}, 
	uint8_t optional :1; //!< (o)
	uint8_t read_only:1; //!< (a)
    uint8_t additional:1; //!< объект может иметь произвольные свойства, кроме указанных additionalProperties:{},
    uint8_t required :1; //!< явное указание
	uint8_t unique	 :1; //!< требуется уникальность записи в списке itemUnique
	uint8_t anyOf    :1; //!< CHOICE(anyOf) - выбор из нескольких схем, ARRAY(STRU)+anyOf
	uint8_t last     :1; //!< последняя запись в списке правил
	union{
		union{
			struct {// кодирование маски для битовой упаковки данных 
				uint16_t len   	:11;//!< длина поля в битах -1 (1..64), или длина структуры данных в байтах
				uint16_t pos   	:5;	//!< позиция по адресу в битах (0..7), для строк - тип кодирования
			} mask;
			uint16_t size;	// Размер структуры
		};
        struct {
            uint16_t min;
            uint16_t max;
        } length; // длина строки
        struct {
            uint16_t min;
            uint16_t max;
        } items; // число элементов массива minItems maxItems
	};
    union {
	    const void* ref;  //!< вложение
        const char*  pattern;     //!< шаблон regexp
        const char*  format;      //!< формат данных: uri, ipv4, byte...
        const char** _enum;       //!< перечисление вариантов
        const char*  _const;	  //!< фиксированное значение строки
        uintptr_t default_value;
        struct {
            float min;
            float max;
        } range;
    };
};
static inline JsonNode* json_new(int type)
{
    JsonNode* js = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
    js->type = type;
    return js;
}
void      json_free(JsonNode* js);
void 	  json_free_antistatic(JsonNode* js);
/* JSON-строка в buf: кавычки и \" \\ \n \r \t \b \f. len == (size_t)-1 — до нуля. */
GString  *json_escape(GString *buf, const char *src, size_t len)
	__attribute__((warn_unused_result))
	__attribute__((nonnull(1, 2)));
/* Снять экранирование на месте. len == (size_t)-1 — до нуля. Пишет '\0', возвращает новую длину. */
int       json_unescape_inline(char *s, size_t len)
	__attribute__((warn_unused_result))
	__attribute__((nonnull(1)));
/* Дописать в buf расшифрованную строку, без кавычек. len == (size_t)-1 — до нуля. */
GString  *json_unescape(GString *buf, const char *src, size_t len)
	__attribute__((warn_unused_result))
	__attribute__((nonnull(1, 2)));
int 	  json_patch (JsonNode* js, JsonNode* patch);
void 	  json_object_merge_patch(JsonNode* js, JsonNode* patch);
/* end — первый байт за пределами буфера (s + len), может быть не '\0' */
JsonNode *json_value_end(char *s, char *end, char **tail, GError **error);
/* совместимость: C-строка */
JsonNode *json_value(char *s, char **tail, GError **error);
JsonNode* json_object_get(JsonNode* js, GQuark id);
#if 1
static inline GSList* json_detach_array(GSList** prev, GQuark id){
	GSList* list;
	while ((list = *prev)!=NULL) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id && (node->type==JSON_ARRAY  || node->type==JSON_OBJECT) ) {
			*prev = list->next; // исключить
			list->next = NULL;
			GSList* array = node->value.list; node->value.list = NULL;
			// g_slice_free1(sizeof(JsonNode), node);
			// g_slist_free(list);
			return array;
		}
		prev = &list->next;
	}
	return NULL;
}
static inline GSList* json_replace_array(GSList* list, GQuark id, GSList* array){
	while (list) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id && node->type==JSON_ARRAY) {
			GSList * ret = node->value.list; node->value.list = array; 
			return ret;
		}
		list = list->next;
	}
	return NULL;
}
static inline GSList* json_replace_object(GSList* list, GQuark id, GSList* obj){
	while (list) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id && node->type==JSON_OBJECT) {
			GSList * ret = node->value.list; node->value.list = obj; 
			return ret;
		}
		list = list->next;
	}
	return NULL;
}
#if 0
static inline JsonNode* json_del_object(GSList** prev, GQuark id){
	GSList* list;
	while (list = *prev) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id && node->type==JSON_OBJECT) {
			*prev = list->next;
			g_slist_free_1(list);
			//json_free_antistatic(node);
			return node;
		}
		prev = &list->next;
	}
	return NULL;
}
#endif
#endif
static inline GSList* json_get_object(GSList* list, GQuark id){
	while (list) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id) {
/*			if (node->type==JSON_LINK) {
				list = node->value.list;
				node = list->data;
			} */
			break;
		}
		list=list->next;
	}
	return list;
}
static inline JsonNode* json_get_node(GSList* list, GQuark id){
	while (list) {
		JsonNode* node = (JsonNode*)list->data;
		if (node->tag_id == id) {
			return node;
		}
		list=list->next;
	}
	return NULL;
}

/*! \breif выбрать элемент массива
	\param idx n-th array element */
static inline JsonNode* json_array_nth(JsonNode* js, int idx)
{
	GSList* list = g_slist_nth(js->value.list, idx);
    return list!=NULL? (JsonNode*)list->data: NULL;
}
static inline uint32_t json_array_length(JsonNode* js)
{
	return g_slist_length(js->value.list);
}

static inline void json_array_free(GSList* array){
	GSList* list = array;
	while (list) {
		JsonNode* node = (JsonNode*)list->data;
		json_free(node);
		list = list->next;
	}
	g_slist_free(array);
}

/*! \brief удалить элемент из списка полей объекта */
static inline
JsonNode* json_object_append(JsonNode* parent, JsonNode* js)
{
    parent->value.list = g_slist_append(parent->value.list, js);
    return parent;
}

void json_to_string(JsonNode* js, GString* str, int offset);
// API совместимо с KeyFile
void json_set_id_integer(JsonNode* js, GQuark group_id, GQuark attr_id, int32_t);// тип int может отличаться для разных платформ
void json_set_id_double (JsonNode* js, GQuark group_id, GQuark attr_id, double);
void json_set_id_value  (JsonNode* js, GQuark group_id, GQuark attr_id, const char*);
void json_set_id_boolean(JsonNode* js, GQuark group_id, GQuark attr_id, int);

int json_schema_valid	(const JsonSchema*, GError** error);
int json_schema_validate(const JsonSchema* schema, JsonNode *node, GError** error);

static inline float    json_object_get_float(JsonNode* js, GQuark id, float default_value){
	JsonNode* node = json_object_get(js, id);
	if (node!=NULL &&  node->type==JSON_FLOAT) 
		return node->value.f;
	return default_value;
}
static inline uint32_t json_object_get_uint(JsonNode* js, GQuark id, uint32_t default_value){
	JsonNode* node = json_object_get(js, id);
	if (node && (node->type==JSON_UINT || node->type==JSON_INT)) 
		return node->value.u;
	return default_value;
}
static inline  int32_t json_object_get_sint(JsonNode* js, GQuark id,  int32_t default_value){
	JsonNode* node = json_object_get(js, id);
	if (node && (node->type==JSON_INT || node->type==JSON_UINT)) 
		return node->value.i;
	return default_value;
}
static inline const char* json_object_get_string(JsonNode* js, GQuark id, const char* default_value){
	JsonNode* node = json_object_get(js, id);
	if (node!=NULL && (node->type==JSON_STRING)) 
		return node->value.s;
	return default_value;
}
static inline GSList*  json_object_get_array(JsonNode* js, GQuark id){
	JsonNode* node = json_object_get(js, id);
	if (node!=NULL && (node->type==JSON_ARRAY || node->type==JSON_OBJECT)) 
		return node->value.list;
	return NULL;
}
static inline GSList* json_set_uint(GSList* root, GQuark id, uint64_t value){
	JsonNode* node = json_get_node(root, id);
	if (node!=NULL){
		node->type    = JSON_UINT;
		node->value.u = value;
	} else {
	    node = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
	    node->type 	  = JSON_UINT;
		node->value.u = value;
		node->tag_id  = id;
		root = g_slist_append(root, node);
	}
	return root;
}
static inline GSList* json_set_string(GSList* root, GQuark id, char* value){
	GSList* list = root;
	if (id  !=0 && root!=NULL) list = json_get_object(root, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_STRING)
			node->value.s = value;
	} else {
	    JsonNode* node = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
	    node->type 	  = JSON_STRING;
		node->value.s = value;
		node->tag_id  = id;
		root = g_slist_append(root, node);
	}
	return root;
}
static inline GSList* json_set_float(GSList* root, GQuark id, float value){
	JsonNode* node;
	node = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
	node->type = JSON_FLOAT;
	node->value.f = value;
	node->tag_id = id;
	return g_slist_append(root, node);
}
static inline GSList* json_set_array(GSList* root, GQuark id, GSList* array){
	JsonNode* node;
	node = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
	node->type = JSON_ARRAY;
	node->value.list = array;
	node->tag_id = id;
	return g_slist_append(root, node);
}
static inline GSList* json_set_object(GSList* root, GQuark id, GSList* array){
	GSList* list = json_replace_object(root, id, array);
	if (list==NULL){
	    JsonNode* node = (JsonNode*)g_slice_alloc0(sizeof(JsonNode));
	    node->type = JSON_OBJECT;
		node->value.list = array;
		node->tag_id = id;
		root = g_slist_append(root, node);
	} else {// удалить старый объект
		json_array_free(list);
	}
	return root;
}

#if 1// json_get_*(list) Интерфейс работает со списками 
static inline uint64_t json_get_oid (GSList* list, GQuark id, uint32_t default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_OID)
			return node->value.u;
	}
	return default_value;
}
static inline uint64_t json_get_uint(GSList* list, GQuark id, uint64_t default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_UINT || node->type==JSON_INT)
			return node->value.u;
	}
	return default_value;
}
static inline bool json_get_bool(GSList* list, GQuark id, bool default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_BOOL)
			return node->value.b;
	}
	return default_value;
}
static inline int64_t json_get_sint(GSList* list, GQuark id, int64_t default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_UINT || node->type==JSON_INT)
			return node->value.i;
	}
	return default_value;
}
static inline float json_get_float(GSList* list, GQuark id, float default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_FLOAT)
			return node->value.f;
		if (node->type==JSON_INT)
			return node->value.i;
		if (node->type==JSON_UINT)
			return node->value.u;
	}
	return default_value;
}
static inline double json_get_double(GSList* list, GQuark id, double default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_FLOAT)
			return node->value.f;
	}
	return default_value;
}
static inline const char* json_get_string(GSList* list, GQuark id, const char* default_value){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_STRING)
			return node->value.s;
	}
	return default_value;
}
/*! \brief по списку параметров находит объект или список с данным идентификатором 
	\param id идентификатор тега
	\return возвращает список или содержимое объекта */
static inline GSList* json_get_array(GSList* list, GQuark id){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_ARRAY || node->type==JSON_OBJECT)
			return node->value.list;
	}
	return NULL;
}
#endif
/*
static inline GSList* json_array_get(GSList* list, GQuark id){
	if (id  !=0) list = json_get_object(list, id);
	if (list!=NULL){
		JsonNode* node  = list->data;
		if (node->type==JSON_ARRAY || node->type==JSON_OBJECT)
			return node->value.list;
	}
	return NULL;
}*/
void json_array_to_string(GSList* list, GString* str, int offset);
static inline const char* json_array_get_string(GSList* list, int idx, const char* default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_STRING)
			return node->value.s;
	}
	return default_value;
}
static inline GSList* json_array_get_array(GSList* list, int idx,  GSList* default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_ARRAY || node->type==JSON_OBJECT)
			return node->value.list;
	}
	return default_value;
}
static inline uint64_t json_array_get_uint(GSList* list, int idx, uint32_t default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_UINT || node->type==JSON_INT)
			return node->value.u;
	}
	return default_value;
}
static inline int64_t json_array_get_sint(GSList* list, int idx, int32_t default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_INT || node->type==JSON_UINT)
			return node->value.i;
	}
	return default_value;
}
static inline bool json_array_get_bool(GSList* list, int idx, bool default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_BOOL)
			return node->value.b;
	}
	return default_value;
}
static inline float json_array_get_float(GSList* list, int idx, float default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_FLOAT)
			return node->value.f;
		if (node->type==JSON_INT)
			return node->value.i; 
		if (node->type==JSON_UINT)
			return node->value.u; 
	}
	return default_value;
}
static inline double json_array_get_double(GSList* list, int idx, double default_value){
	if (idx !=0) list = g_slist_nth(list, idx);
	if (list!=NULL){
		JsonNode* node  = (JsonNode*)list->data;
		if (node->type==JSON_FLOAT)
			return node->value.f;
		if (node->type==JSON_INT)
			return node->value.i; 
		if (node->type==JSON_UINT)
			return node->value.u; 
	}
	return default_value;
}
#ifdef __cplusplus
}
#endif
#endif // JSON_H
