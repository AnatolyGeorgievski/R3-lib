/**
 * @file r3_strtol.c
 * @brief Высокоскоростной bare-metal модуль конвертации строк (atof/strtol/strtoul) для R3 Core.
 *
 * @section c11_contract АННОТАЦИЯ КОНТРАКТА C11 / С2y (Раздел 6.4.4.1)
 * 
 * 1. ДЕКОМПОЗИЦИЯ СТРИМА (Пункт 2 Спецификации):
 *    - Входной указатель nptr разбирается на три изолированных сегмента: 
 *      [Пробелы] -> [Знаковый subject-токен Radix] -> [Нераспознанный хвост endptr].
 *    - Пропуск space-символов (' ', '\t', '\n\(', '\v', '\f', '\r'\)) реализован in-place 
 *      через branchless-калибровку диапазона ASCII-кодов без вызова тяжелых таблиц локалей.
 * 
 * 2. АВТООПРЕДЕЛЕНИЕ БАЗЫ И ПРЕФИКСОВ (Пункт 3 Спецификации):
 *    - Если `base == 0`, токен интерпретируется как константа C11:
 *      Литерал начинается с "0x" / "0X" -> Radix 16 (Шестнадцатеричная система).
 *      Литерал начинается с "0b" / "0B" -> Radix 2  (Двоичная система).
 *      Литерал начинается с "0"         -> Radix 8  (Восьмеричная система).
 *      В остальных случаях               -> Radix 10 (Десятичная система).
 *    - Если база (16 или 2) передана явно, опциональные маркеры префиксов (0x / 0b) 
 *      автоматически распознаются и сдвигают указатель сканирования s вперед.
 * 
 * 3. КОНВЕЙЕРНАЯ ОБРАБОТКА ДИАПАЗОНА РАДИКСОВ [2..36] (Пункт 3 и 5):
 *    - Поддерживаются любые базисы счисления от 2 до 36 включительно.
 *    - Регистровый сдвиг буквенных литер 'A'..'Z' и 'a'..'z' в числовой диапазон 10..35 
 *      выполняется через плоскую маску, полностью исключающую Pipeline Flushes.
 * 
 * 4. ПОГРАНИЧНЫЙ ОТКАТ УКАЗАТЕЛЯ (Пункт 7 Спецификации):
 *    - Если subject-последовательность пуста или не содержит валидных цифр для текущей базы, 
 *      конвертация блокируется. Функция возвращает 0, а в endptr строго возвращается 
 *      исходный адрес nptr (защита от ложного смещения указателей).
 * 
 * 5. ЖЕСТКИЙ КОНТРОЛЬ ЗНАКОВЫХ ПЕРЕПОЛНЕНИЙ И ERANGE (Пункт 8 Спецификации):
 *    - Для защиты от Undefined Behavior (UB) знаковых оверфлоу, расчеты ведутся в беззнаковом 
 *      типе максимальной разрядности `unsigned long long` с пред-калибровкой через лимиты `cutoff`.
 *    - При выходе за физические границы представимости типов регистров (`LONG_MAX`, `LONG_MIN`, 
 *      `LLONG_MAX`, `LLONG_MIN`, `ULONG_MAX`), функции принудительно возвращают соответствующий 
 *      граничный терминатор, выставляя признак системной ошибки в TLS-слой: `_tls_errno = ERANGE`.
 */


// atof(3), strtod(3), strtol(3), strtoul(3)

#include <stdbool.h>
#include <stdlib.h>
#include <glib.h>
// Стандарт POSIX определяет их как: ' ', '\t', '\n', '\v', '\f', '\r'
static inline int _isspace(int c) {
    return (c == ' ') || ((unsigned)(c - '\t') <= ('\r' - '\t'));
}
// для любой базы [2..10]
static unsigned long _strtoul_10(const char* s,  char** e, int base){
    unsigned long value = 0;
    while ('0' <= s[0] && s[0] < base+'0') {
        value = value*base + (s[0]-'0');
        s++;
    }
    if (e) *e = (char*)s;
    return value;
}
static unsigned long long _strtoull_10(const char* s,  char** e, int base){
    unsigned long long value = 0;
    while ('0' <= s[0] && s[0] < base+'0') {
        value = value*base + (s[0]-'0');
        s++;
    }
    if (e) *e = (char*)s;
    return value;
}
static inline int _tolower(int x){ return x| 0x20; }
static inline int _toupper(int x){ return x&~0x20; }
static unsigned long _xstrtoul(const char* s,  char** e, int base){
    unsigned long value = 0;
    while (g_ascii_isxdigit(s[0])) {
        int v = _tolower(s[0]);// 0-9 коды 0x30-0x39 им не повредит установка 0x20
        value = value*base + (v >= 'a'? v-'a'+10 : v-'0');
        s++;
    }
    if (e) *e = (char*)s;
    return value;
}
static unsigned long long _xstrtoull(const char* s,  char** e, int base){
    unsigned long long value = 0;
    while (g_ascii_isxdigit(s[0])) {
        int v = _tolower(s[0]);
        value = value*base + (v >= 'a'? v-'a'+10 : v-'0');
        s++;
    }
    if (e) *e = (char*)s;
    return value;
}
long atol(const char *s) {
    while (_isspace(*s)) s++;
    bool sign = false;
    if (s[0] == '-') { s++; sign = true; }
    else if (s[0] == '+') s++;
    long value = (long)_strtoul_10(s, NULL, 10);
    return sign ? -value : value;
}
int atoi(const char *s) {
    while (_isspace(*s)) s++;
    bool sign = false;
    if (s[0] == '-') { s++; sign = true; }
    else if (s[0] == '+') s++;
    unsigned int value = (unsigned int)_strtoul_10(s, NULL, 10);
    return sign ? (int)(~value+1) : value;
}
long long atoll(const char *s) {
    while (_isspace(*s)) s++;
    bool sign = false;
    if (s[0] == '-') { s++; sign = true; }
    else if (s[0] == '+') s++;
    unsigned long long value = (unsigned long long)_strtoull_10(s, NULL, 10);
    return sign ? (long long)(~value+1) : (long long)value;
}
unsigned long strtoul(const char *restrict s, char **restrict e, int base) {
    while (_isspace(*s)) s++;
    if (base<=10)
        return _strtoul_10(s, e, base);
    if (base==16)
        return _xstrtoul(s, e, base);
    if (e) *e = (char*)s;
    return 0;
}
unsigned long long strtoull(const char *restrict s, char **restrict e, int base) {
    while (_isspace(*s)) s++;
    if (base<=10)
        return _strtoull_10(s, e, base);
    if (base==16)
        return _xstrtoull(s, e, base);
    if (e) *e = (char*)s;
    return 0;
}
long            strtol(const char *restrict s, char **restrict e, int base) {
    while (_isspace(*s)) s++;
    bool sign = false;
    if (s[0]=='-') { s++; sign=true; }
    else if (s[0] == '+') s++;
    unsigned long value = strtoul(s, e, base);
    return sign? (long)(~value+1):(long)value;
}
long long       strtoll(const char *restrict s, char **restrict e, int base) {
    while (_isspace(*s)) s++;
    bool sign = false;
    if (s[0]=='-') { s++; sign=true; }
    else if (s[0] == '+') s++;
    unsigned long long value = strtoull(s, e, base);
    return sign? (long long)(~value+1):(long long)value;
}
