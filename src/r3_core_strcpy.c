/*! \file r3_core_strcpy.c
 *  Проверка на NULL исключена согласно манифесту проекта.
 */
#include <string.h>

char *strcpy(char *restrict dest, const char *restrict src) {
    char *d = dest;
    while (*src) *d++ = *src++;
    *d = '\0';
    return dest;
}
