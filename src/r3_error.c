#include "glib.h"
#include <stdio.h>
#include <stdarg.h>
GError *g_error_new_literal(GQuark domain, int code, const char *message)
{
  GError *error = (GError*)g_slice_alloc(sizeof(GError));
  error->domain = domain;
  error->code = code;
  error->message = g_strdup(message);
  return error;
}
void g_error_free(GError *error){
// удалить сообщения - утечка памяти!!
    if (!error) return;
    if (error->message) g_free(error->message);
    g_slice_free1(sizeof(GError), error);
}
GError* g_error_new_valist (GQuark domain, int code, const char *format, va_list args){
    char buffer[512];
    vsnprintf(buffer, sizeof(buffer), format, args);
    return g_error_new_literal(domain, code, buffer);
}
GError* g_error_new (GQuark domain, int code, const char *format, ...){
    va_list  args;
    va_start(args, format);
    GError* error= g_error_new_valist(domain, code, format, args);
    va_end  (args);
    return error;
}
