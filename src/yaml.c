/*!
Тестирование 
 $ gcc -DTEST_YAML -o test yaml.c -I. r3_string.c r3_slice.c r3_file.c
 $ ./test | jq
 $ ./test | jq | cksum
 */

#include <glib.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "iot_objects.h"

#define _NS _(binary),_(bool),_(float),_(int),_(map),_(null),_(sdnv),_(seq),_(str),_(uint)
#define _(n) _YAML_TAG_##n
enum _type_ids { _NS, _YAML_TAG_COUNT };
#undef _
#define _(n) #n

#define TAG(n) [_YAML_TAG_##n]
static const char*  _type_names[_YAML_TAG_COUNT] = { _NS };
static const int8_t _type_map[_YAML_TAG_COUNT] = {
    TAG(map) = _TYPE_ARRAY| _TYPE_STRU,// структурированный тип
    TAG(seq) = _TYPE_ARRAY| _TYPE_TSTR,// перечисление строк
    TAG(null)  = _TYPE_NULL,
    TAG(bool)  = _TYPE_BOOL,
    TAG(uint)  = _TYPE_UINT,// unsigned int
    TAG(int)   = _TYPE_SINT,// signed int
    TAG(sdnv)  = _TYPE_SDNV,// OID
    TAG(float) = _TYPE_REAL,
    TAG(binary)= _TYPE_BSTR,// base-64 encoded binary string
    TAG(str)   = _TYPE_TSTR,// utf-8 text string
};
/*! \brief Поиск идентификатора в отсортированном массиве 
 */
static int _bsearch(const char* key, int key_len, const char *base[], int num){
	int l = 0, u = num, mid;
	while (l < u) {
		mid = (l + u)>>1;
		register int result = strncmp(key, base[mid], key_len);
		if (result < 0)
			u = mid;
		else if (result > 0)
			l = mid+1;
		else
			return mid+1;
	}
	return l;
}
static int yaml_tag(const char* s, const char** e) {
    const char* key = s;
    while(g_ascii_isalpha(s[0])) s++;
    *e = s[0]==' '?s+1:s;
    return _bsearch(key, s - key, _type_names, _YAML_TAG_COUNT);
}

static bool yaml_comment(const char* s, const char** e, int depth);

static int _offset(const char* s, const char**e, int depth) {
    if (s[0]!='\n') return 1;
    s++; 
    while(depth>0 && s[0]==' ' && s[1]==' ') {
        s+=2, depth--;
    }
    if (depth==0) *e = s;

    return depth==0;
}
static void yaml_string(GString* buf, const char * s, const char** tail, int depth)
{
    char sep = *s++;
    const char* str;
    g_string_append_c(buf, '"');
    do {
        str = s;
        if (buf->str[buf->len-1]!='"')
            g_string_append_len(buf, "\\n", 2); 
        while (s[0]!='\0' && s[0]!=sep && s[0]!='\n') s++;
        g_string_append_len(buf, str, s - str); 
        if (s[0]==sep) {s++; break;}

    } while (_offset(s, &s, depth));
    g_string_append_c(buf, '"');
    // yaml_comment(s, &s, depth);
    while (s[0]!='\n' && s[0]!='\0') s++;
    *tail = s;
}
static void yaml_single_quoted_string(GString* buf, const char * s, const char** tail, int depth)
{
    char sep = *s++;
    const char* str;
    g_string_append_c(buf, '"');
    do {
        str = s;
        while (s[0]!='\0' && s[0]!=sep && s[0]!='\n') s++;
        g_string_append_len(buf, str, s - str); 
        if (s[0]==sep && s[1]==sep) {s+=2; // double single-quoted ('')
        } else
        if (s[0]==sep) 
            if (s[1]==sep) {
                s+=2;
                g_string_append_c(buf, '\''); 
            } else {
                s++; 
                break;
            }
    } while (_offset(s, &s, depth));
    g_string_append_c(buf, '"');
    // yaml_comment(s, &s, depth);
    while (s[0]!='\n' && s[0]!='\0') s++;
    *tail = s;
}

/*! копировать строки сохраняя форматирование, многострочный текст
 */
static void yaml_text(GString* buf, const char * s, const char** tail, int depth, bool preformatted)
{
    int fold = 0;
    while (_offset(s, &s, depth))
    {
        if (fold) {// сжимает пробелы при сшивании строк в режиме !preformatted
            char ch = buf->str[buf->len-1];
            if (ch!=' ') g_string_append_c(buf, ' ');
            fold = 0;
        }

        size_t len = strcspn(s, "\n\"\\");// escaped chars (https://yaml.org/spec/1.2.2/): \0\ \"\a\b\e\f\n\r\t\v\x00\u0000\U000000
        g_string_append_len(buf, s, len); 
        s+=len;
        if (s[0] == '"' || s[0] == '\\') {
            g_string_append_c(buf, '\\');
            g_string_append_c(buf, *s++);
        }
        if (s[0]=='\n') {
            if (preformatted) {
                while (s[1]=='\n') {
                    s++;
                    g_string_append_len(buf, "\\n",2);
                }
                g_string_append_len(buf, "\\n",2);
            } else 
                if (s[1]=='\n') {
                    do {
                        s++;
                        g_string_append_len(buf, "\\n",2);
                    } while (s[1]=='\n');
                } else
                    fold = 1;// проверить пробелы на следующем цикле
        } else
        if (s[0]=='\0') break;
    }
    *tail = s;
}

/*! \brief 
    \note  Ключ должен быть уникальным в пределах коллекции
    \note  Ключ без кавычек не может начинаться со следующих символов, так как они зарезервированы для синтаксиса YAML :
  ! (тег), & (якорь), * (ссылка на якорь), | или > (блочные скаляры)
  , (разделитель в inline-коллекциях) 
  % (директива), @ или ` (зарезервировано для будущих версий YAML)
  
  ? явное указание на ключ
  & якорь (anchor)
  : значение
  # комментарий

  #$%()+-./:<=>[\]^_{} -- надо задать класс первый символ строке

 */
static bool yaml_key(GString * buf, const char* s, const char** e, int depth){
    while (s[0]==' ' && s[1]==' ') {// отступ
        s+=2;
    }
    while (s[0]=='-' && s[1]==' ') {// начало seq, может иметь вложения
        s+=2;
    }
    if (s[0]=='?' && s[1]==' ') {// начало map, ключ
        s+=2;
    }
    if (s[0]=='\'') {
        yaml_single_quoted_string(buf, s, e, depth);
    } else 
    if (s[0]=='"') {
        yaml_string(buf, s, e, depth);
    } else 
    if (g_ascii_isalpha(s[0]) || s[0]=='$' || s[0]=='_' || s[0]=='/') {
        // 
        while(s[0]!='\n' && s[0]!='\0'){
            if (s[0]==':' && (s[1]==' ' || s[1]=='\n')) break;// найден конец
            if (s[0]==' ') while(s[1]==' ') s++; // пропуск пробелов, не копируем

        }
    } 
    return true;
}
/*! \brief выделяет коммент до конца строки 
    между значением и комментарием должен быть пробел иначе оно слипается
 */
static bool yaml_comment(const char* s, const char** e, int depth){
    while(g_ascii_isspace(s[0])) s++;
    if (*s++!='#') return false;
    while(s[0]!='\n' && s[0]!='\0') s++;
    *e = s;
    return true;
}
/*!

Цвет текста (30–37) и яркий текст (90–97)
Цвет        Обычный     Яркий
Чёрный      \033[30m    \033[90m
Красный     \033[31m    \033[91m
Зелёный     \033[32m    \033[92m
Жёлтый      \033[33m    \033[93m
Синий       \033[34m    \033[94m
Пурпурный   \033[35m    \033[95m
Голубой     \033[36m    \033[96m
Белый       \033[37m    \033[97m

Коды стилей можно комбинировать с цветом через точку с запятой ; (например, \033[1;31m — жирный красный).
\033[0m — Сброс всех атрибутов (обязателен в конце строки)
\033[1m — Жирный (Bold) или повышенная яркость
\033[2m — Блеклый (Dim / полужирный)
\033[3m — Курсив (Italic) — поддерживается не всеми терминалами
\033[4m — Подчёркнутый (Underline)
\033[5m — Мигающий (Blink)
\033[7m — Инверсия (Reversed / меняет местами цвет текста и фона)

    \see json_format(..., highlight)
*/
static int has_offset(const char* s, const char**e, int depth) {
    if (s[0]!='\n') return 0;
    while (s[0]=='\n') s++; 
    while(depth>0 && s[0]==' ' && s[1]==' ') {
        s+=2, depth--;
    }
    if (depth==0) *e = s;

    return depth==0;
}
int yaml_highlight(GString* buf, const char* s, const char** e, int depth, bool highlight){
    const char* key= NULL;
    const char* value= NULL;
    const char* comment= NULL;
    int offset = 0;// вложенность
    int array = 0;// вложенность
    const char* str = s;
    while (s[0]==' ' && s[1]==' ') { s+=2; offset++; }
    while (s[0]=='-' && s[1]==' ') { s+=2; array++; }
    if (s>str) {
        g_string_append_len(buf, str, s - str);
    }

    size_t len = strcspn(s, ":\n");
    if (len>0 && s[len] == ':') {// содержит key
        if (highlight) g_string_append(buf, "\e[32m");
        g_string_append_len(buf, s, len);
        if (highlight) g_string_append(buf, "\e[m");
        g_string_append_c(buf, ':');
        s+=len+1;
        len = strcspn(s, "\n");
    }
    if (len!=0) {
        if (s[0] == ' ' && s[1] == '|') {// блок содержит форматирование
            g_string_append_len(buf, s, len);
            s+=len; 
            if (highlight) g_string_append(buf, "\e[96m");
            value = s;
            while (has_offset(s, &s, offset+array+1)) {
                s += strcspn(s, "\n");
            }
            g_string_append_len(buf, value, s - value);
            if (highlight) g_string_append(buf, "\e[m");
        } else
        if (s[0] == ' ' && s[1] == '>') {// блок можно переформатировать
            g_string_append_len(buf, s, len);
            s+=len;
            if (highlight) g_string_append(buf, "\e[96m");
            value = s;
            while (has_offset(s, &s, offset+array+1)) {
                s += strcspn(s, "\n");
            }
            g_string_append_len(buf, value, s - value);
            if (highlight) g_string_append(buf, "\e[m");
        } else
        if (s[0] == ' ' && s[1] == '{') {
            while(*s) {
                len = strcspn(s, "{:,}\n");
                if (len) {
                    if (highlight) g_string_append(buf, s[len]==':'?"\e[32m":"\e[96m");
                    g_string_append_len(buf, s, len);
                    if (highlight) g_string_append(buf, "\e[m");
                }
                s+=len;
                if (s[0]=='\0') break;
                if (s[0]=='\n') break;
                g_string_append_c(buf, *s++);
            }
        } else 
        if (s[0] == ' ' && s[1] == '[') {
            if (s[2]==']'){// такое бывает
                g_string_append_len(buf, s, len);
                s+=len;
            } else {
                while(*s) {
                    len = strcspn(s, "[,]\n");
                    if (len) {
                        if (highlight) g_string_append(buf, "\e[96m");
                        g_string_append_len(buf, s, len);
                        if (highlight) g_string_append(buf, "\e[m");
                    }
                    s+=len;
                    if (s[0]=='\0') break;
                    if (s[0]=='\n') break;
                    g_string_append_c(buf, *s++);
                }
                // puts(buf->str); _exit(1);// \tooo
            }
        } else 
        {// строка до конца Markdown
            if (highlight) g_string_append(buf, "\e[96m");
            value = s;
            s+=len;
            while (has_offset(s, &s, offset+array+1)) {
                s += strcspn(s, "\n");
            }
            g_string_append_len(buf, value, s - value);
            if (highlight) g_string_append(buf, "\e[m");
        }
    }
    if (*s=='\n') {
        s++;
        g_string_append_c(buf, '\n');
    }
    *e = s;
    return offset;
}
/*! \brief 
    \param context - используется для выделения строк в блочном скаляре `|` или `>`
    \note метод работает с отдельными строками или блоками на потоке. 
    При заполнении отдельными строками должно работать сшивание строк текста
 */
int json_from_yaml(GString* buf, const char* s, const char** e, int depth){
    int offset = 0;// надо согласовать с depth, если касается строк
    while(s[0]==' ' && s[1]==' ') { s+=2, offset++; }
    if (yaml_comment(s, e, offset)) return offset;
    int _array = 0;
    // while(s[0]=='-' && s[1]==' ') { s+=2, _array++; }

    // метод: стек закрывающих скобок. Резервируем 1-2 позиции для добавления вложенных скобок
    char* tail = __builtin_alloca(offset+2);// на стеке выкладываем 
    tail+=2;// резервируем для вложенных объектов
    __builtin_strncpy(tail, buf->str + buf->len - offset, offset);
    g_string_truncate(buf, buf->len - offset);
    if (buf->len>1 && buf->str[buf->len-1]!='{' && buf->str[buf->len-1]!='['){
        g_string_append_c(buf, ',');
        g_string_append_c(buf, '\n');
    }
    unsigned type = _TYPE_UNDEF;
// тут кривая логика. Надо однопроходный вариант. OFFSET (`- `)? (key:)? value (\nTAB(+1)value)*
    bool is_enum = false; // is seq, is array_of(string) 
    if (s[0] == '-' && s[1] == ' ') {// is array_of(string) / is array_of objects. может быть отдельной строкой
        s+=2;
        char sep = 0;
        const char* e = s;
        // if ( e[0]=='\0') break;
        if ( e[0]=='\n') {
            is_enum = true;
        } else
        if ( e[0]=='\'' ) {
            sep = *e++; s++;
            while (e[0]!=sep && e[0]!='\n' && e[0]!='\0') e++;
            if (e[0] == sep && e[1] == '\n') is_enum = true;
        } else
        if ( e[0]=='"' ) {
            sep = *e++; s++;
            while (e[0]!=sep && e[0]!='\n' && e[0]!='\0') e++;
            if (e[0] == sep && e[1] == '\n') is_enum = true;
        } else
        if ( e[0]!=':' ) {// 
            do e++;
            while (e[0]!=':' && e[0]!='\n' && e[0]!='\0');
            if (e[0] == '\n') is_enum = true;
        }
        // вставить строку или объект в массив
        if (buf->str[buf->len-1]=='{') {// корректируем массив, если определен как объект см. `{tagname}:\n`
            buf->str[buf->len-1] ='[';
            tail[0] = ']';
        }
        if (is_enum) {// вставить строку
            if (e!=s) {
                g_string_append_c(buf, '"');
                g_string_append_len(buf, s, e - s);
                g_string_append_c(buf, '"');
                s = (sep!=0 && e[0]==sep)? e+1:e;
            }
        } else {// вставить объект, затем может следовать `tag: value`
            g_string_append_c(buf, '{');
            *--tail = '}';
            offset++;
        }
    }
    if (is_enum) {

    } else
    if (g_ascii_isalpha(s[0]) || s[0]=='/' || s[0]=='$' || s[0]=='_' || s[0]=='"' || s[0]=='\'') {// map может быть с кавычками
        const char* tagname = s++;
        int tagname_len=1;
        if (tagname[0] == '"' || tagname[0] == '\'') {
            char sep= *tagname++;
            while (s[0]!=sep && s[0]!='\0') s++;
            tagname_len = s - tagname;
            if (s[0]==sep) s++;
        } else if (s[-1]=='/') {// это может быть шаблон uri `/path/{board}` `chain[]` 0x40-7E может содержать пробелы
            while (g_ascii_isalnum(s[0]) || s[0]=='_' || s[0]=='{' || s[0]=='}' || s[0]=='[' || s[0]==']' || s[0]=='/' || s[0]=='.') s++;
            tagname_len = s - tagname;
        } else {// это может быть mime-Type `application/json`
            while (g_ascii_isalnum(s[0]) || s[0]=='_' || s[0]=='-' || s[0]=='+' || s[0]=='/' || s[0]=='.') s++;
            tagname_len = s - tagname;
        }
        if (s[0]==':' && s[1]=='\n') {
            g_string_append_c(buf, '"');
            g_string_append_len(buf, tagname, tagname_len);
            g_string_append_c(buf, '"');
            g_string_append_len(buf, ":{}", 3);
            s++;
        } else
        if (s[0]==':' && s[1]==' ') {
            g_string_append_c(buf, '"');
            g_string_append_len(buf, tagname, tagname_len);
            g_string_append_c(buf, '"');
            g_string_append_c(buf, ':');
            s+=2;
            if (s[0]=='!') {// tag
                if (s[1]=='!') 
                {// tags: !!map, !!seq, !!str, !!null, !!bool, !!int, !!float, !!binary
                    int n = yaml_tag(s, &s);
                    if (n>=0) type = _type_map[n];
                }
            }
            const char* value = s;
            if (value[0]=='-' && (g_ascii_isdigit(value[1]) || value[1]=='.')) {// !!int
                bool quoted = false;
                char* end =(char*)(value+1);
                if (end[0]!='.') {
                    int64_t v = strtoll(value+1, &end, 10);// преобразовать в int или number
                }
                if (end[0]=='.') {// .nan и -.inf не поддерживаются в JSON
                    double f = strtod(value, &end);
                }
                // if (yaml_comment(end, &end, offset+1)){
                // } else
                if (end[0]!='\n' && end[0]!='\0') {
                    while (end[0]!='\n' && end[0]!='\0') end++;
                    quoted = true;
                }
                if (quoted) g_string_append_c(buf, '"');
                g_string_append_len(buf, value, end - value);
                if (quoted) g_string_append_c(buf, '"');
                s = end;
            } else 
            if (g_ascii_isdigit(value[0]) || value[0]=='.') {// unsigned value, !!int !!float
                char* end =(char*)value;
                bool quoted = false;
                if (value[0]=='0' && value[1]=='b') {// bin
                    uint64_t u = strtoull(value+2, &end, 2);
                } else
                if (value[0]=='0' && value[1]=='o') {// octal
                    uint64_t u = strtoull(value+2, &end, 8);
                } else
                if (value[0]=='0' && value[1]=='x') {
                    uint64_t u = strtoull(value+2, &end, 16);
                } else {
                    uint64_t u = strtoull(value, &end, 10);// преобразовать в uint или number
                    if (end[0]=='.') {
                        double f = strtod(value, &end);
                    }
                }
                // if (yaml_comment(end, &end, offset+1)){
                // } else
                if (end[0]!='\n' && end[0]!='\0') {
                    while (end[0]!='\n' && end[0]!='\0') end++;
                    quoted = true;
                }
                if (quoted) g_string_append_c(buf, '"');
                g_string_append_len(buf, value, end - value);
                if (quoted) g_string_append_c(buf, '"');
                s = end;
            } else 
            if (strncmp("true",value,4)==0 && yaml_comment(value+4, &s, offset+1)) {// on/off yes/no pass/fail
                g_string_append_len(buf, value, 4);
            } else 
            if (strncmp("false",value,5)==0 && yaml_comment(value+5, &s, offset+1)) {
                g_string_append_len(buf, value, 5);
            } else 
            if (strncmp("null",value, 4)==0 && yaml_comment(value+4, &s, offset+1)) {// value[0]=='~' || 
                g_string_append_len(buf, "null", 4);
            } else 
            if (value[0]=='{') {// набор параметров дописать
                s++;
                while (*s != '}') s++; // пусть сломается, надо считать вложенные скобки
                g_string_append_len(buf, "{}", 2);
                while (*s != '\n') s++;// пропуск до конца строки
            } else
            if (value[0]=='[') {// набор параметров перечисление строк
                while (s[0]!=']') s++; // пусть сломается, надо считать вложенные скобки
                if (s[0]==']') {
                    s++;
                    g_string_append_len(buf, "[]", 2);
                }
            } else
            // if (value[0]=='\'') {// строка содержит спец. символы
            //     yaml_single_quoted_string(buf, value, &s, offset+1);
            // } else
            if (value[0]=='"') {// строка содержит спец. символы
                yaml_string(buf, value, &s, offset+1);
            } else
            if (value[0]=='|') {// строка с форматированием и переносом '\\'  → сохраняем \n
                value++;
                if (value[0]=='-') value++;
                else if (value[0]=='+') value++;
                g_string_append_c(buf, '"');
                yaml_text(buf, value, &s, offset+1, true);
                g_string_append_c(buf, '"');
            } else
            if (value[0]=='>') {// Сворачивает одиночные \n в пробел, пустые строки оставляет как \n
                value++;
                if (value[0]=='-') value++;
                g_string_append_c(buf, '"');
                yaml_text(buf, value, &s, offset+1, false);
                g_string_append_c(buf, '"');
            } else {
                g_string_append_c(buf, '"');
                while (*s) {// выделение строки
                    if (s[0]=='\n') break;
                    if (s[0]=='"' || s[0]=='\\') {
                        g_string_append_len(buf, value, s - value);
                        g_string_append_c(buf, '\\');
                        value = s;
                    }
                    s++;
                }
                if (s>value)
                    g_string_append_len(buf, value, s-value);
                if (*s=='\n')// multiline
                    yaml_text(buf, s, &s, offset+1, false);
                g_string_append_c(buf, '"');
                // puts(buf->str); _exit(1);
            }
        } else 
        {// просто строка
            while (s[0]!='\n' && s[0]!='\0') s++;
            g_string_append_c(buf, ' ');
            g_string_append_len(buf, tagname, s - tagname);
        }
    } else {// не таг
        const char* value = s;
        while (s[0]!='\n' && s[0]!='\0') s++;
        g_string_append_c(buf, '"');
        g_string_append_len(buf, value, s - value);
        g_string_append_c(buf, '"');
    }
    if (s[0] == '\n') s++; 
    *e = s;
    if (offset) 
        g_string_append_len(buf, tail, offset);// закрыть скобки
    return offset;
}
#if defined(TEST_YAML)
#include <stdio.h>

int main(){
    char* content = NULL;
    size_t length = 0;
    // FILE* fp  = fopen("openapi.yaml", "r");
    if (!g_file_get_contents("openapi.yaml", &content, &length, NULL)) return -1;
    int offset = 0;
    GString* buf = g_string_sized_new(0x1000*16);
    const char* s = content;
    const char* tail = s;
    g_string_append_c(buf, '{');
    do {
        offset = json_from_yaml(buf, s, &tail, offset);
        if (s==tail) break;
        s = tail;
    } while(tail[0]!='\0');
    // printf("tail:'%-.*s'\n", 12, tail);
    g_string_append_c(buf, '}');
    puts(buf->str);
    return 0;
}
#endif

#if defined(TEST_YAML2)
#include <stdio.h>

int main(int argc, char* argv[]){
    char* content = NULL;
    size_t length = 0;
    // FILE* fp  = fopen("openapi.yaml", "r");
    char*  filename = (argc<2)?"openapi.yaml": argv[1];
    if (!g_file_get_contents(filename, &content, &length, NULL)) return -1;
    int offset = 0;
    GString* buf = g_string_sized_new(0x1000*16);
    const char* s = content;
    const char* tail = s;
    do {
        offset = yaml_highlight(buf, s, &tail, offset, true);
        if (s==tail) break;
        s = tail;
    } while(tail[0]!='\0');
    puts(buf->str);
    return 0;
}
#endif