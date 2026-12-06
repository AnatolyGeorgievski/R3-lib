/*! \defgroup _cli_args Разбор аргументов командной строки
    \brief Разбор аргументов командной строки
    \{

[Строка Usage] — Задается при создании контекста через g_option_context_new("текст")
[Summary]       — Текст-описание до списка опций (g_option_context_set_summary)

Help Options:   — Системный блок GLib (-h, -?, --help, --help-all, --halp={group})
  ...
Application Options: — Основные опции приложения
  ...
[Description]   — Текст после списка опций, например контакты (g_option_context_set_description)


 */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <libgen.h>// определение dirname и basename
#include "r3_args.h"
#include "r3_runtime.h"
struct _GOptionGroup {
    struct _GOptionGroup* next;
    const char* name;               // создает запись `--help-{name}\t {description}`
    const char* description;        // 
    const char* help_description;
    const GOptionEntry *entries;
    void* user_data;
    GOptionParseFunc pre_parse_func;
    GOptionParseFunc post_parse_func;
    GDestroyNotify destroy;
};
struct _GOptionContext {
    const char* title;
    const char* summary;
    const char* description;
    const GOptionEntry* entries;
    struct _GOptionGroup* groups;
    bool help_enabled;
};
/*! \brief создать контекст разбора аргументов */
GOptionContext* g_option_context_new (char* title)
{
    GOptionContext* context = malloc(sizeof(struct _GOptionContext));
    context->title = title;
    context->summary = NULL;
    context->description = NULL;
    context->entries=NULL;
    context->groups=NULL;
    context->help_enabled = true;
    return context;
}
/*! \brief освободить ресурсы связанные с контекстом разбора */
void g_option_context_free (GOptionContext* context)
{
    free(context);
}
/*! \brief сформировать основной набор опций */
void    g_option_context_add_main_entries (GOptionContext *context, GOptionEntry *entries, const char *translation_domain)
{
    context->entries = entries;
}
void    g_option_context_set_summary (GOptionContext *context, const char *summary)
{
    context->summary = summary;
}
void    g_option_context_set_description(GOptionContext *context, const char* description)
{
    context->description = description;
}
void    g_option_context_set_ignore_unknown_options (GOptionContext* context, bool ignore_unknown) {

}
static GOptionGroup* _help_group(GOptionGroup* group, const char* name){
    while (group) {
        if (strcmp(group->name, name)==0) break;
        group = group->next;
    }
    return group;
}
/*! \brief выполнить разбор аргументов командной строки
    Если разбор аргументов прошел успешно, разобранные аргументы удаляются из списка.
    \return 1 - success

    GOption commandline parser:
    * Options can be single letters, prefixed by a single dash.
    * Multiple short options can be grouped behind a single dash.
    * Long options are prefixed by two consecutive dashes.
    * Options can have an extra argument, which can be a number, a string or a filename. For long options, 
      the extra argument can be appended with an equals sign after the option name, which is useful if the extra argument starts with a dash, 
      which would otherwise cause it to be interpreted as another option.
    * Non-option arguments are returned to the application as rest arguments.
    * An argument consisting solely of two dashes `--` turns off further parsing, any remaining arguments (even those starting with a dash) 
      are returned to the application as rest arguments.

    Паттерны в `arg_description` позволяют формировать шаблоны для валидации параметров
    N       - целое число
    [a, b]  - где a,b - числа, `minimum: a, maximum: b`
    BIGNUM  - byte-string формате "0x" big-endian
    N       - числовое значение
    HASH    - 
    UUID    - 128bit unique ID 
    HEX     - byte-string hex encoded
    BASE64  - base64 encoding, format: "byte"
    PATH    -
    URI     -
    URL     -
    FILE    - local file-name, format: "path"/"uri-reference"
    /^.../  - regular expression `type:"string", regex: "^..."`
    a|b     - `enum: [a, b]`
    a,b     - `examples: ["a","b"]`
    *.{c,h} - file name template
    *.conf  - file name template
    {name}/{name}.ext - описание шаблонов имен

 */
int     g_option_context_parse (GOptionContext *context, int *argc, char***argv, void* error)
{
    char **args = *argv;
    int i;
    int count = 1;
    for (i=1; i<*argc; i++)
    {
        char* arg = args[i];
        if (arg[0] == '-'){
            if (arg[1] == '-' && arg[2] == '\0') 
            {// turn off option parsing
                i++;
                break;
            }
            const GOptionEntry* entry = context->entries;
            while (entry->long_name != NULL)
            {
                int len = _strlen(entry->long_name);
                int short_name =  arg[1] == entry->short_name && arg[2] == '\0';

                if (short_name || (arg[1] == '-' && strncmp(entry->long_name, arg+2, len)==0
                    && (arg[2+len]=='\0' || arg[2+len]=='=')))
                {
                    switch(entry->arg){
                    case G_OPTION_ARG_NONE:
                        if (entry->arg_data) 
                            *(int*)entry->arg_data = !(entry->flags & G_OPTION_FLAG_REVERSE);
                        break;
                    case G_OPTION_ARG_INT:
                        if (arg[2+len]=='=') arg+=3+len;
                        else arg = args[++i];
                        if (entry->arg_data!=NULL && i<*argc) {
                            if (arg[0]=='0' && arg[1]=='x') 
                                *(uint64_t*)entry->arg_data = strtoull(arg, NULL, 16);
                            else
                                *(int*)entry->arg_data = strtoll(arg, NULL, 10);
                        }
                        break;
                    case G_OPTION_ARG_INT64:
                        if (arg[2+len]=='=') arg+=3+len;
                        else arg = args[++i];
                        if (entry->arg_data!=NULL && i<*argc) {
                            if (arg[0]=='0' && arg[1]=='x') 
                                *(uint64_t*)entry->arg_data = strtoull(arg, NULL, 16);
                            else
                                *( int64_t*)entry->arg_data = strtoll(arg, NULL, 10);
                        }
                        break;
                    case G_OPTION_ARG_DOUBLE:
                        if (arg[2+len]=='=') arg+=3+len;
                        else arg = args[++i];
                        if (entry->arg_data!=NULL && i<*argc)
                            *(double*)entry->arg_data = strtod(arg, NULL);
                        break;
                    case G_OPTION_ARG_STRING:
                    case G_OPTION_ARG_FILENAME:
                        if (arg[2+len]=='=') arg+=3+len;
                        else arg = args[++i];
                        if (entry->arg_data!=NULL && i<*argc)
                            *(char* *)entry->arg_data = arg;
                        break;
                    case G_OPTION_ARG_CALLBACK:
                        
                        break;
                    default:
                        break;
                    }
                    break;
                }
                entry++;
            }
            if (entry->long_name == NULL){ // разбор опций help и version
                if ((arg[1] == '-' && strncmp("help", &arg[2], 4)==0) || arg[1]=='h' || arg[1]=='?'){
                    GOptionGroup* group = arg[6]=='-'?_help_group(context->groups, arg+7): NULL;
                    if (group) {
                        printf( "\nGroup '%s' Options:\n%s\n", group->name, group->description);
                    } else
                    {
                        char buf[1024];
                        printf("Usage:\n $ %s [OPTION...] %s\n", basename((*argv)[0])/*g_get_prgname()*/, context->title);
                        if (context->summary) 
                            puts(context->summary);
                        if (context->help_enabled) 
                            printf( "\nHelp Options:\n"
                                " --help\t\tShow help options\n");
                        if (context->groups) {
                            printf( 
                                " --help-tools\tShow MCP tools/list\n");
                                // " --help-resources\tShow MCP resources/list\n"
                            GOptionGroup* group = context->groups;
                            while (group) {
                                int tab = 24;
                                int offs = 0;
                                offs+= sprintf(buf+offs," --help-%s", group->name);
                                if(offs>tab){
                                    offs+= sprintf(buf+offs, "  \\\n%*s", tab, "");
                                    tab = offs;
                                }
                                offs+= sprintf(buf+offs,"%*s%s\n", tab-offs, " ", group->description);
                                group = group->next;
                            }
                        }
                        printf( "\nApplication Options:\n");
                        const GOptionEntry* entry = context->entries;
                        for (;entry->long_name != NULL; entry++)
                        {
                            if (entry->flags & G_OPTION_FLAG_HIDDEN)
                                continue;
                            int offs=0;
                            if (entry->short_name) 
                                offs+= sprintf(buf+offs, " -%c,", entry->short_name);
                            else  
                                offs+= sprintf(buf+offs, "    ");
                            if (entry->long_name) 
                                offs+= sprintf(buf+offs, " --%s", entry->long_name);
                            if (entry->arg_description) {
                                offs+= sprintf(buf+offs, "=%s", entry->arg_description);
                            }
                            if (entry->description) {
                                int tab = 24;
                                if(offs>tab){
                                    offs+= sprintf(buf+offs, "  \\\n%*s", tab-1, "");
                                    tab = offs;
                                }
                                offs+= sprintf(buf+offs, "%*s%s", tab-offs, " ", entry->description);
                            }
                            puts(buf);
                        }
                        if (context->description) 
                            puts(context->description);

                        exit (0);
                    }
                } 
                else {
                    args[count++] = arg;
                    // printf("undefined option '%s'\n",args[i]);
                }
            }
        } else { // неразобранные аргументы
            args[count++] = arg;
        }
    }
    for (; i<*argc; i++) {// если разбор был прерван, передать остальные опции
        args[count++] = args[i];
    }

    *argc = count;
    return 1;
}
void    g_option_context_add_group(GOptionContext *context, GOptionGroup *group)
{
    GOptionGroup** prev = &context->groups;
    while (*prev)  prev = &group->next;
    *prev = group;
}
GOptionGroup * g_option_group_new(const char *name, const char *description, const char *help_description,
						     void* user_data, GDestroyNotify destroy)
{
    GOptionGroup * group = malloc(sizeof(struct _GOptionGroup));
    __builtin_bzero(group, sizeof(GOptionGroup));
    group->name = name, group->description = description, group->help_description = help_description;
    group->user_data = user_data;
    group->destroy = destroy;
    return group;
}
void    g_option_group_free(GOptionGroup* group) {
    free(group);
}
void    g_option_group_set_parse_hooks (GOptionGroup* group, GOptionParseFunc pre_parse_func, GOptionParseFunc post_parse_func)
{
    group->pre_parse_func = pre_parse_func;
    group->post_parse_func = post_parse_func;
}
void    g_option_group_add_entries(GOptionGroup *group, const GOptionEntry *entries){
    group->entries = entries;
}
const GOptionEntry *g_option_get_entry(const GOptionEntry *entries, const char* name){
    while(entries->long_name){
        if (entries->long_name==name)
            return (GOptionEntry*)entries;
        entries++;
    }
    return NULL;
}
void		g_option_context_set_help_enabled(GOptionContext *context, bool	help_enabled){
    context->help_enabled = help_enabled;
}
#ifdef TEST_R3_ARGS

#ifndef FALSE
#define FALSE 0
#endif

struct {
    char* input_file;
    char* output_file;
    int port;
    char* host;
    int verbose;
} cli = {
.output_file=NULL,
.input_file=NULL,
.host = "localhost",
.port = 389,
.verbose = FALSE,
};

static GOptionEntry entries[] =
{
  { "input",    'i', 0, G_OPTION_ARG_FILENAME,  &cli.input_file,    "input file name", "*.h" },
  { "output",   'o', 0, G_OPTION_ARG_FILENAME,  &cli.output_file,   "output file name", "mib_*.c" },
  { "port",     'p', 0, G_OPTION_ARG_INT,       &cli.port,          "port", "389" },
  { "host",     'h', 0, G_OPTION_ARG_STRING,    &cli.host,          "host name", "localhost" },

  { "verbose", 'v', 0,  G_OPTION_ARG_NONE, &cli.verbose, "Be verbose", NULL },
  { NULL }
};

int main(int argc, char *argv[])
{

//  GError *error = NULL;
    GOptionContext *context = g_option_context_new ("- command line interface");
    g_option_context_add_main_entries (context, entries, NULL/*GETTEXT_PACKAGE*/);
    if (!g_option_context_parse (context, &argc, &argv, NULL/*&error*/))
    {
      //printf ("option parsing failed: %s\n", error->message);
      exit (1);
    }
    printf("host:\t%s\n", cli.host);
    printf("port:\t%d\n", cli.port);
    return 0;
}
#endif
