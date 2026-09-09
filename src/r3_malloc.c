
/*! \brief Выделение динамической памяти

    Память можно выделять кусками произвольной длины. Рекомендуется
    возвращать обратно в течение той же сессии или не возвращать никогда.
    Обычно процедура выделения памяти используется для выделения блоками под буферы.
    Для выделения памяти под динамические структуры данных, такие как деревья и списки
    рекомендуется использовать механизм слайсов.
*/

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <glib.h>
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
void* g_malloc0(size_t size){
	void* data = g_malloc(size);
	__builtin_bzero(data, size);
	return data;
}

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
