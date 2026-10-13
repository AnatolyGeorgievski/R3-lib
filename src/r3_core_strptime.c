/* SPDX-License-Identifier: (GPL-2.0 OR MIT) */
/*! \file net_strptime.c — Высокоскоростной freestanding парсер времени для netd
 *  Адаптировано из NetBSD для Ring-3 runtime без внешних зависимостей.
 */

#include <time.h>
#include <stdint.h>
#include <stddef.h>
#include "r3_runtime.h"// ради inline определений

/* Уничтожаем макрос NetBSD, используем быструю замену из r3_runtime */
#define TM_YEAR_BASE    1900

#define ALT_E			0x01
#define ALT_O			0x02
#define	LEGAL_ALT(x)		{ if (alt_format & ~(x)) return (0); }

/* Локальные freestanding помощники сравнения строк без locale оверхеда */
static int _strncasecmp(const char *s1, const char *s2, size_t n) {
	if (n == 0) return 0;
	while (n-- > 0) {
		unsigned char c1 = (unsigned char)_tolower(*s1++);
		unsigned char c2 = (unsigned char)_tolower(*s2++);
		if (c1 != c2) return c1 - c2;
		if (c1 == '\0') break;
	}
	return 0;
}

static int _strcasecmp(const char *s1, const char *s2) {
	while (*s1) {
		unsigned char c1 = (unsigned char)_tolower(*s1++);
		unsigned char c2 = (unsigned char)_tolower(*s2++);
		if (c1 != c2) return c1 - c2;
	}
	return (unsigned char)*s1 - (unsigned char)_tolower(*s2);
}

static int conv_num(const char **, int *, int, int);

static const char *day[7] = {
	"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};
static const char *abday[7] = {
	"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
static const char *mon[12] = {
	"January", "February", "March", "April", "May", "June", "July",
	"August", "September", "October", "November", "December"
};
static const char *abmon[12] = {
	"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"


};
static const char *am_pm[2] = { "AM", "PM" };

char *strptime(const char *buf, const char *fmt, struct tm *tm)
{
	char c;
	const char *bp;
	size_t len = 0;
	int alt_format, i, split_year = 0;

	bp = buf;

	while ((c = *fmt) != '\0') {
		alt_format = 0;

		/* Используем _isspace() из r3_runtime (0 оверхеда) */
		if (_isspace((unsigned char)c)) {
			while (_isspace((unsigned char)*bp))
				bp++;
			fmt++;
			continue;
		}

		if ((c = *fmt++) != '%')
			goto literal;

again:		switch (c = *fmt++) {
		case '%':
literal:
			if (c != *bp++)
				return (0);
			break;

		case 'E':
			LEGAL_ALT(0);
			alt_format |= ALT_E;
			goto again;

		case 'O':
			LEGAL_ALT(0);
			alt_format |= ALT_O;
			goto again;

		case 'c':
			LEGAL_ALT(ALT_E);
			if (!(bp = strptime(bp, "%x %X", tm)))
				return (0);
			break;

		case 'D':
			LEGAL_ALT(0);
			if (!(bp = strptime(bp, "%m/%d/%y", tm)))
				return (0);
			break;

		case 'R':
			LEGAL_ALT(0);
			if (!(bp = strptime(bp, "%H:%M", tm)))
				return (0);
			break;

		case 'r':
			LEGAL_ALT(0);
			if (!(bp = strptime(bp, "%I:%M:%S %p", tm)))
				return (0);
			break;

		case 'T':
			LEGAL_ALT(0);
			if (!(bp = strptime(bp, "%H:%M:%S", tm)))
				return (0);
			break;

		case 'X':
			LEGAL_ALT(ALT_E);
			if (!(bp = strptime(bp, "%H:%M:%S", tm)))
				return (0);
			break;

		case 'x':
			LEGAL_ALT(ALT_E);
			if (!(bp = strptime(bp, "%m/%d/%y", tm)))
				return (0);
			break;

		case 'A':
		case 'a':
			LEGAL_ALT(0);
			for (i = 0; i < 7; i++) {
				len = _strlen(day[i]);
				if (_strncasecmp(day[i], bp, len) == 0)
					break;

				len = _strlen(abday[i]);
				if (_strncasecmp(abday[i], bp, len) == 0)
					break;
			}
			if (i == 7)
				return (0);

			tm->tm_wday = i;
			bp += len;
			break;

		case 'B':
		case 'b':
		case 'h':
			LEGAL_ALT(0);
			for (i = 0; i < 12; i++) {
				len = _strlen(mon[i]);
				if (_strncasecmp(mon[i], bp, len) == 0)
					break;

				len = _strlen(abmon[i]);
				if (_strncasecmp(abmon[i], bp, len) == 0)
					break;
			}
			if (i == 12)
				return (0);

			tm->tm_mon = i;
			bp += len;
			break;

		case 'C':
			LEGAL_ALT(ALT_E);
			if (!(conv_num(&bp, &i, 0, 99)))
				return (0);

			if (split_year) {
				tm->tm_year = (tm->tm_year % 100) + (i * 100);
			} else {
				tm->tm_year = i * 100;
				split_year = 1;
			}
			break;

		case 'd':
		case 'e':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_mday, 1, 31)))
				return (0);
			break;

		case 'k':
		case 'H':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_hour, 0, 23)))
				return (0);
			break;

		case 'l':
		case 'I':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_hour, 1, 12)))
				return (0);
			if (tm->tm_hour == 12)
				tm->tm_hour = 0;
			break;

		case 'j':
			LEGAL_ALT(0);
			if (!(conv_num(&bp, &i, 1, 366)))
				return (0);
			tm->tm_yday = i - 1;
			break;

		case 'M':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_min, 0, 59)))
				return (0);
			break;

		case 'm':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &i, 1, 12)))
				return (0);
			tm->tm_mon = i - 1;
			break;

		case 'p':
			LEGAL_ALT(0);
			if (_strcasecmp(am_pm[0], bp) == 0) {
				if (tm->tm_hour > 11)
					return (0);
				bp += _strlen(am_pm[0]);
				break;
			}
			else if (_strcasecmp(am_pm[1], bp) == 0) {
				if (tm->tm_hour > 11)
					return (0);
				tm->tm_hour += 12;
				bp += _strlen(am_pm[1]);
				break;
			}
			return (0);

		case 'S':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_sec, 0, 61)))
				return (0);
			break;

		case 'U':
		case 'W':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &i, 0, 53)))
				return (0);
			break;

		case 'w':
			LEGAL_ALT(ALT_O);
			if (!(conv_num(&bp, &tm->tm_wday, 0, 6)))
				return (0);
			break;

		case 'Y':
			LEGAL_ALT(ALT_E);
			if (!(conv_num(&bp, &i, 0, 9999)))
				return (0);
			tm->tm_year = i - TM_YEAR_BASE;
			break;

		case 'y':
			LEGAL_ALT(ALT_E | ALT_O);
			if (!(conv_num(&bp, &i, 0, 99)))
				return (0);

			if (split_year) {
				tm->tm_year = ((tm->tm_year / 100) * 100) + i;
				break;
			}
			split_year = 1;
			if (i <= 68)
				tm->tm_year = i + 2000 - TM_YEAR_BASE;
			else
				tm->tm_year = i + 1900 - TM_YEAR_BASE;
			break;

		case 'n':
		case 't':
			LEGAL_ALT(0);
			while (_isspace((unsigned char)*bp))
				bp++;
			break;

		default:
			return (0);
		}
	}

	return ((char *)bp);
}

static int conv_num(const char **buf, int *dest, int llim, int ulim)
{
	int result = 0;
	int rulim = ulim;

	if (**buf < '0' || **buf > '9')
		return (0);

	do {
		result *= 10;
		result += *(*buf)++ - '0';
		rulim /= 10;
	} while ((result * 10 <= ulim) && rulim && **buf >= '0' && **buf <= '9');

	if (result < llim || result > ulim)
		return (0);

	*dest = result;
	return (1);
}
