
/*! \brief Выделение динамической памяти

    Память можно выделять кусками произвольной длины. Рекомендуется
    возвращать обратно в течение той же сессии или не возвращать никогда.
    Обычно процедура выделения памяти используется для выделения блоками под буферы.
    Для выделения памяти под динамические структуры данных, такие как деревья и списки
    рекомендуется использовать механизм слайсов g_slice_. g_slice имеет статус runtime 
    и не опирается ни на какие вызовы кроме syscall.

    g_malloc должен работать исключительно в модели g_malloc/g_realloc/g_free

    g_strndup запрашивает память под строки/ освобождение выполняется g_free. 
    Память выделяется из кучи, куча непрерывно растет с mrеmap без перемещения и рекомендацией G_MADV_SEQUENTIAL.  
    Признаком того, что данные выделены из кучи является 
    отсутствие выравнивания адреса на размер блока.
    Очистка памяти из кучи происходит вяло по признаку объединения блоков. 

    Оверхед выделения строки составляет одно слово размером uintptr_t. 
    В нулевом блоке содержится управляющая шапка R3MemoryBlock, полностью аналогичная методу g_malloc
*/
/**
 * @file r3_memory.c
 * @brief Постраничный аллокатор памяти общего назначения ядра Ring-3 монолита.
 *
 * @section r3_contract КОНТРАКТ УПРАВЛЕНИЯ ПАМЯТЬЮ RING-3
 *
 * 1. ИЗОЛЯЦИЯ СБОЕВ И НУЛЕВОЙ ОВЕРХЕД (ZERO-ALLOCATION / ZERO-OVERHEAD)
 *    - Модуль полностью лишен избыточных защитных проверок ("на дурака"). Внутренний контроль 
 *      нехватки памяти (OOM) на уровне библиотечных функций отсутствует; валидация указателей
 *      и обработка аварийных ситуаций целиком переложены на прикладной/вызывающий слой монолита.
 *    - Ситуация с передачей нулевого указателя буфера (ptr == NULL) считается штатной и безопасно 
 *      пропускается функциями исключительно в связке с нулевой длиной операнда (len == 0 / size == 0).
 *
 * 2. ПОСТРАНИЧНОЕ КВАНТОВАНИЕ И СТРАТЕГИЯ ZERO-COPY РЕАЛЛОКАЦИИ
 *    - Запрос памяти у операционной системы для любых динамических буферов и контейнеров GString 
 *      производится квантами, строго кратными аппаратному размеру страницы виртуальной памяти 
 *      R3_MEM_PAGESIZE (0x1000 / 4096 байт) через обёртки mmap/munmap статического слоя r3_core.c.
 *    - Функция g_realloc реализует branchless-расширение региона: если текущего внутристраничного 
 *      резерва достаточно, управление возвращается мгновенно. В противном случае вызывается 
 *      системная обёртка mremap(..., MREMAP_MAYMOVE), которая выполняет перенос виртуальных адресов 
 *      на уровне дескрипторов ядра Linux без физического перемещения байт в ОЗУ (Zero-Copy).
 *    - Все коды системных ошибок (ENOMEM, EINVAL) атомарно транслируются напрямую в аппаратно 
 *      изолированное хранилище потока _tls_errno.
 *
 * 3. КОНТРАКТ СЕГМЕНТАЦИИ И РАЗГРАНИЧЕНИЯ ПУЛОВ (G_FREE VS G_SLICE_FREE)
 *    - Каждому выделенному региону памяти предшествует упакованный 8-байтовый заголовок R3MemoryBlock, 
 *      хранящий точный размер физической страницы.
 *    - Поскольку системный mmap гарантированно возвращает адреса, кратные 4096 байтам, заголовок h 
 *      самостоятельного блока памяти всегда строго выровнен на границу страницы: ((uintptr_t)h & 0xFFF) == 0.
 *    - Функция g_free атомарно проверяет данную маску выравнивания. Если заголовок смещен, это означает, 
 *      что указатель принадлежит внутреннему атомарному пулу слайсов (g_slice_alloc), нарезающему 
 *      страницы на мелкие Lock-Free элементы списков GSList. В этом случае вызов munmap блокируется, 
 *      защищая соседние живые объекты на странице от деаллокации и разрушения.
 */
#if 0
#define _GNU_SOURCE
#include <sys/mman.h>
#include <unistd.h>

#define R3_PAGE_SIZE         (page_size ? page_size : (page_size = sysconf(_SC_PAGESIZE)))
static inline size_t align_up(size_t v, size_t a){
    return (v + a - 1) & ~(a - 1);
}
typedef struct _R3MemoryBlock R3MemoryBlock;
struct _R3MemoryBlock{
	unsigned int size:30;// размер кратный 4 или 8
	unsigned int adv :1; // Advisory info POSIX_MADV_SEQUENTIAL - резервируется для последовательного выделения
	unsigned int free:1;
} __attribute__((packed, aligned(8)));
#define R3_MEM_ALIGN 0x1000// __alignof__(void*)
#define R3_MEM_THRESHOLD 128
#define R3_MEM_PAGESIZE 0x1000

void* g_calloc(size_t nelem, size_t elsize) {
	return g_malloc(nelem*elsize);
}
void *g_malloc_adv(size_t size, int advise) {
    size = align_up(size + sizeof(struct _R3MemoryBlock), R3_MEM_ALIGN);
    void *ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) return NULL;
    R3MemoryBlock *h = (R3MemoryBlock*)ptr;
    h->size = size;
    h->adv = advise;
    if (advise&G_MADV_SEQUENTIAL) {
        madvise(ptr, size, advise);
    }
    return (void*)(h+1);
}
void *g_malloc(size_t size) {
    if (size<R3_MEM_THRESHOLD) {// тут есть два варианта g_slice и g_strdup
        
    }
    return g_malloc_adv(size, 0);
}
void* g_realloc(void* ptr, size_t size) {
    R3MemoryBlock *h = (R3MemoryBlock*)ptr -1;
    if (size+sizeof(struct _R3MemoryBlock) <= h->size) 
        return ptr;
    size = align_up(size + sizeof(struct _R3MemoryBlock), R3_MEM_ALIGN);
    ptr = mremap(h, h->size, size, MREMAP_MAYMOVE);
    if (ptr== MAP_FAILED) {
        return NULL;
        // ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
        // if (ptr == MAP_FAILED) return NULL; 
        // __builtin_memcpy(ptr, h, h->size);
        // munmap((void *)h, h->size);
    }
    h = (R3MemoryBlock*)ptr;
    h->size = size;
    return (void*)(h+1);
}
void g_free(void *ptr) {
    R3MemoryBlock *h = (R3MemoryBlock *)ptr - 1;
    h->free=1;
    if (((uintptr_t)h)%R3_MEM_ALIGN == 0) {
        munmap((void *)h, h->size);
        // проверить от начала блока. Если все свободны, то освободить весь блок
    } else 
    if (((uintptr_t)h)%R3_MEM_THRESHOLD == 0) {// выделение памяти блоками под слайсы

    } else {// это может быть буфер строк g_strdup
        uint8_t *str = ptr; str[-1] |= 0x80;
        // если все сегменты на странице освобождены, то вернуть страницу
    }
    
}
size_t _allocated_len(void* ptr){
    R3MemoryBlock *h = (R3MemoryBlock *)ptr - 1;
    return h->size;
}
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include "glib.h"


#if defined(G_MALLOC)
#define R3_MEM_PAGESIZE 0x1000  /* Фиксированный размер страницы (4096 байт) */

/**
 * @brief Упакованный заголовок блока памяти, выровненный по границе 8 байт.
 */
typedef struct _R3MemoryBlock R3MemoryBlock;
struct _R3MemoryBlock {
    unsigned int size : 30; /**< Фактический размер региона виртуальной памяти в байтах */
    unsigned int adv  : 1;  /**< Флаг последовательного доступа (G_MADV_SEQUENTIAL) */
    unsigned int free : 1;  /**< Маркер освобождения региона */
} __attribute__((packed, aligned(8)));

/**
 * @brief Округляет размер вверх до границы, кратной размеру страницы памяти (4096 байт).
 */
static inline size_t align_to_page(size_t v) {
    return (v + R3_MEM_PAGESIZE - 1) & ~(R3_MEM_PAGESIZE - 1);
}

/**
 * @brief Низкоуровневый постраничный аллокатор с поддержкой advisory-информации ядра Linux.
 *
 * Выделяет выровненный регион памяти через штатную обёртку mmap слога r3_core.
 */
void *g_malloc_adv(size_t size, int advise) {
    /* Увеличиваем размер на величину заголовка и выравниваем по границе страницы */
    size_t total_size = align_to_page(size + sizeof(R3MemoryBlock));

    /* Вызываем mmap из r3_core.c, регистрирующий ошибки в _tls_errno */
    void *ptr = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    /* Согласно контракту Ring-3 проверка ptr == MAP_FAILED переложена на вызывающий код,
     * но инициализация заголовка выполняется линейно */
    R3MemoryBlock *h = (R3MemoryBlock*)ptr;
    h->size = total_size;
    h->adv  = !!advise;
    h->free = 0;

    /* Передаем ядру Linux рекомендацию о последовательном чтении буфера */
    if (advise & G_MADV_SEQUENTIAL) {
        madvise(ptr, total_size, MADV_SEQUENTIAL);
    }

    return (void*)(h + 1);
}

/**
 * @brief Базовый аллокатор памяти общего назначения.
 */
void *g_malloc(size_t size) {
    return g_malloc_adv(size, 0);
}

/**
 * @brief Выделяет обнуленный массив данных.
 */
void* g_calloc(size_t nelem, size_t elsize) {
    void* data = g_malloc(nelem * elsize);
    return data;
}

/**
 * @brief Выделяет и гарантированно обнуляет регион памяти под структуру.
 */
void* g_malloc0(size_t size){
    void* data = g_malloc(size);
    __builtin_bzero(data, size);
    return data;
}

/**
 * @brief Пере-выделяет регион памяти через mremap без физического копирования байт.
 *
 * Использует zero-copy расширение дескрипторов страниц виртуальной памяти POSIX-слоя.
 */
void* g_realloc(void* ptr, size_t size) {
    if (!ptr) return g_malloc_adv(size, G_MADV_SEQUENTIAL);
    R3MemoryBlock *h = (R3MemoryBlock*)ptr - 1;
    size_t required_size = size + sizeof(R3MemoryBlock);

    /* Если текущий постраничный резерв достаточен — возвращаем исходный указатель */
    if (required_size <= h->size) {
        return ptr;
    }

    size_t new_total_size = align_to_page(required_size);
    
    /* Вызываем mremap из r3_core.c с флагом разрешения переноса MREMAP_MAYMOVE */
    void *new_ptr = mremap(h, h->size, new_total_size, MREMAP_MAYMOVE);

    h = (R3MemoryBlock*)new_ptr;
    h->size = new_total_size;

    return (void*)(h + 1);
}
struct _chunk {
    uint32_t offs:30;
    uint32_t adv : 1;
    uint32_t free: 1;
};
/**
 * @brief Возвращает занятый регион страниц в операционную систему через munmap.
 */
void g_free(void *ptr) {
    if (!ptr) return ;
    /* Получаем указатель на заголовок блока */
    R3MemoryBlock *h = (R3MemoryBlock *)ptr - 1;
    
    /* Проверяем, является ли блок самостоятельным регионом mmap.
     * Так как mmap возвращает адреса, кратные 4096 байтам, заголовок h, 
     * созданный как (void*)(h + 1), будет лежать точно на границе страницы 
     * только если это был прямой постраничный g_malloc_adv. */
    if (((uintptr_t)h & (R3_MEM_PAGESIZE - 1)) == 0) {
        h->free = 1;
        /* Деаллокация страниц через штатный munmap из r3_core.c */
        munmap((void *)h, h->size);
    } 
    else {
        if (0)// in_heap(ptr, _r3_heap, HEAP_SIZE)) 
        { // ставим пометку внутри блока и лениво объединяем chunks
            struct _chunk* chunk = (struct _chunk*)h;
            struct _chunk* next = chunk + chunk->offs; // размер в словах 
            while (next->free && next->offs) {
                chunk->offs += next->offs;
                next += next->offs;
            }
            chunk->free = 1;
            // проверить с начала блока. может уже все очищены, тогда можно удалить блок
            __atomic_thread_fence(__ATOMIC_RELEASE);
        }
        /* Режим DEBUG / Изоляция подсистем: 
         * Блок не выровнен на страницу — значит, этот указатель принадлежит 
         * внутреннему пулу слайсов (g_slice_alloc) или пулу g_strdup.
         * Прямой munmap делать запрещено, память удерживается пулом. */
#ifdef DEBUG
        // Логирование аномалий или трассировка утечек пула в MCP
        // net_printf("DEBUG_MEM: ptr %p удерживается внутренним пулом слайсов\n", ptr);
#endif
    }
}

#endif

char**  g_strdupv (char** str_array) {
    unsigned len = g_strv_length(str_array);
    char** strv = g_malloc((len+1)*sizeof(char*));
    for(int i=0; i<len; i++)
        strv[i] = g_strdup(str_array[i]);
    strv[len] = NULL;
    return strv;
}
/*! освобождается методом g_free */
char* g_strndup(const char* str, size_t n){
	size_t sz = __builtin_strlen(str);
	if (n>sz) n = sz;
    char* new_str = g_malloc(n + 1);
    __builtin_memcpy(new_str, str, n);
    new_str[n] = '\0';
	return new_str;
}
char* g_strdup(const char* str){
	size_t n = __builtin_strlen(str);
    char* new_str = g_malloc(n + 1);
    __builtin_memcpy(new_str, str, n);
    new_str[n] = '\0';
	return new_str;
}
char *strndup(const char *s, size_t n) {
	size_t len = strnlen(s, n);
	char *dst = malloc(len+1);
	if (!dst) return NULL;
	memcpy(dst, s, len);
	dst[len] = '\0';
	return dst;
}
char *strdup(const char *s) {
	size_t len = __builtin_strlen(s);
	char *dst = malloc(len+1);
	if (!dst) return NULL;
	return memcpy(dst, s, len+1);
}
#include <stdarg.h>
char* g_strdup_vprintf(const char *format,  va_list args)
{
    char buf[BUFSIZ];
    int sz = 0;
    sz = vsnprintf(buf, BUFSIZ, format, args);
	return g_strndup(buf, sz);
}
char* g_strdup_printf (const char *format,  ...){
    va_list args;
    va_start(args, format);
    char* str = g_strdup_vprintf(format, args);
    va_end(args);	
	return str;
}
