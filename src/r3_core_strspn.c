/*! \file r3_core_strspn.c
 *  Оптимизированная векторизуемая реализация strspn на битовых масках.
 */
#include <string.h>
#include <stddef.h>
#include <stdint.h>

size_t strspn(const char *s, const char *c) {
    const char *start = s;
    uint32_t byteset[8] = {0};
    // Шаг 1: Заполняем карту разрешенных символов
    for (; *c; c++) {
        uint8_t ch = *(const uint8_t *)c;
        byteset[ch >> 5] |= 1u << (ch & 31);
    }
    // Шаг 2: Идем по строке, пока символы входят в разрешенный сет
    for (; *s; s++) {
        uint8_t ch = *(const uint8_t *)s;
        if (!(byteset[ch >> 5] & (1u << (ch & 31)))) 
            break;
    }
    return (size_t)(s - start);
}
