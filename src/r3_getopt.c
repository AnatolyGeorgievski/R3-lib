#include <stdint.h>
#include <stddef.h>

// Глобальные переменные контекста согласно стандарту POSIX
char *optarg = NULL;
int optind   = 1;
int opterr   = 1;
int optopt   = 0;

/**
 * @brief Локальный поиск символа в строке (замена strchr)
 */
static inline const char *_strchr(const char *s, int c) {
    while (*s) {
        if (*s == (char)c) return s;
        s++;
    }
    return NULL;
}

/**
 * @brief Стандартная функция разбора коротких флагов командной строки.
 */
int getopt(int argc, char * const argv[], const char *optstring) {
    // Внутренний статический указатель для обработки сгруппированных флагов (например, -ao)
    static const char *next_char = NULL;

    if (optind >= argc || !argv[optind]) return -1;

    if (next_char == NULL || *next_char == '\0') {
        const char *s = argv[optind];
       
        // Опция обязана начинаться с дефиса '-' и не быть одиночным дефисом
        if (s == NULL || s[0] != '-' || s[1] == '\0') 
            return -1;
        // Если встретили специальный маркер "--", это явный конец всех опций
        if (s[1] == '-' && s[2] == '\0') {
            optind++;
            return -1;
        }
        // Встаем на первый символ флага (сразу за дефисом)
        next_char = &s[1];
    }
    // Считываем текущий символ опции
    optopt = (uint8_t)*next_char++;
   
    // Ищем символ флага в строке допустимых опций optstring
    const char *p = _strchr(optstring, optopt);
    if (p == NULL || optopt == ':') {
        // Опция не распознана
        if (*next_char == '\0')
            optind++;
        return '?';
    }

    // Проверяем, требует ли опция аргумента (наличие двоеточия ':' следом)
    if (p[1] == ':') {
        if (*next_char != '\0') {
            // Сценарий А: Аргумент прижат к флагу (например, -oarg)
            optarg = (char *)next_char;
            optind++;
        } else {
            // Сценарий Б: Аргумент идет через пробел (например, -o arg)
            optind++;
            if (optind >= argc || !argv[optind]) {
                // Если аргумент пропущен, проверяем первый символ optstring
                optarg = NULL;
                if (optstring[0] == ':') {
                    return ':'; // Сигнализируем о пропущенном операнде
                }
                return '?';
            }
            optarg = argv[optind];
            optind++;
        }
        // Сбрасываем каретку сгруппированных флагов, так как аргумент сожрал остаток строки
        next_char = NULL;
    } else {
        // Опция без аргумента. Если это был последний флаг в группе, двигаем optind
        if (*next_char == '\0')
            optind++;
    }

    return optopt;
}
