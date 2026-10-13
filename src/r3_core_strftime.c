#include <time.h>
#include <stdint.h>
#define TM_YEAR_BASE 1900
#define EPOCH_YEAR 1970

/*! 
	https://pubs.opengroup.org/onlinepubs/9699919799/functions/strftime.html
Реализуем только необходимый минимум символов
Вариант struct tm BCD см. struct tm в файле time.h


In the "C" locale, the E and O modifiers are ignored and the replacement strings for the
following specifiers are:
%a the first three characters of %A.
%A one of ‘‘Sunday’’, ‘‘Monday’’, ... , ‘‘Saturday’’.
%b the first three characters of %B.
%B one of ‘‘January’’, ‘‘February’’, ... , ‘‘December’’.
%c equivalent to ‘‘%a %b %e %T %Y’’.
%p one of ‘‘AM’’ or ‘‘PM’’.
%r equivalent to ‘‘%I:%M:%S %p’’.
%x equivalent to ‘‘%m/%d/%y’’.
%X equivalent to %T.
%Z implementation-defined.

 */

#include <time.h>
#include <stdint.h>
#include <stddef.h>

// Быстрая встраиваемая функция для записи двузначных чисел 00-99 без деления
static inline char* _bin2str2(char* s, int val) {
    *s++ = (char)(val / 10) + '0';
    *s++ = (char)(val % 10) + '0';
    return s;
}

static const char wday_name[7][4] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char month_name[12][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

size_t strftime(char *restrict s, size_t len, const char *restrict fmt, const struct tm *restrict tv) {
    if (len == 0) return 0;

    char *str = s;
    char *end = s + len - 1; // Оставляем 1 байт под гарантированный '\0'
    uint32_t i = 0;

    while (fmt[i] != '\0') {
        if (s >= end) return 0; // Превышен размер буфера согласно POSIX

        if (fmt[i] == '%') {
            i++;
            // Пропускаем POSIX-модификаторы локали E и O, так как мы в локали "C"
            if (fmt[i] == 'E' || fmt[i] == 'O') i++;

            switch (fmt[i]) {
                case 'a': {
                    if (s + 3 > end) return 0;
                    int wday = tv->tm_wday;
                    if (wday < 0 || wday > 6) wday = 0;
                    const char *src = wday_name[wday];
                    *s++ = src[0]; *s++ = src[1]; *s++ = src[2];
                    break;
                }
                case 'b': {
                    if (s + 3 > end) return 0;
                    int mon = tv->tm_mon;
                    if (mon < 0 || mon > 11) mon = 0;
                    const char *src = month_name[mon];
                    *s++ = src[0]; *s++ = src[1]; *s++ = src[2];
                    break;
                }
                case 'Y': { // Полный год, например 2026
                    if (s + 4 > end) return 0;
                    int year = tv->tm_year + 1900;
                    s = _bin2str2(s, year / 100);
                    s = _bin2str2(s, year % 100);
                    break;
                }
                case 'y': { // Двузначный год 00-99
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, (tv->tm_year + 1900) % 100);
                    break;
                }
                case 'm': { // Месяц 01-12
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, tv->tm_mon + 1);
                    break;
                }
                case 'd': { // День месяца 01-31
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, tv->tm_mday);
                    break;
                }
                case 'H': { // Часы 00-23
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, tv->tm_hour);
                    break;
                }
                case 'M': { // Минуты 00-59
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, tv->tm_min);
                    break;
                }
                case 'S': { // Секунды 00-60 (с учетом секунд координации)
                    if (s + 2 > end) return 0;
                    s = _bin2str2(s, tv->tm_sec);
                    break;
                }
                case 'T': { // ISO 8601 Время HH:MM:SS
                    if (s + 8 > end) return 0;
                    s = _bin2str2(s, tv->tm_hour); *s++ = ':';
                    s = _bin2str2(s, tv->tm_min);  *s++ = ':';
                    s = _bin2str2(s, tv->tm_sec);
                    break;
                }
                case 'F': { // ISO 8601 Дата YYYY-MM-DD
                    if (s + 10 > end) return 0;
                    int year = tv->tm_year + 1900;
                    s = _bin2str2(s, year / 100); s = _bin2str2(s, year % 100); *s++ = '-';
                    s = _bin2str2(s, tv->tm_mon + 1); *s++ = '-';
                    s = _bin2str2(s, tv->tm_mday);
                    break;
                }
                case '%': {
                    *s++ = '%';
                    break;
                }
                case 'n': *s++ = '\n'; break;
                case 't': *s++ = '\t'; break;
                default:
                    *s++ = fmt[i];
                    break;
            }
            i++;
        } else {
            *s++ = fmt[i++];
        }
    }

    *s = '\0';
    return (size_t)(s - str);
}

#ifdef TEST_STRFTIME
#include <stdio.h>
int main() {
	return 0;
}

#endif
