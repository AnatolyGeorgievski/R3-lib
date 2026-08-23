#include <glib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

void g_print(const char* format, ...){
    char buf[BUFSIZ];
    int sz = 0;
    va_list args;
    va_start(args, format);
    sz = vsnprintf(buf, BUFSIZ, format, args);
    va_end(args);
    fwrite(buf, 1, sz, stdout);
}
#define ALIGN_MASK 127

GString* g_string_new(const char *init){
    GString * str = g_slice_alloc0(sizeof(GString));
    if (init) {
        size_t size = strlen(init);
        str->len = size;
        size = (size + ALIGN_MASK+1)&~ALIGN_MASK;
        str->allocated_len  = size;
        str->str = g_malloc(size+1);
        memcpy(str->str, init, str->len);
        str->str[str->len] = '\0';
    }
    return str;
}
GString* g_string_sized_new(size_t size){
    GString * str = g_slice_alloc(sizeof(GString));
//    if (size) 
    {
        size = (size + ALIGN_MASK+1)&~ALIGN_MASK;
        str->allocated_len  = size;
        str->len = 0;
        str->str = g_malloc(size+1);
        str->str[0]='\0';
    }
    return str;
}
GString* g_string_append_len(GString* str, const char* s, ssize_t size){
    if (size<0) {
        size = strlen(s);
    }
    if (str->allocated_len < str->len+size ){
        str->str = realloc(str->str, str->len+size+1);
        str->allocated_len = str->len+size;
    }
    strncpy(str->str + str->len, s, size);
    str->len += size;
    str->str[str->len] = '\0';
    return str;
}
GString* g_string_append_c(GString* str, char ch){
    return g_string_append_len(str, &ch, 1);
}
GString* g_string_append(GString* str, const char* s){
    return g_string_append_len(str, s, -1);
}
GString* g_string_truncate(GString* str, size_t size){
    if (str->len > size) {
        str->len = size;
        str->str[size]='\0';
    }
    return str;
}
void g_string_append_printf(GString* str, const char* format, ...){
    char buf[BUFSIZ];
    int sz = 0;
    va_list args;
    va_start(args, format);
    sz = vsnprintf(buf, BUFSIZ, format, args);
    va_end(args);
    g_string_append_len(str, buf, sz);
}
void g_string_printf(GString* str, const char* format, ...){
    char buf[BUFSIZ];
    int sz = 0;
    va_list args;
    va_start(args, format);
    sz = vsnprintf(buf, BUFSIZ, format, args);
    va_end(args);
    g_string_truncate  (str, 0);
    g_string_append_len(str, buf, sz);
}

char* g_string_free(GString* str, int free_segment){
    char* s = str->str;
    g_slice_free1(sizeof(GString), str);
    if (free_segment) {
        g_free(s); s=NULL;
    }
    return s;
}
static const uint16_t ascii_table_data[256] = {
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x004, 0x104, 0x104, 0x004, 0x104, 0x104, 0x004, 0x004,
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x140, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x459, 0x459, 0x459, 0x459, 0x459, 0x459, 0x459, 0x459,
  0x459, 0x459, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x653, 0x653, 0x653, 0x653, 0x653, 0x653, 0x253,
  0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253,
  0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253,
  0x253, 0x253, 0x253, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x473, 0x473, 0x473, 0x473, 0x473, 0x473, 0x073,
  0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073,
  0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073,
  0x073, 0x073, 0x073, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x004
  /* the upper 128 are all zeroes */
};

const uint16_t * const g_ascii_table = ascii_table_data;
int64_t g_ascii_strtoll (const char* s, char** tail, unsigned base){
    return strtoll(s, tail, base);
}
double g_ascii_strtod (const char* s, char** tail) {
    return strtod(s, tail);
}