#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

static const double _pow10[] = {
    1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,
    1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20
};
double strtod(const char *restrict s, char **restrict e) {
    if (!s) {
        if (e) *e = NULL;
        return 0.0;
    }

    // 1. Пропускаем пробельные символы (POSIX)
    while (*s == ' ' || (*s >= '\t' && *s <= '\r')) {
        s++;
    }

    // 2. Обрабатываем знак числа
    bool sign = false;
    if (*s == '-') {
        sign = true;
        s++;
    } else if (*s == '+') {
        s++;
    }

    // 3. Парсим целую часть числа
    double value = 0.0;
    const char *start = s;
    
    while (*s >= '0' && *s <= '9') {
        value = value * 10.0 + (*s - '0');
        s++;
    }

    // 4. Парсим дробную часть числа
    if (*s == '.') {
        s++;
        double fraction = 1.0;
        while (*s >= '0' && *s <= '9') {
            fraction *= 0.1;
            value += (*s - '0') * fraction;
            s++;
        }
    }

    // Если не распарсено ни одной цифры, откатываем указатель
    if (s == start || (*s == '.' && s == start + 1)) {
        if (e) *e = (char*)s;
        return 0.0;
    }

    // 5. Обрабатываем экспоненциальную форму (e/E)
    if (*s == 'e' || *s == 'E') {
        const char *exp_start = s;
        s++;
        
        bool exp_sign = false;
        if (*s == '-') {
            exp_sign = true;
            s++;
        } else if (*s == '+') {
            s++;
        }

        if (*s >= '0' && *s <= '9') {
            unsigned int exp_val = 0;
            while (*s >= '0' && *s <= '9') {
                if (exp_val < 400) { // Защита от бесконечного переполнения
                    exp_val = exp_val * 10 + (*s - '0');
                }
                s++;
            }

            if (exp_val > 0) {
                double scale = 1.0;
                unsigned int rem_exp = exp_val;
                while (rem_exp > 20) {
                    scale *= _pow10[20];
                    rem_exp -= 20;
                }
                scale *= _pow10[rem_exp];

                if (exp_sign) {
                    value /= scale;
                } else {
                    value *= scale;
                }
            }
        } else {
            s = exp_start; // Откат, если после e/E нет цифр
        }
    }

    if (e) *e = (char*)s;
    return sign ? -value : value;
}
double atof(const char *s) {
    return strtod(s, NULL);
}
float strtof(const char *restrict s, char **restrict e) {
    return (float)strtod(s, e);
}
