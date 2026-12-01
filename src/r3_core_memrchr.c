/*! \file r3_core_memrchr.c
 *  Поиск байта с конца буфера.
 */
#include <stddef.h>

void *memrchr(const void *m, int c, size_t n)
{
	const unsigned char *s = m;

	c = (unsigned char)c;
	while (n--)
		if (s[n] == c)
			return (void *)(s + n);
	return 0;
}
