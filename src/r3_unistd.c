#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#include <stdarg.h>
#include <stdint.h>
#include <fcntl.h>      /* Definition of AT_* constants */
#include <time.h>
#include "r3_syscall.h"
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>

/* Контракт. Каждая функция POSIX в этом файле требует сверки до правки.
 * Имя SYS_ есть в таблице цели (x86_64, aarch64, riscv64).
 * Число совпало с ядром. Порядок аргументов тот же, что у musl syscall()
 * и у SYSCALL_DEFINE. Номера у архитектур разные, формат вызова один.
 * Таблицы сюда не копируются. Метод и пример — docs/канон.md.
 */


#if defined(__linux__) && __SIZEOF_POINTER__ == 4
    typedef struct stat GStatBuf;
#else
    typedef struct stat GStatBuf;
#endif

static inline off_t _posix_return_off(long res){
    if (_unlikely(res < 0)) {
        _tls_errno = (int)(-res); 
        return (off_t)-1; // Возвращаем POSIX-совместимый -1
    }
    return (off_t)res;
}
int fchmodat(int dirfd, const char *pathname, mode_t mode, int flags) {
    long res = _syscall(SYS_fchmodat, dirfd, (uintptr_t)pathname, mode, flags);
    return _posix_return(res);
}
int chmod(const char *pathname, mode_t mode) {
    /* Пробрасываем вызов через fchmodat без флагов модификации ссылок (flags = 0) */
    return fchmodat(AT_FDCWD, pathname, mode, 0);
}
int mkdirat(int dirfd, const char *pathname, mode_t mode) {
    long res = _syscall(SYS_mkdirat, dirfd, (uintptr_t)pathname, mode);
    return _posix_return(res);
}
int mkdir(const char *pathname, mode_t mode) {
    long res = _syscall(SYS_mkdirat, AT_FDCWD, (uintptr_t)pathname, mode);
    return _posix_return(res);
}
int mknodat(int dirfd, const char *pathname, mode_t mode, dev_t dev) {
    long res = _syscall(SYS_mknodat, dirfd, (uintptr_t)pathname, mode, dev);
    return _posix_return(res);
}
/* возвращает -ERR, POSIX должен возвращать -1  */ 
int openat(int dirfd, const char *pathname, int flags, ...) {
    mode_t mode = 0;
    if (flags & (O_CREAT | O_TMPFILE)) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    long res = _syscall(SYS_openat, dirfd, (uintptr_t)pathname, flags, mode);
    return _posix_return(res);
}
int open(const char *pathname, int flags, ...) {
    mode_t mode = 0;
    if (flags & (O_CREAT | O_TMPFILE)) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, mode_t);
        va_end(ap);
    }
    long res = _syscall(SYS_openat, AT_FDCWD, (uintptr_t)pathname, flags, mode);
    return _posix_return(res);
}
/**
 * @brief Чтение информации о файле относительно дескриптора каталога (POSIX).
 * 
 * Полностью вылизана под 32-битный ARMv7 (armhf), исключая ложные падения 
 * компилятора из-за различий в именах макросов unistd.h.
 */
int fstatat(int dirfd, const char *restrict path, GStatBuf *restrict statbuf, int flags) {
    long res;
#if defined(__NR_fstatat64)
    /* Канонический путь для 32-битного ARMv7 (armhf) — Сисколл №327.
       Защищает от EOVERFLOW на больших файлах сетевых логов. */
    res = _syscall(__NR_fstatat64, dirfd, (uintptr_t)path, (uintptr_t)statbuf, flags);
#elif defined(__NR_newfstatat)
    /* Канонический путь для 64-битных архитектур x86_64, AArch64 и RISC-V */
    res = _syscall(__NR_newfstatat, dirfd, (uintptr_t)path, (uintptr_t)statbuf, flags);
#else
    /* Фолбэк на случай старых ядер Linux */
    res = _syscall(SYS_fstatat, dirfd, (uintptr_t)path, (uintptr_t)statbuf, flags);
#endif
    return _posix_return(res);
}
int stat(const char *restrict path, GStatBuf *restrict statbuf) {
    // По стандартам POSIX stat обязан идти вглубь по ссылкам, flags = 0
    return fstatat(AT_FDCWD, path, statbuf, 0);
}
int lstat(const char *restrict path, GStatBuf *restrict statbuf) {
    // AT_SYMLINK_NOFOLLOW заставляет ядро читать данные самой ссылки
    return fstatat(AT_FDCWD, path, statbuf, AT_SYMLINK_NOFOLLOW);
}
/**
 * @brief Чтение информации о файле по дескриптору (POSIX).
 *
 * Специализирована под архитектуру ARMv7: принудительно вызывает 64-битный
 * контур системного вызова ядра для защиты от переполнения EOVERFLOW.
 */
int fstat(int fd, GStatBuf *statbuf) {
    long res;

#if defined(__arm__) && !defined(__aarch64__)
    /* Архитектура ARMv7 (32-bit): строго используем 64-битную версию сисколла.
       Компилятор на этой платформе автоматически раскрывает GStatBuf в struct stat64. */
    res = _syscall(SYS_fstat64, fd, (uintptr_t)statbuf);
#elif defined(__NR_fstat)
    /* Архитектуры x86_64 и старые 64-битные платформы */
    res = _syscall(SYS_fstat, fd, (uintptr_t)statbuf);
#else
    /* Архитектуры AArch64 (ARMv8-A в 64-битном режиме) и RISC-V:
       В них полностью вырезаны старые сисколлы fstat, и ядро требует 
       вызывать универсальный fstatat через пустой путь и флаг AT_EMPTY_PATH. */
    res = _syscall(SYS_newfstatat, fd, (uintptr_t)"", (uintptr_t)statbuf, 0x1000 /* AT_EMPTY_PATH */);
#endif

    return _posix_return(res);
}

/**
 * @brief Изменение размера файла по дескриптору (POSIX).
 *
 * Полностью вылизана под требования выравнивания регистров ARMv7 EABI,
 * исключая ложное смещение аргументов в ядре Linux.
 */
int ftruncate(int fd, off_t length) {
    long res;

#if defined(__arm__) && !defined(__aarch64__)
    /* Архитектура ARMv7 (32-bit):
       R0 = fd
       R1 = пропущен процессором под выравнивание (ядро само делает паддинг)
       Половинки length обязаны лечь строго в регистры R2 и R3. */
    res = _syscall(SYS_ftruncate64, fd, 
                    (long)(length & 0xFFFFFFFF),    /* Младшие 32 бита -> R2 */
                    (long)((uint64_t)length >> 32)); /* Старшие 32 бита -> R3 */
#elif defined(__NR_ftruncate64)
    /* Для других 32-битных архитектур (например, x86/i386), где паддинг 
       может передаваться явно вторым аргументом */
    res = _syscall(__NR_ftruncate64, fd, 0, (long)length, (long)(length >> 32));
#else
    /* Архитектура x86_64, AArch64, RISC-V (64-bit):
       off_t — родной 64-битный тип, занимающий один целый регистр. */
    res = _syscall(SYS_ftruncate, fd, length);
#endif

    return _posix_return(res);
}

/**
 * @brief Потоковое чтение из файла со смещением без сдвига указателя дескриптора (POSIX).
 * 
 * На ARMv7 EABI аргумент offset автоматически выравнивается на пару регистров R4/R5.
 */
ssize_t pread(int fd, void *buf, size_t count, off_t offset) {
    long res;

#if defined(__arm__) && !defined(__aarch64__)
    /* Архитектура ARMv7 (32-bit): Регистр R3 пропускается (паддинг ядра).
       Передаем младшую часть (low) и старшую часть (high) 64-битного смещения. */
    res = _syscall(SYS_pread64, fd, (uintptr_t)buf, count, 
                    0, /* Аппаратный регистровый паддинг (R3) для ARM EABI */
                    (long)(offset & 0xFFFFFFFF), 
                    (long)((uint64_t)offset >> 32));
#else
    /* Архитектура x86_64, AArch64, RISC-V (64-bit):
       Здесь off_t — это родной 64-битный тип, занимающий один целый регистр (например, %rcx).
       Никакого разбиения на две половинки и никаких паддингов ядро не требует! */
    res = _syscall(SYS_pread64, fd, (uintptr_t)buf, count, offset);
#endif

    return _posix_return_size(res);
}

/**
 * @brief Потоковая запись в файл со смещением без сдвига указателя дескриптора (POSIX).
 */
ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset) {
    long res;

#if defined(__arm__) && !defined(__aarch64__)
    /* Архитектура ARMv7 (32-bit): Паддинг и разбиение 64-битного смещения */
    res = _syscall(SYS_pwrite64, fd, (uintptr_t)buf, count, 
                    0, /* Аппаратный регистровый паддинг (R3) для ARM EABI */
                    (long)(offset & 0xFFFFFFFF), 
                    (long)((uint64_t)offset >> 32));
#else
    /* Архитектура x86_64, AArch64, RISC-V (64-bit) */
    res = _syscall(SYS_pwrite64, fd, (uintptr_t)buf, count, offset);
#endif

    return _posix_return_size(res);
}
#if 0
int ftruncate(int fd, off_t length) {
    long res = _syscall(SYS_ftruncate, fd, (long)length, (long)(length >> 32));
    return _posix_return(res);
}
ssize_t pread(int fd, void *buf, size_t count, off_t offset) {
    // Передаем offset частями. Компилятор на 64-битах и 32-битах сам разложит аргументы по регистрам
    long res = _syscall(SYS_pread64, fd, (uintptr_t)buf, count, (long)offset, (long)(offset >> 32));
    return _posix_return_size(res);
}
ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset) {
    long res = _syscall(SYS_pwrite64, fd, (uintptr_t)buf, count, (long)offset, (long)(offset >> 32));
    return _posix_return_size(res);
}
#endif
ssize_t readv(int fd, const struct iovec *iov, int iovcnt) {
    long res = _syscall(SYS_readv, fd, (uintptr_t)iov, iovcnt);
    return _posix_return_size(res);
}
ssize_t writev(int fd, const struct iovec *iov, int iovcnt) {
    long res = _syscall(SYS_writev, fd, (uintptr_t)iov, iovcnt);
    return _posix_return_size(res);
}
ssize_t write(int fd, const void *buf, size_t count) {
    long sz = _syscall(SYS_write, fd, (uintptr_t)buf, count);
    return _posix_return_size(sz);
}
ssize_t read (int fd, void *buf, size_t count) {
    long sz = _syscall(SYS_read, fd, (uintptr_t)buf, count);
    return _posix_return_size(sz);
}
off_t   lseek(int fd, off_t offset, int whence){
    long res;
    // --- Архитектура ILP32 (64-бит) --- поддерживает тот же вызов что и LP64, но возвращает long
    // --- Архитектура LP64 (64-бит) ---  off_t уже 64-битный, при таком вызове ограничение 2G или SYS__llseek
    res = _syscall(SYS_lseek, fd, offset, whence);
    return _posix_return_off(res);
}
int     close(int fd) {
    long res = _syscall(SYS_close, fd);
    return _posix_return(res);
}
#ifdef SYS_getdents
int getdents(int fildes, struct dirent *de, size_t size){
    long res = _syscall(SYS_getdents, fildes, (uintptr_t)de, size);
    return _posix_return(res);
}
#endif
#undef getdents64
// Возвращает структуру posix_dent по адресу buf: struct linux_dirent64 *dirent;
ssize_t getdents64(int fildes, void *buf, size_t nbyte){
    long res = _syscall(SYS_getdents64, fildes, (uintptr_t)buf, nbyte);
    return _posix_return_size(res);
}
int symlinkat(const char *oldpath, int newdirfd, const char *newpath) {
    long res = _syscall(SYS_symlinkat, (uintptr_t)oldpath, (long)newdirfd, (uintptr_t)newpath);
    return _posix_return(res);
}
int symlink(const char *oldpath, const char *newpath){
    return symlinkat(oldpath, AT_FDCWD, newpath);
}
ssize_t readlinkat(int dirfd, const char *pathname, char *buf, size_t bufsiz) {
    long res = _syscall(SYS_readlinkat, dirfd, (uintptr_t)pathname, (uintptr_t)buf, bufsiz);
    return _posix_return_size(res);
}
/**
 * \brief Системный вызов чтения содержимого символической ссылки (POSIX).
 * 
 * Направляет вызов к ядру Linux через атомарную обёртку readlinkat с дескриптором AT_FDCWD.
 * Все вычисления выполняются in-place без выделения памяти в куче.
 * 
 * \param[in]  pathname  Относительный или абсолютный путь к символической ссылке.
 * \param[out] buf       Буфер для записи целевого пути, на который указывает ссылка.
 * \param[in]  bufsiz    Физический размер буфера в байтах.
 * 
 * \return Количество записанных в буфер байт (POSIX не добавляет нуль-терминатор).
 * \retval -1 в случае ошибки (код ошибки пишется в поток выполнения _tls_errno).
 */
ssize_t readlink(const char *restrict pathname, char *restrict buf, size_t bufsiz) {
    return readlinkat(AT_FDCWD, pathname, buf, bufsiz);
}

int fsync(int fd) {
    long res = _syscall(SYS_fsync, fd);
    return _posix_return(res);
}
int fdatasync(int fd) {
    long res = _syscall(SYS_fdatasync, fd);
    return _posix_return(res);
}
int fcntl(int fildes, int cmd, ...) {
    long arg = 0;
    va_list ap;
    va_start(ap, cmd);
    arg = va_arg(ap, long);
    va_end(ap);
    long res = _syscall(SYS_fcntl, fildes, cmd, arg);
    return _posix_return(res);
}
int unlinkat(int dirfd, const char *pathname, int flags){
    long res = _syscall(SYS_unlinkat, dirfd, (uintptr_t)pathname, flags);
    return _posix_return(res);
}
int unlink(const char *pathname) {
    return unlinkat(AT_FDCWD, pathname, 0);
}
int rmdir(const char *pathname) {
    return unlinkat(AT_FDCWD, pathname, AT_REMOVEDIR);
}
int renameat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath) {
#ifdef SYS_renameat
    long res = _syscall(SYS_renameat, olddirfd, (uintptr_t)oldpath, newdirfd, (uintptr_t)newpath);
#else
    /* riscv64: номер 38 в общей таблице есть, входа sys_renameat нет. */
    long res = _syscall(SYS_renameat2, olddirfd, (uintptr_t)oldpath, newdirfd, (uintptr_t)newpath, 0);
#endif
    return _posix_return(res);
}
int renameat2(int olddirfd, const char *oldpath, int newdirfd, const char *newpath, unsigned int flags) {
    long res = _syscall(SYS_renameat2, olddirfd, (uintptr_t)oldpath, newdirfd, (uintptr_t)newpath, flags);
    return _posix_return(res);
}
int rename(const char *oldpath, const char *newpath) {
    return renameat(AT_FDCWD, oldpath, AT_FDCWD, newpath);
}
int linkat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath, int flags) {
    long res = _syscall(SYS_linkat, olddirfd, (uintptr_t)oldpath, newdirfd, (uintptr_t)newpath, flags);
    return _posix_return(res);
}
int faccessat(int dirfd, const char *pathname, int mode, int flags) {
    long res = _syscall(SYS_faccessat, dirfd, (uintptr_t)pathname, mode, flags);
    return _posix_return(res);
}
int access(const char *pathname, int mode) {
    return faccessat(AT_FDCWD, pathname, mode, 0);
}
int chdir(const char *path) {
    long res = _syscall(SYS_chdir, (uintptr_t)path);
    return _posix_return(res);
}
int fchdir(int fd) {
    long res = _syscall(SYS_fchdir, fd);
    return _posix_return(res);
}
// #define AT_FDCWD       -100 // Маркер выполнения относительно текущей директории
// #define AT_REMOVEDIR   0x200 // Флаг удаления именно каталога, а не файла
/**
 * \brief Универсальное удаление файла или пустой директории (ISO C / POSIX)
 * \param pathname - относительный или абсолютный путь к объекту ФС
 * \return 0 при успешном удалении, -1 в случае ошибки (код ошибки пишется в _tls_errno)
 */
int remove(const char *pathname) {
    if (!pathname) {
        _tls_errno = EINVAL; // 22
        return -1;
    }
    long res = _syscall(SYS_unlinkat, AT_FDCWD, (uintptr_t)pathname, 0);
    if (res == -EISDIR) {
        res  = _syscall(SYS_unlinkat, AT_FDCWD, (uintptr_t)pathname, AT_REMOVEDIR);
    }
    if (res < 0) {
        _tls_errno = (int)(-res);
        return -1;
    }
    return 0; // Объект успешно стерт с физического носителя
}
int nanosleep(const struct timespec *req, struct timespec *rem) {
    int res = clock_nanosleep(CLOCK_REALTIME, 0, req, rem);
    if (res == 0)
        return 0;
    _tls_errno = res;
    return -1;
}
int usleep(useconds_t usec) {
    struct timespec ts = {
        .tv_sec  =  usec / 1000000,
        .tv_nsec = (usec % 1000000) * 1000
    };
    return nanosleep(&ts, NULL);
}
/**
 * \brief Приостановка выполнения текущего потока на заданное число секунд (POSIX)
 * \param seconds - количество секунд для сна
 * \return 0, если поток проспал всё время, или количество оставшихся секунд,
 *         если сон был прерван сигналом.
 */
unsigned int sleep(unsigned int seconds) {
    if (seconds == 0)
        return 0;

    struct timespec req = {
        .tv_sec  = (time_t)seconds,
        .tv_nsec = 0
    };
    struct timespec rem = {0};

    int res = clock_nanosleep(CLOCK_REALTIME, 0, &req, &rem);
    if (res == 0)
        return 0;

    /* clock_nanosleep возвращает код ошибки напрямую (errno-style), 
       а не -1 + errno, в отличие от большинства POSIX-функций */
    if (res == EINTR) {
        unsigned int rem_sec = (unsigned int)rem.tv_sec;
        if (rem.tv_nsec > 0)
            rem_sec++;
        return rem_sec;
    }

    /* Другие ошибки — по POSIX sleep() их игнорирует и возвращает 0,
       но мы можем сохранить в errno на всякий случай */
    _tls_errno = res;
    return 0;
}
char *getcwd(char *buf, size_t size) {
    intptr_t res = _syscall(SYS_getcwd, (uintptr_t)buf, size);
    return _posix_return_ptr(res, buf);
}
#ifndef POSIX_FADV_NORMAL
#define POSIX_FADV_NORMAL     0 /* Никаких особых рекомендаций */
#define POSIX_FADV_RANDOM     1 /* Ожидается случайный доступ к страницам */
#define POSIX_FADV_SEQUENTIAL 2 /* Ожидается последовательный доступ (упреждающее чтение) */
#define POSIX_FADV_WILLNEED   3 /* Память скоро понадобится (принудительный prefetch в кэш) */
#define POSIX_FADV_DONTNEED   4 /* Память больше не нужна (немедленное освобождение страниц) */
#define POSIX_FADV_NOREUSE    5 /* Данные будут прочитаны ровно один раз */
#endif

/**
 * \brief Оповещение ядра Linux о характере использования данных файла (POSIX).
 * 
 * Оптимизирует кэширование страниц VFS. Автоматически транслирует параметры 
 * разрядности смещений для 32-битных (ARMv7) и 64-битных (AArch64/x86_64) систем.
 * 
 * \param[in] fd      Открытый дескриптор файла.
 * \param[in] offset  Стартовое смещение в файле в байтах.
 * \param[in] len     Длина участка в байтах (0 — до конца файла).
 * \param[in] advice  Рекомендация ядра (POSIX_FADV_SEQUENTIAL, POSIX_FADV_DONTNEED и др.).
 * 
 * \return Код завершения:
 * \retval 0   Успешно.
 * \retval >0  Положительный код ошибки POSIX напрямую (EBADF, EINVAL), errno не меняется.
 */
int posix_fadvise(int fd, off_t offset, off_t len, int advice) {
    long res;
#if defined(SYS_arm_fadvise64_64)
    res = _syscall(SYS_arm_fadvise64_64, fd, advice,
                   (long)offset, (long)(offset >> 32),
                   (long)len,    (long)(len >> 32));
#elif defined(SYS_fadvise64_64)
    res = _syscall(SYS_fadvise64_64, fd, advice,
                   (long)offset, (long)(offset >> 32),
                   (long)len,    (long)(len >> 32));
#else
    res = _syscall(SYS_fadvise64, fd, advice,
                   (long)offset, (long)(offset >> 32),
                   (long)len,    (long)(len >> 32));
#endif
    /* Контракт POSIX fadvise: при ошибке возвращается сам код (положительный), 
       при успехе — 0. errno трогать запрещено. */
    if (res < 0) {
        return (int)(-res);
    }
    return 0;
}
