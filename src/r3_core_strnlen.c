/*! \file r3_core_strnlen.c
 *  memchr и strnlen. Длина ограниченной строки — через поиск нуля.
 */
#include <stddef.h>
#include <string.h>

#undef memchr

void *memchr(const void *src, int c, size_t n)
{
	const unsigned char *s = src;

	c = (unsigned char)c;
	for (; n && *s != c; s++, n--)
		;
	return n ? (void *)s : 0;
}

size_t strnlen(const char *s, size_t n)
{
	const char *p = memchr(s, 0, n);

	return p ? (size_t)(p - s) : n;
}
