/*! json_schema

\see (https://json-schema.org/draft/2020-12/json-schema-core)
\see (https://json-schema.org/draft/2020-12/schema)
\see (https://github.com/modelcontextprotocol/modelcontextprotocol/tree/main/schema/2026-07-28)
\sa [RFC8259]The JavaScript Object Notation (JSON) Data Interchange Format, December 2017
    (https://www.rfc-editor.org/info/rfc8259)

\sa  https://github.com/json-schema-org/JSON-Schema-Test-Suite

Сборка:
    $ gcc -DTEST_SCHEMA -o json_schema -I. json.c json_schema.c regex.c base64.c \
        r3_args.c r3_quark.c r3_slist.c r3_slice.c r3_string.c
Валидация объектов:
    $ ./json_schema --ref={#/$defs/ClientRequest} --schema={schema.json} {example}.json 
Генерация схемы:
    $ ./json_schema -x --schema={schema.json} 
    $ ./json_schema -s ../R3-net/schema/schema_2025-11-25.json > test_schema.c
Самотестирование:
    $ ./json_schema --selftest 

## Валидация схемы 

    выполняется не по всем правилам, а по указанной схеме, одному списку правил. 
    Такой подход позволяет существенно упростить и ускорить валидацию.

## Разбор схем

    **Представление схемы (type:"object")**  

    .ref - ссылается на описание вложенных полей JsonSchema[]
    .required - обязательное поле
    .additional - содержит дополнительные поля

    **Обработка списков CHOICE allOf / anyOf / oneOf** 

    .ref - ссылается на список схем JsonSchema**
    .anyOf - любой  набор CHOICE из списка .ref = JsonSchema**
    .allOf - полный набор CHOICE из списка .ref = JsonSchema**

    **Представление схемы (type:"array")**  

    Может быть представлено разными базовыми типами
    - ARRAY(STRU) массив структур "object"
    - ARRAY(TSTR) массив строк
    - ARRAY(SINT) массив целочисленный
    - ARRAY(REAL) массив в числовом формате

    .default
    .minItems -> .length.min
    .maxItems -> .length.max

    **Представление схемы (type:"string")**  

    .ref - указывает на строку, из которой наследуется описание
    .enum - значение задано перечислением вариантов
    .const - фиксированное значение read-only
    .default - значение по умолчанию
    .pattern - шаблон проверки, должен содержать символы /^.../
    .format - одно из обозначений: 
        "uri", 
        "byte", -- для кодирования BSTR + base64
        "date","date-time","email","uri", "uri-template"
    .minLength - диапазон длины
    .maxLength

    поддержка реализуется как default, format, minLength, maxLength.

    **Представление схемы JSON_BITS**  

    Поле может быть packed signed/unsigned и big-endian/little-endian
    .default  -
    .mask.len - длина поля 1-64 бит
    .mask.pos - смещение бит в шаблоне, 0-7

    **Представление схемы (type:"number")**  

    .minimum - 
    .maximum -
    .range={min, max} диапазон значений .min - .max

    **Представление схемы JSON_INT (type:"integer")**  

    .default - значение по умолчанию

    **Представление схемы JSON_INT (type:"boolean")**  

    .default - значение по умолчанию

    **Не типизованные схемы JSON_ANY**  
    Представлены как JSON_ANY

 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <glib.h>
#include "iot_objects.h" // опирается на расширенные типы данных
#include "json.h"

#define _TYPE_STRU _TYPE_STRUCT
#define ARRAY(t) JSON_ARRAY|_TYPE_##t

#define _SCHEMA_NAMESPACE \
    TAG($id),TAG($anchor),TAG($defs),TAG($ref),TAG($schema),TAG($comment),\
    TAG($vocabulary),TAG($dynamicRef),TAG($dynamicAnchor),\
	TAG(type),TAG(title),TAG(description),TAG(properties),TAG(required),TAG(additionalProperties),\
    TAG(const),TAG(default),TAG(pattern),TAG(enum),TAG(format),TAG(minimum),TAG(maximum),\
    TAG(minLength),TAG(maxLength),TAG(exclusiveMinimum),TAG(exclusiveMaximum),\
    TAG(examples),TAG(items),TAG(minItems),TAG(maxItems),TAG(uniqueItems),\
    TAG(oneOf),TAG(allOf),TAG(anyOf),TAG(not),TAG(multipleOf),TAG(if),TAG(then),TAG(else)

// Перечисление идентификаторов полей в запросах и ответах протокола Startum
#define TAG(name) #name // stringify
#define TAG2(name,x) x // stringify
static const char* names[] = {// список имен идентификаторов
	_SCHEMA_NAMESPACE,
	NULL
};
#undef TAG
#undef TAG2
#define TAG(name) SCHEMA_TAG_##name // concatenate
enum {// перечисление идентификаторов
	_SCHEMA_NAMESPACE,
	_SCHEMA_TAG_COUNT
};

static GQuark tags[_SCHEMA_TAG_COUNT];
static void __attribute__((constructor)) _tag_init()
{// статический конструктор, формирует таблицу идентификаторов
	for(int i=0; i<_SCHEMA_TAG_COUNT; i++){
		tags[i] = g_quark_from_static_string(names[i]);
	}
}
#undef  TAG
#define TAG(n) .tag = #n
#define ID(n) tags[SCHEMA_TAG_##n]
#define _(n) #n
#define _NS _(jsonrpc),_(id),_(params),_(method)

// https://github.com/modelcontextprotocol/modelcontextprotocol/tree/main/schema/2026-07-28

// схема конфигурационного файла
const JsonSchema config_schema[] = {
    {.type = JSON_OBJECT, TAG(dev), .ref=(JsonSchema[]){
        {.type = JSON_STRING, TAG(type)},
        {.type = JSON_STRING, TAG(name)},
        {.type = JSON_STRING, TAG(description)},
        {.type = JSON_STRING, TAG(location)},
        {0}
      },
    },
    {.type = JSON_OBJECT, TAG(ctrl), .ref=(JsonSchema[]){
        {.type = JSON_STRING, TAG(type)},
        {0}
      },
    },
    {.type = ARRAY(STRU), TAG(bus), .ref=(JsonSchema[]){
        {.type = JSON_STRING, TAG(type), ._enum = (const char*[]){"uart","fpga"}},
        {.type = JSON_STRING, TAG(name)},
        {.type = JSON_STRING, TAG(path)},
        {.type = JSON_STRING, TAG(baudrate)},
        {.type = JSON_UINT,   TAG(gpio_rst)},
        {.type = JSON_UINT,   TAG(gpio_pd)},
        {0}
      }
    },
    {.type = JSON_OBJECT,   TAG(psu), .ref=(JsonSchema[]){
        {.type = JSON_STRING, TAG(type)},
        {.type = JSON_STRING, TAG(name)},
        {.type = JSON_STRING, TAG(path)},
        {.type = ARRAY(UINT), TAG(port), .range={ .min=0, .max = 999}},
        {0}
      },
    },
    {.type = ARRAY(STRU), TAG(cnt), .ref=(JsonSchema[]){
        {0}
      },
    },
    {.type = ARRAY(STRU), TAG(pool), .ref=(JsonSchema[]){
        {.type = JSON_STRING,  TAG(url)  },
        {.type = JSON_STRING,  TAG(miner), .optional=true},
        {.type = ARRAY(STRU),  TAG(addr), .optional=true},
        {.type = JSON_STRING,  TAG(worker)},
        {.type = JSON_STRING,  TAG(login)},
        {.type = JSON_STRING,  TAG(passwd)},
        {0}
      },
    },
    {0}
};
#undef TAG
#define TAG(n) g_quark_from_static_string(#n)
extern int regex(const char *re, const char *s);
const JsonSchema* json_schema_get_param(const JsonSchema* param_list, GQuark param_id){
    const char* tag = g_quark_to_string(param_id);
    const JsonSchema* param = param_list;
    for(;param->type!=0; param++){
        if (strcmp(param->tag, tag) == 0) break;
    }
    return param;
}
int json_param_validate(JsonNode *node, const JsonSchema* param_list, GQuark param_id){
     const JsonSchema* param = json_schema_get_param(param_list, param_id);
    if (node->type == param->type) {
        switch (param->type & _TYPE_BASE){ // базовые типы
        case _TYPE_BOOL: {
            if (param->type == _TYPE_ENUM) {// тип задан перечислением 8+1

            }
        } break;
        case _TYPE_UINT: {
            return node->value.u>=param->range.min && node->value.u<=param->range.max;
        } break;
        case _TYPE_SINT: {
            return node->value.i>=param->range.min && node->value.i<=param->range.max;
        } break;
        case _TYPE_SDNV: { 
        } break;
        case _TYPE_REAL: {
            return node->value.f >= param->range.min  && node->value.f <= param->range.max;
        } break;
        case _TYPE_BSTR: {
            if (_TYPE_BSTR_BIGNUM);
        } break;
        case _TYPE_TSTR: {
            const char* regexp = param->pattern;
            if (_TYPE_TSTR_BASE64);
            if (_TYPE_TSTR_URI);
            return regex(regexp, node->value.s);
        } break;
        default: break;
        }
    }
}

typedef struct _JsonSchemaBin JsonSchemaBin;
struct _JsonSchemaBin { // \sa struct _ObjectProperty
    uint16_t tag_id;    //!< GQuark или номер по словарю
//    struct _ObjectProperty 
    uint16_t offset;    //!< смещение в структуре данных
    uint8_t  type    :7;//!< базовые типы: _TYPE_NULL, _TYPE_BOOL, _TYPE_UINT, _TYPE_SINT, и CHOICE, ARRAY(STRU), ARRAY(TSTR)
    uint8_t  optional:1;//!< !required
    uint8_t  required:1;//!< !optional
    uint8_t  last    :1;//!< последняя запись в списке схем
    uint8_t  flags;     //!< флаги {oneOf, anyOf, allOf, not}; const, default, enum, pattern, format ...
    uint16_t size;      //!< размер элемента данных
    const uint8_t *rules;// дополнительные свойства, состав определяется флагами
    const void    *ref;
};
/*! Схема может быть упакована в бинарный формат 
    Например, чтобы выполнить валидацию типа String нужно последовательно читать из потока:
    флаги, константу, значения минимума, максимума, enum, и пр. 
    Компилятор схемы создает бинарный файл с точками входа под каждый объект из $defs и _top_level. 
 */
/*! \brief проверить соответствие схеме  
    \return позицию в листе или ошибку < 0 
 */
static inline bool _flag(uint32_t *f){ return (*f>>=1)&1; }
static inline uint16_t _get_len(uint8_t *s, uint8_t **e) {
    uint16_t value = *(uint16_t*)s;
    *e = s + sizeof(value);
    return value;
}
static inline float _get_float(uint8_t *s, uint8_t **e){
    float value = *(float*)s; 
    *e = s + sizeof(value);
    return value;
}
static inline char* _get_str(uint8_t *s, uint8_t **e) {
    int len = *s++;
    char* value = s;
    *e = s + len;
    return value;
}
static inline unsigned _get_tag(uint8_t *s, uint8_t **e) {
    unsigned value = 0;
    do {
        value = (value<<7) | (*s & 0x7F);
    } while (*s++ & ~0x7F);
    *e = s;
    return value;
}
static inline int _get_int(uint8_t *s, uint8_t **e){
    int value = *(int*)s; 
    *e = s + sizeof(value);
    return value;
}
// валидация формата path, byte, hex, base64, uri, uri-template, ....
static int format(GQuark tag, const char* str){
    return 0;
}
// проверка по списку enum
static int enum_l(char* _enum, const char* str){
    return 0;
}
// регулярное выражение
static int pattern(char* re, const char* str){
    return regex(re, str);
}

#define BASE_TYPE(schema) ((schema)->type&_TYPE_BASE)
#define IS_ANY_TYPE(schema) ((schema)->type == _TYPE_UNDEF)
#define IS_CHOICE(schema) (((schema)->type&0xF) == _TYPE_CHOICE)
#define IS_STRUCT(schema) (((schema)->type) == _TYPE_STRUCT)
// это самое чудное что может быть: надо создать бинарный поток из описания в формате Json Schema

const char* _types[] = {
    "array", 
    "boolean", 
    "integer", 
    "number", 
    "object", 
    "string" };

JsonSchemaBin* json_schema_bin_new(GSList* inputSchema,  GError** error){
    GSList* properties = json_get_array(inputSchema, ID(properties));
    int len = g_slist_length(properties);
    // на каждое свойство выделяется 32 байта
    JsonSchemaBin* schema = g_malloc0(len*sizeof(JsonSchemaBin));
    GSList*list = properties;
    for (int i=0;i<len; i++) {// разбор свойств
        JsonNode *prop = list->data;
        schema[i].offset;
        // schema[i].type = _get_type(prop->value.list);
        schema[i].size ;
        list = list->next;
    }
    GSList* required  = json_get_array(inputSchema, ID(required));
    return NULL;
}
int json_schema_bin_validate(const JsonSchemaBin* schema, JsonNode *node, GError** error){
    int res;
    uint32_t f;
    uint8_t *s;

    do {
        JsonNode *n;
        while ((n = json_get_node(node->value.list, schema->tag_id))==NULL) {
            if (!schema->optional || schema->last) return -1;
            schema++;
        } // найдена нода по списку
        f = schema->flags; 
        s = (uint8_t*)schema->rules; 
        
        if (IS_ANY_TYPE(schema)) {// если при этом тип ноды попадает в маску разрешенных типов
            return 0;
        } else
        /* --- CHOICE (anyOf/oneOf/allOf) --- */
        if (IS_CHOICE(schema)) {
        /*  allOf: (AND) Must be valid against all of the subschemas
            anyOf: (OR)  Must be valid against any of the subschemas
            oneOf: (XOR) Must be valid against exactly one of the subschemas
            not  : (NOT) Must not be valid against the given schema
        */
            bool is_one = _flag(&f);
            bool is_any = _flag(&f);
            bool is_all = _flag(&f);

            const JsonSchemaBin **vars = (const JsonSchemaBin **)schema->ref;
            int matched = 0, i = 0;
            for (; vars[i]; i++) {
                if (json_schema_bin_validate(vars[i], node, NULL) == 0){
                    if (is_one && matched) return -1;
                    if (is_any) return  0;
                    matched++;
                } else 
                    if (is_all) return -1;
            }
            if (is_any && matched==0) return -1;
            if (is_all && matched!=i) return -1;
            if (is_one && matched!=1) return -1;    
            return 0;
        }
        if (node->type == JSON_OBJECT) 
        {// конструктивный тип
            if (!IS_STRUCT(schema)) return -1;
            GSList* list = node->value.list;
            while (list) {
                node = (JsonNode*)list->data;
                res = json_schema_bin_validate(schema->ref, node, error);
                if (res<0) return res;
                list = list->next;
            }
        } else 
        if (node->type == JSON_ARRAY){
            if (!IS_ARRAY(schema)) return -1;
            // базовый тип может быть BSTR(6) TSTR(7), BOOL(1), UINT(2), SINT(3), REAL(5), STRU(0) или по выбору ANY
            int n=0;
            // возвращает базовый тип JSON или JSON_OBJECT
            uint8_t base_type = schema->type == ARRAY(STRU)?JSON_OBJECT: BASE_TYPE(schema);
            GSList* list = node->value.list;
            while (list) {
                node = (JsonNode*)list->data;
                if (node->type!= base_type) return -1;
                if (schema->ref) {
                    res = json_schema_bin_validate(schema->ref, node, error);
                    if (res<0) return res;
                }
                n++;
                list = list->next;
            }
            if (_flag(&f) && _get_len(s,&s)>n) return -1;
            if (_flag(&f) && _get_len(s,&s)<n) return -1;
        } else 
        {// примитивный тип
            if (node->type != BASE_TYPE(schema)) return -1;
            if (node->type == JSON_STRING) {
                if (_flag(&f)) // const
                    return (strcmp(_get_str(s,&s), node->value.s)!=0)? -1: 0;
                int len = strlen(node->value.s);
                if (_flag(&f) && _get_len(s,&s)>len) return -1;// minLength
                if (_flag(&f) && _get_len(s,&s)<len) return -1;// maxLength
                if (_flag(&f) && regex (_get_str(s,&s), node->value.s)) return -1;
                if (_flag(&f) && format(_get_tag(s,&s), node->value.s)) return -1;
                if (_flag(&f) && enum_l(_get_str(s,&s), node->value.s)) return -1;
            } else
            if (node->type == JSON_BOOL ) {
                if (_flag(&f))  // const
                    return node->value.b==_flag(&f)?-1:0;
            } else 
            if (node->type == JSON_INT  ) {
                if (_flag(&f))  // const
                    return node->value.f!=_get_float(s,&s)?-1:0;
                if (_flag(&f) && node->value.i<_get_len(s,&s)) return -1;// minimum
                if (_flag(&f) && node->value.i>_get_len(s,&s)) return -1;// maximum
                if (_flag(&f) && node->value.i%_get_int(s,&s)) return -1;// multipleOf
            } else 
            if (node->type == JSON_FLOAT) {
                if (_flag(&f))  // const
                    return node->value.f!=_get_float(s,&s)?-1:0;
                if (_flag(&f) && node->value.i<_get_float(s,&s)) return -1;// minimum
                if (_flag(&f) && node->value.i>_get_float(s,&s)) return -1;// maximum
            } else 
                return -1;
            if (_flag(&f)) {// ссылается на другую запись
                res = json_schema_bin_validate(schema->ref, node, error);
                if (res<0) return res;
            }

        }
    } while(!(schema++)->last);
    return -1;
}
#if defined(TEST_SCHEMA)
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
/*! \brief Json-reference выбрать из схемы `#/$defs/{name}` по ссылке от корня документа
 */
JsonNode* json_schema_select(GSList* list, const char *ref) {
    char tokens[64];
    if (ref[0]=='#') ref++;
    if (ref[0]=='/') ref++;
    strncpy(tokens, ref, 64);
    char* s = (char*)tokens;
    char* s_end = s;
    JsonNode* node  = NULL;
    while (list) {
        const char* token = strtok_r(s, "/", &s_end);// выделить токен
        // printf("select token %s\n", token);
        if (token==NULL) return node;
        node  = json_get_node(list, g_quark_from_string(token));
        if (node==NULL) break;
        if (s_end==NULL) return node;
        list = node->type==JSON_OBJECT? node->value.list: NULL;
        s = NULL;
    }
    // printf("token not found\n");
    return NULL;
}

/*! 
Правила генерации схемы:
 * Мы разбираем объекты верхнего уровня '#/$defs'. Для каждого объекта создается своя запись с именем из схемы
    ``
 * Если на верхнем уровне не типизованный объект, заданный как перечисление вариантов anyOf, создаем CHOICE anyOf
    `const JsonSchema* ${name}[] = {` -- перечисление вариантов
 
 */

 /* ---------- helpers ---------- */
static int is_required(const char* tag, GSList* list){
    while(list) {
        JsonNode* node = list->data;
        if (node->type == JSON_STRING && strcmp(tag, node->value.s)==0)
            return 1;
        list = list->next;
    }
    return 0;
}
static const char* cutoff_ref(const char* prefix, const char* str){
    int len = strlen(prefix);
    if (strncmp(prefix, str, len)==0) str+=len;
    if (str[0]=='/') str++;
    return str;
}
const char* _compress(const char* str){
    int len = strlen(str);
    char* s = (char*)str;
    char* p = (char*)str;
    for(int i=0; i<len; ++i){
        if (*s=='\\'){
            s++;
            switch (*s) {
            case 'r':              s++; break;
            case 'n': *p++ = '\n'; s++; break;
            default: *p++ = *s++; break;
            }
        } else 
            *p++ = *s++;
    }
    return str;
}
/*! отображает параметры объекта
    \param required_params - список обязательных полей в структуре
 */
int json_schema_print        (GSList* root, GSList* list, int tab, GSList* required,    const char* defs);
int json_schema_object_print (GSList* root, GSList* list, int tab, const char* tagname, const char* defs)
{
    const char* title = json_get_string(list, ID(type), NULL);
    
    if (title && tab==0) 
        printf("/*! \\brief %s */\n", title);
    JsonNode* type_node = json_get_node(list, ID(type));
    GSList* properties = json_get_array(list, ID(properties));
    GSList* required   = json_get_array(list, ID(required));
    GSList* additionalProperties = json_get_array(list, ID(additionalProperties));
    if (tab==0) {//top level
        const char* description = json_get_string(list, ID(description), NULL);
        if (description) printf("/* %s\n */\n", _compress(description));
        printf("const JsonSchema %s[] = {// JSON_OBJECT\n", tagname);
    } else {

        printf("%*s{.type=JSON_OBJECT, TAG(%s)", tab, "", tagname);
        if (additionalProperties) printf(", .additional=1");
        if(is_required(tagname, required))
            printf(", .required=1");
    }
    if (properties) {// разбор свойств, свойство может быть с префиксом oneOf->JSON_CHOICE
        if (tab) printf(", .ref=(const JsonSchema[]){\n");
        json_schema_print(root, properties, tab+2, required, defs);
        if (tab) printf("%*s}", tab, "");
    }
    if (list->next==NULL && tab>0)
        printf(", .last=1"); // последнее правило в списке
    if (tab==0) {//top level
        printf("};\n");
    } else 
        printf("},\n");
}
int json_schema_print(GSList* root, GSList* list, int tab, GSList* required_params, const char* defs)
{
//    GSList* list = root;
    while(list) {
        JsonNode* node = (JsonNode*)list->data;
        if (node->type == JSON_OBJECT) {
            const char* tagname = g_quark_to_string(node->tag_id);
            const char* ref = json_get_string(node->value.list, ID($ref), NULL);
            const char* description = json_get_string(node->value.list, ID(description), NULL);
            JsonNode* type_node = json_get_node(node->value.list, ID(type));
            const char* type=NULL;// = json_get_string(node->value.list, ID(type), NULL);
            if (type_node==NULL) {
            } else
            if (type_node->type==JSON_STRING) {// как правило представлен типом "string"
                type = type_node->value.s;
            } else 
            if (type_node->type==JSON_ARRAY) {// может быть представлен несколькими типами: int,string

            }
            if (type==NULL) {// `oneOf`, `anyOf`, `allOf`, `not` - может быть одно правило или множество
                GSList* oneOf =  json_get_array(node->value.list, ID(oneOf));
                if (oneOf) {
                    printf("%*s{.type=JSON_CHOICE, TAG(%s), .oneOf", tab, "", tagname);
                }
                GSList* anyOf =  json_get_array(node->value.list, ID(anyOf));
                if (anyOf) {
                    if (tab==0){
                        if (description) printf("/* %s\n */\n", description);
                        printf("const JsonSchema* %s[] = {// CHOICE anyOf\n", tagname);
                    } else
                        printf("%*s{.type=CHOICE(anyOf), TAG(%s), .ref = (const JsonSchema*[]){"
                            "// CHOICE anyOf\n", tab, "", tagname);
                    GSList* l = anyOf;
                    while (l) {
                        JsonNode* n = l->data;
                        if (n->type==JSON_OBJECT) {
                            const char* ref = json_get_string(n->value.list, ID($ref), NULL);
                            if (ref) {
                                printf("%*s%s,\n", tab+2, "", cutoff_ref(defs, ref));
                            }
                        }
                        l = l->next;
                    }
                    printf("%*sNULL\n%*s}", tab+2, "", tab, "");
                    if(is_required(tagname, required_params)) {
                        printf(", .required=1");
                    }
                    if (list->next==NULL && tab>0)
                        printf(", .last=1"); // последнее правило в списке
                    if (tab==0)
                        printf(";\n");
                    else 
                        printf("},\n");
                }
                GSList* allOf =  json_get_array(node->value.list, ID(allOf));
                if (allOf) {
                    if (tab==0) {
                        if (description) printf("/* %s\n */\n", description);
                        printf("const JsonSchema* %s[] = {// CHOICE anyOf\n", tagname);
                    } else
                        printf("%*s{.type=CHOICE(allOf), TAG(%s), .ref = (const JsonSchema*[]){"
                            "// CHOICE allOf\n", tab, "", tagname);
                    GSList* l = allOf;
                    while (l) {
                        JsonNode* n = l->data;
                        if (n->type==JSON_OBJECT) {
                            const char* ref = json_get_string(n->value.list, ID($ref), NULL);
                            if (ref) {
                                printf("%*s%s,\n", tab+2, "", cutoff_ref(defs, ref));
                            }
                        }
                        l = l->next;
                    }
                    printf("%*sNULL\n%*s}", tab+2, "", tab, "");
                    if(is_required(tagname, required_params)) {
                        printf(", .required=1");
                    }
                    if (list->next==NULL || tab==0)
                        printf(", .last=1"); // последнее правило в списке
                    if (tab==0)
                        printf(";\n");
                    else 
                        printf("},\n");
                }
                GSList* not =  json_get_array(node->value.list, ID(not));
                if (not) {
                    printf("%*s.type=JSON_CHOICE, TAG(%s), .not", tab, "", tagname);
                }
                // это может быть перечисление enum -> _TYPE_ENUM тип "string"
                GSList* enum_ =  json_get_array(node->value.list, ID(enum));
                // if (enum_ ) _exit(0);
                if (!oneOf && !allOf && !anyOf && !not) {
                    if (ref) {// dereference
                        node = json_schema_select(root, ref);
                        type = json_get_string(node->value.list, ID(type), NULL);
                    }
                    if (tab==0){
                        if (description) printf("/* %s\n */\n", _compress(description));
                        printf("const JsonSchema %s =\n", tagname);
                    }
                    if (type==NULL){
                        printf("%*s{.type=JSON_ANY,    TAG(%s)", tab, "", tagname);
                        if (ref) 
                            printf(", .ref=&%s", cutoff_ref(defs, ref));
                    } else {// типизованный со ссылкой
                        if (strcmp(type,"object")==0) {
                            printf("%*s{.type=JSON_OBJECT, TAG(%s)", tab, "", tagname);
                            if (ref) 
                                printf(", .ref=%s", cutoff_ref(defs, ref));
                        } else {// простой тип
                            if (strcmp(type,"string")==0) {
                                printf("%*s{.type=JSON_STRING, TAG(%s)", tab, "", tagname);
                            } else
                            if (strcmp(type,"integer")==0) {
                                printf("%*s{.type=JSON_INT,    TAG(%s)", tab, "", tagname);
                            } else
                            if (strcmp(type,"number")==0) {
                                printf("%*s{.type=JSON_FLOAT,  TAG(%s)", tab, "", tagname);
                            }
                            if (ref) 
                                printf(", .ref=&%s", cutoff_ref(defs, ref));
                        }
                    }
                    if(is_required(tagname, required_params)) {
                        printf(", .required=1");
                    }
                    if (list->next==NULL || tab==0)
                        printf(", .last=1"); // последнее правило в списке
                    if (tab==0)
                        printf("};\n");
                    else 
                        printf("},\n");
                }
            } else 
            if (strcmp(type, "object") == 0) {
                GSList* additionalProperties = json_get_array(node->value.list, ID(additionalProperties));
                if (tab==0) {//top level
                    if (description) printf("/* %s\n */\n", _compress(description));
                    printf("const JsonSchema %s[] = {// JSON_OBJECT\n", tagname);
                } else {
                    printf("%*s{.type=JSON_OBJECT, TAG(%s)", tab, "", tagname);
                    if (additionalProperties) printf(", .additional=1");
                    if(is_required(tagname, required_params))
                        printf(", .required=1");
                    if (ref) printf(", .ref=%s", cutoff_ref(defs, ref));
                    ref = NULL;
                }
                GSList* properties = json_get_array(node->value.list, ID(properties));
                if (properties) {// разбор свойств, свойство может быть с префиксом oneOf->JSON_CHOICE
                    GSList* required   = json_get_array(node->value.list, ID(required));
                    if (tab) printf(", .ref=(const JsonSchema[]){\n");
                    json_schema_print(root, properties, tab+2, required, defs);
                    if (tab) printf("%*s}", tab, "");
                }
                if (list->next==NULL && tab>0)
                    printf(", .last=1"); // последнее правило в списке
                if (tab==0) {//top level
                    printf("};\n");
                } else 
                    printf("},\n");
            } else 
            if (strcmp(type, "array" ) == 0) {
                if (tab==0) {
                    if (description) printf("/* %s\n */\n", _compress(description));
                    printf("const JsonSchema %s =\n", tagname);
                }
                GSList* items = json_get_array(node->value.list, ID(items));
                unsigned int minItems = json_get_uint(node->value.list, ID(minItems), 0);
                unsigned int maxItems = json_get_uint(node->value.list, ID(maxItems), 0);
                // unsigned int _default = json_get_uint(node->value.list, ID(default), 0);
                const char* stype =  NULL;
                if (items) {// разбор свойств, свойство может быть с префиксом oneOf->JSON_CHOICE
                    stype =  json_get_string(items, ID(type), NULL);
                    const char* ref = json_get_string(items, ID($ref), NULL);
                    if (stype==NULL && ref) {//dereference
                        node = json_schema_select(root, ref);
                        stype =  json_get_string(node->value.list, ID(type), NULL);
                    }
                    if (stype==NULL) {
                        GSList* anyOf = json_get_array(node->value.list, ID(anyOf));
                        printf("%*s{.type=ARRAY(STRU), TAG(%s)", tab, "", tagname);
                        if (anyOf) printf(", .anyOf=1");
                        if (ref) printf(", .ref=%s", cutoff_ref(defs, ref));
                    } else
                    if (strcmp(stype, "object")==0) {
                        printf("%*s{.type=ARRAY(STRU), TAG(%s)", tab, "", tagname);
                        if (ref) printf(", .ref=%s", cutoff_ref(defs, ref));
                    } else {// простые типы
                        if (strcmp(stype, "number")==0) {
                            printf("%*s{.type=ARRAY(REAL), TAG(%s)", tab, "", tagname);
                        } else
                        if (strcmp(stype, "integer")==0) {
                            printf("%*s{.type=ARRAY(SINT), TAG(%s)", tab, "", tagname);
                            if (!ref) {
                                JsonNode* n = json_get_node(items, ID(minimum));
                                JsonNode* m = json_get_node(items, ID(maximum));
                                if (n && n->type==JSON_INT)
                                    printf(", .range.min=%"PRId64, n->value.i);
                                if (m && m->type==JSON_INT)
                                    printf(", .range.max=%"PRId64, m->value.i);
                            }
                        } else
                        if (strcmp(stype, "boolean")==0) {
                            printf("%*s{.type=ARRAY(BOOL), TAG(%s)", tab, "", tagname);
                        } else
                        if (strcmp(stype, "string")==0) {
                            printf("%*s{.type=ARRAY(TSTR), TAG(%s)", tab, "", tagname);
                        } else {
                            printf("%*s{.type=ARRAY(UDEF), TAG(%s)", tab, "", tagname);
                        }
                        if (ref) printf(", .ref=&%s", cutoff_ref(defs, ref));
                    }
                } else  {
                    printf("%*s{.type=JSON_ARRAY,  TAG(%s)", tab, "", tagname);
                }
                if (maxItems && maxItems>=minItems)
                    printf(", .items={%d,%d}", minItems, maxItems);
                if (minItems)
                    printf(", .items.min=%d", minItems);
                if (!ref) {// если определен список свойств
                    GSList* properties = json_get_array(items, ID(properties));
                    if (properties) {// разбор свойств, свойство может быть с префиксом oneOf->JSON_CHOICE
                        GSList* required   = json_get_array(items, ID(required));
                        if (tab) printf(", .ref=(const JsonSchema[]){\n");
                        json_schema_print(root, properties, tab+2, required, defs);
                        if (tab) printf("%*s}", tab, "");
                    }
                }                

                if(is_required(tagname, required_params))
                    printf(", .required=1");
                if (list->next==NULL && tab>0)
                    printf(", .last=1"); // последнее правило в списке
                if (tab==0)
                    printf("};\n");
                else 
                    printf("},\n");
            } else {// простые типы
                if (tab==0) {
                    if (description) printf("/* %s\n */\n", _compress(description));
                    printf("const JsonSchema %s =\n", tagname);
                }
                if (strcmp(type, "string") == 0) {// const|enum|format "minLength": "maxLength" "pattern"
                    printf("%*s{.type=JSON_STRING, TAG(%s)", tab, "", tagname);
                    const char* const_ =  json_get_string(node->value.list, ID(const), NULL);
                    if (const_) printf(", ._const=\"%s\"", const_);
                    const char* format =  json_get_string(node->value.list, ID(format), NULL);
                    if (format) printf(", .format=\"%s\"", format);
                    const char* pattern =  json_get_string(node->value.list, ID(pattern), NULL);
                    if (pattern) printf(", .pattern=\"%s\"", pattern);
                    GSList* enum_ =  json_get_array(node->value.list, ID(enum));
                    if (enum_) {
                        printf(", ._enum=(const char*[]){");
                        while (enum_) {
                            JsonNode* n = enum_->data;
                            printf("\"%s\",", n->value.s);
                            enum_ = enum_->next;
                        }
                        printf("NULL}");
                    }
                } else 
                if (strcmp(type, "boolean")== 0) {// const|default
                    printf("%*s{.type=JSON_BOOL,   TAG(%s)", tab, "", tagname);
                    bool _def = json_get_bool(node->value.list, ID(default), 0);
                } else 
                if (strcmp(type, "integer")== 0) {// minimum|maximum|multipleOf
                    printf("%*s{.type=JSON_INT,    TAG(%s)", tab, "", tagname);
                    const char* const_ =  json_get_string(node->value.list, ID(const), NULL);
                    if (const_) {
                        printf(", ._const=\"%s\"", const_);
                    }
                } else 
                if (strcmp(type, "number") == 0) {// minimum|maximum|exclusiveMin
                    printf("%*s{.type=JSON_FLOAT,  TAG(%s)", tab, "", tagname);
                    if(is_required(tagname, required_params))
                        printf(", .required=1");
                    float _def = json_get_float(node->value.list, ID(default), 0);
                    float _max = json_get_float(node->value.list, ID(maximum), 0);
                    float _min = json_get_float(node->value.list, ID(minimum), 0);
                    if (_max!=_min) {
                        printf(", .range={%g,%g}", _min, _max);
                    }
                } else 
                {
                    printf("%*s{.type=JSON_UNDEF,  TAG(%s)", tab, "", tagname);
                }
                if(is_required(tagname, required_params))
                    printf(", .required=1");
                if (list->next==NULL || tab==0)
                    printf(", .last=1"); // последнее правило в списке
                if (tab==0)
                    printf("};\n");
                else
                    printf("},\n");
            }
        } else {// LOST - нарушена логика Json schema
            printf("%*sLOST, TAG(%s)\n", tab, "", g_quark_to_string(node->tag_id));
            return 1;
        }
        list = list->next;
    }
    return 0;
}

/* печать одного свойства */
static void print_property(GSList *root, JsonNode *prop, GSList *required, int tab, const char* defs)
{
    const char *pname = g_quark_to_string(prop->tag_id);
    int req = is_required(pname, required);
    const char *type  = json_get_string(prop->value.list, ID(type), NULL);
    const char *ref   = json_get_string(prop->value.list, ID($ref), NULL);
    const char *cst   = json_get_string(prop->value.list, ID(const), NULL);
    const char *fmt   = json_get_string(prop->value.list, ID(format), NULL);
    GSList *enum_     = json_get_array(prop->value.list, ID(enum));
    GSList *anyOf     = json_get_array(prop->value.list, ID(anyOf));
    GSList *items     = json_get_array(prop->value.list, ID(items));

    printf("%*s{", tab, "");

    /* тип */
    if (anyOf) {
        printf(".type = JSON_CHOICE, TAG(%s), .anyOf = 1", pname);
        /* собрать список ref’ов */
        printf(", .ref = (const JsonSchema*[]){");
        for (GSList *l = anyOf; l; l = l->next) {
            const char *r = json_get_string(((JsonNode*)l->data)->value.list, ID($ref), NULL);
            if (r) printf("%s,", cutoff_ref(defs, r));
        }
        printf("NULL}");
    }
    else if (type && strcmp(type, "string") == 0) {
        printf(".type = JSON_STRING, TAG(%s)", pname);
        if (cst) printf(", ._const = \"%s\"", cst);
        if (fmt) printf(", .format = \"%s\"", fmt);
        if (enum_) {
            printf(", ._enum = (const char*[]){");
            for (GSList *l = enum_; l; l = l->next)
                printf("\"%s\",", ((JsonNode*)l->data)->value.s);
            printf("NULL}");
        }
    }
    else if (type && strcmp(type, "boolean") == 0)
        printf(".type = JSON_BOOL, TAG(%s)", pname);
    else if (type && strcmp(type, "integer") == 0)
        printf(".type = JSON_INT, TAG(%s)", pname);
    else if (type && strcmp(type, "number") == 0)
        printf(".type = JSON_FLOAT, TAG(%s)", pname);
    else if (type && strcmp(type, "object") == 0) {
        printf(".type = JSON_OBJECT, TAG(%s)", pname);
        if (ref) printf(", .ref = %s", cutoff_ref(defs, ref));
        /* если есть вложенные properties — можно инлайнить */
    }
    else if (type && strcmp(type, "array") == 0) {
        /* определяем тип элементов */
        const char *itype = items ? json_get_string(items, ID(type), NULL) : NULL;
        const char *iref  = items ? json_get_string(items, ID($ref), NULL) : NULL;
        if (iref)
            printf(".type = ARRAY(STRU), TAG(%s), .ref = %s", pname, cutoff_ref(defs, iref));
        else if (itype && strcmp(itype, "string") == 0)
            printf(".type = ARRAY(TSTR), TAG(%s)", pname);
        else
            printf(".type = JSON_ARRAY, TAG(%s)", pname);
    }
    else if (ref) {
        printf(".type = JSON_ANY, TAG(%s), .ref = %s", pname, cutoff_ref(defs, ref));
    }
    else {
        printf(".type = JSON_ANY, TAG(%s)", pname);
    }

    if (req) printf(", .required = 1");
    /* else printf(", .optional = 1");  — по желанию */

    printf("},\n");
}
/* печать одного свойства */
static void json_schema_defs_print(GSList* root, GSList* defs) {
    GSList* list = defs;
    while(list) {
        JsonNode* node = list->data;
        if (node->type==JSON_OBJECT) {
            const char* tagname = g_quark_to_string(node->tag_id);
            JsonNode* type_node = json_get_node(node->value.list, ID(type));
            if (type_node==NULL) {
                const char* ref = json_get_string(node->value.list, ID($ref), NULL);
                if (ref) {
                    node = json_schema_select(root, ref);
                    type_node = json_get_node(node->value.list, ID(type));
                }
            }
            const char* type = type_node && type_node->type == JSON_STRING? type_node->value.s: NULL;
            if (type && strcmp(type, "object")==0) {
                printf("const JsonSchema %s[]", tagname);
            } else 
            if (type) {
                printf("const JsonSchema %s", tagname);
            } else 
            if (type_node) {
                printf("const JsonSchema %s", tagname);
            } else {
                GSList * anyOf = json_get_array(node->value.list, ID(anyOf));
                GSList * allOf = json_get_array(node->value.list, ID(allOf));
                if (anyOf || allOf)
                    printf("const JsonSchema*%s[]", tagname);
            }
            printf(";\n");
        }
        list = list->next;
    }
}

typedef struct _MainOptions {
    char* ref;
    char* defs;
    char* schema;
    int extract;
    int selftest;
    int verbose;
    int verify;
} MainOptions;
MainOptions options = {
    .ref="#/$defs/ClientRequest",
    .defs="#/$defs",
    .schema="schema.json"
};
static GOptionEntry entries[] = {
  { "ref",      'r', 0, G_OPTION_ARG_STRING,   &options.ref,            "Json Reference", "#/$defs/ClientRequest"},
  { "defs",     'd', 0, G_OPTION_ARG_STRING,   &options.defs,           "Json Reference to $defs", "#/$defs"},
  { "schema",   's', 0, G_OPTION_ARG_FILENAME, &options.schema,         "Json Schema", "{schema}.json"},
  { "selftest",  0 , 0, G_OPTION_ARG_NONE,     &options.selftest,       "self test"},
  { "extract",  'x', 0, G_OPTION_ARG_NONE,     &options.extract,        "extract schema from {schema}.json"},
  { "verify",   'V', 0, G_OPTION_ARG_NONE,     &options.verify,         "verify archive"},
  { "verbose",  'v', 0, G_OPTION_ARG_NONE,     &options.verbose,        "be verbose"},
  {NULL}
};
#include <locale.h>
int main(int argc, char* argv[])
{
	setlocale(LC_ALL, "");
	setlocale(LC_NUMERIC, "C");
	GOptionContext *opt_context = g_option_context_new ("# Json Schema extractor\n"
        "(c) 2026 Anatoly Georgievski (https://github.com/AnatolyGeorgievski)");
    // 2. Добавляем опции (конфиг, вход, выход)
    g_option_context_add_main_entries (opt_context, entries, NULL/*GETTEXT_PACKAGE*/);
    // 3. Добавляем примеры использования (Use Cases) в Description
    g_option_context_set_description(opt_context, NULL);
    // 4. Добавляем GOptionGroup
    // 5. Выполняем разбор
    if (!g_option_context_parse (opt_context, &argc, &argv, NULL)) _Exit(1);
    g_option_context_free (opt_context);


    FILE* fp = fopen(options.schema,"r");
    if (fp==NULL) {
        printf(" -- not found\n");
        return 1;
    }
    // g_file_get_contents();
    fseeko(fp, 0, SEEK_END);
    off_t size = ftello(fp);
    fseeko(fp, 0, SEEK_SET);

    char* contents = malloc(size+4);
    size_t length = 0;
    do {// загрузить файл целиком
        size_t n =  fread(contents+length, 1, size-length, fp);
        length+=n;
    } while (length<size);
    
    JsonNode* root = json_value(contents, NULL, NULL);
    if (root) {
        JsonNode * schema = json_schema_select(root->value.list, "#/$schema");
        const char* prefix = options.defs;
        JsonNode * defs = json_schema_select(root->value.list, prefix);
        if (defs==NULL) {// другие префиксы
            prefix = "#/definitions";
            defs = json_schema_select(root->value.list, prefix);
        }
        if (schema && schema->type==JSON_STRING)
            printf("// $schema: \"%s\"\n", schema->value.s); 
printf("#include \"json.h\"\n"
"#define _TYPE_STRU  0x20\n"
"#define _TYPE_UINT  0x02\n"
"#define _TYPE_SINT  0x03\n"
"#define _TYPE_TSTR  0x07\n"
"#define _FLAG_allOf 0x30\n"
"#define _FLAG_anyOf 0x10\n"
"#define _FLAG_oneOf 0x00\n"
"#define CHOICE(Of) JSON_CHOICE|_FLAG_##Of\n"
"#define ARRAY(t) JSON_ARRAY|_TYPE_##t\n"
"#define TAG(n) .tag=#n\n\n");
        if (options.extract);
        if (defs && defs->type == JSON_OBJECT) {
            json_schema_defs_print(root->value.list, defs->value.list);
            json_schema_print(root->value.list, defs->value.list, 0, NULL, prefix);
            // json_schema_print_(root->value.list, defs->value.list, 0);
        }
        // кроме определений схема может содержать один объект со своими свойствами.
        // построить объект см. validation.json
        printf("\n");
        json_schema_object_print(root->value.list, root->value.list, 0, "_top_level", prefix);
    }
    fclose(fp);
}

#endif// TEST_SCHEMA