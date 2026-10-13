// r3_core_memcpy.c

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
/*! \brief копирование буфера 
	Внимание: компилятор пытается оптимизировать путем вызова memcpy 
	-fno-tree-loop-distribute-patterns
*/
void *memmove(void *dst, const void *src, size_t n) __attribute__((leaf,optimize("03","no-tree-loop-distribute-patterns")));
void *memmove(void *dst, const void *src, size_t n) {
	char *d = dst;
	const char *s = src;

	if (d==s) return d;
	if ((uintptr_t)s-(uintptr_t)d-n <= -2*n) return memcpy(d, s, n);
	if (d<s) {
		for (; n; n--) *d++ = *s++;
	} else {
		while (n) n--, d[n] = s[n];
	}

	return dst;
}