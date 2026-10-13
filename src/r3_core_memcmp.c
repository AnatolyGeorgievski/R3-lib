#include <stdint.h>
#include <string.h>
/*! \brief сравнение двух буферов */
int memcmp(const void *vl, const void *vr, size_t n) __attribute__((leaf));
int memcmp(const void *vl, const void *vr, size_t n)
{
	const unsigned char *l=vl, *r=vr;
	for (; n && *l == *r; n--, l++, r++);
	return n ? *l-*r : 0;
}