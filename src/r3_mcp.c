/* \brief MCP сервис без учета транспорта

MCP может работать поверх: stdio posix-pipes, HTTP, TCP, CoAP over TCP


// типичный цикл STDIO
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
`*.{c,h}`        -- пример использования - шаблон  bash-glob, кодируются в "examples", format: "path"; \see (https://tldp.org/LDP/abs/html/globbingref.html)
`path/{name}.conf` -- пример построения шаблона файла \see [RFC 6570]: URI Template, кодируются в format: "uri-template"
`a`, `b`         -- "examples" кодируются как список


## Glob стиль и регулярные выражения Regex

Glob          Regex         uri-template
[...]         [...]         
[^..]         [^..]
[a-z]         [a-z]         
?(pattern)    (pattern)?    
*(pattern)    (pattern)*     
+(pattern)    (pattern)+  

?(pattern-list) — Ноль или одно совпадение с шаблонами.
*(pattern-list) — Ноль или более совпадений.
+(pattern-list) — Одно или более совпадений.
@(pattern-list) — Ровно одно совпадение.
!(pattern-list) — Всё, кроме указанных шаблонов

POSIX:
[[:alnum:]] — Буквы и цифры.
[[:alpha:]] — Только буквы.
[[:digit:]] — Только цифры (эквивалент [0-9]).
[[:lower:]] / [[:upper:]] — Символы в нижнем / верхнем регистре.
[[:space:]] — Пробельные символы (пробелы, табуляция)

### Выражение слов _Shell Parameter Expansion_

Применяется при работе с текстовыми шаблонами, например при составлении prompts. 
Текстовые шаблоны применяются в описаниях GOptionGroup и примерах "examples".

${parameter}
	возвращает значение переменной
${parameter:-значение}
	Если значение переменной не определено, то возвращается «значение». Не изменяет значение переменной
${parameter:=значение}
	Если значение переменной не определено, присваивает переменной значение и возвращает значение.
${parameter:?[значение]}
${parameter:+значение}
	Если значение переменной определено, то возвращается «значение».
${#parameter}
	Длина строки
${parameter:позиция}
	выделяет подстроку начиная с заданной позиции
${parameter:позиция:длина}
	выделяет подстроку заданной длины, начиная с заданной позиции
${parameter#шаблон}
	Удаление префикса
${parameter##шаблон}
	Удаление наибольшего префикса
${parameter%шаблон}
	Удаление суффикса
${parameter%%шаблон}
	Удаление наибольшего суффикса

${parameter/pattern/string}
${parameter//pattern/string}
${parameter/#pattern/string}
${parameter/%pattern/string}

\see  (https://www.gnu.org/software/bash/manual/bash.html#Shell-Parameter-Expansion)

### Использование форматов со строками G_OPTION_ARG_STRING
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
 "uri-template"  — [RFC 6570]: URI Template
5. UUID и идентификаторы
 "uuid" — Строковое представление UUID версии 1, 3, 4 или 5 в соответствии с RFC 4122 (например, 123e4567-e89b-12d3-a456-426614174000). Добавлено в Draft 2019-09.
6. Регулярные выражения и указатели
 "regex" — Строка, которая должна являться валидным регулярным выражением (в синтаксисе ECMA-262 / JavaScript).
 "json-pointer" — Строка JSON Pointer (RFC 6901) для навигации по JSON (например, /foo/bar).
 "relative-json-pointer" — Относительный JSON Pointer.

LLM распознает строго генерирует текст под форматы:
 "date-time", "date", "time" — для любых инструментов планирования, календарей и логов.
 "email" — для интеграций с почтовыми сервисами.
 "uri", "uri-reference" — ключевые форматы для MCP, так как сам протокол построен на передаче ссылок к ресурсам.
 "uuid" — часто используется для запросов к базам данных (поиск пользователя или сессии по ID)

 \see [MCP schema](schema/schema.json)

## Безопасность path

Для format: path / resources/read:
запрет `..`, абсолютных путей вне whitelist; только под `cwd` / заданный root.

g_log() перенаправляет сообщения в `notifications/message` (domain, log_level, data)

### URI Template (RFC 6570) — примеры для ресурсов / path / query

 1. Простая подстановка (Level 1)
    {name}.html
      name=index  →  index.html

 2. Path segments (Level 3)
    {/path}
      path=a/b/c  →  /a/b/c
    /files{/name}
      name=dump.pcap  →  /files/dump.pcap

 3. Query string (Level 3)
    {?query}
      query=cat     →  ?query=cat
    {?q,lang}
      q=cat, lang=en  →  ?q=cat&lang=en

 4. Query key=value (несколько параметров)
    {?key,value}
      key=id, value=42  →  ?key=id&value=42
    /search{?q,page,limit}
      q=log, page=1, limit=20  →  /search?q=log&page=1&limit=20

 5. Query с range / списком
    {?range}                    — одна переменная = "1,2"
      range=1,2  →  ?range=1,2
    {?range*}                   — explode списка
      range=[1,2]  →  ?range=1&range=2
    {?from,to}
      from=1, to=2  →  ?from=1&to=2

 6. Варианты схемы (scheme)
    Жёстко в шаблоне:
      file:///{path}
      coap://{host}/{path}
      http://{host}{/path}{?q}
    Переменная схема (осторожно — не всегда безопасно):
      {+scheme}://{host}{/path}
        scheme=https, host=example.com, path=a
        →  https://example.com/a
    Или отдельные шаблоны на схему:
      file:///{workdir}/{name}.conf
      coap://{device}/{rt}

 Модификаторы (Level 4):
    {var:3}   — префикс 3 символа
    {var*}    — explode списка / map


### Чек-лист по функционалу сервера:

"ServerNotification": {
    "CancelledNotification"
    "ProgressNotification"
    "ResourceListChangedNotification"
    "SubscriptionsAcknowledgedNotification"
    "ResourceUpdatedNotification"
    "PromptListChangedNotification"
    "ToolListChangedNotification"
    "LoggingMessageNotification"
},
"ServerResult": {
    "$ref": "#/$defs/Result"
    "$ref": "#/$defs/InputRequiredResult"
    "$ref": "#/$defs/DiscoverResult"
    "$ref": "#/$defs/ListResourcesResult"
    "$ref": "#/$defs/ListResourceTemplatesResult"
    "$ref": "#/$defs/ReadResourceResult"
    "$ref": "#/$defs/SubscriptionsListenResult"
    "$ref": "#/$defs/ListPromptsResult"
    "$ref": "#/$defs/GetPromptResult"
    "$ref": "#/$defs/ListToolsResult"
    "$ref": "#/$defs/CallToolResult"
    "$ref": "#/$defs/CompleteResult"
}

**Методы MCP в формате json-RPC**  

**MCP methods vs protocol version**  
|method                              | dir  | 24-11 25-03 25-06 25-11 26-07
|------------------------------------|------|-------------------------------
|initialize                          | C→S  |  ●     ●     ●     ●     ○
|notifications/initialized           | C→S  |  ●     ●     ●     ●     ○
|server/discover                     | C→S  |  –     –     –     –     ●
|tools/list, tools/call              | C→S  |  ●     ●     ●     ●     ●
|resources/list, read, templates/list| C→S  |  ●     ●     ●     ●     ●
|resources/subscribe, unsubscribe    | C→S  |  ●     ●     ●     ●     –
|prompts/list, prompts/get           | C→S  |  ●     ●     ●     ●     ●
|completion/complete                 | C→S  |  ●     ●     ●     ●     ●
|subscriptions/listen                | C→S  |  –     –     –     –     ●
|notifications/cancelled             |      |  ●     ●     ●     ●     ●
|notifications/ * /list_changed      | S→C  |  ●     ●     ●     ●     ○
|notifications/resources/updated     | S→C  |  ●     ●     ●     ●     ○
|notifications/progress              | S→C  |  ●     ●     ●     ●     ●
|notifications/message               | S→C  |  ●     ●     ●     ●     ○
|sampling/createMessage              | S→C  |  ●     ●     ●     ●     ○
|roots/list                          | S→C  |  ●     ●     ●     ●     ○
|elicitation/create                  | S→C  |  –     –     ●     ●     ○
 
 * ● present  ○ deprecated  – absent/replaced

 * 26-07: list_changed/subscribe → subscriptions/listen;
 * roots/sampling/logging deprecated; MRTR instead of S→C requests.


* замечание: не ясно как реализовать state-less сервер, если подписка предполагает сохранение состояния. 
Единственный способ - передавать состояние через "_meta" при каждом запросе.
Состояние клиента описывается RequestMetaObject:
"io.modelcontextprotocol/clientCapabilities"
"io.modelcontextprotocol/clientInfo"
"io.modelcontextprotocol/logLevel"
"io.modelcontextprotocol/protocolVersion"
"progressToken" -- указывает, что клиент хочет получать уведомления progress по этому запросу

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

**Разделы файла mcp.json**

| Файл / структура | Когда отправляется |
|------------------|-----------------------------------------------|
| `serverInfo` + `capabilities` | `initialize` |
| `tools[]`        | `tools/list`     |
| `resources[]`    | `resources/list` |
| `prompts[]`      | `prompts/list`   |

Манифест остаётся статическим описанием; в runtime из него читаются только нужные срезы под конкретный JSON-RPC метод.

Примеры ресурсов в mcp.json

Resources/templates:
file:///bmu/{model}_{hardware}_{releaseDate}.bmu -- прошивки в формате BMU
file:///schema/schema_{protocolVersion}.json     -- схема протокола MCP
file:///log/log_{tokenId}.jsonl  -- журнал записи протокола json-RPC (общение с пулом)
file:///log/log_{tokenId}.pcap   -- журнал записи протокола UART
file:///config/topo_{board}.json -- топология / совместимость платы

Resources:
file:///schema/config.json       -- json-схема конфигурационного файла
file:///config/config.json       -- текущая конфигурация устройства, содержит {model}, {hardware}, {releaseDate}
file:///config/mcp.json          -- статическая конфигурация MCP сервера

Prompts:
Промпт содержит фрагмент контекста [{"role": assistant/user, "content":{"message":{text,type}}}*]
Промпт message включает шаблон, в который могут подставляться переменные.


*/
#include <inttypes.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "iot_objects.h"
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
/*
	MCP_t* server_data = mcp_init(NULL, config_list);
	stream_server(mcp_service, server_data, PORT_TCP_MCP);
#define PORT_HTTP     8080 - регистрация на HTTP/SSE
#define PORT_MCP_TCP  any  - зарегистрированного нет
#define PORT_CoAP_TCP 5683 [RFC 8323], по умолчанию для coap+tcp используется порт 5683

 */
typedef int   (*MCPToolFunc) (const char *tool_name, GSList  *params, void* data, GError **error);
// флаги подписки
#define FLAG_PROMPTS    (1u<<0)
#define FLAG_RESOURCES  (1u<<1)
#define FLAG_TOOLS      (1u<<2)

typedef struct _MCP MCP_t;
struct _MCP {
    const char* server_name;
    const char* server_version;
    const char* protocol_version;// должна быть согласована с клиентом
    GOptionEntry* entries;// Список опций main, должен содержать все аргументы tools
    GSList* config;     // содержимое MCP.json, разобранный формат JsonNode*
    GSList* tools;      // MCP_tool  поиск функции по имени инструмента
    GSList* resources;  // поиск функции по схеме URI. Основная схема: `file://` с корнем `CWD`
    // client state:
    uint32_t subscription_filter;
    enum _LogLevel log_level;
    GString* str;       // динамический буфер 
    // \see stream server api
    void  *fd;
    int  (*recv )(void* h,       uint8_t*, size_t );
    int  (*send )(void* h, const uint8_t*, size_t );
    void (*close)(void* h);// при возникновении ошибки должен закрыть соединение
};
struct _MCP_tool {
    const char* name;
    const char* title;
    const char* description;
    JsonSchemaBin* inputSchema; //валидация схемы
    JsonSchemaBin* outputSchema;
    GOptionEntry* entries;  // список опций для CLI интерфейса сформирован из config
    MCPToolFunc func;       // функция запускает работу инструмента
    void* data;             // параметры функции `func(name, request, data)`
    GDestroyNotify destroy; // при удалении инструмента `destroy(data)`
};
struct _MCP_resource {
    const char* name;
    const char* title;
    const char* description;
    const char* uri;
    const char* mime_type;
};
struct _MCP_resource_template {
    const char* name;
    const char* title;
    const char* description;
    const char* uri_template; // 
    const char* mime_type;
};
struct _MCP_prompt {// цели и решаемые задачи
    const char* name;       // имя сценария
    const char* title;      // 
    const char* description;// что делать 
    GOptionEntry* entries;  // список аргументов задания
};
// notifications
int mcp_tools_list_changed(MCP_t* mcp);
int mcp_prompts_list_changed(MCP_t* mcp);
int mcp_resources_list_changed(MCP_t* mcp);
int mcp_resources_updated(MCP_t* mcp, const char* uri);
int mcp_subscriptions_ack(MCP_t* mcp);
int mcp_cancelled(MCP_t* mcp, const char* reason, JsonNode* request_id);
int mcp_progress_notify(MCP_t* mcp, float progress, float total, const char* message, JsonNode* token);
int mcp_message(MCP_t* mcp, const char* logger, const char* log_level,  const char* message);


// Пространство имен протокола MCP, включает JSON schema
#define _MCP_NAMESPACE \
    TAG($id),TAG($anchor),TAG($defs),TAG($ref),TAG($schema),TAG($comment),\
    TAG(jsonrpc),TAG(id),TAG(method),TAG(params),TAG(result),TAG(error),\
    TAG(mcp),TAG(type),TAG(name),TAG(title),TAG(description),TAG(_meta),TAG(progressToken),\
    TAG(items),TAG(minItems),TAG(maxItems),TAG(uniqueItems),\
    TAG(protocolVersion), TAG(capabilities), TAG(serverInfo), TAG(instructions),\
    TAG(tools),TAG(prompts),TAG(resources),TAG(resourceTemplates),\
    TAG(properties),TAG(required),TAG(uri),TAG(version),TAG(arguments),TAG(level),\
    TAG(oneOf),TAG(allOf),TAG(anyOf),TAG(not),TAG(multipleOf),\
    TAG(const),TAG(default),TAG(enum),TAG(examples),TAG(format),\
    TAG(pattern),TAG(minimum),TAG(maximum)

// Перечисление идентификаторов полей в запросах и ответах протокола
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
static GString* json_escape(GString *buf, const char *src, size_t len);

/*! \brief Json-reference выбрать из схемы `#/$defs/{name}` по ссылке от корня документа
 */
static JsonNode* json_reference_node(JsonNode* node, const char *ref) {
    if (ref[0]=='#' && ref[1]=='/') ref+=2;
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
static int mcp_stdio_send(void* fd, const uint8_t* data, size_t len){
    int n = fwrite(data, 1, len, (FILE*)fd);
    fflush((FILE*)fd);
    return n;
}
MCP_t* mcp_server_init(MCP_t* mcp, char* content){
    JsonNode* config_node = json_value (content, NULL, NULL);
    if (config_node==NULL) return NULL;
    if (mcp==NULL) mcp = g_malloc(sizeof(MCP_t));
    mcp->config = config_node->value.list;
    mcp->protocol_version = json_get_string(mcp->config , ID(protocolVersion), "0.1");
    GSList* serverInfo = json_get_array(mcp->config, ID(serverInfo));
    mcp->server_name    = json_get_string(serverInfo, ID(name), "");
    mcp->server_version = json_get_string(serverInfo, ID(version), "0.1");
    mcp->send = mcp_stdio_send;
    mcp->fd  = stdout;
    mcp->str = g_string_sized_new(0x1000*2);// буфер составления пакетов
    mcp->entries = NULL; // \see add group_entries

    if (0) {// отладка 
        printf("protocolVersion: %s\n", mcp->protocol_version);
        printf("server_name    : %s\n", mcp->server_name);
        printf("server_version : %s\n", mcp->server_version);
    }
    return mcp;
}
static GOptionEntry* _group_entries(GSList* arguments, GOptionEntry* entries){
    int len = g_slist_length(arguments);
    GOptionEntry* group_entries = g_malloc0((len+1)*sizeof(GOptionEntry));
    GOptionEntry* group_entry = group_entries;
    GSList* list = arguments;
    while (list) {
        JsonNode* arg = list->data;
        const char* name = NULL;
        if (arg->type==JSON_STRING) {
            name = arg->value.s;
        } else 
        if (arg->type==JSON_OBJECT) {
            name = g_quark_to_string(arg->tag_id);
        }
        if (name) {
            GOptionEntry* entry = entries;
            while (entry->long_name && strcmp(entry->long_name, name)!=0) entry++;
            if (entry->long_name) {// запись найдена
                *group_entry++ = *entry;// копируем
            } else if (arg->type==JSON_OBJECT) {// заполнить поля по описанию

            } else {// не найдена, надо выдать ошибку
            }
        }
        list = list->next;
    }
    return group_entries;
}
int mcp_server_add_group_options(MCP_t* mcp, GOptionContext * opt_context, GOptionEntry* entries) 
{
    if (mcp==NULL) return -1;
    mcp->entries = entries;
    GSList*tools = json_get_array(mcp->config, ID(prompts));
    while (tools) {
        JsonNode* tool = tools->data;
        if (tool->type==JSON_OBJECT){
            const char* tool_name = json_get_string(tool->value.list, ID(name), NULL);
            const char* title = json_get_string(tool->value.list, ID(title), NULL);
            const char* description = json_get_string(tool->value.list, ID(description), NULL);
            GSList* arguments = json_get_array(tool->value.list, ID(arguments));
            GOptionEntry* group_entries = _group_entries(arguments, entries);
            GOptionGroup* group = g_option_group_new(tool_name, title, description, NULL, NULL);
            g_option_group_add_entries(group, group_entries);
            g_option_context_add_group(opt_context, group);
        }
        tools = tools->next;
    }
    const char* instructions = json_get_string(mcp->config, ID(instructions), NULL);
    if (instructions)
        g_option_context_set_description(opt_context, instructions);
    return 0;
}
// {"jsonrpc":"2.0","id":1,"method":"initialize"}
void mcp_initialize(MCP_t* mcp, const char* name){
    char buf[512];
    int offs = 0;
    offs += sprintf(buf+offs, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\","
        "\"params\":{\"protocolVersion\":\"" MCP_VERSION "\",\"capabilities\":{},\"clientInfo\":{\"name\":\"%s\",\"version\":\"1.0\"}}}\n", name);
    mcp->send(mcp->fd, buf, offs);
}
GString* mcp_tool_info(GString* buf, const GOptionEntry* entry, const char** required)
{
    for (int i = 0; entry[i].long_name; i++) {
        const char* type=NULL;
        const char* items="";
        switch (entry[i].arg) {
        default: 
        case G_OPTION_ARG_CALLBACK: break;
        case G_OPTION_ARG_NONE:   type = "boolean"; break;
        case G_OPTION_ARG_INT:    type = "integer"; break;
        case G_OPTION_ARG_INT64:  type = "integer"; break;
        case G_OPTION_ARG_DOUBLE: type = "number";  break;
        case G_OPTION_ARG_STRING: type = "string";  break;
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

        if (i) g_string_append_c(buf, ',');
        g_string_append_printf(buf, "\"%s\":{\"type\":\"%s\", \"description\":\"%s\"%s",
            entry[i].long_name, type, entry[i].description, items);

        const char *s = entry[i].arg_description;
        if (s && s[0]!='\0') {
            int slen = strlen(s);
            const char *e = s + slen;
            if (e-s>2 && s[0] == '/' && e[-1] == '/') 
            {// если /^...$/ - регулярное выражение, "pattern":
                buf = g_string_append(buf, "\"pattern\":");
                buf = json_escape(buf, s+1, e-s-2);
            } else
            if ((e = strchr(s, '|')) != NULL) 
            {// если задано перечислением вариантов, то "enum":
                buf = g_string_append(buf, ",\"enum\":[");
                do {
                    buf = g_string_append_c(buf, '"');
                    buf = g_string_append_len(buf, s, e-s);
                    buf = g_string_append_c(buf, '"');
                    buf = g_string_append_c(buf, ',');
                    s = e+1; 
                } while ((e = strchr(s, '|')) != NULL);
                buf = g_string_append_c(buf, '"');
                buf = g_string_append  (buf, s);
                buf = g_string_append_c(buf, '"');
                buf = g_string_append_c(buf, ']');
            } else
            if (strchr(s, '|') != NULL)
            {// если задано диапазоном, то "maximum", "minimum" 

            } else 
            {// если задано значением, то "default" 
                buf = g_string_append(buf, ",\"default\":");
                buf = json_escape(buf, s, slen);
            }
        }
        buf = g_string_append_c(buf, '}');
    }
    buf = g_string_append_c(buf, '}');
    if (required) {
        buf = g_string_append(buf, ",\"required\":[");
        const char** r = required;
        while (*r) {// список полей
            buf = g_string_append_c(buf, '"');
            buf = g_string_append  (buf, *r);
            buf = g_string_append_c(buf, '"');
            r++;
        }
        buf = g_string_append_c(buf, ']');
    }
    return g_string_append_c(buf, '}');
}
/* Экранирует src[0..len) в JSON-строку с кавычками.
 * Возвращает число записанных байт (включая кавычки), без '\0'.
 * buf должен быть достаточно большим. 
 * \sa g_strescape()
 */
static GString* json_escape(GString *buf, const char *src, size_t len)
{
    buf = g_string_append_c(buf, '"');
    for (size_t i = 0; i < len && src[i]; i++) {
        unsigned char c = (unsigned char)src[i];
        char esc = 0;
        switch (c) {
        case '"':  esc = '"';  break;
        case '\\': esc = '\\'; break;
        case '\n': esc = 'n';  break;
        case '\r': esc = 'r';  break;
        case '\t': esc = 't';  break;
        case '\b': esc = 'b';  break;
        case '\f': esc = 'f';  break;
        default:
            // if (c < 0x20) {
            //     offs += sprintf(buf + offs, "\\u%04x", c);
            //     continue;
            // }
            break;
        }

        if (esc) {
            g_string_append_c(buf, '\\');
            g_string_append_c(buf, esc);
        } else {
            g_string_append_c(buf, c);
        }
    }
    return g_string_append_c(buf, '"');
}

static GString* _comma(GString* buf){
    if (buf->str[buf->len-1]!='{' && buf->str[buf->len-1]!='[') 
        buf = g_string_append_c(buf, ',');
    return buf;
}
static GString* _append_tag (GString* buf, const char* tagname){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":", tagname);
    return buf;
}
static GString* _append_open (GString* buf, const char* tagname){
    buf = _comma(buf);
    if (tagname)
    g_string_append_printf(buf, "\"%s\":", tagname);
    return g_string_append_c(buf, '{');
}
static GString* _append_close(GString* buf){
    return g_string_append_c(buf, '}');
}
static GString* _append(GString* buf, const char* tagname, const char* value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":\"%s\"", tagname, value);
    return buf;
}
static GString* _append_esc(GString* buf, const char* tagname, const char* text){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":", tagname);
    buf = json_escape(buf, text, -1);
    return buf;
}
static GString* _append_any(GString* buf, const char* tagname, const char* value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":%s", tagname, value);
    return buf;
}
static GString* _append_int(GString* buf, const char* tagname, int64_t value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":%"PRId64, tagname, value);
    return buf;
}
static GString* _append_uint(GString* buf, const char* tagname, uint64_t value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":%"PRIu64, tagname, value);
    return buf;
}
static GString* _append_num(GString* buf, const char* tagname, double value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":%g", tagname, value);
    return buf;
}
static GString* _append_bool(GString* buf, const char* tagname, int value){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":%s", tagname, value?"true":"false");
    return buf;
}
static inline GString* _append_raw(GString* buf, const char* data){
    return g_string_append(buf, data);
}
static inline GString* _append_c(GString* buf, char c){
    return g_string_append_c(buf, c);
}
static GString* _append_printf(GString* buf, char* tagname, const char* format, ... ){
    buf = _comma(buf);
    g_string_append_printf(buf, "\"%s\":", tagname);
    va_list args;
    va_start(args, format);
    g_string_append_vprintf(buf, format, args);
    va_end(args);
    return buf;
}
// если находит ссылку {$ref:"string"}, то подставляет значение из #/$defs
static GString* _append_node(GString* buf, const char* tagname, JsonNode* node){
    if (node==NULL) return buf;
    JsonNode* root = NULL;
    buf = _comma(buf);
    if (tagname)// при работе с массивами
        g_string_append_printf(buf, "\"%s\":", tagname);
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
        g_string_append_printf(buf, "%s", node->value.b?"true":"false");
    } else 
    if (node->type== JSON_INT) {
        g_string_append_printf(buf, "%"PRId64, node->value.i);
    } else 
    if (node->type== JSON_UINT) {
        g_string_append_printf(buf, "%"PRIu64, node->value.u);
    } else 
    if (node->type== JSON_FLOAT) {
        g_string_append_printf(buf, "%g", node->value.f);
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
            buf = json_escape(buf, node->value.s, -1);
        }
    } else {

    }
    return buf;
}
// сообщение об ошибке {jsonrpc:"2.0", id:, error: {code, message }}
static GString* mcp_error(GString *pdu, int code, const char *message) {
    GString *p = pdu;
    p = _append_int(p, "code", code);
    p = _append(p, "message", message);
    return p;
}
GString* mcp_tools_call(MCP_t *mcp, GString *pdu, const char *result, int is_error)
{
    GString *p = pdu;
    p = _append_raw (p, "\"content\":[{\"type\":\"text\",\"text\":");
    if (result)
        p = json_escape(p, result, -1);
    else
        p = _append_raw (p, "\"\"");
    p = _append_raw (p, "}],");
    p = _append_bool(p, "isError", is_error);
    return p;
}
/*! \brief добавить новый инструмент в список */
int mcp_tools_new(MCP_t* mcp, const char *tool_name, MCPToolFunc callback, void* user_data, GDestroyNotify destroy){
    struct _MCP_tool* tool = g_malloc0(sizeof(struct _MCP_tool));
    tool->name = tool_name;
    tool->data = user_data;
    tool->func  = callback;
    tool->destroy = destroy;
    mcp->tools = g_slist_append(mcp->tools, tool);

    if ((mcp->subscription_filter & FLAG_TOOLS)==0) return 0;
    return mcp_tools_list_changed(mcp);
}
/*! \brief добавить новый ресурс в список */
int mcp_resource_new(MCP_t* mcp, const char* uri){

    if ((mcp->subscription_filter & FLAG_RESOURCES)==0) return 0;
    return mcp_resources_list_changed(mcp);
}
// Все "notifications/*" должны отсылаться методом _notify, на своем буфере
static int _notify(MCP_t * mcp, GString* p) {
    int n = mcp->send(mcp->fd, p->str, p->len);
    g_string_free(p, TRUE);
    return n;
}
// отослать сообщение клиенту
int mcp_message(MCP_t* mcp, const char* logger, const char* log_level,  const char* message){
    GString* p = g_string_sized_new(256);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/message");
    p = _append_open(p, "params");
    // параметром может быть "_meta" - optional
    if (logger)// -- optional
    p = _append(p, "logger", logger);
    p = _append(p, "level", log_level);
    p = _append_esc(p, "data", message);
    p = _append_c(p, '}');
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
// отослать уведомлении об обновлении ресурса URI
int mcp_resources_updated(MCP_t* mcp, const char* uri){
    GString* p = g_string_sized_new(256);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/resources/updated");
    p = _append_open(p, "params");
    // параметром может быть "_meta" - optional
    p = _append(p, "uri", uri);
    p = _append_c(p, '}');
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
int mcp_resources_list_changed(MCP_t* mcp){
    GString* p = g_string_sized_new(128);
    p = _append_c(p, '{');
    p = _append (p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/resources/list_changed");
    // параметром может быть "_meta" - optional
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
int mcp_prompts_list_changed(MCP_t* mcp){
    GString* p = g_string_sized_new(128);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/prompts/list_changed");
    // параметром может быть "_meta" - optional
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
/*! "notifications/tools/list_changed" */ 
int mcp_tools_list_changed(MCP_t* mcp){
    GString* p = g_string_sized_new(128);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/tools/list_changed");
    // параметром может быть "_meta"
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
int mcp_subscriptions_ack(MCP_t* mcp){
    GString* p = g_string_sized_new(256);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/subscriptions/acknowledged");
    p = _append_open(p, "params");
    // параметром может быть "_meta"
    p = _append_bool(p, "promptsListChanged",   (mcp->subscription_filter & FLAG_PROMPTS));
    p = _append_bool(p, "resourcesListChanged", (mcp->subscription_filter & FLAG_RESOURCES));
    p = _append_bool(p, "toolsListChanged",     (mcp->subscription_filter & FLAG_TOOLS));
    // array(string): resourceSubscriptions - выдает уведомления notifications/resources/updated
    p = _append_c(p, '}');
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
/*! \brief
    \param progress - [0,total]
    \param total - Total number of items to process (or total progress required), if known. 
    \param message - An optional message describing the current progress.
    \param token - [string, integer], A progress token, used to associate progress notifications with the original request.
    \note Thread-safe
 */
int mcp_progress_notify(MCP_t* mcp, float progress, float total, const char* message, JsonNode* token){
    GString* p = g_string_sized_new(512);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/progress");
    p = _append_open(p, "params");
    if (token->type==JSON_STRING) {
        p = _append(p, "progressToken", token->value.s);
    } else 
    if (token->type==JSON_INT) {
        p = _append_int(p, "progressToken", token->value.i);
    } else {// параметр обязательный, не должны сюда попадать
    }
    p = _append_num(p, "progress", progress);
    if (total!= 0) 
        p = _append_num(p, "total", total);
    if (message!= NULL) 
    p = _append_esc(p, "message", message);
    p = _append_c(p, '}');
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
int mcp_cancelled(MCP_t* mcp, const char* reason, JsonNode* request_id){
    GString* p = g_string_sized_new(256);
    p = _append_c(p, '{');
    p = _append(p, "jsonrpc", "2.0");
    p = _append(p, "method", "notifications/cancelled");
    p = _append_open(p, "params");
    if (request_id->type==JSON_STRING) {
        p = _append(p, "requestId", request_id->value.s);
    } else 
    if (request_id->type==JSON_INT) {
        p = _append_int(p, "requestId", request_id->value.i);
    } else {// параметр обязательный, не должны сюда попадать
    }
    if (reason!= NULL) 
    p = _append(p, "reason", reason);
    p = _append_c(p, '}');
    p = _append_c(p, '}');
    return _notify(mcp, p);
}
GOptionEntry* _get_entry(GOptionEntry* ops, GQuark name_id) {
    const char* name = g_quark_to_string(name_id);
    for(;ops->long_name;ops++) {
        if (strcmp(ops->long_name, name)==0) break;
    }
    return ops;
}
/*! \brief Вызвать исполнение инструмента 

    Функция заполняет параметры в опциях лишь устанавливает флаг запуска инструмента, не запускает функцию.
    \return длина данных в буфере или 0 в случае ошибки */
static GString* mcp_server_tools_call(MCP_t *mcp, GString *pdu, JsonNode *params, GError **error)
{
    const char *name = json_get_string(params->value.list, ID(name), NULL);
    if (!name) {
        *error = g_error_new_literal(0, MCP_ERR_PARAMS, "missing tool name");
        return 0;
    }

    /* 1) runtime tool registry */
    for (GSList *l = mcp->tools; l; l = l->next) {
        struct _MCP_tool *tool = l->data;
        if (strcmp(tool->name, name) == 0 && tool->func) {
            JsonNode *_meta = json_get_node(params->value.list, ID(_meta));
            JsonNode *progressToken=NULL;
            if (_meta && _meta->type==JSON_OBJECT) 
                progressToken = json_get_node(_meta->value.list, ID(progressToken));// integer or string
            GSList *arguments = json_get_array(params->value.list, ID(arguments));
            //
            GSList *list = arguments;
            if (mcp->entries)
            while(list) {
                JsonNode* arg = list->data;
                GOptionEntry* entry = _get_entry(mcp->entries, arg->tag_id);
                if (arg->type==JSON_BOOL && entry->arg==G_OPTION_ARG_NONE){
                    *(bool*)entry->arg_data = arg->value.b;
                } else
                if (arg->type==JSON_INT && entry->arg==G_OPTION_ARG_INT){
                    *(int*)entry->arg_data = arg->value.i;
                } else
                if (arg->type==JSON_INT && entry->arg==G_OPTION_ARG_INT64){
                    *(int64_t*)entry->arg_data = arg->value.i;
                } else
                if (arg->type==JSON_FLOAT && entry->arg==G_OPTION_ARG_DOUBLE){
                    *(double*)entry->arg_data = arg->value.f;
                } else
                if (arg->type==JSON_STRING
                && (entry->arg==G_OPTION_ARG_STRING || entry->arg==G_OPTION_ARG_FILENAME)){
                    /// \todo удалить предыдущее значение
                    if (*(char**)entry->arg_data) 
                        g_free(*(char**)entry->arg_data);
                    *(char**)entry->arg_data = g_strdup(arg->value.s);
                } else
                if (arg->type==JSON_ARRAY /* of "string" */
                && (entry->arg==G_OPTION_ARG_STRING_ARRAY || entry->arg==G_OPTION_ARG_FILENAME_ARRAY)){
                    if (*(char***)entry->arg_data) 
                        g_strfreev(*(char***)entry->arg_data);
                    int len = g_slist_length(arg->value.list);
                    char** strv = g_malloc((len+1)*sizeof(char*));
                    GSList* l = arg->value.list;
                    for(int i=0; i<len; i++){
                        JsonNode *n = l->data;
                        strv[i] = n->value.s;
                        l = l->next;
                    }
                    strv[len] = NULL;
                    *(char***)entry->arg_data = strv;
                } else {
                    // не поддерживаем
                }
                list = list->next;
            }

            /* func пишет текст в t->data или возвращает через out-param — упростим: */
            if (tool->func) {
                int res = tool->func(name, arguments, tool->data, error);
                if (*error==NULL)
                    return mcp_tools_call(mcp, pdu, "", res);
                else { 
                    *error = g_error_new(ID(mcp), MCP_ERR_PARAMS, "Unknown tool: %s", name);
                    return 0;
                }
            }
        }
    }
    /* 2) fallback: tool есть только в манифесте — заглушка, отослать ошибку по *_tools_call */
    *error = g_error_new_literal(ID(mcp), MCP_ERR_PARAMS, "unknown tool");
    return 0;
}
static GString* mcp_server_prompts_get(MCP_t *mcp, GString *pdu, JsonNode *params, GError **error)
{
    const char *name = json_get_string(params->value.list, ID(name), NULL);
    if (!name) {
        *error = g_error_new_literal(0, MCP_ERR_PARAMS, "missing prompt name");
        return 0;
    }
    const char *descr = "Run diagnostics"; /* TODO найти в mcp->config prompts[] */
// список сообщений чередующиеся записи role
    GString *p = pdu;
    p = _append(p, "description", descr);
    p = _append_raw(p, ",\"messages\":[{\"role\":\"user\",\"content\":{");
    p = _append(p, "type", "text");
    /// \todo bash/jinja templates
    p = _append_esc(p, "text", descr);
    p = _append_raw(p, "}}]");
    return p;
}

/*! \brief проверить, что путь существует не выходит за пределы CWD getcwd() */
static int json_safe_path(const char *path) {
    if (!path || !path[0] || strstr(path, "..")) return 0;
    /* опционально: realpath + strncmp(cwd) */
    return 1;
}
static GString* mcp_server_resources_read(MCP_t *mcp, GString *pdu, JsonNode *params, GError **error)
{
    const char *uri = json_get_string(params->value.list, ID(uri), NULL);
    if (!uri) {
        *error = g_error_new_literal(ID(mcp), MCP_ERR_PARAMS, "missing uri");
        return 0;
    }
    const char *path = NULL;
    if (strncmp(uri, "file://", 7) == 0)
        path = uri + 7;          /* file:///config.json → /config.json или config.json */
    else {
        *error = g_error_new_literal(ID(mcp), MCP_ERR_PARAMS, "unsupported uri scheme");
        return 0;
    }
    if (path[0] == '/') path++;  /* упрощённо: относительный путь к CWD */
    if (!json_safe_path(path)) {
        *error = g_error_new_literal(ID(mcp), MCP_ERR_PARAMS, "path not allowed");
        return 0;
    }

    char *text = NULL;
    size_t len = 0;
    if (!g_file_get_contents(path, &text, &len, error))
        return 0;

    GString *p = pdu;
    p = _append_raw(p, "\"contents\":[{");
    p = _append(p, "uri", uri);
    p = _append(p, "mimeType", "text/plain");
    p = _append_esc(p, "text", text);// если на стеке не собирается, разбить на фрагменты/страницы
    p = _append_raw(p, "}]");
    g_free(text);
    return p;
}
static GString* mcp_server_resources_subscribe(MCP_t *mcp, GString *pdu, JsonNode* params, GError** error)
{
    const char *uri = json_get_string(params->value.list, ID(uri), NULL);
    return pdu;
}
static GString* mcp_server_resources_unsubscribe(MCP_t *mcp, GString *pdu, JsonNode* params, GError** error)
{
    const char *uri = json_get_string(params->value.list, ID(uri), NULL);
    return pdu;
}
static GString* mcp_server_logging_set_level(MCP_t *mcp, GString *pdu, JsonNode* params, GError** error)
{
    const char *log_level = json_get_string(params->value.list, ID(level), NULL);
    mcp->log_level = 0;
    return pdu;
}


/*! \brief Дописать поля initialize/discover в уже начатый result-объект.
 *  pdu указывает на место ПОСЛЕ {"jsonrpc":"2.0","id":...,"result":{
 *  Возвращает число записанных байт.
 */
static GString* mcp_server_discover(MCP_t *mcp, GString* pdu) {
    GString * p = pdu;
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
    return p;
}
/*! \brief Дописать result для tools/list.
 *  pdu — позиция внутри "result":{ ... }
 *  Конфиг обязан содержать #/tools (массив).
 *  Возвращает число записанных байт.
 */
static GString* mcp_server_tools_list(MCP_t *mcp, GString *pdu) {
    return _append_node(pdu, "tools", json_get_node(mcp->config, ID(tools)));// "#/tools"
}
static GString* mcp_server_prompts_list(MCP_t *mcp, GString *pdu) {
    return _append_node(pdu, "prompts", json_get_node(mcp->config, ID(prompts)));// "#/prompts"
}
static GString* mcp_server_resources_list(MCP_t *mcp, GString *pdu) {
    return _append_node(pdu, "resources", json_get_node(mcp->config, ID(resources)));// "#/resources"
}
static GString* mcp_server_resources_templates_list(MCP_t *mcp, GString *pdu) {
    return _append_node(pdu, "resourceTemplates", json_get_node(mcp->config, ID(resourceTemplates)));
}
// stateless server reply
int mcp_server_reply(MCP_t* mcp, char* data, size_t dlen) 
{
    GError* error=NULL;
    JsonNode* node = json_value(data, NULL, NULL);
    // json_schema_validate();
    if (node==NULL) return -1;
    JsonNode* node_id  = json_get_node(node->value.list, ID(id));// или строка или число
    if(node_id==NULL || !(node_id->type==JSON_STRING || node_id->type==JSON_INT)){
        return -1; // если не указан id, не обрабатываем сообщение
    }
    const char* method = json_get_string(node->value.list, ID(method), NULL);
    if (method==NULL) {
        error = g_error_new_literal(ID(mcp), MCP_ERR_NO_METHOD, "Method not found");
    }
    JsonNode* params = json_get_node(node->value.list, ID(params));
    // сформировать шапку
    GString* p = g_string_truncate(mcp->str, 0);
    p = _append_raw (p, "{\"jsonrpc\":\"2.0\"");

    p = _append_node(p, "id", node_id);
    size_t p_error = p->len; // позиция записи result/error для отката
    p = _append_open(p, "result");
    if (error) {
    } else
    if (strcmp(method, "initialize")==0
    ||  strcmp(method, "server/discover")==0)
    {// "required": ["capabilities", "clientInfo", "protocolVersion"],
        p = mcp_server_discover(mcp, p);
    } else
    if (strcmp(method, "subscriptions/listen")==0){
        // send "notifications/subscriptions/acknowledged",
    } else
    if (strncmp(method, "notifications/", 14)==0){
        if (strcmp(method+14, "initialized")==0){// ничего
            return 0;
        } else
        if (strcmp(method+14, "roots/list_changed")==0){// ничего
            return 0;
        } else
        if (strcmp(method+14, "cancelled")==0){// reason, requestId
            return 0;
        }
        
    } else
    if (strcmp(method, "ping")==0){
        // пустой отклик типа `result:{}` -- Ack
    } else
    if (strncmp(method, "prompts/", 8)==0){
        if (strcmp(method+8, "list")==0){
            p = mcp_server_prompts_list(mcp, p);
        }else 
        if (strcmp(method+8, "get")==0){
            p = mcp_server_prompts_get(mcp, p, params, &error);
        } else
            return 0;
    } else
    if (strncmp(method, "tools/", 6)==0){
        if (strcmp(method+6, "list")==0){
            p = mcp_server_tools_list(mcp, p);
        } else 
        if (strcmp(method+6, "call")==0){
            p = mcp_server_tools_call(mcp, p, params, &error);
        } else
            return 0;
    } else 
    if (strncmp(method, "resources/", 10)==0){
        if (strcmp(method+10, "list")==0){
            p = mcp_server_resources_list(mcp, p);
        } else 
        if (strcmp(method+10, "read")==0){
            p = mcp_server_resources_read(mcp, p, params, &error);
        } else 
        if (strcmp(method+10, "templates/list")==0){
            p = mcp_server_resources_templates_list(mcp, p);
        } else 
        if (strcmp(method+10, "subscribe")==0){// это из другого протокола ... 2025-11-25
            p = mcp_server_resources_subscribe(mcp, p, params, &error);
        } else
        if (strcmp(method+10, "unsubscribe")==0){
            p = mcp_server_resources_unsubscribe(mcp, p, params, &error);
        } else
            return 0;
    } else
    if (strcmp(method, "completion/complete")==0){
    } else
    if (strcmp(method, "logging/setLevel")==0){
        p = mcp_server_logging_set_level(mcp, p, params, &error);
    } else {
        error = g_error_new_literal(ID(mcp), MCP_ERR_NO_METHOD, "Method not found");
    }
    if (error) {// заполнить сообщение, перезаписать 
        p = g_string_truncate(p, p_error); // восстановить указатель записи после id
        p = _append_open(p, "error");
        p = mcp_error(p, error->code, error->message);
        p = _append_c(p, '}');
    } else 
        p = _append_c(p, '}');
    p = _append_raw(p, "}\n"); // одна скобка закрывает result/error, вторая {id:... result/error:{}}
    return mcp->send(mcp->fd, p->str, p->len);
}
#define BUFFER_SZ 1536
int mcp_service(MCP_t *mcp)
{
    static int once = 0;
    if (mcp==NULL) return once = 1-once;//
    char  buf[BUFFER_SZ];
    size_t len  = 0;
    while (fgets(buf, sizeof(buf), stdin) != NULL) {
        if (buf[0] == '\n') continue;// пустая строка
        int res = mcp_server_reply(mcp, buf, BUFFER_SZ);
        // if (mcp->str->len) mcp->send(mcp, str->str, str->len);
        // if (mcp->state==ST_TOOLS_CALL) return 1;// выход с последующим возвращением
    }
    return 0; /* EOF на stdin */
}
GString* mcp_get_buffer(MCP_t* mcp){// забирает буфер для заполнения
    return atomic_exchange(&mcp->str, NULL);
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
    "warning",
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
    GString* buf = g_string_sized_new(512);
    int fd = (intptr_t)unused_data;
    g_string_append_printf(buf, "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/message\",\"params\":{\"level\":\"%s\",", 
        _log_level_names[__builtin_ctz((G_LOG_LEVEL_MASK&log_level)>>2)]);
    if (log_domain)
        buf = _append(buf, "logger", log_domain);
    buf = _append_raw(buf, ",\"data\":");
    buf = json_escape(buf, message, -1);
    buf = _append_raw(buf, "}}\n");
    int n = write(fd, buf->str, buf->len);
    if (n!=buf->len){}
    g_string_free(buf, TRUE);
}


#define HTML_SYNTAX "<[%]>\" \t\r\n"
#define JSON_SYNTAX "{[:,-]}\" \t\r\n"
#define YAML_SYNTAX "{[:,]}|>#\"\' \t\r\n"
#define BASH_SYNTAX "{}[]()|&;<>$`\\\"'# \t\r\n"
#define MARKDOWN_SYNTAX "#*_`~[]()!|>- \t\r\n\\"
#define SP ' '
enum _format { FORMAT_JSON, FORMAT_YAML, FORMAT_HTML };
static int _offset(const char* s, const char**e, int depth) {
    if (s[0]!='\n') return 1;
    s++; 
    while(depth>0 && s[0]==' ' && s[1]==' ') {
        s+=2, depth--;
    }
    if (depth==0) *e = s;
    return depth==0;
}

/*! копировать строки сохраняя форматирование, многострочный текст
 */
static void yaml_text(GString* buf, const char * s, const char** tail, int depth, bool preformatted)
{
    int fold = 0;
    // g_string_append_c(buf, '"');
    while (_offset(s, &s, depth))
    {
        if (fold) {// сжимает пробелы при сшивании строк в режиме !preformatted
            char ch = buf->str[buf->len-1];
            if (ch!=' ') g_string_append_c(buf, ' ');
            fold = 0;
        }

        size_t len = strcspn(s, "\n");
        g_string_append_len(buf, s, len); 
        s+=len;
        if (s[0]=='\0') break;
        if (s[0]=='\n') {
            if (preformatted) {
                while (s[1]=='\n') {
                    s++;
                    g_string_append_len(buf, "\n",1);
                }
                g_string_append_len(buf, "\n",1);
            } else 
                if (s[1]=='\n') {
                    do {
                        s++;
                        g_string_append_len(buf, "\n",1);
                    } while (s[1]=='\n');
                } else
                    fold = 1;// проверить пробелы на следующем цикле
        }
    }
    // g_string_append_c(buf, '"');
    *tail = s;
}
/*! \brief Json format - форматирование для целей отладки сообщений
    \param highlight - подсветка синтаксиса

    \todo добавить чередование цветов на скобках.
    \todo опция выбора списка спец символов под json|yaml

   Поведение:
    * игнорирует все пробелы/переводы строк в исходнике;
    * вставляет '\n' и отступы по 2-3 пробела;
    * сохраняет строки, числа, true/false/null без изменений;
  Markdown
    '#' — заголовки (нужно посмотреть, сколько # подряд и есть ли пробел после).
    '*', _ — курсив/жирный (нужно считать количество и смотреть парность/контекст).
    '`' — инлайн-код или fenced code block (тройные ```).
    `[]` / `()` — ссылки и изображения.
    `!` — начало изображения ![...](...).
    `|` — таблицы.
    `>`, `-` — цитаты и списки.
    `\` — экранирование.
  Bash
    $ — переменные ($VAR, ${...}, $(...)).
    ` — command substitution (устаревший стиль).
    # — комментарии (только если это начало токена).
    кавычки ", ', \ — строки.
    |, &, ;, >, < — операторы.
*/
int json_format(GString* str, const char* s, int highlight, int format){
    g_string_truncate(str, 0);
    // if (!str) str = g_string_sized_new(2048);
    // const int highlight = 1;
    // чередование цветов на скобках
    const char* syntax = JSON_SYNTAX;
    const char* brace_color[] = {"\e[93m", "\e[95m", "\e[94m", "\e[96m"};
    if (format==FORMAT_YAML) syntax = YAML_SYNTAX;
    int offset = 0;
    const int tab_offset = 2;
    int tab=0;
    bool key=0, value=false;
    const char* p = s;
    size_t len=0;
    while(s[0]==' ' && s[1]==' ') {
        s+=2, offset++;
    }    
    while (*s) {
    next_token:
        len = strcspn(s, syntax);// while ()
        if (len > 0) {
        // обычный текст / идентификатор / число
        // здесь можно проверить, не ключевое ли это слово
            // size_t start = str->len;// позиция начала записи, где должна располагаться цветовая разметка
            // if (highlight) g_string_append_len(str, "\e[30m", 5); // потом цвет подправим
            g_string_append_len(str, s, len);
            s = s+len;
            if (format==FORMAT_YAML && *s==' ') {// трамбовать пробелы
                s++;
                while(*s==' ') s++;
                // добавить или заменить пробел на _
                if (*s=='\n'){
                    yaml_text(str, s, &s, offset+1, false);
                } 
                if (*s=='\0') break;
                if (*s==':') {// многострочный
                } else
                {
                    g_string_append_c(str, SP);
                    goto next_token;// YAML_TOKEN " #\n"
                } 
            } 
            p = s;
            // может быть ':' '\n'
        } else
            p = s+len;
        switch(p[0]){
        case '[':
        case '{':
        case '(':
            if (highlight) g_string_append_len(str, brace_color[tab%3], 5);
            g_string_append_c(str, p[0]);
            if (highlight) g_string_append(str, "\e[m");
            tab++;
            g_string_append_printf(str, "\n%*s", tab*tab_offset, "");
            p++;
            break; 
        case ',':// добавить перенос строки
            if (highlight) g_string_append(str, "\e[1;37m");
            g_string_append_c(str, p[0]);
            if (highlight) g_string_append(str, "\e[m");
            g_string_append_printf(str, "\n%*s", tab*tab_offset, "");
            p++;
            break; 
        case '"':// выделение строки
            s = p++;
            while (*p) {
                if (*p == '"') { p++; break; }
                if (*p == '\\' && p[1]) p++;
                p++;
            }
            // key/value
            if (highlight) g_string_append_len(str, (p[0]==':')?"\e[32m":"\e[96m", 5);
            g_string_append_len(str, s, p-s);
            if (highlight) g_string_append(str, "\e[m");
            break;
        case ':':// добавить пробел
            if (highlight) g_string_append(str, "\e[37m");
            g_string_append_c(str, p[0]);
            if (highlight) g_string_append(str, "\e[m");
            g_string_append_c(str, ' ');
            p++;
            if (format == FORMAT_YAML) {
                if (p[0]=='\n') {
                    // depth++;
                } else
                if (p[0]==' ' ) {
                    p++;
                    if (p[0]=='|') {// выделить блок с форматированием
                        p++;
                        yaml_text(str, p, &p, offset+1, true);
                    }
                    else
                    if (p[0]=='>') {// выделить блок
                        p++;
                        yaml_text(str, p, &p, offset+1, false);
                    } else
                    {
                        yaml_text(str, p, &p, offset+1, false);
                    }
                }
            }
            break;
        case '\n':
            p++;
            if (format == FORMAT_YAML) {
                g_string_append_c(str, '\n');
                offset = 0;
                while (p[0]==' ' && p[1]==' ') { p+=2; offset++; }
            }
            //fwrite(str->str, 1, str->len, stdout); g_string_truncate(str, 0);
            break;
        case '\r':
        case '\t':// игнорировать пробелы в исходной строке
            p++;
            break;
        case ' ' : p++;
            break;
        case ']':
        case '}':
        case ')':
            if (tab>0) tab--;
            g_string_append_printf(str, "\n%*s", tab*tab_offset, "");
            if (highlight) g_string_append_len(str, brace_color[tab%3], 5);
            g_string_append_c(str, p[0]);
            if (highlight) g_string_append(str, "\e[m");
            p++;
            break;
        case '#': // YAML коммент до конца строки
            s = p++;
            while (*p) if (*p++ == '\n') break;
            if (highlight) g_string_append(str, "\e[37m");
            g_string_append_len(str, s, p-s);
            if (highlight) g_string_append(str, "\e[m");
            break;
        case '\'':// YAML выделение строки в одинарных кавычках
            s = p++;
            while (*p) {
                if (*p++ == '\'')
                    if(*p == '\'') p++;
                    else break;
            }
            if (highlight) g_string_append(str, "\e[36m");
            g_string_append_len(str, s, p-s);
            if (highlight) g_string_append(str, "\e[m");
            break;
        
        default: 
            g_string_append_c(str, p[0]);
            p++;
            break;
        }
        s = p;
    }
    g_string_append_c(str, '\n');

    return 0;
}
#if defined(TEST_HIGHLIGHT)
#include <locale.h>
int main(int argc, char* argv[]){
    setlocale(LC_ALL, "ru_RU.UTF-8");
    setlocale(LC_NUMERIC, "C");
    if (argc<2) return -1;
    char* path = argv[1];
    char* content;
    size_t length;
    if (!g_file_test(path, G_FILE_TEST_EXISTS)) return -1;
    if (!g_file_get_contents(path, &content, &length, NULL)) return -1;
    GString* str = g_string_sized_new(0x1000);
    json_format(str, content, true, FORMAT_YAML);
    fwrite(str->str, 1, str->len, stdout);
    g_string_free(str, TRUE);
    g_free(content);
    return 0;
}
#endif
/*! \brief Сжатие методом удаления пробелов
   Поведение:
    * игнорирует все пробелы/переводы строк в исходнике;
 */
int json_compress(GString* str, const char* s){
    const char* p = s;
    while (*s) {
        size_t len = strcspn(s, JSON_SYNTAX);// todo ускорить по таблице как g_ascii_is*
        p = s+len;
        g_string_append_len(str, s, len);
        switch(p[0]){
        case '\t':// игнорировать пробелы в исходной строке
        case '\r':
        case '\n':
        case ' ' : p++;
            break;
        case '"':// выделение строки
            s = p++;
            while (*p) {
                if (*p == '"') { p++; break; }
                if (*p == '\\' && p[1]) p++;
                p++;
            }
            g_string_append_len(str, s, p-s);
            break;
        default: 
            g_string_append_c(str, p[0]);
            p++;
            break;
        }
        s = p;
    }
    g_string_append_c(str, '\n');

    return 0;
}
/*! \brief Подставляет в строку шаблоны
   Поведение:
    * выделяет шаблоны ${name}  -- подстановка параметра bash-style
    * выделяет шаблоны {{name}} -- выражение jinja-style
 */
int json_template(GString* str, const char* s){
    const char* p = s;
    while (*s) {
        size_t len = strcspn(s, "$");
        p = s+len;
        g_string_append_len(str, s, len);
        switch(p[0]){
        case '$':
            if (p[1]=='{') {
                const char* name = p;
                p+=2;
                while (p[0]!=':' && p[0]!='}' && p[0]!='\0') p++;
                // ${#name} - длина строки
                if (p[0]!=':' && p[1]=='=') {// ${name:=default}
                } else 
                if (p[0]!=':' && p[1]=='?') {// ${name:?default}
                } else 
                if (p[0]!=':') {// ${name:offset} ${name:offset:len}

                }
            }
        default: 
            g_string_append_c(str, p[0]);
            p++;
            break;
        }
        s = p;
    }
    g_string_append_c(str, '\n');

    return 0;
}
/*! \brief Проверка формата строки 
*/
/* format_id — enum, согласованный с GQuark / схемой */
enum {
    FORMAT_NONE = 0,
    /* Dates and Times */
    FORMAT_DATE,              /* RFC 3339 §5.6 / ISO 8601 — full-date: YYYY-MM-DD */
    FORMAT_TIME,              /* RFC 3339 §5.6 / ISO 8601 — full-time */
    FORMAT_DATE_TIME,         /* RFC 3339 §5.6 / ISO 8601 — date-time */
    FORMAT_DURATION,          /* ISO 8601 §4.4.3 duration (JSON Schema 2019-09+) */
    /* Email */
    FORMAT_EMAIL,             /* RFC 5321 §4.1.2 / RFC 5322 — addr-spec (практический subset) */
    FORMAT_IDN_EMAIL,         /* RFC 6531 — Internationalized Email */
    /* Host / IP */
    FORMAT_HOSTNAME,          /* RFC 1123 §2.1 / RFC 1034 §3.5 — hostname */
    FORMAT_IDN_HOSTNAME,      /* RFC 5890 — IDNA */
    FORMAT_IPV4,              /* RFC 2673 / RFC 791 — IPv4 address */
    FORMAT_IPV6,              /* RFC 4291 — IPv6 address */
    /* URI / IRI */
    FORMAT_URI,               /* RFC 3986 — URI */
    FORMAT_URL,               /* то же, что uri (синоним в экосистеме; формально RFC 3986) */
    FORMAT_URI_REFERENCE,     /* RFC 3986 §4.1 — URI-reference */
    FORMAT_IRI,               /* RFC 3987 — IRI */
    FORMAT_IRI_REFERENCE,     /* RFC 3987 — IRI-reference */
    FORMAT_URI_TEMPLATE,      /* RFC 6570 — URI Template */
    /* Identifiers */
    FORMAT_UUID,              /* RFC 4122 (→ RFC 9562) — UUID string */
    /* Pointers / patterns */
    FORMAT_JSON_POINTER,      /* RFC 6901 — JSON Pointer */
    FORMAT_RELATIVE_JSON_POINTER, /* draft-handrews-relative-json-pointer / JSON Schema */
    FORMAT_REGEX,             /* ECMA-262 RegExp (JSON Schema: format "regex") */
    /* Paths (не из JSON Schema core — расширения для CLI/MCP) */
    FORMAT_PATH,              /* POSIX pathname; безопасность: без .. вне CWD */
    FORMAT_FILENAME,          /* POSIX filename (один компонент, без /) */
};
extern int regex(const char *re, const char *s);
/*! \brief Проверка format из JSON Schema (draft 2019-09 / 2020-12).
 *  \return 1 — ok, 0 — не подходит, -1 — неизвестный format
    \todo проверить упростить выражения
 */
int json_string_format(unsigned format_id, const char *str)
{
    if (!str) return 0;

    switch (format_id) {
    case FORMAT_DATE:
        /* YYYY-MM-DD - валидность даты не проверяется */
        return regex("^([0-9]{4})-(0[1-9]|1[0-2])-(0[1-9]|[12][0-9]|3[01])$", str) == 0;
    case FORMAT_TIME:
        /* hh:mm:ss[.frac][Z|±hh:mm] — упрощённо */
        return regex(
            "^([01][0-9]|2[0-3]):[0-5][0-9]:[0-5][0-9]"
            "(\\.[0-9]+)?(Z|[+-]([01][0-9]|2[0-3]):[0-5][0-9])?$",
            str) == 0;
    case FORMAT_DATE_TIME:
        /* [RFC 3339] subset */
        return regex(
            "^[0-9]{4}-(0[1-9]|1[0-2])-(0[1-9]|[12][0-9]|3[01])"
            "T([01][0-9]|2[0-3]):[0-5][0-9]:[0-5][0-9]"
            "(\\.[0-9]+)?(Z|[+-]([01][0-9]|2[0-3]):[0-5][0-9])$",
            str) == 0;
    case FORMAT_DURATION:
        /* ISO 8601 duration, упрощённо: P…T… */
        return regex(
            "^P([0-9]+Y)?([0-9]+M)?([0-9]+W)?([0-9]+D)?"
            "(T([0-9]+H)?([0-9]+M)?([0-9]+(\\.[0-9]+)?S)?)?$",
            str) == 0
            && str[0] == 'P' && str[1] != '\0';
    case FORMAT_UUID:
        return regex(
            "^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[1-5][0-9a-fA-F]{3}"
            "-[89abAB][0-9a-fA-F]{3}-[0-9a-fA-F]{12}$",
            str) == 0;
    case FORMAT_EMAIL:
        /* практичный subset, не полный RFC 5322 */
        return regex("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$", str) == 0;
    case FORMAT_HOSTNAME:
        return regex(
            "^([A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?\\.)*"
            "[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?$",
            str) == 0 && strlen(str) <= 253;
    case FORMAT_IPV4:
        return regex(
            "^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.){3}"
            "(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$",
            str) == 0;
    case FORMAT_IPV6:
        /* грубая проверка; для production лучше inet_pton */
        return regex("^[0-9a-fA-F:]+$", str) == 0 && strchr(str, ':') != NULL;
    case FORMAT_URI:
        /* scheme://… */
        return regex("^[A-Za-z][A-Za-z0-9+.-]*:[^\\s]*$", str) == 0;
    case FORMAT_URI_REFERENCE:
        /* URI или relative-ref — почти что угодно без пробелов */
        return str[0] != '\0' && strchr(str, ' ') == NULL && strchr(str, '\n') == NULL;
    case FORMAT_URI_TEMPLATE:
        /* RFC 6570: допускает { } */
        return str[0] != '\0' && strchr(str, ' ') == NULL;
    case FORMAT_JSON_POINTER:
        /* "" или /token (/ escaped ~0 ~1) */
        if (str[0] == '\0') return 1;
        if (str[0] != '/') return 0;
        return regex("^(/([^~/]|~[01])*)*$", str) == 0;
    case FORMAT_RELATIVE_JSON_POINTER:
        return regex("^(0|[1-9][0-9]*)(#|(/([^~/]|~[01])*)*)$", str) == 0;
    case FORMAT_PATH:
    case FORMAT_FILENAME: {
        /* запрет path traversal и NUL */
        if (str[0] == '\0') return 0;
        if (strchr(str, '\0') != str + strlen(str)) return 0;
        if (strstr(str, "..")) return 0;          /* жёстко; при необходимости смягчить */
        if (str[0] == '/' && format_id == FORMAT_FILENAME)
            return 0;                             /* filename без ведущего / */
        return strchr(str, '\n') == NULL;
    }
    case FORMAT_REGEX:
        /* строка должна быть валидным regex
           достаточно попробовать скомпилировать / пустой match */
        return regex(str, "") >= -1;
    default:
        return -1;  /* неизвестный format — по JSON Schema обычно ignore */
    }
}

#if 0
/*! \brief Создание узла дерева документа
 */
static int yaml_element_new(char* s, char** tail, int parent_offset)
{
    // YamlNode* elem=NULL;
    if (g_ascii_isalnum(s[0]) || s[0]=='"' || s[0]=='_' || 
		s[0]=='/' || s[0]=='$' || s[0]=='{' // Тэги
	) {
        char* name = s;
        if (s[0]=='"') {
            name++,s++;
            while(s[0]!='\0' && s[0]!='"' && s[0]!='\n'/* && s[1]==':'*/) s++;
        } else{
            while(s[0]!='\0' && s[0]!=':' && s[0]!='\n') s++;
		}
		char ch = s[0]; s[0] = '\0';
        JsonNode* elem = json_new(JSON_STRING);
		elem->tag_id = g_quark_from_string(name);
		s[0] = ch;
		if (ch) s++;
        if (ch=='\n' || ch=='\0'){
		} else {
			if (ch=='"' && s[1]==':') s+=2;
			while (s[0]==' ') s++;
			char* value = s;
			while(s[0]!='\0' /*&& s[0]!='\r'*/ && s[0]!='\n') s++;
			if (value != s) {
                if (value[0]=='-' && g_ascii_isdigit(value[1])) {
                    char* end =NULL;
                    elem->value.i = strtoll(value, &end, 10);// преобразовать в int или number
                    if (value[0]=='.') {
                        elem->value.f = elem->value.u +  strtod(value, &end);
                        elem->type = JSON_FLOAT;
                    } else
                        elem->type = JSON_INT;
                } else 
                if (g_ascii_isdigit(value[0])) {
                    char* end =NULL;
                    if (value[0]=='0' && value[1]=='x')
                        elem->value.u = strtoull(value+2, &end, 16);
                    else {
                        elem->value.u = strtoull(value, &end, 10);// преобразовать в uint или number
                        if (end[0]=='.') {
                            elem->value.f = strtod(value, &end);
                            elem->type = JSON_FLOAT;
                        } else
                            elem->type = JSON_UINT;
                    }
                } else 
                if (strncmp("true",value,4)==0) {
                    elem->value.b = 1;
                    elem->type = JSON_BOOL;
                } else 
                if (strncmp("false",value,4)==0) {
                    elem->value.b = 0;
                    elem->type = JSON_BOOL;
                } else 
                if (value[0]=='~' || strncmp("null",value, 5)==0) {
                    elem->value.b = 0;
                    elem->type = JSON_NULL;
                } else 
				if (value[0]=='{') {// набор параметров дописать
                    elem->type = JSON_OBJECT;
                } else
				if (value[0]=='[') {// набор параметров перечисление строк
                    elem->type = JSON_ARRAY;
				} else
				if (value[0]=='"') {// строка содержит спец. символы
					elem->value.s = yaml_string_decode(value, s-value);
                    elem->type = JSON_STRING;
				} else
				if (value[0]=='|') {// строка с форматированием и переносом '\\'
					if (value[1]=='-') ;
					if (s[0]=='\n') s++;
					elem->value.s = yaml_string(NULL, s, &s, parent_offset+2, '\n');
                    elem->type = JSON_STRING;
				} else
				if (value[0]=='>') {// тег
					if (value[1]=='-') ;// модификатор
					if (s[0]=='\n') s++;
					elem->value.s = yaml_string(NULL, s, &s, parent_offset+2, ' ');
                    elem->type = JSON_STRING;
				} else {
					elem->value.s = yaml_string(value, s, &s, parent_offset+2, ' ');
                    elem->type = JSON_STRING;
				}
			} else {// пустое значение

			}
		}
        //if (s[0]=='\r') s++;
        if (s[0]=='\n') s++;

    } else {
		return (-9);
	}
    if (tail) *tail = s;
    return 0;
}

void json_node_append(GSList** parents, JsonNode*node, int depth) {
    g_slist_append(parents[depth], node);
    parents[depth+1] = node;
}
/*! \brief Разбор строки в стиле YAML
 */
JsonNode* yaml_parse(const char* s,const char** tail, GError**error)
{
    JsonNode* root = json_new(JSON_OBJECT);
    GSList* parents[8]={0};// ограниченная глубина
    while (s[0]!='\0'){
        int offset=0;// отступ вначале строки
        while(s[0]==' ' && s[1]==' ') { s+=2, offset++; }
        if (offset==0 && s[0]=='#') {// comment до конца строки
            s+=2;
            while (s[0]!='\0' && s[0]!='\n') s++;
            if (s[0]=='\n') s++;
            continue;
        }
        if (s[0]=='-' && s[1]==' ') {// элемент списка
            s+=2;
            JsonNode*node = yaml_element_new(s, &s, offset+2);
            json_node_append(parents, node, offset);
        } else
        //if (g_ascii_isalpha(s[0]))
        {// пара ключ: значение, может начаться с '/' '$'
            // выделить имя, если после имени :
            JsonNode*node = yaml_element_new(s, &s, offset+2);
			json_node_append(parents, node, offset);
        }
    }
    if (tail) *tail = s;
    return root;
}
#endif
#if 0
/*! Сформировать параметр arg_description на основе схемы */
char* json_arg_description(const JsonSchemaBin* schema){
    GString * str;
    if (schema->type == JSON_FLOAT) {
        if (_flag(f,CONST))   { }
        if (_flag(f,MINIMUM)) {
            _min = _get_float(s,&s);
        }
        if (_flag(f,MAXIMUM)) {
            _max = _get_float(s,&s);
        }
        if (_flag(f,DEFAULT)) { }
        if (_flag(f,EXAMPLES)){ }
    } else
    if (schema->type == JSON_INT) {
        if (_flag(f,CONST))   { }
        if (_flag(f,MINIMUM)) { }
        if (_flag(f,MAXIMUM)) { }
        if (_flag(f,DEFAULT)) { }
        if (_flag(f,EXAMPLES)){ }
    } else
    if (schema->type == JSON_STRING) {
        if (_flag(f,CONST))   { }
        if (_flag(f,MIN_LEN)) { }
        if (_flag(f,MAX_LEN)) { }
        if (_flag(f,DEFAULT)) { }
        if (_flag(f,ENUM))    { }
        if (_flag(f,PATTERN)) {
            g_string_append_printf(str, " /%s/", _get_str(s, &s));
        }
        if (_flag(f,FORMAT))  {}
        if (_flag(f,EXAMPLES)){}
    } else
    if (schema->type == ARRAY(TSTR)) {
    }
    return 
}
#endif
#if defined (TEST_MCP)
typedef struct _MainOptions {
    char* ref;
    char* defs;
    char* schema;
    char* input;
    int extract;
    int selftest;
    int verbose;
    int verify;
} MainOptions;
MainOptions options = {
    .ref="#/$defs/ClientRequest",
    .defs="#/$defs",
    // .schema="schema.json"
};
static GOptionEntry entries[] = {
  { "input",    'i', 0, G_OPTION_ARG_FILENAME, &options.input,          "Json Lines log format", "*.jsonl"},
  { "ref",      'r', 0, G_OPTION_ARG_STRING,   &options.ref,            "Json Reference", "#/$defs/ClientRequest"},
  { "schema",   's', 0, G_OPTION_ARG_FILENAME, &options.schema,         "Json Schema", "{schema}.json"},
  { "selftest",  0 , 0, G_OPTION_ARG_NONE,     &options.selftest,       "self test"},
  { "extract",  'x', 0, G_OPTION_ARG_NONE,     &options.extract,        "extract schema from {schema}.json"},
  { "verify",   'V', 0, G_OPTION_ARG_NONE,     &options.verify,         "verify archive"},
  { "verbose",  'v', 0, G_OPTION_ARG_NONE,     &options.verbose,        "be verbose"},
  {NULL}
};
#include <locale.h>
#include <stdlib.h>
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
static char *sample_mcp_json =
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
"  \"resourceTemplates\": ["
"    {"
"      \"uriTemplate\": \"file:///config/topo_{board}.json\","
"      \"name\": \"board_topology\","
"      \"description\": \"Топология платы topo_{board}.json\","
"      \"mimeType\": \"application/json\""
"    },"
"    {"
"      \"uriTemplate\": \"file:///schema/schema_{protocolVersion}.json\","
"      \"name\": \"protocol_schema\","
"      \"description\": \"Схема протокола schema_{protocolVersion}.json\","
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

static const char sample_test_json[] =
"{\"name\":\"bmu_parser.exe\", \"description\":\"Use Cases:\","
"\"inputSchema\":{\"type\":\"object\",\"properties\": {\"hardware\":{\"type\":\"string\", \"description\":\"hardware type; pattern: ${board}_${model}\","
"\"enum\":[\"S19\",\"S21\",\"E9pro\",\"E11\",\"L9\",\"AMLCtrl_BHB42XXX\",\"CVCtrl_BHB42 XXX ...\"]},"
"\"board\":{\"type\":\"string\", \"description\":\"board name\",\"enum\":[\"AMLCtrl\",\"BBCtrl\",\"CVCtrl\",\"zynq7007 ...\"]},"
"\"model\":{\"type\":\"string\", \"description\":\"hash-board model\",\"default\":\"BHB42XXX\"},"
"\"key\":{\"type\":\"string\", \"description\":\"encryption key\",\"format\":\"path\",\"default\":\"key.bin\"},"
"\"selftest\":{\"type\":\"boolean\", \"description\":\"self test\"},"
"\"verify\":{\"type\":\"boolean\", \"description\":\"verify archive\"},"
"\"verbose\":{\"type\":\"boolean\", \"description\":\"be verbose\"}}}}";

/*! \brief выделить объект Json в строке по количеству открывающих и закрывающих скобок. 
    \param buffer строка содержащая обрывок
    \param size длина строки в буфере
    \param len максимальная длина с открывающими И закрывающими скобками
    \return 0 и len=0 - если объект не найден; число скобок открывающих, 0 - число открывающих равно числу закрывающих. 
    Возможна ситуация, когда выделенная строка состоит из пробелов

    \note В кавычках скобок нет, не проверяем */
static int _open_braces(const char* buffer, uint32_t size, uint32_t* len){
	int offs = 0, braces = 0;
	while (offs<size && (buffer[offs]==' ' || buffer[offs]=='\n' || buffer[offs]=='\t')) offs++;
	if (buffer[offs]=='{' && offs<size) {
		braces++;
		offs++;
		while(braces>0 && offs<size) {
			if (buffer[offs]=='{') braces++;
			if (buffer[offs]=='}') braces--;
			offs++;
		}
	}
	if (len) {// вместе с переводом строки -- должно быть согласовано при разборе
        // while (offs<size && (buffer[offs]==' ' || buffer[offs]=='\n' || buffer[offs]=='\t')) offs++;
		if (offs<size && buffer[offs]=='\n') offs++;
		*len = offs;
	}
	return braces;
}
static int _file_get_contents(const char* filename, char **_contents, size_t* _length) {
    FILE* fp = fopen(options.input,"r");
    if (fp==NULL) return 0;
    fseeko(fp, 0, SEEK_END);
    off_t size = ftello(fp);
    fseeko(fp, 0, SEEK_SET);

    char* contents = malloc(size+4);
    size_t length = 0;
    do {// загрузить файл целиком
        size_t n =  fread(contents+length, 1, size-length, fp);
        length+=n;
    } while (length<size);
    *_contents = contents;
    *_length = length;

    return 1;
}
int main(int argc, char* argv[]){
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

    GString* str = g_string_sized_new(2048);
    printf(" -- JSON Compress test --\n");
    json_compress(str, sample_mcp_json);
    puts(str->str);
    printf(" -- JSON Format test --\n");
    g_string_truncate(str, 0);
    json_format(str, sample_test_json, 1);
    puts(str->str);
    printf(" -- JSON Format test --\n");
    g_string_truncate(str, 0);
    json_format(str, sample_mcp_json, 1);
    puts(str->str);


    printf(" -- MCP init --\n");
    g_string_truncate(str, 0);
    json_compress(str, sample_mcp_json);
    MCP_t mcp;
    size_t length = 0;
    char* input_schema=NULL;
    char* service_schema = str->str;
    if(0 && _file_get_contents(options.schema, &input_schema, &length)){
        service_schema = input_schema;
    }
    mcp_server_init(&mcp, service_schema);

    printf(" -- MCP propcol test: %s\n", options.input);

    char* log_contents = NULL;
    if(!_file_get_contents(options.input, &log_contents, &length))
    {
        printf(" '%s' -- not found\n", options.input);
        return 1;
    }

    char* chunk = log_contents;
    JsonNode *node = NULL;
    // 
    uint32_t chunk_len=0;
    while(chunk[0]!='\0' && _open_braces(chunk, length, &chunk_len)==0) {
        printf(" -- MCP request  --\n");
        printf("%-.*s\n", chunk_len, chunk);

        printf(" -- MCP response --\n");
        mcp_server_reply(&mcp, chunk, chunk_len);
        chunk+=chunk_len;
    }
    g_string_free(str, TRUE);
    if (input_schema) free(input_schema);
    if (log_contents) free(log_contents);

    return 0;
}
#endif