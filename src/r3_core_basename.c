/*! \file r3_core_basename.c
 */
#include <stddef.h>
// #include "r3_runtime.h"
// char *__xpg_basename(char *path) __attribute__((alias("basename")));

char *r3_basename(char *s) {
    size_t i;
    // По стандарту POSIX, если строка пустая или NULL — возвращаем "."
    if (!s || !*s) return ".";
    i = __builtin_strlen(s) - 1;
    // Цикл 1: Зануление хвостовых слэшей
    for (; i && s[i] == '/'; i--)
        s[i] = '\0';
    // Цикл 2: Поиск левой границы. Идем строго до тех пор, 
    for (; i && s[i - 1] != '/'; i--) ;
    return s + i;
}
