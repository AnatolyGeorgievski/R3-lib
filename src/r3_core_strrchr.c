/*! \file r3_core_strchr.c
 *  Минимальная реализация strchr для R3 Core.
 */
#include <string.h>
#include <stddef.h>
char * strrchr(const char *s, int c) {
    char *last = NULL;
    do {
        if (*s == (char)c) last = (char *)s; /* Фиксируем последнее совпадение */
    } while (*s++);
    return last;
}