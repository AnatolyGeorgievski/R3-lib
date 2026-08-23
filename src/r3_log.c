/*! \brief система сбора сообщений */
#include <glib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <string.h>
typedef struct _GLogDomain	GLogDomain;
typedef struct _GLogHandler	GLogHandler;
struct _GLogDomain
{
  char		    *log_domain;
  GLogLevelFlags fatal_mask;
  GLogHandler	*handlers;
  GLogDomain	*next;
};
struct _GLogHandler
{
  unsigned		 id;
  GLogLevelFlags log_level;
  GLogFunc	     log_func;
  void*          data;
  GDestroyNotify destroy;
  GLogHandler	*next;
};
static GLogDomain *log_domains=NULL;
static volatile int handler_uniqie_id=0;

unsigned  g_log_set_handler(const char *log_domain, GLogLevelFlags log_levels, GLogFunc log_func, void* user_data)
{
    GLogDomain * domain = log_domains;
    GLogDomain * prev = NULL;
    while (domain){
        if (strcmp(log_domain, domain->log_domain)==0) 
            break;
        prev = domain;
        domain = domain->next;
    }
    if (domain==NULL){
        domain = g_slice_new0(GLogDomain);
        domain->log_domain = g_strdup(log_domain);
    }
    GLogHandler * handler = g_slice_new0(GLogHandler);
    handler->data = user_data;
    handler->log_func = log_func;
    handler->log_level= log_levels;
    handler->id = atomic_fetch_add(&handler_uniqie_id, 1);
    handler->next = domain->handlers;
    domain->handlers = handler;
    return handler->id;
}
void g_logv(const char *log_domain, GLogLevelFlags log_level, 
        const char *format, va_list argv)
{
    char buffer[BUFSIZ];
    int sz = 0;
    sz += vsnprintf(buffer+sz, BUFSIZ-sz, format, argv);
    char* message = buffer;
    GLogDomain * domain = log_domains;
    while (domain){
        if (strcmp(log_domain, domain->log_domain)==0) 
            break;
        domain = domain->next;
    }
    if (domain){
        GLogHandler * handler = domain->handlers;
        while (handler){
            if (handler->log_func!=NULL) {
                handler->log_func(log_domain, log_level, message, handler->data);
            }
            handler = handler->next;
        }
    } else {
//        fputs(buffer, stdout);
    }
}
void g_log (const char *log_domain, GLogLevelFlags log_level, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    g_logv(log_domain, log_level, format, args);
    va_end(args);
}

void g_log_default_handler (const char *log_domain, GLogLevelFlags log_level, 
    const char *message, void *unused_data)
{
    fprintf(stdout, "%s:%s\n", log_domain, message);
}
