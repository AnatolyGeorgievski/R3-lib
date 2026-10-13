/*! \defgroup _lulian люлянский календарь
Царь Юрий (Юлий Цезарь) утвердил календарь Юлианский. В Юлианский календаре в году 365 дней и 1/4, каждые 4 года начисляется ещё один день.
Исчисление ведется от начала времен, которые, было установлено, начинаются в 4800 г. до н.э.
Поп Григорий (Папа Грегори XIII) 4 окт.1582 ввел Григорианский календарь, который уточнял Юлианский.
С тех пор, каждые 100 лет лишний день не начисляется, а каждые 400 всё-таки начисляется.
Продолжительность года составила 365 и 97/400, вернее 365 + 1/4 - 1/100 +1/400
Барон Мюнхгаузен пробовал ввести свою поправку, но был бит за это.
Ошибка в Григорианском календаре накапливается за 3200 лет.

Синхронизация календарей требуется раз в 100 лет. от 1.3.2000 до 28.2.2100 можно использовать люлянские формулы, упрощенные,
потом убавить день и ещё на сто лет хватит.

Первичным является количество дней, от календаря не зависит.
Количество дней можно перевести в календарную дату число-месяц-год
Из количества дней можно вычислить день недели. День недели не зависит от календаря.

Начало времен в каждой операционке свое. В нашей системе начало времен вымеряется по утренней звезде от 1.1.1970.
Для перевода даты люниксовой в дату люлянскую надо использовать магическое число Люлян - разницу начала исчислений.

В будущих версиях, возможно, понадобится держать время летнее и зимнее - декретное.
Правила перевода часов: часы переводятся в 3 часа ночи в последнее воскресенье марта вперед и
обратно на час назад в последнее воскресенье октября.

    \see http://www.tondering.dk/claus/cal/calendar29.pdf
    \see http://www.chinesecalendar.net
    \{
*/

/*! \brief Преобразование времени
 4.14 Seconds Since the Epoch

A value that approximates the number of seconds that have elapsed since the Epoch. A Coordinated Universal Time name (specified in terms of seconds (tm_sec), minutes (tm_min), hours (tm_hour), days since January 1 of the year (tm_yday), and calendar year minus 1900 (tm_year)) is related to a time represented as seconds since the Epoch, according to the expression below.

If the year is <1970 or the value is negative, the relationship is undefined. If the year is >=1970 and the value is non-negative, the value is related to a Coordinated Universal Time name according to the C-language expression, where tm_sec, tm_min, tm_hour, tm_yday, and tm_year are all integer types:

    tm_sec + tm_min*60 + tm_hour*3600 + tm_yday*86400 +
        (tm_year-70)*31536000 + ((tm_year-69)/4)*86400 -
        ((tm_year-1)/100)*86400 + ((tm_year+299)/400)*86400


        
*/

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

/*
 * timezone — смещение локального времени относительно UTC в секундах.
 *
 * POSIX-семантика:
 *   local_time = UTC - timezone
 *
 * Примеры:
 *   timezone = 0;          // UTC
 *   timezone = -3*3600;    // MSK (UTC+3)  ← внимание: знак минус
 *   timezone =  5*3600;    // UTC-5
 *
 * В R3 по умолчанию timezone = 0 (чистый UTC).
 * Летнее время (DST) не поддерживается (daylight = 0).
 */
// Глобальные переменные временных зон. DEFAULT видимость делает их доступными в .dynsym
long timezone = 0;
long __timezone = 0;
// Также для полной совместимости с POSIX часто требуются:
int daylight = 0;
char *tzname[2] = {"UTC", "UTC"};


#define TM_YEAR_BASE 1900

#define EPOCH_YEAR 1970

static inline uint32_t div5(uint32_t v){
    return (v*0xCCCCCCCDULL)>>34;
}
static inline uint32_t div10(uint32_t v){
    return (v*0xCCCCCCCDULL)>>35;
}
static inline uint32_t div60(uint32_t v){
	return (v*0x88888889ULL)>>37;
}
static inline uint32_t div100(uint32_t v) {
    return (v*0xA3D70A3EULL)>>38;
}
static inline uint32_t div400(uint32_t v) {
    return (v*0xA3D70A3EULL)>>40;
}
static inline uint32_t div365(uint32_t v) {// справедливо для чисел 31 бит.
    return (v*0xB38CF9B1ULL)>>40;
}
static inline uint32_t div153(uint32_t v) {
    return (v*0xD62B80D7ULL)>>39;
}
static inline uint32_t div1461(uint32_t v) {// B=1461: 0xB36D8398 nd=42
    return (v*0xB36D8398ULL)>>42;
}
static inline uint32_t div146097(uint32_t v) {// B=146097: 0xE5AC1AF4 nd=49
    return (v*0xE5AC1AF4ULL)>>49;
}
static inline uint32_t rem7(uint32_t v) {// справедливо для чисел 31 бит.
    uint32_t q = (v*0x92492493ULL)>>34;
	return v - q*7;
}
/* Is YEAR + TM_YEAR_BASE a leap year?  */
/*! \brief Является ли год високосным
	\param year год НЭ ...2021...2026
 */
static bool g_date_is_leap_year (uint32_t year)
{
  /* Don't add YEAR to TM_YEAR_BASE, as that might overflow.
     Also, work even if YEAR is negative.  */
#if 1
	uint32_t q = div100(year);
	uint32_t r = (year - q*100);
	return ((r!=0?year:q) & 3) == 0;
#else // этот вариант взят из Glib
  return ( (((year % 4) == 0) && ((year % 100) != 0)) ||
           (year % 400) == 0  );
#endif
}
/*! Преобразует штамп времени в секундах во время суток
*/
static inline uint32_t g_timestamp_to_hms (time_t timestamp, struct tm*  t)
{
    uint32_t days= (timestamp*0xC22E4507ULL)>>48;// 1/(3600*24)
    uint32_t n = timestamp - days*(3600*24);

    uint32_t v;
    v = (n*0x88888889ULL)>>37; // n/60;
    t->tm_sec = n - v*60; // %60
    n = v;
    v = (n*0x88888889ULL)>>37; // 1/60
    t->tm_min = n - v*60; // %60
    t->tm_hour= v;
	return days;
}
#define TM_YEAR_BASE 1900
#define LULIAN_OFFSET 2440587 // количество дней между 1.1.1900 и началом счисления 1.1.AD.
/*! \brief преобразует люлянский день в число, месяц и год в Гришином исчислении
    \param lulian_days - количество люлянских дней от магической люлянской даты
    \param day - число, 1..31
    \param month - месяц, 0..11
    \param year - год, ...2010...
*/
static struct tm* g_days_to_dmy (uint32_t days, struct tm*  t)
{
  /* Formula taken from the Calendar FAQ; the formula was for the
   *  Julian Period which starts on 1 January 4713 BC, so we add
   *  1,721,425 to the number of days before doing the formula.
   *
   * I'm sure this can be simplified for our 1 January 1 AD period
   * start, but I can't figure out how to unpack the formula.
   */
/*
  uint32 A, B, C, D, E, M;
  A = d->julian_days + 1721425 + 32045;
  B = ( 4 *(A + 36524) )/ 146097 - 1;
  C = A - (146097 * B)/4;
  D = ( 4 * (C + 365) ) / 1461 - 1;
  E = C - ((1461*D) / 4);
  M = (5 * (E - 1) + 2)/153;

  m = M + 3 - (12*(M/10));
  day = E - (153*M + 2)/5;
  y = 100 * B + D - 4800 + (M/10);
  */
    /*  d = JD-AD -- количество дней от начала летосчисления
    1461 дней на четыре года + 1 количество високосных годов = 365*4+1
    146097 - дней на 400 лет - каждые 100 лет високосный год отменяется, каждые 400 лет не отменяется
    */
    uint32_t a = days + (2440587 + 32045);// LULIAN_OFFSET
    uint32_t b = div146097(4*a+3);// /146097; -- число пропусков циклов 400лет
    uint32_t c = a - ((146097*b)>>2);
    uint32_t d = div1461(4*c + 3);// /1461; -- число пропусков високосных лет каждые 4 года
    uint32_t e = c - ((1461*d)>>2);
    uint32_t m = div153(5*e + 2);// /153;
    uint32_t y = 100 * b + d - 4800 + div10(m);
    t->tm_mon  = m + 2 - (12*div10(m));// 0..11
    t->tm_mday = e - div5(153*m + 2)+1;
	t->tm_year = y - 1900;// TM_YEAR_BASE
	// надо посчитать число yday - _days(year) -- день года
//	printf (" Y=%d\r\n", year);
	return t;
}
/*! \brief переводит календарную дату в люлянское исчисление
    \param day - число, 1..31
    \param month - месяц, 1..12
    \param year - год, ...2010...
    \return количество дней от начала люлянского исчисления
    */
static uint32_t g_lulian_from_dmy (uint8_t day, uint8_t month, uint16_t year)
{
    uint32_t y = year +4800 - !!(month<3);
    static const uint16_t b[] = {275,306,337,0,31,61,92,122,153,184,214,245,275};
    return day + b[month] + 365*y + (y>>2) - div100(y) +(div100(y)>>2) - 32046;
}


struct tm *gmtime_r(const time_t *restrict timer, struct tm *restrict t) {
    if (!timer || !t) return NULL;

    uint32_t days = g_timestamp_to_hms(*timer, t);
    t->tm_wday = rem7(days + 4);

    g_days_to_dmy(days, t);

    // Безопасный расчет tm_yday без завязки на жесткий LULIAN_OFFSET
    uint32_t epoch_days = g_lulian_from_dmy(1, 1, EPOCH_YEAR);
    uint32_t start_of_year_days = g_lulian_from_dmy(1, 1, t->tm_year + TM_YEAR_BASE) - epoch_days;
    t->tm_yday = days - start_of_year_days;

    t->tm_isdst = 0;
    return t;
}

struct tm* localtime_r(const time_t * __restrict timer, struct tm * __restrict t) {
    if (!timer || !t) return NULL;

    time_t ts = *timer - timezone; 

    // ВАЖНО: сохраняем HMS, так как g_days_to_dmy их не считает
    uint32_t yday = g_timestamp_to_hms(ts, t); 
    t->tm_wday = rem7(yday + 4);

    // Передаем временную структуру, g_days_to_dmy заполнит только поля даты
    g_days_to_dmy(yday, t); 

    const uint32_t epoch_days  = g_lulian_from_dmy(1, 1, EPOCH_YEAR);
    uint32_t start_of_year_days = g_lulian_from_dmy(1, 1, t->tm_year + TM_YEAR_BASE) - epoch_days;
    t->tm_yday = yday - start_of_year_days;

    t->tm_isdst = -1; // Системе неизвестно про DST без парсинга правил
    return t;
}

time_t mktime(struct tm *t) {
    if (!t) return (time_t)-1;

    uint16_t year = t->tm_year + TM_YEAR_BASE;
    uint8_t month = t->tm_mon + 1; 
    uint8_t day   = t->tm_mday;

    const uint32_t epoch_lulian_days  = g_lulian_from_dmy(1, 1, EPOCH_YEAR);
    uint32_t target_lulian_days = g_lulian_from_dmy(day, month, year);

    int32_t days_since_1970 = (int32_t)(target_lulian_days - epoch_lulian_days);

    // Исправлен синтаксис расчета секунд (заменены точки с запятой на операторы +)
    time_t timestamp = (time_t)days_since_1970 * 86400 
                     + (time_t)t->tm_hour * 3600             
                     + (time_t)t->tm_min * 60                
                     + t->tm_sec;                             
    uint32_t yday = g_timestamp_to_hms(timestamp, t); 
    uint32_t start_of_year_days = g_lulian_from_dmy(1, 1, year) - epoch_lulian_days;
    t->tm_wday = rem7(yday + 4);
    t->tm_yday = (int)(yday - start_of_year_days);
    t->tm_isdst = 0;

    // Переводим нормализованное локальное время обратно к UTC для возврата из функции
    return timestamp+ timezone;
}
struct tm *gmtime(const time_t *timer) {
    static struct tm static_tm;
    return gmtime_r(timer, &static_tm);
}
struct tm *localtime(const time_t *timer) {
    static struct tm static_local_tm;
    return localtime_r(timer, &static_local_tm);
}
#if 0
/* r3_core_gmtime.c или r3_core_time.c */
time_t timegm(struct tm *tm)
{
	/* если есть timegm в коде — оставить одну реализацию;
	   иначе: временно timezone=0 + mktime, или явный алгоритм дней с 1970 */
	char *tz = getenv("TZ");
	setenv("TZ", "UTC", 1);
	tzset();
	time_t t = mktime(tm);
	if (tz) setenv("TZ", tz, 1); 
    else unsetenv("TZ");
	tzset();
	return t;
}
#endif

/*! \brief struct tm (UTC fields) → time_t, без TZ/setenv.
 *  Тот же контур, что mktime (lulian days + hms), без +timezone.
 */
time_t timegm(struct tm *t)
{
	if (!t)
		return (time_t)-1;

	uint16_t year  = (uint16_t)(t->tm_year + TM_YEAR_BASE);
	uint8_t  month = (uint8_t)(t->tm_mon + 1);
	uint8_t  day   = (uint8_t)t->tm_mday;

	const uint32_t epoch_lulian = g_lulian_from_dmy(1, 1, EPOCH_YEAR);
	uint32_t target_lulian = g_lulian_from_dmy(day, month, year);
	int32_t days_since_1970 = (int32_t)(target_lulian - epoch_lulian);

	time_t timestamp = (time_t)days_since_1970 * 86400
			 + (time_t)t->tm_hour * 3600
			 + (time_t)t->tm_min * 60
			 + (time_t)t->tm_sec;

	/* нормализация полей tm (как в mktime), без локального сдвига */
	uint32_t yday = g_timestamp_to_hms(timestamp, t);
	uint32_t start_of_year = g_lulian_from_dmy(1, 1, year) - epoch_lulian;
	t->tm_wday  = (int)rem7(yday + 4);
	t->tm_yday  = (int)(yday - start_of_year);
	t->tm_isdst = 0;

	return timestamp; /* UTC: без + timezone */
}
// time_t __timegm_time64(struct tm *t) __attribute__((alias("timegm")));
#if defined(TEST_TIME)
/*
# собрать вместе с твоими файлами
gcc -DTEST_TIME -O2 -o test_dates r3_core_gmtime.c
*/ 
#include <stdio.h>
#include <time.h>
#include <stdint.h>
#include <string.h>

/* Нужны объявления из твоего r3_core_gmtime.c */
struct tm *gmtime_r(const time_t *restrict timer, struct tm *restrict t);
time_t mktime(struct tm *t);

static int days_in_month(int year, int mon)
{
    static const int mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (mon == 1) { /* февраль */
        int y = year;
        if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))
            return 29;
    }
    return mdays[mon];
}

int main(void)
{
    time_t t = 0;               /* 1970-01-01 00:00:00 UTC */
    const time_t end = 100LL * 365 * 86400;  /* примерно 100 лет */
    /* точнее: до 2070-01-01 */
    struct tm end_tm = {0};
    end_tm.tm_year = 2070 - 1900;
    end_tm.tm_mon  = 0;
    end_tm.tm_mday = 1;
    time_t end_t = mktime(&end_tm);

    printf("Testing gmtime_r + mktime from 1970-01-01 to 2070-01-01\n");
    printf("=======================================================\n");

    uint64_t checked = 0;
    uint64_t errors  = 0;

    while (t < end_t) {
        struct tm tm1, tm2;
        memset(&tm1, 0, sizeof(tm1));
        memset(&tm2, 0, sizeof(tm2));

        /* 1. timestamp → struct tm */
        if (!gmtime_r(&t, &tm1)) {
            printf("FAIL: gmtime_r returned NULL at t=%lld\n", (long long)t);
            errors++;
            t += 86400;
            continue;
        }

        /* 2. struct tm → timestamp (должен вернуть то же самое) */
        time_t t2 = mktime(&tm1);

        if (t2 != t) {
            printf("FAIL: mktime mismatch\n");
            printf("  t  = %lld\n", (long long)t);
            printf("  t2 = %lld\n", (long long)t2);
            printf("  date = %04d-%02d-%02d %02d:%02d:%02d\n",
                   tm1.tm_year + 1900, tm1.tm_mon + 1, tm1.tm_mday,
                   tm1.tm_hour, tm1.tm_min, tm1.tm_sec);
            errors++;
        }

        /* 3. Проверка полей на здравый смысл */
        if (tm1.tm_mon  < 0 || tm1.tm_mon  > 11 ||
            tm1.tm_mday < 1 || tm1.tm_mday > 31 ||
            tm1.tm_wday < 0 || tm1.tm_wday > 6  ||
            tm1.tm_yday < 0 || tm1.tm_yday > 365) {
            printf("FAIL: invalid fields at t=%lld\n", (long long)t);
            printf("  %04d-%02d-%02d wday=%d yday=%d\n",
                   tm1.tm_year + 1900, tm1.tm_mon + 1, tm1.tm_mday,
                   tm1.tm_wday, tm1.tm_yday);
            errors++;
        }

        /* 4. Проверка, что mday не превышает длину месяца */
        int dim = days_in_month(tm1.tm_year + 1900, tm1.tm_mon);
        if (tm1.tm_mday > dim) {
            printf("FAIL: mday=%d > days_in_month=%d at %04d-%02d\n",
                   tm1.tm_mday, dim, tm1.tm_year + 1900, tm1.tm_mon + 1);
            errors++;
        }

        checked++;
        t += 86400;     /* следующий день */
    }

    printf("\nChecked %llu days\n", (unsigned long long)checked);
    printf("Errors  %llu\n", (unsigned long long)errors);

    if (errors == 0)
        printf("ALL OK\n");
    else
        printf("FAILED\n");

    return errors ? 1 : 0;
}
#endif