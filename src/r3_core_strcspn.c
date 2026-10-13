/*! \file r3_core_strcspn.c
 */
#include <string.h>
#include <stddef.h>
#include <stdint.h>

size_t strcspn(const char *s, const char *c) {
    const char *a = s;
    uint32_t byteset[8] = {0}; 
    // Заполнение битовой карты (Bit Set)
    for (; *c; c++) {
        uint8_t ch = *(const uint8_t *)c;
        byteset[ch >> 5] |= (1u << (ch & 31));
    }
    // Сканирование строки (Bit Test / BIC)
    for (; *s; s++) {
        uint8_t ch = *(const uint8_t *)s;
        if (byteset[ch >> 5] & (1u << (ch & 31)))
            break;
    }
    return (size_t)(s - a);
}
