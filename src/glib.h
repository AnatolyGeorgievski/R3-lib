#ifndef _GLIB_H
#define _GLIB_H

#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/types.h>
#include "r3_args.h"// GOptions

// Макрос для автоматического сообщения компилятору размеров и правил очистки
#define G_ATTR_MALLOC(dealloc)  __attribute__((malloc, malloc(dealloc), alloc_size(1), returns_nonnull))
#define G_ATTR_CALLOC(dealloc)  __attribute__((malloc, malloc(dealloc), alloc_size(1, 2), returns_nonnull))
#define G_ATTR_REALLOC(dealloc) __attribute__((malloc, malloc(dealloc), alloc_size(2), returns_nonnull))

#define GINT_TO_POINTER(i)  ((void*) (intptr_t)(i))
#define GPOINTER_TO_INT(p)  ((intptr_t)(p))

#ifndef	FALSE
#define	FALSE	(0)
#endif

#ifndef	TRUE
#define	TRUE	(!FALSE)
#endif
// \see gstrfuncs.h
/* Functions like the ones in <ctype.h> that are not affected by locale. */
/**
 * Контракт Ring-3 мы исключаем избыточные проверки "на дурака" в теле функции, переносим эти проверки на уровень компилятора
 * 1. __attribute__((format(printf, idx, first))) — заставляет компилятор на этапе сборки сверять типы аргументов 
 * с маской строки форматирования. Спасает от порчи стека.
 * 2. __attribute__((nonnull(...))) — гарантирует, что ИИ не передаст NULL в функции обработки строк.
 * 3. __attribute__((pure)) — указывает, что функция зависит только от аргументов и глобальной памяти (Read-Only) и 
 * не производит побочных эффектов. Позволяет компилятору выполнять CSE (Common Subexpression Elimination).
 * 4. __attribute__((leaf)) — сообщает, что функция не вызывает функции из других модулей и не возвращается в текущий модуль по коллбэкам. 
 * Позволяет компилятору удерживать переменные в регистрах CPU без сброса в память.
 */
/* 
 * Синхронизируем перечисление GLib GAsciiType, под  glibc держим отдельную таблицу совместимую с musl.
 * Большая таблица glib полностью уничтожается.
 */
typedef enum {
  G_ASCII_ALNUM  = 1 << 0,
  G_ASCII_ALPHA  = 1 << 1,
  G_ASCII_CNTRL  = 1 << 2,
  G_ASCII_DIGIT  = 1 << 3,
  G_ASCII_GRAPH  = 1 << 4,
  G_ASCII_LOWER  = 1 << 5,
  G_ASCII_PRINT  = 1 << 6,
  G_ASCII_PUNCT  = 1 << 7,
  G_ASCII_SPACE  = 1 << 8,
  G_ASCII_UPPER  = 1 << 9,
  G_ASCII_XDIGIT = 1 << 10
} GAsciiType;
// таблица определена в G
extern const uint16_t * const g_ascii_table;

#define g_ascii_isalnum(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_ALNUM) != 0)

#define g_ascii_isalpha(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_ALPHA) != 0)

#define g_ascii_iscntrl(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_CNTRL) != 0)

#define g_ascii_isdigit(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_DIGIT) != 0)

#define g_ascii_isgraph(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_GRAPH) != 0)

#define g_ascii_islower(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_LOWER) != 0)

#define g_ascii_isprint(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_PRINT) != 0)

#define g_ascii_ispunct(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_PUNCT) != 0)

#define g_ascii_isspace(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_SPACE) != 0)

#define g_ascii_isupper(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_UPPER) != 0)

#define g_ascii_isxdigit(c) \
  ((g_ascii_table[(uint8_t) (c)] & G_ASCII_XDIGIT)!= 0)

static inline double g_ascii_strtod (const char* s, char** tail) {
    return strtod(s, tail);
}
static inline int64_t g_ascii_strtoll (const char* s, char** tail, unsigned base){
    return strtoll(s, tail, base);
}
static inline uint64_t g_ascii_strtoull (const char* s, char** tail, unsigned base){
    return strtoull(s, tail, base);
}
static inline int g_ascii_tolower(int c)
{
	if (c >= 'A' && c <= 'Z')
		return c + ('a' - 'A');
	return c;
}
static inline int g_ascii_xdigit_value (char c)
{
  if (g_ascii_isxdigit (c)) {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      return c - 'A' + 10;
  }
  return -1;
}

char*   g_strescape    (const char* source, const char* exceptions);
char*   g_strcompress  (const char* s);
char*   g_strchomp(char *string);
char*   g_strchug (char *string);
char*   g_strconcat (const char *string1, ...);
char*   g_strjoin (const char *separator, ...);
char*   g_strjoinv(const char *separator, char **str_array);
char**	g_strsplit     (const char* s, const char  *delimiter,	int max_tokens);
char**  g_strsplit_set (const char *string, const char *delimiters, int max_tokens);
char**  g_strdupv (char** str_array);
unsigned g_strv_length(char** str_array);
bool    g_strv_contains(const char* const* strv, const char* str);
bool    g_str_has_prefix(const char* str, const char* prefix);
bool    g_str_has_suffix(const char* str, const char* suffix);
bool    g_str_is_ascii(const char* str);
bool    g_str_equal(const void* v1, const void* v2);
unsigned g_str_hash(const void* v);
unsigned g_direct_hash(const void* v); // преобразование через uintptr_t

#define G_ASCII_DTOSTR_BUF_SIZE (29 + 10)
#define	G_STR_DELIMITERS "_-|> <."
typedef char** GStrv;
// \see net_template.c 
char*   g_uri_parse_scheme (const char *uri);
char*   g_uri_escape_string(const char *unescaped, const char *reserved_chars_allowed, bool allow_utf8);

typedef enum _g_log_level {
  /* log flags */
  G_LOG_FLAG_RECURSION          = 1 << 0,
  G_LOG_FLAG_FATAL              = 1 << 1,

  /* GLib log levels */
  G_LOG_LEVEL_ERROR             = 1 << 2,       /* always fatal */
  G_LOG_LEVEL_CRITICAL          = 1 << 3,
  G_LOG_LEVEL_WARNING           = 1 << 4,
  G_LOG_LEVEL_MESSAGE           = 1 << 5,
  G_LOG_LEVEL_INFO              = 1 << 6,
  G_LOG_LEVEL_DEBUG             = 1 << 7,

  G_LOG_LEVEL_MASK              = ~3u
} GLogLevelFlags;
typedef       void* gpointer;// убрать
typedef const void* gconstpointer;// убрать
typedef uint32_t        GQuark;
typedef struct _GNode   GNode;
typedef struct _GData   GData;
typedef struct _GTree   GTree;
typedef struct _GList   GList;
typedef struct _GSList  GSList;
#define __G_SLIST_H__
typedef struct _GSlice  GSlice;
typedef struct _GError  GError;
typedef struct _GString GString;
typedef struct _GTreeNode GTreeNode;
typedef struct _GHashTable  GHashTable;

typedef int  (*GCompareFunc)(const void* a, const void* b);
typedef int  (*GCompareDataFunc)(const void* a, const void* b, void* user_data);
typedef void (*GDestroyNotify)(void* data);
typedef void (*GFunc)(void* data, void* user_data);
typedef uint32_t (*GHashFunc)(const void* key);
GError* g_error_new (GQuark domain, int32_t code, const char *format, ...);
GError* g_error_new_literal(GQuark domain, int32_t code, const char *message);
GError* g_error_new_valist (GQuark domain, int32_t code, const char *format, va_list args);
void    g_error_free(GError *error);

struct _GError {
  GQuark      domain;
  int32_t     code;
  char       *message;
};
struct _GSList {
	void * data;
	struct _GSList *next;
};
struct _GNode {
  void*    data;
  GNode	  *next;
  GNode	  *prev;
  GNode	  *parent;
  GNode	  *children;
};
GQuark g_quark_try_string_len(const char* string, size_t len);
GQuark g_quark_try_string    (const char* string);
GQuark g_quark_from_string   (const char* string);
GQuark g_quark_from_static_string (const char *string);
const char* g_quark_to_string(GQuark quark);
const char* g_intern_try_string   (const char *string, size_t len);
const char* g_intern_string       (const char *string);
const char* g_intern_static_string(const char *string);

__attribute__((malloc, alloc_size(1), warn_unused_result))
void* g_slice_alloc (size_t size);
__attribute__((malloc, alloc_size(1), warn_unused_result))
static inline void* g_slice_alloc0(size_t size){
	void* data = g_slice_alloc(size);
	__builtin_bzero(data, size);
	return data;
}

void  g_slice_free1 (size_t size, void* data);
#define g_slice_new(type)  ((type*)g_slice_alloc(sizeof(type)))
#define g_slice_new0(type) ((type*)g_slice_alloc0(sizeof(type)))
#define g_slice_free(type, mem)    g_slice_free1(sizeof (type), (mem))

GSList*  g_slist_copy    (GSList* list);
GSList*  g_slist_append  (GSList* list, void* data);
void     g_slist_free    (GSList* list);
unsigned g_slist_length  (GSList* list);
GSList*  g_slist_nth     (GSList* list, unsigned n);
void*    g_slist_nth_data(GSList* list, unsigned n);
GSList*  g_slist_prepend (GSList* list, void* data);
GSList*  g_slist_prepend_atomic   (GSList** head, void* data);
void*    g_slist_pop_atomic(GSList** head);
GSList*  g_slist_reverse (GSList* list);
GSList*  g_slist_remove  (GSList* list, const void* data);
static inline 
void     g_slist_free_1  (GSList* list) { g_slice_free1(sizeof(GSList), list); }
GSList*  g_slist_insert       (GSList * list, void* data, int position);
GSList*  g_slist_insert_before(GSList * list, GSList* sibling, void* data);
GSList*  g_slist_insert_after (GSList * list, GSList* sibling, void* data);
GSList*  g_slist_insert_sorted(GSList * list, void* data, GCompareFunc func);
typedef void* (* GCopyFunc) (const void* src, void* user_data);
/* --- Официальные GLib-совместимые интерфейсы внешнего связывания (Antistatic) --- */
GSList* g_slist_copy_deep(GSList* list, GCopyFunc func, void* user_data);
void    g_slist_free_full(GSList *list, GDestroyNotify free_func);
GSList* g_slist_delete_link(GSList* list, GSList* link_);
GSList* g_slist_remove_link(GSList* list, GSList* link_);
GSList* g_slist_delete_link(GSList* list, GSList* link_);
/* --- Уникальное Lock-Free расширение ядра Ring-3 монолита --- */
GSList* g_slist_remove_link_atomic(GSList** head_ptr, GSList* link_);

struct _GString {
  char  *str;
  size_t len;
  size_t allocated_len;
};
GString* g_string_new(const char* init);
char*    g_string_free(GString* str, int free_segment);
//GString  g_string_sized_init(const* buff, size_t size) { return (GString){.str = buff, .allocated_len=size}; }
GString* g_string_sized_new(size_t size);
GString* g_string_truncate(GString* str, size_t size);
void     g_string_printf  (GString* str, const char* format, ...);
void     g_string_vprintf (GString* str, const char* format, va_list args);
GString* g_string_append  (GString* str, const char* s);
GString* g_string_append_c(GString* str, char ch);
GString* g_string_append_len(GString* str, const char* s, ssize_t size);
void     g_string_append_printf (GString* str, const char* format, ...);
void     g_string_append_vprintf(GString* str, const char* format, va_list args);
GString* g_string_overwrite     (GString* str, size_t pos, const char* buf);
GString* g_string_overwrite_len (GString* str, size_t pos, const char* buf, ssize_t len);
unsigned g_string_hash(const GString* str);

GNode*	 g_node_new		        (void*  data);
void	   g_node_destroy       (GNode *root);
void	   g_node_unlink	      (GNode *node);
GNode*   g_node_copy          (GNode *node);
GNode*	 g_node_insert		    (GNode *parent, int position, GNode *node);
GNode*	 g_node_insert_before	(GNode *parent, GNode		  *sibling, GNode		  *node);
/* sibling == NULL — последний ребёнок. node — корень. */
#define g_node_append(parent, node)	g_node_insert_before((parent), NULL, (node))
GNode*   g_node_insert_after  (GNode *parent, GNode     *sibling, GNode     *node); 
GNode*	 g_node_prepend		    (GNode *parent, GNode		  *node);
GNode*	 g_node_get_root	    (GNode *node);
bool     g_node_is_ancestor	  (GNode *node, GNode	*descendant);
uint32_t g_node_depth		      (GNode *node);
void	   g_node_reverse_children (GNode	*node);
uint32_t g_node_n_children	  (GNode *node);
GNode*	 g_node_nth_child	    (GNode *node, unsigned n);
GNode*	 g_node_last_child	  (GNode *node);
uint32_t g_node_child_position(GNode *node, GNode *child);
int	     g_node_child_index	  (GNode *node, void* data);

GTree*   g_tree_new_full        (GCompareDataFunc  key_compare_func,
                                 void*             key_compare_data,
                                 GDestroyNotify    key_destroy_func,
                                 GDestroyNotify    val_destroy_func);
GTree*   g_tree_new (GCompareFunc      key_compare_func);
void*    g_tree_lookup (GTree *tree, const void* key);
int      g_tree_remove (GTree *tree, const void* key);
void     g_tree_insert (GTree *tree, void* key, void* value);
void     g_tree_replace(GTree *tree, void* key, void* value);
GTreeNode*  g_tree_lookup_node(GTree *tree, const void* key);
GTreeNode*  g_tree_node_next (GTreeNode* node);
GTreeNode*  g_tree_node_previous(GTreeNode* node);
void*       g_tree_node_key  (GTreeNode* node);
void*       g_tree_node_value(GTreeNode* node);
typedef bool (*GTraverseFunc)(void* key, void* value, void* user_data);
void     g_tree_foreach(GTree *tree, GTraverseFunc traverse_func, void* user_data);
int      g_tree_nnodes (GTree *tree);


typedef enum {
  G_FILE_TEST_IS_REGULAR    = 1 << 0,
  G_FILE_TEST_IS_SYMLINK    = 1 << 1,
  G_FILE_TEST_IS_DIR        = 1 << 2,
  G_FILE_TEST_IS_EXECUTABLE = 1 << 3,
  G_FILE_TEST_EXISTS        = 1 << 4
} GFileTest;

int   g_file_test (const char *filename, GFileTest test);
char* g_file_find(char *out_buf, size_t buf_size, const char *filename, ...);
int   g_file_get_contents (const char *filename, char **contents, size_t *length, GError **error);
int   g_file_set_contents (const char *filename, const char *contents, ssize_t length, GError **error);
char* g_build_filename (const char *first, ...);
char* g_strdup_printf  (const char *format, ...);
char* g_strdup_vprintf (const char *format,  va_list args);
char* g_strdup(const char* str);
char* g_strndup(const char* str, size_t n);
/* Logging and Progress messages */
typedef int  (*GHRFunc)(void*  key, void*  value, void* user_data);
typedef void (*GLogFunc)(const char *log_domain, GLogLevelFlags log_level, const char *message, void* user_data);
void      g_log (const char *log_domain, GLogLevelFlags log_level, const char *format, ...);
void      g_logv(const char *log_domain, GLogLevelFlags log_level, const char *format, va_list args);
unsigned  g_log_set_handler(const char *log_domain, GLogLevelFlags log_levels, GLogFunc log_func, void* user_data);
unsigned  g_log_set_handler_full  (const char *log_domain, GLogLevelFlags log_levels, GLogFunc log_func,
                                         void *user_data,  GDestroyNotify destroy);
void      g_log_remove_handler    (const char *log_domain, unsigned handler_id);
void      g_log_default_handler   (const char *log_domain, GLogLevelFlags log_level, const char *message,
                                         void *unused_data);
GLogFunc  g_log_set_default_handler (GLogFunc log_func, void* user_data);
void      g_progress(const char *log_domain, float fraction, float _max, const char* message);
// void    (* GPrintFunc) (const char* string);
void      g_print(const char* format, ...);

/* Thread Pools */
typedef struct _GThreadPool GThreadPool;
GThreadPool* g_thread_pool_new ( GFunc func, void* user_data, int   max_threads,
  bool  exclusive, GError** error);
void g_thread_pool_free (GThreadPool* pool, bool immediate, bool wait_);
bool g_thread_pool_push (GThreadPool* pool, void* data,  GError** error);
void g_thread_pool_set_max_idle_time(unsigned int interval);
bool g_thread_pool_set_max_threads (GThreadPool* pool, int max_threads, GError** error);
unsigned int g_thread_pool_unprocessed (GThreadPool* pool);

/* PCRE Regex */
#define G_REGEX_DEFAULT 0
#define G_REGEX_MATCH_DEFAULT 0
typedef unsigned GRegexMatchFlags;
typedef unsigned GRegexCompileFlags;
typedef struct _GRegex GRegex;
typedef struct _GMatchInfo GMatchInfo;
char*   g_regex_escape_string(const char* string, int length);
bool    g_regex_match_simple (const char* pattern, const char* string, GRegexCompileFlags compile_options, GRegexMatchFlags match_options);
char**  g_regex_split_simple (const char* pattern, const char* string, GRegexCompileFlags compile_options, GRegexMatchFlags match_options);
GRegex* g_regex_new  (const char* pattern, GRegexCompileFlags compile_options, GRegexMatchFlags match_options,GError** error);
bool    g_regex_match(const GRegex* regex, const char* string, GRegexMatchFlags match_options, GMatchInfo** match_info);
void    g_regex_unref(GRegex* regex);

/* BASE64 */
char*    g_base64_encode (const uint8_t* data,  size_t len);
uint8_t* g_base64_decode (const char* text,  size_t* out_len);
uint8_t* g_base64_decode_inplace (char* text, size_t* out_len);
/* UTF-8 */
typedef uint32_t gunichar;
char*    g_utf8_next_char(const char* p);
char*    g_utf8_prev_char(const char* p);
uint32_t g_utf8_get_char (const char* p);
/* outbuf == NULL — только длина. Буфер не короче 6 байт, '\0' не пишет. */
int      g_unichar_to_utf8(gunichar c, char *outbuf);
long     g_utf8_strlen   (const char* p, ssize_t max);

bool     g_utf8_validate    (const char* str, ssize_t max_len, const char** end);
bool     g_utf8_validate_len(const char* str,  size_t max_len, const char** end);
char*    g_utf8_find_next_char(const char* p, const char* end);
char*    g_utf8_find_prev_char(const char* str, const char* p);

#define G_MALLOC
#define G_MADV_SEQUENTIAL 1
void* g_malloc0(size_t size);
#if defined(G_MALLOC)
/* Сначала объявляем функцию деаллокации, чтобы компилятор 
   мог подставить её имя в атрибуты макросов ниже */
void  g_free(void*);
void* g_malloc_adv(size_t size, int advise) G_ATTR_MALLOC(g_free);
void* g_malloc (size_t size) G_ATTR_MALLOC(g_free);
void* g_realloc(void*, size_t) G_ATTR_REALLOC(g_free);
void* g_calloc(size_t nelem, size_t elsize) G_ATTR_CALLOC(g_free);
#else
static inline void *g_malloc_adv(size_t size, int advise){
    return malloc(size);
}
static inline void *g_malloc(size_t size){
    return malloc(size);
}
static inline void* g_realloc(void* ptr, size_t size){
    return realloc(ptr, size);
}
static inline void* g_calloc(size_t nelem, size_t elsize){
    return malloc(nelem*elsize);
}
static inline void g_free(void *ptr){
    free(ptr);
}
#endif
static inline void g_strfreev(char** v){ g_free((void*)v); }
#define g_new(type,n)  ((type*)g_malloc (sizeof(type)*(n)))
#define g_new0(type,n) ((type*)g_malloc0(sizeof(type)*(n)))

#if defined(__linux__) && __SIZEOF_POINTER__ == 4 && !defined(__MUSL__) && !defined(__musl__)
    typedef struct stat64 GStatBuf;
#else
    typedef struct stat GStatBuf;
#endif
typedef struct _GMappedFile GMappedFile;
GMappedFile *g_mapped_file_new(const char *filename, bool writable, GError **error) ;
GMappedFile *g_mapped_file_ref(GMappedFile *file);
void         g_mapped_file_unref(GMappedFile *file);
char        *g_mapped_file_get_contents(GMappedFile *file);
size_t       g_mapped_file_get_length(GMappedFile *file);
int          g_mapped_file_make_cstring(GMappedFile *file);
GMappedFile *g_mapped_file_new_from_fd(int fd, bool writable, GError **error);

/*! дикие инсайды */
static inline GString *_string_append_len(GString *s, const char *src, size_t len) {
	size_t room = (s->allocated_len > s->len) ? (s->allocated_len - s->len) : 0;
	size_t n = (len > room) ? room : len;
	if (n > 0 && src)
		__builtin_memcpy(s->str + s->len, src, n);
	s->len += len; /* virtual length (may exceed buffer) */
	return s;
}
static inline GString *_string_append(GString *s, const char *src) {
	return _string_append_len(s, src, __builtin_strlen(src));
}
static inline GString *_string_append_c(GString *s, int ch) {
	if (s->allocated_len > s->len)
		s->str[s->len] = (char)ch;
	s->len++;
	return s;
}
#endif