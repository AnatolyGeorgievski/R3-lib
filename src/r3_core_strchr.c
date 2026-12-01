/*! \file r3_core_strchr.c
 *  Минимальная реализация strchr для R3 Core.
 */
#include <string.h>
#include <stddef.h>

#undef strchr
#undef strrchr
#undef strstr
#undef memchr

char *strchr(const char *s, int c) {
    char ch = (char)c;
    while (*s != ch) {
        if (*s == '\0') {
            return NULL;
        }
        s++;
    }
    return (char *)s;
}
