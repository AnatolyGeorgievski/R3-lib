/*! \file r3_core_strstr.c
 */
#include <string.h>
#include <stddef.h>

#undef strchr
#undef strrchr
#undef strstr
#undef memchr

char *strstr(const char *haystack, const char *needle) {
    char n_first = *needle;
    if (n_first == '\0')
        return (char *)haystack;
    // Шаг 1: Быстрый сканирующий цикл по первому символу подстроки.
    for (; *haystack != '\0'; haystack++) {
        if (*haystack == n_first) {
            const char *h = haystack + 1;
            const char *n = needle + 1;
            // Шаг 2: Внутренний сравнение остатка подстроки.
            while (*n != '\0' && *h == *n) { h++; n++; }
            if (*n == '\0') 
                return (char *)haystack;
        }
    }
    return NULL;
}
