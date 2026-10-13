#if 0
#define FUTEX_WAIT_BITSET   9
#define FUTEX_WAKE_BITSET   10

/**
 * \brief Ожидание изменения бита в памяти программы со стороны другого треда
 * \param flag_ptr  - указатель на 32-битную переменную в ОЗУ
 * \param wait_mask - маска битов, изменения которых мы ждем (например, 0x04)
 * \return если возвращаемое значение 0 - следует проверить код ошибки
 */
uint32_t osSignalWait(volatile uint32_t *signals, uint32_t mask, const struct timespec *timeout) {
    uint32_t flags = atomic_fetch_and(signals, ~mask);
    if (flags & mask)  return flags;
    long res = _syscall(SYS_futex, (uintptr_t)signals, FUTEX_WAIT_BITSET, (long)flags, (uintptr_t)timeout, (uintptr_t)NULL, mask);
    if (res<0) {
        _tls_errno = -res;
        return 0;
    }
    return atomic_fetch_and(signals, ~mask);
}
uint32_t osSignalSet(volatile uint32_t *signals, uint32_t mask) {
    return atomic_fetch_or(signals, mask);
}
// void osSignalNotify(volatile uint32_t *signals, uint32_t mask) {
//     const long waiters = 1;
//     _syscall(SYS_futex, (uintptr_t)signals, FUTEX_WAKE_BITSET, waiters, (uintptr_t)NULL, (uintptr_t)NULL, mask);
// }
void osSignalNotify(pid_t owner_tid, int rt_signal) {
    _syscall(SYS_tkill, (long)owner_tid, (long)rt_signal);
}
void osSchedYield(void) {
    _syscall(SYS_sched_yield);
}
#endif
#ifndef _GNU_SOURCE 
#define _GNU_SOURCE 
#endif
#define _LARGEFILE64_SOURCE
#include <sys/types.h>
#include <time.h>
#include <stdint.h>
#include <stdarg.h>
#include <unistd.h>
#include <stdatomic.h>
#include "r3_syscall.h"
#include "r3_runtime.h"

uid_t getuid(void) {
    long res = _syscall(SYS_getuid);
    return (uid_t)_posix_return(res);
}
gid_t getgid(void) {
    long res = _syscall(SYS_getgid);
    return (gid_t)_posix_return(res);
}
pid_t getpid(void) {
    return (pid_t)_syscall(SYS_getpid);
}
pid_t getppid(void) {
    return (pid_t)_syscall(SYS_getppid);
}
/**
 * \brief Системный вызов получения эффективного идентификатора пользователя (POSIX).
 * 
 * \return Эффективный UID текущего процесса (uid_t). Ошибки транслируются через _posix_return.
 */
uid_t geteuid(void) {
    long res = _syscall(SYS_geteuid);
    return (uid_t)_posix_return(res);
}
/**
 * \brief Системный вызов получения эффективного идентификатора группы (POSIX).
 * 
 * \return Эффективный GID текущего процесса (gid_t).
 */
gid_t getegid(void) {
    long res = _syscall(SYS_getegid);
    return (gid_t)_posix_return(res);
}

int kill(pid_t pid, int sig) {
    long res = _syscall(SYS_kill, pid, sig);
    return _posix_return(res);
}
int tkill(int tid, int sig) {
    long res = _syscall(SYS_tkill, (long)tid, (long)sig);
    return _posix_return(res);
}
// If tgid is specified as -1, tgkill() is equivalent to tkill().
int tgkill(int tgid, int tid, int sig) {
    long res = _syscall(SYS_tgkill, (long)tgid, (long)tid, (long)sig);
    return _posix_return(res);
}
int raise(int sig) {
	return kill(getpid(), sig);
}
int clock_gettime(clockid_t clk_id, struct timespec *tp){
#if defined(__linux__) && __SIZEOF_POINTER__ == 4
    long res = _syscall(SYS_clock_gettime64, clk_id, (uintptr_t)tp);
#else
    long res = _syscall(SYS_clock_gettime, clk_id, (uintptr_t)tp);
#endif
    return _posix_return(res);
}
int clock_getres(clockid_t clk_id, struct timespec *res_ts) {
#if defined(__linux__) && __SIZEOF_POINTER__ == 4
    long res = _syscall(SYS_clock_getres_time64, clk_id, (uintptr_t)res_ts);
#else
    long res = _syscall(SYS_clock_getres, clk_id, (uintptr_t)res_ts);
#endif
    return _posix_return(res);
}
int clock_settime(clockid_t clk_id, const struct timespec *tp) {
#if defined(__linux__) && __SIZEOF_POINTER__ == 4
    long res = _syscall(SYS_clock_settime64, clk_id, (uintptr_t)tp);
#else
    long res = _syscall(SYS_clock_settime, clk_id, (uintptr_t)tp);
#endif
    return _posix_return(res);
}
int clock_nanosleep(clockid_t clock_id, int flags,
                    const struct timespec *request, struct timespec *remain)
{
#if defined(__linux__) && __SIZEOF_POINTER__ == 4
    long res = _syscall(SYS_clock_nanosleep_time64,
                        clock_id, flags, (uintptr_t)request, (uintptr_t)remain);
#else
    long res = _syscall(SYS_clock_nanosleep,
                        clock_id, flags, (uintptr_t)request, (uintptr_t)remain);
#endif
    if (res < 0)
        return (int)(-res);
    return 0;
}
int reboot() {
    // 0xfee1dead и 672274793 — обязательные маркеры авторизации сисколла,
    // 0x01234567 (LINUX_REBOOT_CMD_REBOOT) — триггер физического RESET.
    _syscall(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, (uintptr_t)NULL);
    return 0;
}
/**
 * \brief Системный вызов замещения образа текущего процесса (POSIX / Linux)
 * \param pathname   Путь к исполняемому файлу или скрипту (например, "/tmp/fw-update")
 * \param argv       Массив аргументов командной строки, заканчивающийся NULL
 * \param envp       Массив переменных окружения (Environment), заканчивающийся NULL
 * \return При успешном вызове НЕ возвращает управление. При ошибке возвращает -1.
 */
int execve(const char *pathname, char *const argv[], char *const envp[]) {
    long res = _syscall(SYS_execve, (uintptr_t)pathname, (uintptr_t)argv, (uintptr_t)envp);
    // Сюда мы попадаем только в случае сбоя (файл не найден, нет прав выполнения)
    return _posix_return(res);
}

/**
 * \brief Системный вызов принудительного сброса кэшей ФС на физический носитель (POSIX / Linux)
 * Известен как "вызов последней надежды" перед перезагрузкой или выключением питания.
 * \return Всегда возвращает 0 (согласно семантике ядра Linux)
 */
void sync(void) {
    _syscall(SYS_sync, 0, 0, 0);
}
/**
 * @brief Безопасное получение случайных байт от ядра Linux
 * @param buf Буфер для записи случайных данных
 * @param buflen Количество запрашиваемых байт
 * @param flags Флаги (например, GRND_NONBLOCK = 0x0001) GRND_RANDOM
 * @return Количество полученных байт, или -1 в случае ошибки
 */
ssize_t getrandom(void *buf, size_t buflen, unsigned int flags) {
    long res = _syscall(SYS_getrandom, (uintptr_t)buf, buflen, flags);
    return _posix_return_size(res);
}
// #include <stdarg.h>
// int ioctl(int fd, unsigned long request, ...) {
//     void *arg = NULL;
//     va_list ap;
//     va_start(ap, request);
//     arg = va_arg(ap, void *);
//     va_end(ap);
//     long res = _syscall(SYS_ioctl, fd, request, (uintptr_t)arg);
//     return _posix_return(res);
// }

// Второй аргумент ioctl: musl (в т.ч. aarch64) — int; glibc LP64 — unsigned long.
#if defined(__GLIBC__) && __SIZEOF_POINTER__ == 8
typedef unsigned long ioctl_req_t;
#else
typedef int ioctl_req_t;
#endif

int ioctl(int fd, ioctl_req_t request, ...) {
    void *arg = NULL;
    va_list ap;
    va_start(ap, request);
    arg = va_arg(ap, void *);
    va_end(ap);
    
    // Системный вызов ядра Linux всегда принимает request как регистровое значение (long)
    long res = _syscall(SYS_ioctl, fd, (long)request, (uintptr_t)arg);
    return _posix_return(res);
}

int sysinfo(struct sysinfo *info) {
    long res = _syscall(SYS_sysinfo, (uintptr_t)info, 0, 0);
    return _posix_return(res);
}
#include <sys/mount.h>
/**
 * \brief Системная обертка для монтирования файловых систем (POSIX / Linux)
 * \param source           Путь к устройству или источнику (например, "proc", "/dev/sda1")
 * \param target           Целевая точка монтирования в FS (например, "/proc", "/mnt/nvram")
 * \param fs_type          Тип FS текстовой строкой (например, "proc", "sysfs", "ext4", "vfat", ubifs)
 * \param mountflags       Битовая маска флагов ядра (MS_RDONLY, MS_NOSUID, MS_NOEXEC и т.д.)
 * \param data             Указатель на кастомные опции монтирования, зависящие от ФС (или NULL)
 * \return 0 при успешном монтировании, -1 при ошибке (код ошибки пишется в _tls_errno)
 */
int mount(const char *source, const char *target,
          const char *fs_type, unsigned long mount_flags,
          const void *data) 
{
    long res = _syscall(SYS_mount, 
                        (uintptr_t)source, 
                        (uintptr_t)target, 
                        (uintptr_t)fs_type, 
                        (long)mount_flags, 
                        (uintptr_t)data);
                        
    return _posix_return(res);
}
/*!
 \brief Размонтирует файловую систему с поддержкой расширенных флагов (системный вызов).
 
 Функция выполняет прямой системный вызов ядра Linux для отсоединения целевой 
 точки монтирования. В отличие от классического umount, позволяет принудительно 
 прерывать операции ввода-вывода или выполнять ленивое отключение.

 \param target [in] Путь к точке монтирования (каталогу) в VFS.
 \param flags  [in] Флаги поведения: MNT_FORCE, MNT_DETACH, MNT_EXPIRE, UMOUNT_NOFOLLOW.
 \return Возвращает 0 при успешном размонтировании. В случае ошибки возвращает -1, 
         а код ошибки транслируется в поток выполнения через `_posix_return`.
 */
int umount2(const char *target, int flags) {
	// Системный вызов SYS_umount2 принимает 2 аргумента: 
	// указатель на строку пути и битовую маску флагов поведения ядра
	long res = _syscall(SYS_umount2, (uintptr_t)target, (long)flags);
	
	// Используем ваш внутренний диспетчер для обработки кодов ошибок Linux [-4095, -1]
	return _posix_return(res);
}
#ifndef loff_t
typedef int64_t loff_t;
#endif
/**
 * @brief Низкоуровневая реализация copy_file_range через макрос ядра _syscall / syscall
 */
ssize_t copy_file_range(int fd_in, loff_t *off_in, int fd_out, loff_t *off_out, size_t len, unsigned int flags)
{
    /* 
     * Вызываем встроенную функцию ядра, передавая номер сискалла и 6 аргументов.
     * Возвращает количество клонированных байт, либо -1 при ошибке (errno устанавливается ядром).
     */
    long res = _syscall(SYS_copy_file_range, fd_in, (uintptr_t)off_in,fd_out,  (uintptr_t)off_out, len, flags);
    return _posix_return(res);
}
