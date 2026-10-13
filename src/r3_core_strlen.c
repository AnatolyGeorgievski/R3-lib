#include <stdio.h>
#include <string.h>
size_t strlen(const char *s)  __attribute__((pure,leaf,optimize("03","no-tree-loop-distribute-patterns")));
size_t strlen(const char *s)
{
	const char *p = s;
	while (*p) p++;
	return (size_t)(p - s);
}