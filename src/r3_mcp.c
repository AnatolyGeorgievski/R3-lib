/*
{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2024-11-05","capabilities":{},"clientInfo":{"name":"example-client","version":"1.0"}}}
{"jsonrpc":"2.0","id":1,"result":{"protocolVersion":"2024-11-05","capabilities":{"tools":{},"resources":{}},"serverInfo":{"name":"log","version":"2026.08.18"}}}

{"jsonrpc":"2.0","id":2,"method":"tools/list"}
{"jsonrpc":"2.0","id":2,"result":{
    "tools": [
      {
        "name": "decode_log",
        "description": "Декодировать журнал хэш-платы",
        "inputSchema": {
          "type": "object",
          "properties": {
            "input":  {"type": "string", "description": "файл .raw/.txt/.pcap"},
            "config": {"type": "string", "description": "topology .conf"},
            "type":   {"type": "string", "description": "S19, S19j, S21..."},
          },
          "required": ["input"]
        }
      },
      . . .

{"jsonrpc": "2.0","id": 3,"method": "tools/call", "params": {
    "name": "decode_log",
    "arguments": {
      "input": "dump.raw",
      "config": "topol.conf",
      "type": "S19j"
    }
  }
}
{"jsonrpc":"2.0","id":4,"method":"resources/list"}


// типичный цикл
while (getline(&line, &len, stdin) != -1) {
    // обработать JSON-RPC
}
// сюда попадаем при EOF → просто выходим


GOptionArg                      JSON Schema
G_OPTION_ARG_NONE               boolean, "default":true
G_OPTION_ARG_STRING             string
G_OPTION_ARG_FILENAME           string, "format":"path"
G_OPTION_ARG_INT                integer
G_OPTION_ARG_DOUBLE             number
G_OPTION_ARG_STRING_ARRAY       array, items:{"type":"string"}
G_OPTION_ARG_FILENAME_ARRAY     array, items:{"type":"string", "format":"path"}


argDescription  := [ =default ]  [ TYPE | UNITS ]  [ constraint ]…
constraint      := range | enum | pattern | pair

argDescription  := [ default ]  [ TYPE | UNITS ]  [ CLASS ]  [ constraint ]…

CLASS           := ℕ | ℤ | ℚ | ℝ | $\mathbb{B}$
                 | $\in$ set-literal

default   = number | string | true | false | yes | no
UNITS     = N | V | A | W | C | % | rpm | s | ms | …
TYPE      = INT | FLOAT | STRING | FILENAME | PATH | URL | UUID | HEX | HASH | DATE 
range     = [min;max] | >=0 | >0
interval  = [a,b] | (a,b) | [a,b) | (a,b] | [a,inf) | (-inf,b]
pair      = [yes/no]
enum      = {a,b,c}
pattern   = /^…$/ или  a|b|c - альтернативные значения

Шаблоны в поле `argDescription`:
`N:{0,2,4}`      -- перечисление вариантов enum: N- целые числа 
`true  :[true/false]`  -- поля boolean, default: true
`yes   :[y/n]`   -- поля boolean
`0     :[0,3]`   -- целые значения `type:"integer", minimum:0, maximum:3, default:0`
`12.0 V:[11,15]` -- пример заполнения `type:"number", units:"V", minimum:11.0, maximum:15.2, default:12.0`
`60.0 C:[25,65]` -- пример заполнения "units":"C"
`{1,4,6}`        -- множество задано перечислением
`S19|S21|E9`     -- пример перечисления вариантов pattern branch
`/^\d $/`        -- pattern regexp
`filename.json`  -- пример использования
`*.{c,h}`        -- пример использования - шаблон, кодируются в "examples"
`path/{name}.conf` -- пример построения шаблона файла, кодируются в "examples"

Использование форматов со строками G_OPTION_ARG_STRING
1. Даты и время (Dates and Times)
 "date-time" — Полная дата и время с временной зоной в формате RFC 3339 (например, 2026-08-19T11:08:00Z).
 "date"      — Строка даты (например, 2026-08-19)."time" — Строка времени (например, 11:08:00).
 "duration"  — Длительность во времени по стандарту ISO 8601 (например, P3D — 3 дня). Добавлено в Draft 2019-09.
2. Электронная почта (Email addresses)
 "email"     — Стандартный адрес электронной почты (например, user@example.com).
 "idn-email" — Интернационализированный email с поддержкой национальных алфавитов (например, `юзер@письмо.рф`).
3. Хосты и IP-адреса (Hostnames and IP Addresses)
 "hostname"      — Имя хоста интернета (например, example.com или localhost).
 "idn-hostname"  — Интернационализированное имя хоста (например, `резидент.рф`).
 "ipv4"          — IPv4-адрес в точечно-десятичной нотации (например, 192.168.1.1).
 "ipv6"          — IPv6-адрес (например, 2001:db8::1).
4. Идентификаторы ресурсов (URIs)
 "uri"           — Абсолютный URI, включая схему (например, https://example.com).
 "uri-reference" — Абсолютный URI или относительная ссылка (например, /page.html или ../image.png).
 "iri"           — Интернационализированный URI (IRI), поддерживающий Unicode (например, `https://пример.рф`).
 "iri-reference" — Относительный или абсолютный IRI с поддержкой Unicode.
 "uri-template"  — [RFC 6570]
5. UUID и идентификаторы
 "uuid" — Строковое представление UUID версии 1, 3, 4 или 5 в соответствии с RFC 4122 (например, 123e4567-e89b-12d3-a456-426614174000). Добавлено в Draft 2019-09.
6. Регулярные выражения и указатели
 "regex" — Строка, которая должна являться валидным регулярным выражением (в синтаксисе ECMA-262 / JavaScript).
 "json-pointer" — Строка JSON Pointer (RFC 6901) для навигации по JSON (например, /foo/bar).
 "relative-json-pointer" — Относительный JSON Pointer.

LLM распознает «из коробки» и строго генерирует текст под них:
 "date-time", "date", "time" — для любых инструментов планирования, календарей и логов.
 "email" — для интеграций с почтовыми сервисами.
 "uri", "uri-reference" — ключевые форматы для MCP, так как сам протокол построен на передаче ссылок к ресурсам.
 "uuid" — часто используется для запросов к базам данных (поиск пользователя или сессии по ID)

 \see [MCP schema](schema.json)
Безопасность, 
 - запрещать пути FILENAME выходящие за пределы CWD
g_log() перенаправляет сообщения в `notifications/message` (domain, log_level, data)

"completion/complete",
"prompts/get",
"prompts/list",
"resources/list",
"resources/read",
"resources/templates/list",
"roots/list",                               сервер запрашивает список корневых ссылок URI 
"tools/list",                               клиент запрашивает список инструментов
"tools/call",
"notifications/cancelled",
"notifications/subscriptions/acknowledged",
"notifications/tools/list_changed",
"notifications/message",                    отсылается сервером с учетом logLevel 
"notifications/progress",                   отсылается сервером
"notifications/prompts/list_changed",       отсылается сервером
"notifications/resources/list_changed",
"notifications/resources/updated",
"subscriptions/listen",                     подписка клиента на уведомления и сообщения
"sampling/createMessage",
"server/discover",
"elicitation/create",


### Сценарий использования MCP-манифеста

| № | Запрос клиента (JSON-RPC method) | Что клиент хочет | Какой фрагмент `mcp.json` уходит в ответе | Примечание |
|---|----------------------------------|------------------|-------------------------------------------|------------|
| 1 | `initialize` / `server/discover` | Узнать возможности сервера | `serverInfo` + `capabilities` + `protocolVersion` | Один раз при подключении |
| 2 | `tools/list`                     | Список доступных инструментов | массив **`tools[]`** (name, title, description, inputSchema, outputSchema, annotations) | Может быть с cursor/пагинацией |
| 3 | `tools/call`                     | Вызвать инструмент | **не фрагмент файла** — выполняется callback; `inputSchema` из `tools[i]` используется только для **валидации** arguments | На входе строгая проверка по `$ref` |
| 4 | `resources/list`                 | Список ресурсов | массив **`resources[]`** (uri, name, title, description, mimeType) | |
| 5 | `resources/read`                 | Прочитать ресурс | **не фрагмент файла** — данные генерируются в рантайме по `uri` | |
| 6 | `resources/subscribe`            | Подписка на обновления | берётся `uri` из **`resources[]`** | Далее сервер шлёт `notifications/resources/updated` |
| 7 | `prompts/list`                   | Список промптов | массив **`prompts[]`** (name, title, description, arguments) | |
| 8 | `prompts/get`                    | Получить текст промпта | **`prompts[i]`** + подстановка arguments → сообщения | description используется как инструкция агенту |
| 9 | `logging/setLevel`               | Уровень логов | — | capabilities.logging |
|10 | `completion/complete`            | Автодополнение аргументов | — | capabilities.completions |

---

### Детализация по `tools/list`

| Поле в ответе `tools/list` | Откуда в `mcp.json` |
|----------------------------|---------------------|
| `name`        | `tools[i].name`           |
| `title`       | `tools[i].title`          |
| `description` | `tools[i].description`    |
| `inputSchema` | `tools[i].inputSchema`    |
| `outputSchema`| `tools[i].outputSchema`   |
| `annotations` | `tools[i].annotations`    |

→ схема представлена как ссылка `{ "$ref": "#/$defs/Input…" }`, клиенту можно отдать уже развёрнутую схему

**порядок действий агента (по prompt)

| Промпт | Последовательность вызовов |
|--------|----------------------------|
| **diagnose** | `status_get` → `process_get` → `board_status` → `psu_status` → `fan_status` → `logs_tail` |
| **safe_optimize** | `status_get` + `board_status` + `fan_status` + `psu_status` → анализ → (подтверждение) → `board_set_voltage` / `fan_set_pwm` → повторный `status_get` |
| **startup_checklist** | `config_get` → `status_get` → `process_get` (дождаться stage=mining) |
| **incident_response** | `status_get` → `board_status` → `fan_status` → `logs_tail(level=error)` → рекомендации |
| **explain_error** | `logs_tail` → `board_status` / `psu_status` → объяснение |

---

**Разделы файла mcp.json**

| Файл / структура | Когда отправляется |
|------------------|-----------------------------------------------|
| `serverInfo` + `capabilities` | `initialize` |
| `tools[]`        | `tools/list`     |
| `resources[]`    | `resources/list` |
| `prompts[]`      | `prompts/list`   |

Манифест остаётся статическим описанием; в рантайме из него читаются только нужные срезы под конкретный JSON-RPC метод.

*/
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <glib.h>
#include "json.h"
// коды сообщений об ошибке
#define MCP_ERR_HEADERS    -32020// несоответствие заголовков HTTP и jsonrpc
#define MCP_ERR_CAPS       -32021// требуется поддержка способностей capability the client did not declare
#define MCP_ERR_PROTOCOL   -32022// версия протокола не известна или не поддерживается
#define MCP_ERR_PARSE      -32700
#define MCP_ERR_INVALID    -32600
#define MCP_ERR_NO_METHOD  -32601
#define MCP_ERR_PARAMS     -32602
#define MCP_ERR_INTERNAL   -32603

#define MCP_VERSION "2026-07-28"
/* Поддерживаемые версии (от новой к старой) */
static const char *mcp_versions[] = {
    "2026-07-28",
    "2025-11-25",
    "2025-06-18",
    "2025-03-26",
    "2024-11-05",
    NULL
};
typedef struct _MCP MCP_t;
struct _MCP_tool {
    const char* name;
    const char* description;
    GOptionEntry* entries;
    const char** inputSchema;
    const char** outputSchema;
    const char** required;
};
struct _MCP {
    const char* server_name;
    const char* server_version;
    const char* protocol_version;
    GSList* config;// содержимое MCP.json 
    int fd;
    int  (*recv )(int , const uint8_t*, size_t );
    int  (*send )(int , const uint8_t*, size_t );
    void (*close)(int);
};


#define _MCP_NAMESPACE \
    TAG($id),TAG($anchor),TAG($defs),TAG($ref),TAG($schema),TAG($comment),\
    TAG(id),TAG(uri),TAG(name),TAG(method),TAG(params),\
    TAG(type),TAG(title),TAG(items),TAG(description),\
    TAG(prompts),TAG(resources),TAG(tools),\
    TAG(capabilities), TAG(serverInfo), TAG(instructions),\
    TAG(properties),TAG(required),TAG(vocabulary),\
    TAG(pattern), TAG(oneOf),TAG(allOf), TAG(enum),TAG(format),TAG(minimum),TAG(maximum)

// Перечисление идентификаторов полей в запросах и ответах протокола Startum
#define TAG(name) #name // stringify
#define TAG2(name,x) x // stringify
static const char* names[] = {// список имен идентификаторов
	_MCP_NAMESPACE,
	NULL
};
#undef TAG
#undef TAG2
#define TAG(name) MCP_TAG_##name // concatenate
enum {// перечисление идентификаторов
	_MCP_NAMESPACE,
	_MCP_TAG_COUNT
};

static GQuark tags[_MCP_TAG_COUNT];
static void __attribute__((constructor)) _tag_init()
{// статический конструктор, формирует таблицу идентификаторов
	for(int i=0; i<_MCP_TAG_COUNT; i++){
		tags[i] = g_quark_from_static_string(names[i]);
	}
}
#undef  TAG
#define ID(name) tags[MCP_TAG_##name]

extern int json_escape(char *buf, const char *src, size_t len);

/*! \brief Json-reference выбрать из схемы `#/$defs/{name}` по ссылке от корня документа
 */
static JsonNode* json_reference_node(JsonNode* node, const char *ref) {
    if (ref[0]=='#' && ref[0]=='/') ref+=2;
    else return NULL;
    if (ref[0]=='\0') return node;
    int len = __builtin_strlen(ref);
    char *tokens = __builtin_alloca(len+1); // на стеке
    __builtin_memcpy(tokens, ref, len);
    tokens[len]=0;
    char* s_end = tokens;
    const char* token = strtok_r(tokens, "/", &s_end);
    while (node && token) {
        if (node->type==JSON_OBJECT) {
            node  = json_get_node(node->value.list, g_quark_from_string(token));
        // } else 
        // if (node->type==JSON_ARRAY) {// не встречается
        } else 
            break;
        token = strtok_r(NULL, "/", &s_end);
    }
    return NULL;
}

void mcp_initialize(MCP_t* mcp, const char* name){
    char buf[512];
    int offs = 0;
    offs += sprintf(buf+offs, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\","
        "\"params\":{\"protocolVersion\":\"" MCP_VERSION "\",\"capabilities\":{},\"clientInfo\":{\"name\":\"%s\",\"version\":\"1.0\"}}}\n", name);
    mcp->send(mcp->fd, buf, offs);
}
int mcp_tool_info(char* buf, const GOptionEntry* entry, const char** required)
{
    int offs = 0;
    // offs+= sprintf(buf+offs, "\"name\":\"%s\", \"description\":\"%s\","
    //         "\"inputSchema\":{\"type\":\"object\",\"properties\": {",
    //         tool->name, tool->description ? tool->description : "");
    // GOptionEntry* entry = tool->entries;
    for (int i = 0; entry[i].long_name; i++) {
        const char* type=NULL;
        const char* items="";
        switch (entry[i].arg) {
        default: 
        case G_OPTION_ARG_STRING: type = "string";  break;
        case G_OPTION_ARG_NONE:   type = "boolean"; break;
        case G_OPTION_ARG_INT:    type = "integer"; break;
        case G_OPTION_ARG_DOUBLE: type = "number";  break;
        case G_OPTION_ARG_FILENAME: 
            type = "string";  
            items = ",\"format\":\"path\"";
            break;
        case G_OPTION_ARG_STRING_ARRAY: 
            type = "array";
            items = ",\"items\":{\"type\":\"string\"}";
            break;
        case G_OPTION_ARG_FILENAME_ARRAY: 
            type = "array";  
            items = ",\"items\":{\"type\":\"string\",\"format\":\"path\"}";
            break;
        }

        if (i) buf[offs++] = ',';
        offs+= sprintf(buf+offs, "\"%s\":{\"type\":\"%s\", \"description\":\"%s\"%s",   entry[i].long_name, type, entry[i].description, items);

        const char *s = entry[i].arg_description;
        if (s && s[0]!='\0') {
            int slen = strlen(s);
            const char *e = s + slen;
            if (e-s>2 && s[0] == '/' && e[-1] == '/') 
            {// если /^...$/ - регулярное выражение, "pattern":
                offs+= sprintf(buf+offs, "\"pattern\":");
                offs+= json_escape(buf+offs, s+1, e-s-2);
            } else
            if ((e = strchr(s, '|')) != NULL) 
            {// если задано перечислением вариантов, то "enum":
                offs += sprintf(buf + offs, ",\"enum\":[");
                do {
                    buf[offs++] = '"';
                    strncpy(buf+offs, s, e-s);
                    offs+= e-s;
                    buf[offs++] = '"';
                    buf[offs++] = ',';
                    s = e+1; 
                } while ((e = strchr(s, '|')) != NULL);
                buf[offs++] = '"';
                strcpy(buf+offs, s);
                offs+= strlen(s);
                buf[offs++] = '"';
                buf[offs++] = ']';                
            } else
            if (strchr(s, '|') != NULL)
            {// если задано диапазоном, то "maximum", "minimum" 

            } else 
            {// если задано значением, то "default" 
                offs += sprintf(buf + offs, ",\"default\":");
                offs += json_escape(buf + offs, s, slen);
            }
        }
        buf[offs++] = '}';
    }
    buf[offs++] = '}';
    if (required) {
        offs+= sprintf(buf+offs, ",\"required\":[");
        const char** r = required;
        while (*r) {// список полей
            offs+= sprintf(buf+offs, "\"%s\"", *r);
            r++;
        }
        buf[offs++] = ']';
    }
    buf[offs++] = '}';
    buf[offs]=0;
    return offs;
}
static char* _comma(char* buf){
    if (buf[-1]!='{' && buf[-1]!='[') *buf++=',';
    return buf;
}
static char* _append_open (char* buf, const char* tagname){
    buf = _comma(buf);
    return buf + sprintf(buf, "\"%s\":{", tagname);
}
static char* _append_close(char* buf){
    *buf++='}';
    return buf;
}
static char* _append(char* buf, const char* tagname, const char* value){
    buf = _comma(buf);
    return buf + sprintf(buf, "\"%s\":\"%s\"", tagname, value);
}
static char* _append_any(char* buf, const char* tagname, const char* value){
    buf = _comma(buf);
    return buf + sprintf(buf, "\"%s\":%s", tagname, value);
}
static char* _append_int(char* buf, const char* tagname, int value){
    buf = _comma(buf);
    return buf + sprintf(buf, "\"%s\":%d", tagname, value);
}
static char* _append_bool(char* buf, const char* tagname, int value){
    buf = _comma(buf);
    return buf + sprintf(buf, "\"%s\":%s", tagname, value?"true":"false");
}
static char* _append_c  (char* buf, const char c){
    *buf++ = c;
    return buf;
}
static char* _append_raw(char* buf, const char* data){
    return buf + sprintf(buf, "%s", data);
}
// если находит ссылку {$ref:"string"}, то подставляет значение из #/$defs
static char* _append_node(char* buf, const char* tagname, JsonNode* node){
    JsonNode* root = NULL;
    buf = _comma(buf);
    if (tagname)// при работе с массивами
        buf += sprintf(buf, "\"%s\":", tagname);
    if (node->type== JSON_OBJECT) {
        buf = _append_c(buf, '{');
        GSList * list = node->value.list;
        while (list) {
            JsonNode* n = list->data;
            buf = _append_node(buf, g_quark_to_string(n->tag_id), n);
            list = list->next;
        }
        buf = _append_c(buf, '}');
    } else
    if (node->type== JSON_ARRAY) {
        buf = _append_c(buf, '[');
        GSList * list = node->value.list;
        while (list) {
            JsonNode* n = list->data;
            buf = _append_node(buf, NULL, n);
            list = list->next;
        }
        buf = _append_c(buf, ']');
    } else
    if (node->type== JSON_BOOL) {
        buf += sprintf(buf, "%s", node->value.b?"true":"false");
    } else 
    if (node->type== JSON_INT) {
        buf += sprintf(buf, "%"PRId64, node->value.i);
    } else 
    if (node->type== JSON_UINT) {
        buf += sprintf(buf, "%"PRIu64, node->value.u);
    } else 
    if (node->type== JSON_FLOAT) {
        buf += sprintf(buf, "%g", node->value.f);
    } else 
    if (node->type== JSON_STRING) {
        if (root!=NULL && node->tag_id == tags[MCP_TAG_$ref]){// dereference node
            JsonNode* node = json_reference_node(root, node->value.s);
            GSList * list = node->value.list;
            while (list) {// копировать все элементы списка
                JsonNode* n = list->data;
                buf = _append_node(buf, g_quark_to_string(n->tag_id), n);
                list = list->next;
            }
        } else {
            buf += json_escape(buf, node->value.s, -1);
        }
    } else {

    }
    return buf;
}
static char* mcp_error(char *pdu, int code, const char *message)
{
    char *p = pdu;
    p = _append_raw(p, "\"error\":{");
    p = _append_int(p, "code", code);
    p = _append(p, "message", message);
    p = _append_c(p, '}');
    return p;
}
int mcp_tools_call(MCP_t *mcp, char *pdu, const char *result, int is_error)
{
    char *p = pdu;
    p = _append_raw (p, "\"content\":[{\"type\":\"text\",\"text\":");
    p+= json_escape(p, result ? result : "", -1);
    p = _append_raw (p, "}],");
    p = _append_bool(p, "isError", is_error);
    return p - pdu;
}
static int mcp_server_tools_call (MCP_t *mcp, char *pdu, JsonNode* params, GError** error)
{
    // json_get_string(req->ID(name));
    // mcp_tools_select(mcp->tools, );
    return 0;
}
static int mcp_server_prompts_get(MCP_t *mcp, char *pdu, JsonNode* params, GError** error)
{
    const char *prompt_name = json_get_string(params->value.list, ID(name), NULL);
    return 0;
}
// GetPromptRequestParams
// arguments": { "additionalProperties": { "type": "string"
// return messages:[content, role], resultType 
static int mcp_server_resources_read(MCP_t *mcp, char *pdu, JsonNode* params, GError** error)
{
    const char *prompt_name = json_get_string(params->value.list, ID(uri), NULL);
    return 0;
}
/*! \brief Дописать поля initialize/discover в уже начатый result-объект.
 *  pdu указывает на место ПОСЛЕ {"jsonrpc":"2.0","id":...,"result":{
 *  Возвращает число записанных байт.
 */
int mcp_server_discover(MCP_t *mcp, char* pdu) {
    char * p = pdu;
    GSList *list = mcp->config;
    p = _append(p,"protocolVersion", mcp->protocol_version);
    JsonNode *caps = json_get_node(mcp->config, ID(capabilities));//"#/capabilities"
    if (caps && caps->type == JSON_OBJECT)
        p = _append_node(p, "capabilities", caps);
    JsonNode *info = json_get_node(mcp->config, ID(serverInfo));// "#/serverInfo"
    if (info && info->type == JSON_OBJECT)
        p = _append_node(p, "serverInfo", info);
    /* опционально вписать сценарий использования Use Cases, инструкции попадают в контекст LLM */
    JsonNode *inst = json_get_node(mcp->config, ID(instructions));// "#/instructions"
    if (inst && inst->type == JSON_STRING)
        p = _append(p, "instructions", inst->value.s);
    // можно взять инструкции из options->summary / options->description
    if (0) {// минимальный fallback
        p = _append_open(p,"capabilities");
        p = _append_any(p,"tools","{}");
        p = _append_any(p,"resources","{}");
        p = _append_any(p,"logging","{}");
        p = _append_close(p);
        p = _append_open(p,"serverInfo");
        p = _append(p,"name",     mcp->server_name);
        p = _append(p,"version",  mcp->server_version);
        p = _append_close(p);
    }
    return p - pdu;
}
/*! \brief Дописать result для tools/list.
 *  pdu — позиция внутри "result":{ ... }
 *  Конфиг обязан содержать #/tools (массив).
 *  Возвращает число записанных байт.
 */
static int mcp_server_tools_list(MCP_t *mcp, char *pdu) {
    char * p = _append_node(pdu, "tools", json_get_node(mcp->config, ID(tools)));// "#/tools"
    return p - pdu;
}
static int mcp_server_prompts_list(MCP_t *mcp, char *pdu) {
    char * p = _append_node(pdu, "prompts", json_get_node(mcp->config, ID(prompts)));// "#/prompts"
    return p - pdu;
}
static int mcp_server_resources_list(MCP_t *mcp, char *pdu) {
    char * p = _append_node(pdu, "resources", json_get_node(mcp->config, ID(resources)));// "#/resources"
    return p - pdu;
}
// stateless server reply
int mcp_server_reply(MCP_t* mcp, char* data, size_t dlen) 
{
    GError* error=NULL;
    JsonNode* node = json_value(data, NULL, NULL);
    // json_schema_validate();

    JsonNode* node_id  = json_get_node(node->value.list, ID(id));// или строка или число
    const char* method = json_get_string(node->value.list, ID(method), NULL);
    int offs=0;
    char buf[1536];
    char* p = buf;
    // сформировать шапку
    p = _append_raw(p, "{\"jsonrpc\":\"2.0\"");
    p = _append_node(p, "id", node_id);
    p = _append_raw(p, ",\"result\":{");

    if (strcmp(method, "initialize")==0
    ||  strcmp(method, "server/discover")==0)
    {// "required": ["capabilities", "clientInfo", "protocolVersion"],
        p += mcp_server_discover(mcp, p);
    } else
    if (strcmp(method, "subscriptions/listen")==0){
        // send "notifications/subscriptions/acknowledged",
    } else
    if (strcmp(method, "notifications/initialized")==0){// ничего

    } else
    if (strncmp(method, "prompts/", 8)==0){
        if (strcmp(method+8, "list")==0){
            p += mcp_server_prompts_list(mcp, p);
        }else 
        if (strcmp(method+8, "get")==0){
            JsonNode* params = json_get_node(node->value.list, ID(params));
            p += mcp_server_prompts_get(mcp, p, params, &error);
        }
    } else
    if (strncmp(method, "tools/", 6)==0){
        if (strcmp(method+6, "list")==0){
            p += mcp_server_tools_list(mcp, p);
        } else 
        if (strcmp(method+6, "call")==0){
            JsonNode* params = json_get_node(node->value.list, ID(params));
            p += mcp_server_tools_call(mcp, p, params, &error);
        }
    } else 
    if (strncmp(method, "resources/", 10)==0){
        if (strcmp(method+10, "list")==0){
            p += mcp_server_resources_list(mcp, p);
        } else 
        if (strcmp(method+10, "read")==0){
            JsonNode* params = json_get_node(node->value.list, ID(params));
            p += mcp_server_resources_read(mcp, p, params, &error);
        } else 
        if (strcmp(method+10, "templates/list")==0){
        } else 
        if (strcmp(method+10, "subscribe")==0){
        } else
        if (strcmp(method+10, "unsubscribe")==0){
        }
    } else {
        // g_set_error(&error, 0, -32601, "Method not found: %s", method);
    }
    if (error) {
        p = mcp_error(p, error->code, error->message);
    }
    p = _append_raw(p, "}");
    return mcp->send(mcp->fd, buf, p-buf);
}
#define BUFFER_SZ 1536
int mcp_service(MCP_t *mcp)
{
    char  buf[BUFFER_SZ];
    size_t len  = 0;
    while (fgets(buf, sizeof(buf), stdin) != NULL) {
        if (buf[0] == '\n') continue;// пустая строка
        mcp_server_reply(mcp, buf, BUFFER_SZ);
    }
    return 0; /* EOF на stdin */
}

/* enum _LogLevel
0       Emergency   : system is unusable
1       Alert       : action must be taken immediately
2       Critical    : critical conditions
3       Error       : error conditions
4       Warning     : warning conditions
5       Notice      : normal but significant condition
6       Informational: informational messages
7       Debug       : debug-level messages
*/
static const char* _log_level_names[] = {// в порядке  GLogLevelFlags
    "error",
    "critical",
    "warning"
    "notice",
    "info",
    "debug",
// "alert",
// "emergency",
};
#include <unistd.h>
void g_log_mcp_handler (const char *log_domain, GLogLevelFlags log_level, 
    const char *message, void *unused_data)
{
    char buf[1536];
    int offs = 0;
    int fd = (intptr_t)unused_data;
    offs += sprintf(buf+offs, "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/message\",\"params\":{\"level\":\"%s\",", 
        _log_level_names[__builtin_ctz((G_LOG_LEVEL_MASK&log_level)>>2)]);
    if (log_domain)
        offs += sprintf(buf+offs, ",\"logger\":\"%s\",", log_domain);
    offs += sprintf(buf+offs, "\"data\":");
    offs += json_escape(buf+offs, message, -1);
    offs += sprintf(buf+offs, "}}\n");
    int n = write(fd, message, offs);
    if (n!=offs){}
}
/* \brief Json format
   Поведение:
    * игнорирует все пробелы/переводы строк в исходнике;
    * вставляет '\n' и отступы по 2 пробела;
    сохраняет строки, числа, true/false/null без изменений;
*/
int json_format(GString* str, const char* s, int tab){
    // GString* str = g_string_sized_new(2048);
    const char* p = s;
    while (*s) {
        size_t len = strcspn(s, "{[]}\"");
        const char* p = s+len;
        g_string_append_len(str, s, len+1);
        switch(p[0]){
        case '[':
        case '{':
            g_string_append_printf(str, "\n%*s", tab, "");
            tab+=2;
            break; 
        case '"':// пропуск до конца строки
            s = p;
            while (*p) {
                if (*p == '\\' && p[1]) {
                    p +=2;
                    continue;
                }
                if (*p == '"') break;
                p++;
            }
            g_string_append_len(str, s, p-s+1);
            break;
        case ']':
        case '}':
            if (p[1]==',') {
                g_string_append_c(str, ',');
                p++;
            }
            tab-=2;
            g_string_append_printf(str, "\n%*s", tab, "");
            break;
        default: break;
        }
        s = p;
    }
    g_string_append_c(str, '\n');

    return 0;
}
#if defined (TEST_MCP)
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
  { "schema",   's', 0, G_OPTION_ARG_FILENAME, &options.schema,         "Json Schema", "{schema}.json"},
  { "selftest",  0 , 0, G_OPTION_ARG_NONE,     &options.selftest,       "self test"},
  { "extract",  'x', 0, G_OPTION_ARG_NONE,     &options.extract,        "extract schema from {schema}.json"},
  { "verify",   'V', 0, G_OPTION_ARG_NONE,     &options.verify,         "verify archive"},
  { "verbose",  'v', 0, G_OPTION_ARG_NONE,     &options.verbose,        "be verbose"},
  {NULL}
};
#include <locale.h>

/*
Тест Полный цикл mcp_server_reply

Имитирует клиентские запросы из комментария в начале файла:
    initialize
    tools/list
    tools/call
    resources/list
    prompts/list
    server/discover

Порядок загрузки. Используем тестовый файл jsonl, 
в котором каждая запись - строка с открывающей и закрывающей скобкой {}
воспринимается как отдельный запрос. Тест должен сверять со схемой входные и выходные запросы.
Если все тесты пройдены возвращает 1. 
*/

/* минимальный mcp.json для тестов */
static const char *sample_mcp_json =
"{"
"  \"protocolVersion\": \"2026-07-28\","
"  \"serverInfo\": {"
"    \"name\": \"log\","
"    \"version\": \"2026.08.18\""
"  },"
"  \"capabilities\": {"
"    \"tools\": {},"
"    \"resources\": {},"
"    \"logging\": {}"
"  },"
"  \"instructions\": \"Decode hash-board logs\","
"  \"tools\": ["
"    {"
"      \"name\": \"decode_log\","
"      \"description\": \"Декодировать журнал хэш-платы\","
"      \"inputSchema\": {"
"        \"$ref\": \"#/$defs/DecodeLogInput\""
"      }"
"    }"
"  ],"
"  \"resources\": ["
"    {"
"      \"uri\": \"file:///tmp/dump.pcap\","
"      \"name\": \"dump\","
"      \"mimeType\": \"application/octet-stream\""
"    },"
"    {"
"      \"uri\": \"file:///config.json\","
"      \"name\": \"config\","
"      \"mimeType\": \"application/json\""
"    },"
"    {"
"      \"uri\": \"file:///schema/config.json\","
"      \"name\": \"config Schema\","
"      \"mimeType\": \"application/json\""
"    }"
"  ],"
"  \"prompts\": ["
"    {"
"      \"name\": \"diagnose\","
"      \"description\": \"Полная диагностика\""
"    }"
"  ],"
"  \"$defs\": {"
"    \"DecodeLogInput\": {"
"      \"type\": \"object\","
"      \"properties\": {"
"        \"input\":  {\"type\": \"string\", \"description\": \"файл *.{raw,txt,pcap}\"},"
"        \"config\": {\"type\": \"string\", \"description\": \"topology.conf\"},"
"        \"type\":   {\"type\": \"string\", \"description\": \"тип машины S19, S19j, S21...\", \"enum\": [\"S19\",\"S19j\",\"S21\"]}"
"      },"
"      \"required\": [\"input\"]"
"    }"
"  }"
"}";

int main(){
	setlocale(LC_ALL, "");
	setlocale(LC_NUMERIC, "C");
	GOptionContext *opt_context = g_option_context_new ("# MCP stdio service\n"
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
    return 0;
}
#endif