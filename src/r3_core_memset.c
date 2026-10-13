#include <stdint.h>
#include <stdlib.h>
/*! \brief заполнение буфера нулями 
	Внимание: компилятор пытается оптимизировать путем вызова memset
	-fno-tree-loop-distribute-patterns

	*/

//#pragma GCC unroll 8
void *memset(void *restrict out, int c, size_t length)  __attribute__((optimize("03","no-tree-loop-distribute-patterns")));
void *memset(void *restrict out, int c, size_t length)
{
	if (length) {
		uint8_t * dst = (void*)out;
		do {
			*dst++ = c;
		} while (--length);
	}
	return (void*)out;
}