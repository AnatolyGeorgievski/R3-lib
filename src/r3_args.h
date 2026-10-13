/*! Разбор списка аргументов, совместим с glib

 */
#if !defined(R3_ARGS_H_INCLUDED) && !defined(__G_LIB_H__)
#define R3_ARGS_H_INCLUDED
#include <stdbool.h>
typedef enum
{
  G_OPTION_ARG_NONE,
  G_OPTION_ARG_STRING,
  G_OPTION_ARG_INT,
  G_OPTION_ARG_CALLBACK,
  G_OPTION_ARG_FILENAME,
  G_OPTION_ARG_STRING_ARRAY,
  G_OPTION_ARG_FILENAME_ARRAY,
  G_OPTION_ARG_DOUBLE,
  G_OPTION_ARG_INT64,
  G_OPTION_ARG_OBJECT, // JsonNode?
} GOptionArg;
typedef enum
{
  G_OPTION_ERROR_UNKNOWN_OPTION,
  G_OPTION_ERROR_BAD_VALUE,
  G_OPTION_ERROR_FAILED
} GOptionError;

/* 
G_OPTION_FLAG_HIDDEN 
The option doesn't appear in --help output.

G_OPTION_FLAG_IN_MAIN
The option appears in the main section of the --help output, even if it is defined in a group.
 
G_OPTION_FLAG_REVERSE
For options of the G_OPTION_ARG_NONE kind, this flag indicates that the sense of the option is reversed.

G_OPTION_FLAG_NO_ARG
For options of the G_OPTION_ARG_CALLBACK kind, this flag indicates that the callback does not take any argument (like a G_OPTION_ARG_NONE option). Since 2.8
 
G_OPTION_FLAG_FILENAME
For options of the G_OPTION_ARG_CALLBACK kind, this flag indicates that the argument should be passed to the callback in the GLib filename encoding rather than UTF-8. Since 2.8
 
G_OPTION_FLAG_OPTIONAL_ARG
For options of the G_OPTION_ARG_CALLBACK kind, this flag indicates that the argument supply is optional. If no argument is given then data of GOptionParseFunc will be set to NULL. Since 2.8
 
G_OPTION_FLAG_NOALIAS
This flag turns off the automatic conflict resolution which prefixes long option names with groupname- if there is a conflict. This option should only be used in situations where aliasing is necessary to model some legacy commandline interface. It is not safe to use this option, unless all option groups are under your direct control. Since 2.8.
*/
typedef enum
{
  G_OPTION_FLAG_NONE        = 0,
  G_OPTION_FLAG_HIDDEN		= 1 << 0,
  G_OPTION_FLAG_IN_MAIN		= 1 << 1,
  G_OPTION_FLAG_REVERSE		= 1 << 2,
  G_OPTION_FLAG_NO_ARG		= 1 << 3,
  G_OPTION_FLAG_FILENAME    = 1 << 4,
  G_OPTION_FLAG_OPTIONAL_ARG    = 1 << 5,
  G_OPTION_FLAG_NOALIAS	        = 1 << 6
} GOptionFlags;
#define G_OPTION_REMAINING ""

typedef struct _GError GError;
typedef struct _GOptionEntry GOptionEntry;
typedef struct _GOptionGroup GOptionGroup;
typedef struct _GOptionContext GOptionContext;
typedef void  (*GDestroyNotify) (void* data);
typedef int   (*GOptionArgFunc) (const char *option_name, const char  *value, void* data, GError **error);
typedef bool  (*GOptionParseFunc) (GOptionContext* context, GOptionGroup* group, void* data, GError** error);
struct _GOptionEntry {
  const char *long_name;
  char        short_name;
  int         flags;

  GOptionArg  arg;
  void*       arg_data;

  const char *description;
  const char *arg_description;
};

GOptionContext*
        g_option_context_new (char* title);
void    g_option_context_add_main_entries(GOptionContext *context, GOptionEntry *entries, const char *translation_domain);
void    g_option_context_set_summary     (GOptionContext *context, const char *summary);
void    g_option_context_set_ignore_unknown_options (GOptionContext* context, bool ignore_unknown);
void    g_option_context_set_description (GOptionContext *context, const char* description);
void		g_option_context_set_help_enabled(GOptionContext *context, bool	help_enabled);
int     g_option_context_parse (GOptionContext *context, int *argc, char***argv, void* error);
void    g_option_context_free  (GOptionContext *context);
void    g_option_context_set_main_group(GOptionContext *context, GOptionGroup *group);
void    g_option_context_add_group(GOptionContext *context, GOptionGroup *group);
void    g_option_group_add_entries(GOptionGroup *group, const GOptionEntry *entries);
void    g_option_group_set_parse_hooks (GOptionGroup* group, GOptionParseFunc pre_parse_func, GOptionParseFunc post_parse_func);
void    g_option_group_free       (GOptionGroup *group);
// мы добавляем инструменты MCP tools через описание групп .name = tool
// g_options_get_entries
GOptionGroup *g_option_group_new(const char *name, const char *description, const char *help_description,
						     void* user_data, GDestroyNotify destroy);
GOptionGroup *g_option_context_get_main_group (GOptionContext *context);
#endif // R3_ARGS_H_INCLUDED

