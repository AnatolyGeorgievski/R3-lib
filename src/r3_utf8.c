#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <glib.h>

#define UNICODE_VALID(Char)            \
    ((Char) < 0x110000 &&              \
     (((Char) & 0xFFFFF800) != 0xD800))
// для констант
#define UTF8_LENGTH(Char)              \
  ((Char) < 0x80 ? 1 :                 \
   ((Char) < 0x800 ? 2 :               \
    ((Char) < 0x10000 ? 3 :            \
     ((Char) < 0x200000 ? 4 :          \
      ((Char) < 0x4000000 ? 5 : 6)))))
/*
   Char. number range  |        UTF-8 octet sequence
      (hexadecimal)    |              (binary)
   --------------------+---------------------------------------------
   0000 0000-0000 007F | 0xxxxxxx
   0000 0080-0000 07FF | 110xxxxx 10xxxxxx
   0000 0800-0000 FFFF | 1110xxxx 10xxxxxx 10xxxxxx
   0001 0000-0010 FFFF | 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
   
   Определены 17 страниц по 16 бит.

*/
#define malformed_sequence ~0u
// длина последовательности вычисляется по первому символу
static inline int _utf8_len(uint32_t ch) {
    return __builtin_clz(~(ch<<24));
}
static inline const char* _utf8_next_char(const char* str) {
	uint32_t ch = *(uint8_t*)str;
	return str + (ch >= 0x80?_utf8_len(ch):1);
}
static inline uint32_t _utf8_get(const uint8_t* s, int len) {
    uint32_t ch = s[0] & (0x7F >> len);
    for (int i = 1; i<len; ++i) {
        if ((s[i] & 0xc0) != 0x80) {
            ch = malformed_sequence;
            break;
        }
        ch = (ch<<6) | (s[i] & 0x3F);
    }
    return ch;
}


char* g_utf8_find_prev_char (const char *str, const char *p) {
    while (p-->str) {
        if ((*p & 0xc0) != 0x80)
            return (char *)p;
    }
    return NULL;
}
char* g_utf8_find_next_char (const char *p, const char *end) {
    if (end) {
        for (++p; p < end && (*p & 0xc0) == 0x80; ++p);
        return (p >= end) ? NULL : (char *)p;
    } else {
        for (++p; (*p & 0xc0) == 0x80; ++p);
        return (char *)p;
    }
}
/*! \brief минимальная поддержка кириллицы в UTF-8
    Возвращает длину символа (1 или 2) и записывает code point.
    При невалидной последовательности возвращает 1 и берёт один байт. */
uint32_t g_utf8_get_char_ (const char* str) 
{
	uint8_t* s = (uint8_t*)str;
	if (s[0]&0x80){
		if ((s[0]&0xE0)==0xC0 && (s[1]&0xC0)==0x80){
			return (uint32_t)(s[0] & 0x1FU)<<6 | (s[1] & 0x3FU);
		} else
		if ((s[0]&0xF0)==0xE0 && (s[1]&0xC0)==0x80 && (s[2]&0xC0)==0x80){
			return (uint32_t)(s[0] & 0x0FU)<<12 | (uint32_t)(s[1] & 0x3FU)<<6 | (s[2] & 0x3FU);
		}
	}
	return s[0];
}
uint32_t g_utf8_get_char(const char *str/* , const char **s_next */) {
    const uint8_t *s = (const uint8_t *)str;
    uint32_t ch = s[0];
    if (ch >= 0x80) {
        int len = _utf8_len(ch);
        ch = _utf8_get(s, len);
        // *s_next = str + len;
    } else {
        // *s_next = str + 1;
    }
    return ch;
}
int g_unichar_to_utf8(gunichar c, char *outbuf)
{
    int len = UTF8_LENGTH(c);
    int first;
    if (c < 0x80)
        first = 0;
    else if (c < 0x800)
        first = 0xc0;
    else if (c < 0x10000)
        first = 0xe0;
    else if (c < 0x200000)
        first = 0xf0;
    else if (c < 0x4000000)
        first = 0xf8;
    else
        first = 0xfc;
    if (outbuf) {
        for (int i = len - 1; i > 0; --i) {
            outbuf[i] = (c & 0x3f) | 0x80;
            c >>= 6;
        }
        outbuf[0] = c | first;
    }
    return len;
}
char* g_utf8_next_char(const char* str) {
	uint32_t ch = *(uint8_t*)str;
	return (char *)str + (ch >= 0x80?_utf8_len(ch):1);
}
char* g_utf8_prev_char(const char *p) {
    while ((*--p & 0xc0) == 0x80);
    return (char *)p;
}
bool g_utf8_validate_len(const char *str, size_t max_len, const char **end){
    const char *s = str;
    while (s < str + max_len) {
        uint32_t c = g_utf8_get_char(s);
        if (!UNICODE_VALID(c)) {
            if (end) *end = s;
            return false;
        } else
        if (c==0) break;
        s = _utf8_next_char(s);
    }
    if (end) *end = s;
    return (s<=str + max_len);
}
bool g_utf8_validate (const char *str, ssize_t max_len, const char **end) {
  size_t max_len_unsigned = (max_len >= 0) ? (size_t) max_len : __builtin_strlen (str);
  return g_utf8_validate_len (str, max_len_unsigned, end);
}
long  g_utf8_strlen (const char *p, ssize_t max) {
    long len = 0;
    if (max<0) {
        while (*p) {
            p = _utf8_next_char(p);
            ++len;
        }
    } else {
        const char *s = p;
        while (*p && p - s < max) {
            p = _utf8_next_char(p);
            ++len;
        }
    }
    return len;
}
// Детектирует обрыв строки, неполный пакет
bool g_utf8_is_incomplete(const char *str, const char* end){
    const uint8_t *p = (const uint8_t *)end;
    if (p[-1] < 0x80) return false;
    int len = 1;
    while (p-->(uint8_t *)str){
        if ((*p & 0xC0) != 0x80) break;
        ++len;
    }
    return len != _utf8_len(p[0]);
}
// long g_utf8_strlen (const char* p, ssize_t max) { }
