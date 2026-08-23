/* Compact regex implementation matching JSON Schema "pattern"
 * (ECMA-262 subset / PCRE-like)
 * \see https://www.w3.org/TR/2004/REC-xmlschema-2-20041028/#regexs
 * \see https://www.pcre.org/original/doc/html/pcresyntax.html
 * \see [RFC9485] I-Regexp: An Interoperable Regular Expression Format (https://www.rfc-editor.org/rfc/rfc9485.html)
 * \see [ECMA-262] ECMAScript® 2026 Language Specification, 17th edition / June 2026 (https://www.ecma-international.org/wp-content/uploads/ECMA-262.pdf)
 *
 * Supported:
 *   . ^ $           (anchors)
 *   * + ?           (quantifiers)
 *   {n} {n,} {n,m}
 *   |               (alternation)
 *   ()              (groups)
 *   [] [^] [a-z]    (character classes)
 *   \d\D\w\W\s\S    (character types)
 *   \. \* \\ etc.   (escaping)
 *
 * CHARACTER TYPES
 *   .          any character except [^\r\n]
 *   \d         decimal digit
 *   \D         non-digit
 *   \w         word character [^\p{P}\p{Z}\p{C}] (all characters except the set of "punctuation", "separator" and "other" characters)
 *   \W         non-word character
 *   \s         whitespace [#x20\t\n\r]
 *   \S         non-whitespace [^\s]
 *   \p{}       unicode character property
 *   \P{}       negative character property
 * Если Юникод выключен, \w эквивалентен классу символов [a-zA-Z0-9_]
 * 
 * QUANTIFIERS
 *   ?          0 or 1, greedy
 *   *          0 or more, greedy
 *   +          1 or more, greedy
 *   {n}        exactly n
 *   {n,m}      at least n, at most m
 *   {n,}       n or more
 *
 * CHARACTER CLASSES
 *   [...]      positive class
 *   [^...]     negative class
 *   [x-y]      range
 *
 * ANCHORS
 *   ^          start of string
 *   $          end of string

Класс может содержать любой валидный utf8 символ,исключая '-','[\]':
CCchar = ( %x00-2C / %x2E-5A ; '.'-'Z' 
 / %x5E-D7FF ; skip surrogate code points
 / %xE000-10FFFF ) / SingleCharEsc

regexp      = branch *( "|" branch )
branch      = *piece
piece       = atom [ quantifier ]
quantifier  = ( "*" / "+" / "?" ) / range
range       = "{" QuantExact [ "," [ QuantExact ] ] "}"
QuantExact  = 1*%x30-39 ; '0'-'9'
atom        = NormalChar / charClass / ( "(" regexp ")" )

charClass   = "." / SingleCharEsc / charClassEsc / charClassExpr
charClassExpr = "[" [ "^" ] ( "-" / CCE1 ) *CCE1 [ "-" ] "]"
NormalChar  = ( %x00-27 / "," / "-" / %x2F-3E ; '/'-'>'
 / %x40-5A ; '@'-'Z'
 / %x5E-7A ; '^'-'z'
 / %x7E-D7FF ; skip surrogate code points
 / %xE000-10FFFF )

Сборка тестирование:
 $ gcc -DTEST_REGEX -o test -I. regex.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <glib.h>

#define UNICODE_VALID(x) ((x) < 0x110000 && (((x) & 0xFFFFF800) != 0xD800))
/* 0000 0000-0000 007F | 0xxxxxxx
   0000 0080-0000 07FF | 110xxxxx 10xxxxxx
   0000 0800-0000 FFFF | 1110xxxx 10xxxxxx 10xxxxxx
   0001 0000-0010 FFFF | 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
  -- Определены 17 страниц по 16 бит. */
#define malformed_sequence ~0u
// длина последовательности вычисляется по первому символу
static inline int _utf8_len(uint32_t ch) {
    return __builtin_clz(~(ch<<24));
}
static inline const char* _utf8_next_char(const char* str) {
	uint32_t ch = *(uint8_t*)str;
	return str + (ch >= 0x80?_utf8_len(ch):1);
}
static inline uint32_t _utf8_get(const uint8_t* s, int len) {
    uint32_t ch = s[0] & (0x7F >> len);
    for (int i = 1; i<len; ++i) {
        if ((s[i] & 0xC0) != 0x80) {
            ch = malformed_sequence;
            break;
        }
        ch = (ch<<6) | (s[i] & 0x3F);
    }
    return ch;
}
static uint32_t utf8_get(const char *str, const char **s_next)
{
    const uint8_t *s = (const uint8_t *)str;
    uint32_t ch = s[0];
    if (ch < 0x80) {
        *s_next = str + 1;
    } else {
        int len = _utf8_len(s[0]);
        ch = _utf8_get(s, len);
        *s_next = str + len;
    }
    return ch;
}
static int match_one  (const char *re, const char **re_end, const char *s, const char **s_end);
static int match_group(const char *re, const char **re_end, const char *s, const char **s_end);
static int match_class(const char *re, const char **re_end, unsigned int c);
/* Возвращает 1, если удалось взять следующую альтернативу.
   Продвигает *re_end на начало следующей альтернативы.
   Если альтернатив больше нет — возвращает 0. */
static int match_branch(const char *re, const char **re_end)
{
    int depth = 0;
    while (*re) {
        if (*re == '\\' && re[1]) re++;
        else if (*re == '(') depth++;
        else if (*re == ')') depth--;
        else if (*re == '|' && depth == 0) {
            *re_end = re + 1;          // начало следующей альтернативы
            return 1;
        }
        re++;
    }
    return 0;                         // больше альтернатив нет
}
static int match_string(const char *r, const char *s)
{
    while (*r && *r != '$' && *r != '|') {   // останавливаемся и на '|'
        if (!match_one(r, &r, s, &s))
            return 0;
    }
    return (*r == '\0' || *r == '|' || (*r == '$' && *s == '\0'));
}
/*! \brief экранирование в режиме ASCII
    в режиме unicode могут быть расхождения по выделениям, например пробел 0x00A0
 */
static int match_escape(const char *re, const char **re_end, unsigned int c){
    int ok;
    switch (*re) {
        case 'd': ok =  g_ascii_isdigit(c); break;
        case 'D': ok = !g_ascii_isdigit(c); break;
        case 'w': ok =  (g_ascii_isalnum(c) || c == '_'); break;
        case 'W': ok = !(g_ascii_isalnum(c) || c == '_'); break;
        case 's': ok =  g_ascii_isspace(c); break;
        case 'S': ok = !g_ascii_isspace(c); break;

    /* common escapes */
        case 'n': ok = (c == '\n'); break;
        case 't': ok = (c == '\t'); break;
        case 'r': ok = (c == '\r'); break;
        case 'f': ok = (c == '\f'); break;
        case 'v': ok = (c == '\v'); break;
        case '0': ok = (c == '\0'); break;
    /* literal escaped character */
        default:  ok = (*re == c); break;
    }
    *re_end = re+1;
    return ok;
}
/* ===== публичный API ===== */
int regex(const char *re, const char *s)
{
    do {
        /* текущая альтернатива */
        if (*re == '^') {
            if (match_string(re + 1, s))
                return 1;
        } else {
            const char *p = s;
            do {
                if (match_string(re, p))
                    return 1;
            } while (*p++);
        }
    } while (match_branch(re, &re));
    return 0;
}
static int match_class(const char *re, const char **re_end, unsigned int c)
{
    int inv = 0;
    if (*re == '^') { inv = 1; re++; }

    int ok = 0;
    while (*re && *re != ']') {
        if (re[0] == '\\' && re[1]) {
            re++;
            ok |= match_escape(re, &re, c);
        } else {
            unsigned r = utf8_get(re, &re);
            if (*re == '-' && re[1] && re[1] != ']') {
                unsigned r2 = utf8_get(re+1, &re);
                ok |= (c >= r && c <= r2);
            } else {
                ok |= (r == c);
            }
        }
    }
    if (*re == ']') re++;
    *re_end = re;
    return inv ? !ok : ok;
}
static void quantifiers(const char *re, const char **re_end, int *min, int *max)
{
    switch (*re++) {
    case '*': *min = 0; *max = -1; break;
    case '+': *min = 1; *max = -1; break;
    case '?': *min = 0; *max =  1; break;
    case '{': {
        *min = 0;
        while (isdigit(*re))
            *min = *min * 10 + (*re++ - '0');
        if (*re == ',') {
            re++;
            if (isdigit(*re)) {
                *max = 0;
                while (isdigit(*re))
                    *max = *max * 10 + (*re++ - '0');
            } else 
                *max = -1;          /* {n,} */
        } else 
            *max = *min;            /* {n} */
        if (*re == '}') re++;
    } break;
    default: // нет квантификатора
        *min = 1; *max = 1; 
        --re;
        break;
    }
    *re_end = re;
}
/* ===== один атом + квантификатор ===== */
static int match_one(const char *_re, const char **re_end, const char *s, const char **s_end)
{
    const char *re = _re;
    int min = 1, max = 1;
    int n = 0;
    const char *sp = s;
    do {
        re = _re;                     /* каждый раз начинаем атом заново */
        const char *e = sp;
        unsigned c = utf8_get(sp, &e);
        int ok = 0;
        if (*re == '\\' && re[1]) {
            re++;
            ok = match_escape(re, &re, c);
        } else if (*re == '[') {
            re++;
            ok = match_class(re, &re, c);
        } else if (*re == '(') {
            re++;
            ok = match_group(re, &re, sp, &e);
        } else if (*re == '.') {
            re++;
            ok = (c != 0);
        } else {
            unsigned r = utf8_get(re, &re);
            ok = (r == c && c != 0);
        }
        if (ok) sp = e;
        /* квантификатор смотрим только один раз — после первого атома */
        if (n == 0)
            quantifiers(re, re_end, &min, &max);
        if (!ok) break;
        n++;
        if (c == '\0') break;
    } while (n < max || max < 0);

    *s_end = sp;
    return n >= min;
}
static int match_alt(const char *r, const char *re_end, const char *s, const char **s_end) {
    const char *sp = s;
    while (r < re_end) {            /* -1 из-за ')' */
        if (!match_one(r, &r, sp, &sp))
            return 0;
    }
    *s_end = sp;
    return 1;
}
/*! \brief группа с альтернативами (a|b|c)  */
static int match_group(const char *re, const char **re_end, const char *s, const char **s_end)
{
    const char *alt_start = re;
    int depth = 1;// вложенные скобки
    while (*re && depth) {
        if (*re == '\\' && re[1]) re++;
        else if (*re == '(') depth++;
        else if (*re == ')') depth--;
        else if (*re == '|' && depth == 1) {
            /* пробуем текущую альтернативу */
            if (match_alt(alt_start, re, s, s_end)) {
                /* успешно — пропускаем остаток до закрывающей ')' */
                while (*re && depth) {// поиск закрывающей скобки
                    if (*re == '\\' && re[1]) re++;
                    else if (*re == '(') depth++;
                    else if (*re == ')') depth--;
                    re++;
                }
                *re_end = re;
                return 1;
            }
            alt_start = re + 1;     /* следующая альтернатива */
        }
        re++;
    }
    *re_end = re;
    /* последняя альтернатива (до ')') */
    return match_alt(alt_start, re-1, s, s_end);
}
/* ===== тест ===== */
#ifdef TEST_REGEX
int main(void)
{
 struct { const char *re, *s; int expect; } t[] = {
    // пути
    { "^/dev/[a-zA-Z0-9/_.-]+$", "/dev/gpiochip0", 1 },
    { "^/dev/[a-zA-Z0-9/_.-]+$", "/dev/ttyAML3", 1 },
    { "^/sys/class/pwm/pwmchip[0-9]$", "/sys/class/pwm/pwmchip0", 1 },
    { "^(/[a-zA-Z0-9_-]+|/\\.\\.)+$", "/dev/../etc/passwd", 1 },

    // имена
    { "^[a-zA-Z][a-zA-Z0-9_.+-]*$", "i2c0-soft", 1 },
    { "^[a-zA-Z][a-zA-Z0-9_.+-]*$", "hb.rst", 1 },
    { "^[a-zA-Z][a-zA-Z0-9_.+-]*$", "S19j Hyd", 1 },
    { "^[a-zA-Z][a-zA-Z0-9_.+-]*$", "123abc", 0 },

    // stratum
    { "^stratum\\+tcp://[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}(:[0-9]+)?$", "stratum+tcp://192.168.191.199:3002", 1 },
    { "^stratum\\+tcp://[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}(:[0-9]+)?$", "http://192.168.1.10:3002", 0 },

    // числа
    { "^[0-9]+(\\.[0-9]+)?$", "12.9", 1 },
    { "^[0-9]+(\\.[0-9]+)?$", "350", 1 },
    { "^[0-9]+(\\.[0-9]+)?$", "12.", 0 },

    // gpio списки
    { "^[0-9]+(,[0-9]+)*$", "454,455,456", 1 },
    { "^[0-9]+(,[0-9]+)*$", "447", 1 },
    { "^[0-9]+(,[0-9]+)*$", "454,455,456,", 0 },

    // tty port string
    { "^chain=[0-9]+&baudrate=[0-9]+&stopbits=[0-9]+$", "chain=0&baudrate=115740&stopbits=2", 1 },

    // chip id
    { "^[0-9]{4}$", "1362", 1 },
    { "^[0-9]{4}$", "136", 0 },

    // edge/bias
    { "^(rising|falling|both)$", "falling", 1 },
    { "^(pullup|pulldown|disable)$", "pullup", 1 },

    // старые тесты
    { "^[0-9]+$", "12345", 1 },
    { "^[0-9]+$", "12a45", 0 },
    { "^\\d{3}-\\d{2}$", "123-45", 1 },
    { "^[a-zA-Z_]\\w*$", "_var1", 1 },
    { "^a*b+", "aaabbb", 1 },
    { "^a?b?c?", "ac", 1 },
    { "foo|bar", "bar", 1 },
    { "^[a-z]{2,4}$", "abc", 1 },
    { "^[a-z]{2,4}$", "a", 0 },
    { "^(abc|def)$", "def", 1 },
    { "^(abc|def)$", "ab", 0 },

    { "^(a+)+$", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", 1 },
    { "^(a+)+$", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab", 0 },  // должно быть медленно
    { "(a|a)*b", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaac", 0 },
    { "(x+x+)+y", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxz", 0 },
    { NULL, NULL, 0 }
 };

    for (int i = 0; t[i].re; i++) {
        int r = regex(t[i].re, t[i].s);
        printf("%s\t/%s/  -> %s\n",
               r == t[i].expect ? "OK " : "FAIL",
               t[i].re, r ? "match" : "no");
    }
    return 0;
}
#endif