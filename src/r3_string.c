/**
 * @file r3_core_gstring.c
 * @brief Изолированная Ring-3 реализация подсистемы GString библиотеки GLib.
 *
 * Модуль спроектирован как высокопроизводительный текстовый конвейер без контроля OOM
 * на уровне библиотеки. Распределение памяти адаптировано под пакетную обработку
 * и сетевое логирование (монолит ядра, netd).
 *
 * @note Архитектурные контракты Ring-3:
 * - Все аллокации аппаратно выравниваются вверх по сетке в 128 байт.
 * - Проверки на дурака (NULL) отсутствуют; передача buf=NULL валидна только при len=0.
 * - Интегрирован сатуратор пограничных состояний виртуальной длины POSIX vsnprintf.
 * @note Функции используют метод g_malloc_adv(G_MADV_SEQUENTIAL)/g_realloc/g_free для выделения памяти 
 * из операционной системы блоками не менее 128b
 */

#include <glib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

/* g_print → vprintf (net_printf when linked → MCP capture / write(1);
 * without net_printf: provide weak vprintf or link r3_stdio). */
extern int vprintf(const char *fmt, va_list ap);
void g_print(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	(void)vprintf(format, args);
	va_end(args);
}
#define ALIGN_MASK 127
/**
 * @brief Освобождает ресурсы, занятые объектом GString.
 *
 * @param[in] str           Указатель на структуру динамической строки.
 * @param[in] free_segment  Флаг очистки внутреннего байтового буфера:
 *                          если истинен (!= 0) — уничтожается и строка, и контейнер;
 *                          если ложен (0) — буфер отчуждается и возвращается наружу.
 * @return Символьный буфер данных (char*), если free_segment == 0, иначе NULL.
 */
char* g_string_free(GString* str, int free_segment){
    if (!str) return NULL;
    char* s = str->str;
    g_slice_free1(sizeof(GString),  str);
    if (free_segment) {
        g_free(s); s=NULL;
    }
    return s;
}
/**
 * @brief Инициализирует пустой объект GString с гарантированным резервом памяти.
 *
 * Выделяет контейнер и байтовый буфер. Размер буфера принудительно округляется
 * вверх до ближайшего числа, кратного 128 байтам.
 *
 * @param[in] size  Минимально необходимый начальный размер буфера в байтах.
 * @return Указатель на инициализированную структуру GString.
 */
GString* g_string_sized_new(size_t size){
    GString * str = g_slice_alloc(sizeof(GString));
//    if (size) 
    {
        size = (size + ALIGN_MASK+1)&~ALIGN_MASK;
        str->allocated_len  = size;
        str->len = 0;
        str->str = g_malloc_adv(size, G_MADV_SEQUENTIAL);
        str->str[0]='\0';
    }
    return str;
}
/**
 * @brief Конструирует объект GString и инициализирует его копией C-строки.
 *
 * @param[in] init  Исходная нуль-терминированная строка для копирования.
 * @return Указатель на новый объект GString с копией данных.
 */
GString* g_string_new(const char *init){
    size_t size = __builtin_strlen(init);
    GString* str = g_string_sized_new(size);
    __builtin_memcpy(str->str, init, size);
    str->len = size;
    str->str[size]='\0';
    return str;
}
/**
 * @brief Дописывает фрагмент памяти заданной длины в конец строки GString.
 *
 * Если текущего резерва (`allocated_len`) недостаточно для размещения новых данных
 * и терминирующего нуля, буфер расширяется с сохранением выравнивания в 128 байт.
 *
 * @param[in,out] str   Целевой контейнер GString.
 * @param[in]     s     Указатель на дописываемый фрагмент данных.
 * @param[in]     size  Количество байт для записи. Если меньше 0, длина
 *                      вычисляется автоматически через `strlen(s)`.
 * @return Указатель на модифицированный GString.
 */
GString* g_string_append_len(GString* str, const char* s, ssize_t size){
    if (size<0) { 
        size = __builtin_strlen(s);
    }
    if (size>0) {
        if (str->allocated_len < str->len+size+1 ){
            size_t new_size = (str->len+size + ALIGN_MASK+1)&~ALIGN_MASK;
            str->str = g_realloc(str->str, new_size);
            str->allocated_len = new_size;
        }
        /* стандартное поведение strncpy — забить нулями остаток до длины size
         */
        __builtin_strncpy(str->str + str->len, s, size);
        // __builtin_memcpy(str->str + str->len, s, size);
        str->len += size;
        str->str[str->len] = '\0';
    }
    return str;
}
/**
 * @brief Дописывает один одиночный символ в конец строки.
 *
 * @param[in,out] str  Целевой контейнер GString.
 * @param[in]     ch   Дописываемый символ.
 * @return Указатель на модифицированный GString.
 */
GString* g_string_append_c(GString* str, char ch){
    return g_string_append_len(str, &ch, 1);
}
/**
 * @brief Дописывает нуль-терминированную строку в конец GString.
 *
 * @param[in,out] str  Целевой контейнер GString.
 * @param[in]     s    Исходная C-строка.
 * @return Указатель на модифицированный GString.
 */
GString* g_string_append(GString* str, const char* s){
    return g_string_append_len(str, s, -1);
}
/**
 * @brief Усекает строку до заданной длины.
 *
 * Метод не освобождает выделенную память буфера, изменяя только логический
 * маркер длины и устанавливая нуль-терминатор в позицию усечения.
 *
 * @param[in,out] str   Целевой контейнер GString.
 * @param[in]     size  Новая логическая длина строки.
 * @return Указатель на усеченный GString.
 */
GString* g_string_truncate(GString* str, size_t size){
    if (str->len > size) {
        str->len = size;
        str->str[size]='\0';
    }
    return str;
}
/**
 * @brief Перезаписывает фрагмент внутренностей GString заданной длины с указанной позиции.
 *
 * Соответствует эталонному контракту GLib Reference Manual. Сохраняет нетронутым
 * хвост оригинальной строки за границей записи. Если запись выходит за правый край
 * текущей строки, `len` автоматически увеличивается, а буфер при необходимости расширяется.
 *
 * @param[in,out] str  Целевой контейнер GString.
 * @param[in]     pos  Индекс (смещение) внутри буфера, с которого начнется перезапись.
 *                     Должен быть строго <= str->len.
 * @param[in]     buf  Указатель на вставляемые данные.
 * @param[in]     len  Количество байт для записи. Если меньше 0, вычисляется через `strlen(buf)`.
 * @return Указатель на модифицированный GString.
 */
GString* g_string_overwrite_len(GString* str, size_t pos, const char* buf, ssize_t len) {
    if (pos > str->len) return str;
    if (len < 0) len = __builtin_strlen(buf);
    if (len == 0) return str;
    if (str->allocated_len < pos + len + 1) {
        size_t new_size = (pos + len + ALIGN_MASK + 1) & ~ALIGN_MASK;
        str->str = g_realloc(str->str, new_size);
        str->allocated_len = new_size;
    }
    __builtin_memcpy(str->str + pos, buf, len);
    if (pos + len > str->len) {
        str->len = pos + len;
        str->str[str->len] = '\0';
    }
    return str;
}
/**
 * @brief Перезаписывает фрагмент внутренностей C-строкой с указанной позиции.
 *
 * @param[in,out] str  Целевой контейнер GString.
 * @param[in]     pos  Индекс (смещение) начала перезаписи (<= str->len).
 * @param[in]     buf  Вставляемая нуль-терминированная C-строка.
 * @return Указатель на модифицированный GString.
 */
GString* g_string_overwrite(GString* str, size_t pos, const char* buf) {
    return g_string_overwrite_len(str, pos, buf, -1);
}
/**
 * @brief Форматирует и дописывает va_list аргументы в конец GString.
 *
 * @note Логика защиты стека:
 * Метод изолирует вызывающий стек ядра от виртуальной длины (Virtual Length)
 * кастомной `vsnprintf`. Если форматируемые данные обрезаются на физической
 * границе `BUFSIZ`, в аппендер передается реальный срез буфера (`BUFSIZ - 1`),
 * предотвращая Buffer Overread стековой памяти.
 *
 * @param[in,out] str     Целевой контейнер GString.
 * @param[in]     format  Строка разметки формата POSIX.1-2024 / ISO C.
 * @param[in]     args    Список вариативных аргументов va_list.
 */
static inline size_t r3_vsn_written(int n, size_t bufsz)
{
	if (n <= 0 || bufsz == 0)
		return 0;
	if ((size_t)n >= bufsz)
		return bufsz - 1;
	return (size_t)n;
}
void g_string_append_vprintf(GString* str, const char* format, va_list args){
    char buf[BUFSIZ];
    int sz = vsnprintf(buf, sizeof buf, format, args);
    // этот вариант рабочий, функция не возвращает значения < 0
    size_t actual_bytes = ((size_t)sz >= sizeof(buf)) ? sizeof(buf) - 1 : (size_t)sz;
    // size_t actual_bytes = r3_vsn_written(sz, sizeof(buf));
    g_string_append_len(str, buf, actual_bytes);
}
/**
 * @brief Полностью перезаписывает GString отформатированным va_list списком.
 *
 * Текущее содержимое строки сбрасывается (длина устанавливается в 0).
 *
 * @param[in,out] str     Целевой контейнер GString.
 * @param[in]     format  Строка разметки формата.
 * @param[in]     args    Список вариативных аргументов va_list.
 */
void g_string_vprintf(GString* str, const char* format, va_list args){
    g_string_truncate  (str, 0);
    g_string_append_vprintf(str, format, args);
}
/**
 * @brief Форматирует и дописывает строку с переменным числом аргументов в конец GString.
 *
 * @param[in,out] str     Целевой контейнер GString.
 * @param[in]     format  Строка разметки формата.
 * @param[in]     ...     Вариативные параметры.
 */
void g_string_append_printf(GString* str, const char* format, ...){
    va_list args;
    va_start(args, format);
    g_string_append_vprintf(str, format, args);
    va_end(args);
}
/**
 * @brief Полностью перезаписывает содержимое GString форматированной строкой.
 *
 * @param[in,out] str     Целевой контейнер GString.
 * @param[in]     format  Строка разметки формата.
 * @param[in]     ...     Вариативные параметры.
 */
void g_string_printf(GString* str, const char* format, ...){
    va_list args;
    va_start(args, format);
    g_string_vprintf(str, format, args);
    va_end(args);
}
/**
 * @brief Вычисляет количество элементов в массиве строк GStrv.
 *
 * Массив должен завершаться указателем NULL.
 *
 * @param[in] str_array  Указатель на массив C-строк.
 * @return Количество строк в переданном массиве (исключая терминирующий NULL).
 */
unsigned g_strv_length(char** str_array){
    unsigned len =0;
    while (*str_array++) len++;
    return len;
}
/**
 * @brief Выполняет линейный поиск строки внутри массива GStrv.
 *
 * @param[in] strv  Массив строк, завершающийся указателем NULL.
 * @param[in] str   Искомая нуль-терминированная C-строка.
 * @return true, если точное совпадение найдено через strcmp(), иначе false.
 */
bool    g_strv_contains(const char* const* strv, const char* str){
    while (*strv && strcmp(*strv, str)!=0) strv++;
    return *strv != NULL;
}
/**
 * @brief Статический массив флагов классификации символов ASCII.
 *
 * Маски бит синхронизированы с перечислением GAsciiType заголовка glib.h.
 */
static const uint16_t ascii_table_data[256] = {
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x004, 0x104, 0x104, 0x004, 0x104, 0x104, 0x004, 0x004,
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004, 0x004,
  0x140, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x459, 0x459, 0x459, 0x459, 0x459, 0x459, 0x459, 0x459,
  0x459, 0x459, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x653, 0x653, 0x653, 0x653, 0x653, 0x653, 0x253,
  0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253,
  0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253, 0x253,
  0x253, 0x253, 0x253, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x0d0,
  0x0d0, 0x473, 0x473, 0x473, 0x473, 0x473, 0x473, 0x073,
  0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073,
  0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073, 0x073,
  0x073, 0x073, 0x073, 0x0d0, 0x0d0, 0x0d0, 0x0d0, 0x004
  /* the upper 128 are all zeroes */
};
const uint16_t * const g_ascii_table = (const uint16_t * const)ascii_table_data;
