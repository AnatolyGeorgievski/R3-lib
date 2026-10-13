#include <string.h>
static inline int _isupper(int c) {
	return (unsigned)(c-'A') < 26;
}
static inline int _tolower(int c) {
	return (_isupper(c))?  c | 32 : c;
}
int strncasecmp(const char *_l, const char *_r, size_t n) {
	const unsigned char *l=(void *)_l, *r=(void *)_r;
	if (!n--) return 0;
	for (; *l && *r && n && (*l == *r || _tolower(*l) == _tolower(*r)); l++, r++, n--);
	return _tolower(*l) - _tolower(*r);
}
