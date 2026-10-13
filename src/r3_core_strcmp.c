#include <string.h>
#include <ctype.h>

/*! \brief сравнение строк */
int strcmp (const char *p1, const char *p2)
{
	const unsigned char *s1 = (const unsigned char *) p1;
	const unsigned char *s2 = (const unsigned char *) p2;
	unsigned char c1, c2;
	do {
	  c1 = (unsigned char) *s1++;
	  c2 = (unsigned char) *s2++;
	  if (c1 == '\0')
		break;
	} while (c1 == c2);
	return c1 - c2;
}
static inline int tolower_(int x){ return x| 0x20; }
// int toupper(int x){ return x&~0x20; }

int strcasecmp(const char *_l, const char *_r)
{
	const unsigned char *l=(void *)_l, *r=(void *)_r;
	for (; *l && *r && (*l == *r || tolower_(*l) == tolower_(*r)); l++, r++);
	return tolower_(*l) - tolower_(*r);
}