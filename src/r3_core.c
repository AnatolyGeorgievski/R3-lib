/*! \file r3_core.c
_POSIX_SOURCE:
    _POSIX_C_SOURCE defined: 200809L
    _ATFILE_SOURCE  defined
_GNU_SOURCE:
    _LARGEFILE64_SOURCE defined
 */
/*! \file r3_core.c
 *
 *  R3 Core — минимальный статический POSIX-слой поверх сырых Linux syscall’ов.
 *
 *  Цель:
 *    Полностью статическая замена musl/glibc для монолитных приложений
 *    в духе R3 RTOS. Никакого динамического за счет статической компиляции,
 *    глобальных состояний (кроме TLS-errno), никакой проверки параметров.
 *    Проверка на NULL исключена, там где это должен делать прикладной код.
 *
 *  Поддерживаемые архитектуры:
 *    armhf, armv7, aarch64, riscv64, x86_64
 *
 *  Требования к ядру:
 *    Linux ≥ 4.19 (гарантированное наличие time64- syscall’ов и *at-интерфейсов)
 *
 *  Ключевые принципы:
 *    1. Все вызовы идут напрямую через syscall(). Никаких обёрток libc.
 *    2. Предпочтительны *at-варианты + AT_FDCWD вместо старых функций.
 *    3. errno хранится в аппаратном TLS процесса (_tls_errno).
 *       __errno_location() возвращает указатель на него.
 *    4. Никаких проверок входных параметров «защита от дурака».
 *       Если программист передал мусор — пусть исправляет свой код.
 *    5. На 32-битных архитектурах сразу используются 64-битные/time64
 *       варианты (fstat64, clock_gettime64, mmap2 и т.д.).
 *    6. Функции, возвращающие указатели (mmap, mremap, getcwd),
 *       используют intptr_t для результата syscall.
 *    7. Нет жира. Перед новым кодом выкинуть лишнее, уплотнить и связать
 *       уже существующее. Не реализовывать возможности стандарта, которыми
 *       не пользуемся и не намерены пользоваться. Код не растёт бесконтрольно.
 *
 *  Совместимость:
 *    - POSIX.1-2008 + _ATFILE_SOURCE + _GNU_SOURCE
 *    - Поведение errno и возвращаемых значений полностью POSIX-совместимо
 *    - getcwd никогда не выделяет память (buf == NULL запрещён)
 *
 *  Намеренно отсутствует:
 *    - fork / exec / signals
 *    - dup* / pipe*
 *    - sbrk / brk / malloc -- см. r3_malloc.c
 *    - stdio               -- r3_stdio.c; vsnprintf стабилен. 🌀 карантин: r3_stream.c
 *
 *  Ссылки:
 *    https://pubs.opengroup.org/onlinepubs/9799919799
 *    https://arm.syscall.sh/
 *    https://arm64.syscall.sh/
 * 
 * сборка без crt:
 *  -static -nostdlib -ffreestanding
 */
#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#include <stdarg.h>
#include <stdint.h>
#include "r3_syscall.h"
#include <sys/syscall.h>
#include <sys/mman.h>   /* PROT_*, MAP_*, MREMAP_* */
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

// 1. Объявляем локальную переменную потока, привязанную к аппаратному TLS процессора (не реализовано)
volatile int _tls_errno = 0;
/* 
 * 2. Реализуем функции-локаторы адреса согласно регламенту ARM ABI.
 * Если внешний скомпилированный плагин (или код) попытается прочитать/записать errno,
 * линкер подставит эти функции, и они вернут указатель на аппаратный TLS нашего монолита.
 */
int *__errno_location(void) {
    return (int*)&_tls_errno;
}
#if 0
volatile int *__aeabi_errno_addr(void) {
    return (volatile int *)&_tls_errno;
}
#endif
// ---- уйдет в runtime
void *mmap(void *addr, size_t length, int prot, int flags,
           int fd, off_t offset)
{
    // if (offset & 0xFFF) {// должно быть кратно странице
    //     _tls_errno = EINVAL; // EINVAL 22
    //     return MAP_FAILED;
    // }
#if defined(__arm__) || defined(__ILP32__) || defined(__i386__)
// #if defined(SYS_mmap2)// defined(__linux__) && __SIZEOF_POINTER__ == 4
    intptr_t res = _syscall(SYS_mmap2, (uintptr_t)addr, length, prot, flags, fd, (long)(offset >> 12));
#else
    intptr_t res = _syscall(SYS_mmap, (uintptr_t)addr, length,  (long)prot, (long)flags, (long)fd, (long)offset);
#endif
    /* Корректная HighMem-проверка кодов ошибок Linux [-4095, -1] */
    if ((uintptr_t)res >= (uintptr_t)-4095) {
        _tls_errno = (int)(-res);
        return MAP_FAILED;
    }
    return (void *)res;
}
int munmap(void *addr, size_t length) {
    long res = _syscall(SYS_munmap, (uintptr_t)addr, length);
    return _posix_return(res);
}
void *mremap(void *old_address, size_t old_size,
             size_t new_size, int flags, ... /* void *new_address */)
{
    void *new_address = NULL;
    if (flags & MREMAP_FIXED) {
        va_list ap;
        va_start(ap, flags);
        new_address = va_arg(ap, void *);
        va_end(ap);
    }
    intptr_t res = _syscall(SYS_mremap, (uintptr_t)old_address, old_size,
                       new_size, flags, (uintptr_t)new_address);
    if ((uintptr_t)res >= (uintptr_t)-4095) {
        _tls_errno = (int)(-res);
        return MAP_FAILED;
    }
    return (void *)res;
}
int madvise(void *addr, size_t length, int advice) {
    long res = _syscall(SYS_madvise, (uintptr_t)addr, length, (long)advice);
    return _posix_return(res);
}
int mprotect(void *addr, size_t len, int prot) {
    long res = _syscall(SYS_mprotect, (uintptr_t)addr, len, (long)prot);
    return _posix_return(res);
}
__attribute__((noreturn)) 
void _Exit(int status) {
    _exit(status);
}
// 1. Маркеры таблиц конструкторов, генерируемые линкером хоста
extern void (*__init_array_start []) (void) __attribute__((weak));
extern void (*__init_array_end [])   (void) __attribute__((weak));
// 2. Маркеры таблиц деструкторов (у вас в коде они уже объявлены как weak)
extern void (*__fini_array_start []) (void) __attribute__((weak));
extern void (*__fini_array_end [])   (void) __attribute__((weak));
static void (*__fini_func)(void) = NULL;
__attribute__((noreturn)) 
void _exit(int status) {
    _syscall(SYS_exit_group, status);
    __builtin_unreachable();
}
__attribute__((noreturn)) 
void exit(int status) {
    /* 4. Деструкторы (в обратном порядке) */
    if (__fini_array_start && __fini_array_end) {
        size_t n = __fini_array_end - __fini_array_start;
        while (n-- > 0)
            if (__fini_array_start[n])
                __fini_array_start[n]();
    }
    if (__fini_func) __fini_func();
    _exit(status);
}
static char **__envp = NULL;
/**
 * @brief Безопасное bare-metal извлечение переменной окружения по имени
 * @param name Имя переменной (например, "NETNL_LISTEN" или "PATH")
 * @return Указатель на значение переменной внутри памяти процесса, или NULL
 */
char *getenv_len(const char *name, size_t nlen) {
    if (!name || !__envp) return NULL;
    // Перебираем массив строк окружения ядра Linux, пока не дойдем до NULL терминатора
    for(char **env = __envp; *env != NULL; env++) {
        char *entry = *env;
        size_t i;
        for (i=0; i < nlen && entry[i] == name[i]; i++);
        // Если имя совпало полностью И следующим символом в строке идет знаки равенства '='
        if (i == nlen && entry[nlen] == '=')
            return &entry[nlen + 1];
    }
    return NULL; // Переменная окружения не найдена
}
char *getenv(const char *name) {
    size_t nlen = __builtin_strlen(name);
    return getenv_len(name, nlen);
}

__attribute__((noreturn))
int __libc_start_main(int (*main)(int, char **, char **),
                      int argc, char **argv,
                      void (*init)(void),
                      void (*fini)(void),
                      void (*rtld_fini)(void),
                      void  *stack_end)
{
    /* 1. Конструкторы */
    if (init) init();
    if (__init_array_start && __init_array_end) {
        size_t n = __init_array_end - __init_array_start;
        for (size_t i = 0; i < n; i++)
            if (__init_array_start[i])
                __init_array_start[i]();
    }
    __fini_func = fini; 
    /* 2. Добываем envp (если нужно) */
    char **envp = argv + argc + 1;
    __envp = envp;
    /* 3. Вызов main */
    int status = main(argc, argv, envp);
    exit(status);
}
/* Символы,  делятся на две группы:
    * Регистраторы исключений и раскрутки стека GCC: __register_frame_info и __deregister_frame_info.
    * Транзакционная память Intel/GCC: _ITM_registerTMCloneTable и _ITM_deregisterTMCloneTable.
    * Механизм завершения C++: __cxa_finalize.
    
    Компилятор GCC неявно добавляет их во все объектные файлы при сборке через стандартный CRT (C Runtime), 
    на случай если в проекте появится C++ код или обработка исключений.
 */
// Заглушка для C++ деструкторов глобальных объектов
void __cxa_finalize(void *d) {
    (void)d; // Игнорируем параметр
}
// Заглушки для подсистемы регистрации исключений (Frame Info)
void __register_frame_info(const void *f, void *o) {
    (void)f; (void)o;
}
void __deregister_frame_info(const void *f) {
    (void)f;
}
// Заглушки для транзакционной памяти ITM (Intel Transactional Memory)
void _ITM_registerTMCloneTable(void *a, size_t b) {
    (void)a; (void)b;
}
void _ITM_deregisterTMCloneTable(void *a, size_t b) {
    (void)a; (void)b;
}
void __gmon_start__(void) {
}

#if 0 // CRT

int __libc_start_main(int (*main)(int, char **, char **),
                      int argc, char **argv,
                      void (*init)(void),
                      void (*fini)(void),
                      void (*rtld_fini)(void),
                      void *stack_end);

extern int main(int, char **, char **);
/* Обычная C-функция — здесь уже можно писать нормальный код */
static void __attribute__((noreturn, used))
__r3_start_c(long *sp)
{
    int    argc = (int)sp[0];
    char **argv = (char **)&sp[1];

    __libc_start_main(main, argc, argv,
                      NULL,     /* init */
                      NULL,     /* fini */
                      NULL,     /* rtld_fini */
                      sp);      /* stack_end */

    __builtin_unreachable();
}

/* Единственный naked-кусок — только достать sp и прыгнуть в C */
#if defined(__x86_64__)
__attribute__((naked, noreturn))
void _start(void)
{
    __asm__ volatile (
        "xorl %%ebp, %%ebp\n"
        "movq %%rsp, %%rdi\n"       /* 1-й аргумент = sp */
        "jmp  __r3_start_c\n"
        ::: "memory"
    );
}

#elif defined(__aarch64__)
__attribute__((naked, noreturn))
void _start(void)
{
    __asm__ volatile (
        "mov x29, #0\n"
        "mov x30, #0\n"
        "mov x0, sp\n"              /* 1-й аргумент = sp */
        "b   __r3_start_c\n"
        ::: "memory"
    );
}

#elif defined(__arm__)
__attribute__((naked, noreturn))
void _start(void)
{
    __asm__ volatile (
        "mov fp, #0\n"
        "mov lr, #0\n"
        "mov r0, sp\n"
        "b   __r3_start_c\n"
        ::: "memory"
    );
}

#elif defined(__riscv) && __riscv_xlen == 64
__attribute__((naked, noreturn))
void _start(void)
{
    __asm__ volatile (
        "li  s0, 0\n"
        "li  ra, 0\n"
        "mv  a0, sp\n"
        "tail __r3_start_c\n"
        ::: "memory"
    );
}
#endif

#endif
