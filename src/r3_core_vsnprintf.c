/*! \file r3_core_vsnprintf.c
 *  \brief Pure format engine — no I/O, no MCP, no stdio sinks.
 *
 *  ========================================================================
 *  КОНТРАКТ (фиксирован; вывод — только net_printf.c / netd)
 *  ========================================================================
 *  POSIX.1-2024 / ISO C:
 *    int vsnprintf(char *restrict s, size_t n, const char *restrict format, va_list ap);
 *    int  snprintf(char *restrict s, size_t n, const char *restrict format, ...);
 *    int  strfromd(char *restrict s, size_t n, const char *restrict format, double fp);
 *
 *  • Не вызывают write/printf/syscall. Не знают про mcp_printf_handler.
 *  • size==0: в буфер не пишем, возвращаем виртуальную длину (POSIX замер).
 *    buf при size==0 не используем (может быть любым). При size>0 buf валиден
 *    (Ring-3: не проверяем NULL).
 *  • При size>0: завершающий '\\0'.
 *  • Возврат: число символов без '\\0' (ISO C / POSIX virtual length).
 *  • Линкуется в LIB_SRC (можно TEST_PRINTF без netd).
 *  ========================================================================
 */
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>  /* ssize_t */

/*
 * +-----------+-------+-------+--------+------------------------------------+
 * | Data Model|  int  |  long |  long+ |  Platform / ABI constraints        |
 * +-----------+-------+-------+--------+------------------------------------+
 * | ILP32     | 32-bit| 32-bit| 64-bit | armhf, armv7. va_arg(ap, long long)|
 * |           |       |       |        | breaks if size mismatch.           |
 * +-----------+-------+-------+--------+------------------------------------+
 * | LP64      | 32-bit| 64-bit| 64-bit | Linux x86_64, aarch64, riscv64.    |
 * |           |       |       |        | sizeof(long) == sizeof(void*).     |
 * +-----------+-------+-------+--------+------------------------------------+
 * | LLP64     | 32-bit| 32-bit| 64-bit | Windows x64 (_Win64).              |
 * |           |       |       |        | long is 32-bit, %l modifier != ptr |
 * +-----------+-------+-------+--------+------------------------------------+
 *
 * CRITICAL PRECISION CONSTRAINTS:
 * 1. %l modifier: Fetches 32 bits on ILP32/LLP64, but 64 bits on LP64.
 *    For absolute 64-bit portability, MOD_LL (%ll) MUST be used for int64_t.
 * 2. Variadic promotion: 'float' is always promoted to 64-bit 'double' inside
 *    va_list across all models. Register width (32-bit vs 64-bit GPRs) mandates
 *    explicit masking when raw-casting bit representations.
 */

enum { MOD_NO=0, MOD_HH, MOD_H, MOD_L, MOD_LL, MOD_J, MOD_Z, MOD_FP16, MOD_BF16, MOD_HF8 };
// Таблица десятичных степеней для бинарного поиска %e/%E без использования pow()
static const double _pow10_steps[] = {
    1e1, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256
};
// Типы данных для внутреннего трекера аргументов
typedef enum {
    ARG_TYPE_INT,
    ARG_TYPE_LONG, // 32 или 64 бита
    ARG_TYPE_LLONG,// 64 бит
    ARG_TYPE_PTR,
    ARG_TYPE_DOUBLE// 64 бита
} r3_arg_type_t;
/*! Быстрый перевод unsigned long в строку с конца буфера. 
    \return длина строки
 */
#define BBUFSZ 48
// GCC сам превратит деление и остаток на 10 в умножение и сдвиг, надо проверить
static inline int _ul2str(char *buf, char** e, unsigned long val) {
    char *p = buf+BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = (char)(val%10 + '0');
        val /= 10;
    }
    *e = p;
    return buf+BBUFSZ-p;
}
static inline int _ull2str(char *buf, char** e, unsigned long long val) {
    char *p = buf+BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = (char)(val%10 + '0');
        val /= 10;
    }
    *e = p;
    return buf+BBUFSZ-p;
}

// перевод в Hex (для %x, %X и %p)
static const char _hex_digits_lower[] = "0123456789abcdef";
static const char _hex_digits_upper[] = "0123456789ABCDEF";

static inline int _ul2hex(char *buf, char** e, unsigned long val, const char *digits) {
    char *p = buf+BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = digits[val & 0xF];
        val >>= 4;
    }
    *e = p;
    return buf+BBUFSZ-p;
}
static inline int _ull2hex(char *buf, char** e, unsigned long long val, const char *digits) {
    char *p = buf+BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = digits[val & 0xF];
        val >>= 4;
    }
    *e = p;
    return buf+BBUFSZ-p;
}
static inline int _ull2bin(char *buf, char** e, unsigned long long val) {
    char *p = buf + BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = (char)((val & 1) + '0');
        val >>= 1;
    }
    *e = p;
    return buf + BBUFSZ - p;
}
static inline int _ull2oct(char *buf, char** e, unsigned long long val) {
    char *p = buf + BBUFSZ;
    if (val == 0) {
        *--p = '0';
    } else
    while (val > 0) {
        *--p = (char)((val & 7) + '0');
        val >>= 3;
    }
    *e = p;
    return buf + BBUFSZ - p;
}
// parser чисел для разбора индексов позиций (например, "12$")
static inline unsigned long _strtoul( const char *s, const char** e) {
    unsigned long val = 0;
    while (*s >= '0' && *s <= '9') {
        val = val*10 + (*s - '0');
        s++;
    }
    if (e) *e = s;
    return val;
}
static inline size_t _strnlen(const char *str, size_t n) {
	register const char* s = str;
	while (s[0] != '\0' && (n--)) s++;
	return s-str;
}
void *memrchr(const void *m, int c, size_t n) {
	const unsigned char *s = m;
	c = (unsigned char)c;
	while (n--) if (s[n]==c) return (void *)(s+n);
	return 0;
}
void *memchr(const void *src, int c, size_t n) {
	const unsigned char *s = src;
	c = (unsigned char)c;
	for (; n && *s != c; s++, n--);
	return n ? (void *)s : 0;
}
size_t strnlen(const char *s, size_t n) {
	const char *p = memchr(s, 0, n);
	return p ? p-s : n;
}
// Таблица десятичных степеней для Wait-free бинарного поиска %e/%E без pow()
static const double _r3_pow10_steps[] = {
    1e1, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256
};

static int _fmt_float(char *nbuf, char **t_str, double dbl_val, char fmt_type, int precision, int *sign_out) {
    uint64_t v = *(uint64_t*)&dbl_val;
    int sign = (v >> 63) & 1;
    uint64_t mant = v & ((1ULL << 52) - 1);
    uint32_t biased_exp = (uint32_t)((v >> 52) & 0x7FFu);

    *sign_out = sign ? '-' : 0;

    if (precision < 0) precision = 6;
    if (precision > 30) precision = 30; // Защита локального буфера

    char *p = nbuf + BBUFSZ;
    *--p = '\0';

    // ДОМЕН 1: Спецзначения (NaN / Infinity)
    if (biased_exp == 0x7FFu) {
        *t_str = (mant == 0) ? ((fmt_type == 'E' || fmt_type == 'G' || fmt_type == 'F') ? "INF" : "inf") 
                             : ((fmt_type == 'E' || fmt_type == 'G' || fmt_type == 'F') ? "NAN" : "nan");
        if (mant != 0) *sign_out = 0; // Подавляем знак для NaN
        return 3;
    }

    // ДОМЕН 2: Вещественный нуль
    if (biased_exp == 0 && mant == 0) {
        if (fmt_type == 'e' || fmt_type == 'E') {
            *--p = '0'; *--p = '0'; *--p = '+'; *--p = fmt_type;
        }
        if (precision > 0) {
            int f_idx = 0;
            while (f_idx < precision) { *--p = '0'; f_idx++; }
            *--p = '.';
        }
        *--p = '0';
        *t_str = p;
        return (int)(nbuf + BBUFSZ - 1 - p);
    }

    // Масштабирование десятичной экспоненты для %e / %E
    int dec_exp = 0;
    bool is_exp_format = (fmt_type == 'e' || fmt_type == 'E');
    if ((fmt_type == 'g' || fmt_type == 'G') && ((int)biased_exp - 1023 < -4 || (int)biased_exp - 1023 >= 20)) {
        is_exp_format = true;
    }

    if (is_exp_format && dbl_val != 0.0) {
        double abs_val = dbl_val < 0.0 ? -dbl_val : dbl_val;
        if (abs_val >= 10.0) {
            int bit = 8;
            while (bit >= 0) {
                double step = _r3_pow10_steps[bit];
                if (abs_val >= step) { abs_val /= step; dbl_val /= step; dec_exp += (1 << bit); }
                bit--;
            }
        } else if (abs_val < 1.0) {
            int bit = 8;
            while (bit >= 0) {
                double step = _r3_pow10_steps[bit];
                if (abs_val * step < 10.0) { abs_val *= step; dbl_val *= step; dec_exp -= (1 << bit); }
                bit--;
            }
            if (abs_val < 1.0) { dbl_val *= 10.0; dec_exp--; }
        }
        v = *(uint64_t*)&dbl_val;
        mant = v & ((1ULL << 52) - 1);
        biased_exp = (uint32_t)((v >> 52) & 0x7FFu);
    }

    // ИСПРАВЛЕНО: Честное fixed-округление мантиссы +0.5 ULP до битового разделения фаз
    double round_offset = 0.5;
    for (int i = 0; i < precision; i++) round_offset /= 10.0;
    if (dbl_val >= 0.0) dbl_val += round_offset;
    else dbl_val -= round_offset;

    v = *(uint64_t*)&dbl_val;
    mant = v & ((1ULL << 52) - 1);
    biased_exp = (uint32_t)((v >> 52) & 0x7FFu);
    
    // ДОМЕН 3: ТРЕХЗОННЫЙ FIXED КОНВЕЙЕР (Ликвидация UB)
    uint64_t int_part = 0;
    uint64_t frac_part = 0;
    uint64_t shift = 52;

    if (biased_exp == 0) { 
        // Чистый денормал (нормализуем сдвигом влево)
        frac_part = mant;
        shift = 52 + 1022;
        while (!(frac_part & (1ULL << 52))) { frac_part <<= 1; shift--; }
    } else {
        int exp = (int)biased_exp - 1023;
        mant |= (1ULL << 52); // Скрытая единица

        if (exp >= 52) {
            // ЗОНА А: Число полностью целое, дробной части физически нет
            int_part = mant << (exp - 52);
            frac_part = 0;
            shift = 0;
        } else if (exp >= 0) {
            // ЗОНА Б: Стандартное разделение (0 <= exp < 52)
            int_part = mant >> (52 - exp);
            frac_part = mant & ((1ULL << (52 - exp)) - 1);
            shift = 52 - exp;
        } else {
            // ЗОНА В: Число строго меньше 1.0 (exp < 0)
            int_part = 0;
            frac_part = mant;
            shift = 52 + (-exp);
        }
    }

    // --- Математическое округление (+0.5 ULP на границе точности) ---
    if (precision >= 0 && shift > 0) {
        uint64_t round_mult = 1;
        for (int i = 0; i < precision; i++) round_mult *= 10;
        
        // Умножаем дробь на множитель точности, делим на shift и проверяем остаток бита
        uint64_t scaled_frac = (frac_part * round_mult);
        uint64_t half = 1ULL << (shift - 1);
        
        if ((scaled_frac & ((1ULL << shift) - 1)) >= half) {
            frac_part += (1ULL << shift) / round_mult;
            // Если дробная часть переполнилась, переносим единицу в целую часть
            if (shift < 64 && (frac_part >> shift) > 0) {
                int_part += (frac_part >> shift);
                frac_part &= ((1ULL << shift) - 1);
            }
        }
    }

    // Сборка научной экспоненты хвоста
    if (is_exp_format) {
        unsigned int abs_dec = dec_exp < 0 ? -dec_exp : dec_exp;
        if (abs_dec == 0) { *--p = '0'; *--p = '0'; }
        else {
            int dc = 0;
            while (abs_dec > 0) { *--p = (char)((abs_dec % 10) + '0'); abs_dec /= 10; dc++; }
            if (dc == 1) *--p = '0';
        }
        *--p = (dec_exp < 0) ? '-' : '+'; *--p = (fmt_type == 'G' || fmt_type == 'E') ? 'E' : 'e';
    }

    // Вывод дробной части умножением на 10
    if (precision > 0 && shift > 0) {
        char frac_buf[BBUFSZ];
        int f_idx = 0;
        while (f_idx < precision) {
            frac_part *= 10;
            frac_buf[f_idx++] = (char)((frac_part >> shift) + '0');
            frac_part &= ((1ULL << shift) - 1);
        }
        int copy_idx = f_idx;
        while (copy_idx > 0) *--p = frac_buf[--copy_idx];
        *--p = '.';
    } else if (precision > 0) {
        // Если shift == 0 (очень большое целое число), дробь строго забивается нулями
        int f_idx = 0;
        while (f_idx < precision) { *--p = '0'; f_idx++; }
        *--p = '.';
    }

    // Вывод целой части
    if (int_part == 0) {
        *--p = '0';
    } else {
        while (int_part > 0) {
            *--p = (char)((int_part % 10) + '0');
            int_part /= 10;
        }
    }

    *t_str = p;
    return (int)(nbuf + BBUFSZ - 1 - p);
}
// Макросы оптимизации ветвлений компилятора
#ifndef _likely
#define _likely(x)      __builtin_expect(!!(x), 1)
#endif
#ifndef _unlikely
#define _unlikely(x)    __builtin_expect(!!(x), 0)
#endif

/**
 * @brief Высокопроизводительный форматировщик шестнадцатеричной плавающей точки (%a / %A).
 * @note Соответствует ISO C23 / POSIX.1-2024. Полностью избавлен от циклов поиска и стековых буферов.
 * 
 * @param nbuf       Стековый локальный буфер сборки воркера (размер >= 32).
 * @param t_str      Выходной указатель на фактическое начало строки в буфере.
 * @param dval       Исходное форматируемое число double.
 * @param fmt_type   Символ спецификатора ('a' или 'A').
 * @param precision  Заданная точность вывода дробной части (-1 для авто-выбора).
 * @param sign_out   Выходной указатель для фиксации знака ('-' или 0).
 * @return int       Полная виртуальная длина сгенерированного токена в байтах.
 */
static int _fmt_hex_float(char *nbuf, char **t_str, double dval, char fmt_type, int precision, int *sign_out) {
    uint64_t bits;
    __builtin_memcpy(&bits, &dval, sizeof(uint64_t));

    // Извлекаем три жесткие битовые зоны IEEE-754
    uint64_t mant = bits & 0x000FFFFFFFFFFFFFULL;          // Младшие 52 бита
    uint32_t biased_exp = (uint32_t)((bits >> 52) & 0x7FFu); // 11 бит порядка
    int sign = (int)(bits >> 63);                           // 63-й бит знака

    *sign_out = sign ? '-' : 0;

    // Запись идет строго справа налево от конца буфера nbuf
    char *p = nbuf + BBUFSZ;
    *--p = '\0';

    // Битовая маска для выбора регистра 'x'/'X' и 'p'/'P' без ветвления
    char case_mask = (char)(fmt_type & 0x20);
    const char *hex_digits = case_mask ? "0123456789abcdef" : "0123456789ABCDEF";

    // ========================================================================
    // 1. КРАЙНИЕ И СПЕЦИАЛЬНЫЕ СОСТОЯНИЯ (NaN / Inf)
    // ========================================================================
    if (__builtin_expect(biased_exp == 0x7FFu, 0)) {
        const char *spec_str = (mant != 0) ? (case_mask ? "nan" : "NAN") : (case_mask ? "inf" : "INF");
        *--p = spec_str[2]; *--p = spec_str[1]; *--p = spec_str[0];
        *t_str = p;
        return 3;
    }

    // ========================================================================
    // 2. ФИНИТНАЯ ЛОГИКА: Вещественный ноль ИЛИ Субнормали (Subnormal -> 0.0)
    // ========================================================================
    if (__builtin_expect(biased_exp == 0, 0)) {
        *--p = '0'; *--p = '+'; *--p = (char)(case_mask | 'P');
        
        int zero_precision = (precision >= 0) ? precision : 1;
        if (zero_precision > 12) zero_precision = 12; // Защита nbuf
        
        if (zero_precision > 0) {
            while (zero_precision-- > 0) *--p = '0';
            *--p = '.';
        }
        *--p = '0'; *--p = (char)(case_mask | 'X'); *--p = '0';
        *t_str = p;
        return (int)(nbuf + BBUFSZ - 1 - p);
    }

    // ========================================================================
    // 3. ОСНОВНОЙ КОНВЕЙЕР: Нормализованные числа (100% Битовая точность)
    // ========================================================================
    int format_exp = (int)biased_exp - 1023;

    // --- Запись двоичной экспоненты p[+-]exp ---
    int abs_exp = format_exp < 0 ? -format_exp : format_exp;
    if (abs_exp == 0) {
        *--p = '0';
    } else {
        while (abs_exp > 0) {
            *--p = (char)('0' + (abs_exp % 10));
            abs_exp /= 10;
        }
    }
    *--p = (format_exp < 0) ? '-' : '+';
    *--p = (char)(case_mask | 'P');

    // --- Аппаратный бесцикловый расчет значащего окна мантиссы ---
    int active_nibbles = 13;

    if (precision >= 0) {
        active_nibbles = precision > 13 ? 13 : precision;
        
        // Дозапись нулей в правый хвост строки, если запрошенная точность избыточна
        if (precision > 13) {
            int extra_zeros = precision - 13;
            if (extra_zeros > 10) extra_zeros = 10;
            while (extra_zeros-- > 0) *--p = '0';
        }
    } else {
        active_nibbles = mant?13 -(__builtin_ctzll(mant) >> 2): 0;
    }

    // Прямая посимвольная выборка нибблов из val справа налево в буфер nbuf
    // Сразу смещаем сетку мантиссы, полностью отсекая хвостовые нули на битовом уровне
    uint64_t val = mant >> ((13 - active_nibbles) * 4);
    
    for (int i = 0; i < active_nibbles; i++) {
        *--p = hex_digits[val & 0xFu];
        val >>= 4;
    }

    // Вывод разделительной точки при наличии дробной части
    if (active_nibbles > 0) {
        *--p = '.';
    }

    // --- Запись префиксов и ведущей единицы ---
    *--p = '1'; // Неявная скрытая единица IEEE-754 нормализованного double
    *--p = (char)(case_mask | 'X');
    *--p = '0';

    *t_str = p;
    return (int)(nbuf + BBUFSZ - 1 - p);
}
/**
 * \brief Безопасное форматирование вещественного числа типа double в строковый буфер фиксированной длины.
 *
 * Функция выполняет изолированную конвертацию числа с плавающей запятой `fp` в текстовый вид 
 * согласно спецификатору `format`. Принимает строго ограниченный размер буфера `n`, гарантируя 
 * защиту от Buffer Overflow.
 *
 * \param[out] s       Указатель на целевой байтовый массив для записи (restrict).
 * \param[in]  n       Физический размер выделенного буфера в байтах (включая место под '\0').
 * \param[in]  format  Строка формата (разрешены только спецификаторы double: %a, %A, %e, %E, %f, %F, %g, %G).
 * \param[in]  fp      Преобразуемое число двойной точности (double).
 * 
 * \return Количество символов, которое было бы записано, если бы размер буфера `n` был достаточно велик 
 *         (не включая терминирующий null-символ).
 * 
 * \note   **Критерий успешности записи (ISO C11 / POSIX):**
 *         Вывод, завершающийся символом '\0', считается полностью и без искажений записанным в буфер 
 *         **только в том случае, если возвращаемое значение является неотрицательным и строго меньше `n`**.
 *         Если возвращаемое значение >= `n`, это гарантирует, что буфер был переполнен, а строка усечена.
 * 
 * \see _string_append_len
 */
int strfromd(char *restrict s, size_t n, const char *restrict format, double fp) {
    if (s == NULL || n == 0 || format == NULL || format[0] != '%') return -1;
    const char *fmt = format + 1;
    int precision = -1;
    if (*fmt == '.')
        precision = _strtoul(fmt+1, &fmt);
    
    char fmt_type = *fmt;
    char caps_fmt = (char)(fmt_type & ~0x20); // Быстрый перевод в верхний регистр
    char nbuf[BBUFSZ]; // Единый стековый буфер сборки (BBUFSZ = 32)
    char *t_str = NULL;
    int sign_char = 0;
    int len = 0;
    // Диспетчеризация конвейера (is_hex компилируется в плоский регистровый флаг)
    if (caps_fmt == 'A') {
        len = _fmt_hex_float(nbuf, &t_str, fp, fmt_type, precision, &sign_char);
    } else 
    if ((unsigned)(caps_fmt - 'E') <= (unsigned)('G' - 'E')) {
        len = _fmt_float(nbuf, &t_str, fp, fmt_type, precision, &sign_char);
    } else
        return 0;
    if (sign_char)
        nbuf[BBUFSZ - ++len] = (char)sign_char;
#if 0
    size_t copy_len = (len < n) ? len : (n - 1);
    if (n>0 && s){// если есть куда писать
        __builtin_memcpy(s, &nbuf[BBUFSZ - len], copy_len);
        s[copy_len] = '\0';
    }
#else
    /* ISO: полный вывод только если return < n */
    if (n > 0 && s) {
        int copy_len = (size_t)len < n? len : n - 1;
        if (copy_len>0)
            __builtin_memcpy(s, &nbuf[BBUFSZ - len], copy_len);
        s[copy_len] = '\0';
    }
#endif
    return len; // Возвращает полную длину, которая была бы записана (Virtual Length)
}

int strfromf(char *restrict s, size_t n, const char *restrict format, float fp) {
    return strfromd(s, n, format, (double)fp);
}
extern long  g_utf8_strlen (const char *p, ssize_t max);
int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap) {
    char *dst = NULL;
    char *end = NULL;
    if (size > 0) {
        dst = buf;
        end = buf + size - 1; /* place for guaranteed '\0' */
    }
    int total = 0; /* POSIX virtual length (excl. NUL); write only while dst < end */

    while (*fmt) {
        if (*fmt != '%') {
            if (dst < end) *dst++ = *fmt;
            total++;
            fmt++;
            continue;
        }
        fmt++; // Пропускаем '%'
        
        // 1. Разбор флагов (+, -, 0)
        bool flag_plus = false, flag_minus = false, flag_zero = false, 
            flag_space = false, flag_altform = false, flag_sep = false;
        while (*fmt) {// тут может быть другая структура
            // можно нераспознанный символ использовать как разделитель разрядов
            if (*fmt == '+') flag_plus = 1;
            else if (*fmt == '-') flag_minus = 1;
            else if (*fmt == '0') flag_zero = 1;
            else if (*fmt == '#') flag_altform = 1;
            else if (*fmt == ' ') flag_space = 1;
            else if (*fmt == '\'') flag_sep = 1; // разделитель 
            else break;
            fmt++;
        }
        // Позиционный индекс текущего токена n$
        unsigned arg_pos = 0;// нумерация от 1...
        unsigned n = _strtoul(fmt, &fmt);
        if (n > 0 && *fmt == '$') {
            arg_pos = n;
            fmt++; // Пропускаем '$'
            n = 0;
        }
        // 2. Разбор ширины поля (Width)
        int width = 0;
        if (*fmt == '*') {
            width = va_arg(ap, int);
            if (width < 0) {
                flag_minus = 1; // Отрицательная ширина превращается во флаг левого выравнивания
                width = ~width+1;
            }
            fmt++;
        } else {
            if (arg_pos) {
                width = _strtoul(fmt, &fmt);
            } else
                width = n;
        }

        // 3. Разбор точности (Precision)
        int precision = -1;
        if (*fmt == '.') {
            fmt++;
            if (*fmt == '*') {
                precision = va_arg(ap, int);
                fmt++;
            } else
                precision = _strtoul(fmt, &fmt);
        }

        // 4. Разбор модификаторов длины (%z, %ll, %l, %j, %h, %hh)
        int modifier = MOD_NO;
        if (*fmt == 'z') {
            modifier = MOD_Z;
            fmt++;
        } else if (*fmt == 'l') {
            fmt++;
            if (*fmt == 'l') {
                modifier = MOD_LL;
                fmt++;
            } else {
                modifier = MOD_L;
            }
        } else if (*fmt == 'h') {
            fmt++;
            if (*fmt == 'h') {
                modifier = MOD_HH;
                fmt++;
            } else {
                modifier = MOD_H;
            }
        } else if (*fmt == 'j') {
            modifier = MOD_J;
            fmt++;
        }
        

        // 5. Конвейер обработки спецификаторов типов данных
        char nbuf[BBUFSZ]; // Локальный буфер сборки на стеке воркера
        char* s = nbuf;
        int len = 0;
        int ulen = 0;
        int is_numeric = 0;
        int sign_char = 0;

        switch (*fmt) {
            case 'c': {
                s[0] = (char)va_arg(ap, int);
                len = 1;
            } break;
            case 's': {
                s = va_arg(ap, char *);
                if (s == NULL) s = "(null)";
                len = _strnlen(s, precision);
                ulen = g_utf8_strlen(s, precision);
            } break;
            case 'b':
            case 'B': 
            {
                unsigned long long val;
                if (modifier == MOD_LL || modifier == MOD_J) val = va_arg(ap, unsigned long long);
                else if (modifier == MOD_L) val = va_arg(ap, unsigned long);
                else if (modifier == MOD_Z) val = va_arg(ap, size_t);
                else if (modifier == MOD_H) val = (unsigned short)va_arg(ap, unsigned int);
                else if (modifier == MOD_HH) val = (unsigned char)va_arg(ap, unsigned int);
                else val = va_arg(ap, unsigned int);

                // Вызываем наш неблокирующий двоичный генератор
                len = _ull2bin(nbuf, &s, val);
                // Обработка префикса альтернативной формы 0b / 0B по стандарту C23
                if (flag_altform && val != 0) {
                    *--s = *fmt;   // 'b' или 'B'
                    *--s = '0';    // '0'
                    len += 2;
                }
                is_numeric = 1;
            } break;
            case 'd':
            case 'i': {
                long long val;
                if (modifier == MOD_LL || modifier == MOD_J) val = va_arg(ap, long long);
                else if (modifier == MOD_L) val = va_arg(ap, long);
                else if (modifier == MOD_Z) val = va_arg(ap, ssize_t);
                else if (modifier == MOD_H) val = (short)va_arg(ap, int);
                else if (modifier == MOD_HH) val = (signed char)va_arg(ap, int);
                else val = va_arg(ap, int);

                if (val < 0) {
                    sign_char = '-';
                    val = ~val +1;
                } else if (flag_plus) {
                    sign_char = '+';
                }
                len = _ull2str(s, &s, (unsigned long long)val);
                is_numeric = 1;
            } break;
            case 'u': {
                unsigned long long val;
                if (modifier == MOD_LL || modifier == MOD_J) val = va_arg(ap, unsigned long long);
                else if (modifier == MOD_L) val = va_arg(ap, unsigned long);
                else if (modifier == MOD_Z) val = va_arg(ap, size_t);
                else if (modifier == MOD_H) val = (unsigned short)va_arg(ap, unsigned int);
                else if (modifier == MOD_HH) val = (unsigned char)va_arg(ap, unsigned int);
                else val = va_arg(ap, unsigned int);

                len = _ull2str(s, &s, val);
                is_numeric = 1;
            } break;
            case 'o': {
                unsigned long long val;
                if (modifier == MOD_LL || modifier == MOD_J) val = va_arg(ap, unsigned long long);
                else if (modifier == MOD_L) val = va_arg(ap, unsigned long);
                else if (modifier == MOD_Z) val = va_arg(ap, size_t);
                else if (modifier == MOD_H) val = (unsigned short)va_arg(ap, unsigned int);
                else if (modifier == MOD_HH) val = (unsigned char)va_arg(ap, unsigned int);
                else val = va_arg(ap, unsigned int);

                len = _ull2oct(s, &s, val);
                is_numeric = 1;
            } break;
            case 'x':
            case 'X':
            {
                unsigned long long val;
                if (modifier == MOD_LL || modifier == MOD_J) val = va_arg(ap, unsigned long long);
                else if (modifier == MOD_L) val = va_arg(ap, unsigned long);
                else if (modifier == MOD_Z) val = va_arg(ap, size_t);
                else if (modifier == MOD_H) val = (unsigned short)va_arg(ap, unsigned int);
                else if (modifier == MOD_HH) val = (unsigned char)va_arg(ap, unsigned int);
                else val = va_arg(ap, unsigned int);

                const char *hex_digits = (*fmt == 'x') ? _hex_digits_lower : _hex_digits_upper;
                len = _ull2hex(s, &s, val, hex_digits);
                if (flag_altform && val != 0) {
                    *--s = *fmt;   // 'x' или 'X'
                    *--s = '0';    // '0'
                    len += 2;
                }
                is_numeric = 1;
            } break;
            case 'p': {
                uintptr_t val = (uintptr_t)va_arg(ap, void *);
                #if (__SIZEOF_LONG__==__SIZEOF_POINTER__)// зависит от разрядности 
                    len = _ul2hex(s, &s, val, _hex_digits_lower);
                #else // LLP64
                    len = _ull2hex(s, &s, val, _hex_digits_lower);
                #endif
                *--s = 'x';
                *--s = '0';
                len+=2;
                is_numeric = 1;
            } break;
            case 'a':
            case 'A': {
                double val = va_arg(ap, double);
                len = _fmt_hex_float(s, &s, val, *fmt, precision, &sign_char);
                if (sign_char == 0 && flag_plus) sign_char = '+';
                is_numeric = 1;
            } break;
            case 'e':
            case 'E':
            case 'g': 
            case 'G': 
            case 'f': 
            case 'F': 
            {
                double val = va_arg(ap, double);
                len = _fmt_float(s, &s, val, *fmt, precision, &sign_char);
                if (sign_char == 0 && flag_plus) sign_char = '+';
                is_numeric = 1;
            } break;
            case '%':
            default: {
                *s = *fmt;
                len = 1;
                break;
            }
        }
        fmt++;

        // 6. Форматированный вывод токена с учетом отступов (Padding)
        int padding = width - (ulen?ulen:len) - (sign_char ? 1 : 0);
        if (padding < 0) padding = 0;

        /* padding / body: always count total; write only if dst < end */
        if (!flag_minus && flag_zero && is_numeric) {
            if (sign_char) {
                if (dst < end) *dst++ = (char)sign_char;
                total++;
                sign_char = 0;
            }
            while (padding-- > 0) {
                if (dst < end) *dst++ = '0';
                total++;
            }
        }

        if (!flag_minus) {
            while (padding-- > 0) {
                if (dst < end) *dst++ = ' ';
                total++;
            }
        }

        if (sign_char) {
            if (dst < end) *dst++ = (char)sign_char;
            total++;
        }

        for (int k = 0; k < len; k++) {
            if (dst < end) *dst++ = s[k];
            total++;
        }

        if (flag_minus) {
            while (padding-- > 0) {
                if (dst < end) *dst++ = ' ';
                total++;
            }
        }
    }

    if (size > 0)
        *dst = '\0';
    return total; /* virtual length excl. NUL */
}
