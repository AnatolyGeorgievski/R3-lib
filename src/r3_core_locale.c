#include <locale.h>
#include <stdint.h>

static const char _r3_locale_c[]     = "C";
static char _r3_locale_utf8[]  = "en_US.UTF-8";
char *setlocale(int category, const char *locale) {
    // Если прикладной код передал NULL, он просто запрашивает текущую локаль
    if (category == LC_NUMERIC) 
        return (char *)_r3_locale_c;
    if (locale == NULL) 
        return (char *)_r3_locale_utf8;
    __builtin_memcpy(_r3_locale_utf8, locale, 5);
    return _r3_locale_utf8;
}
