       

#include <stdio.h>
#include <stdarg.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "r3_syscall.h"       

// Команда записи в кольцевой буфер printk согласно kernel/printk/syslog.c

/* Системные действия klogctl / SYS_syslog согласно спецификации ядра Linux */
#define SYSLOG_ACTION_CLOSE           0  /* Закрыть журнал (деактивировать сисколл, не используется) */
#define SYSLOG_ACTION_OPEN            1  /* Открыть журнал (активировать сисколл, не используется) */
#define SYSLOG_ACTION_READ            2  /* Блокирующее чтение из /proc/kmsg (ждет появления новых логов) */
#define SYSLOG_ACTION_READ_ALL        3  /* Считать весь накопленный буфер на стеке (аналог dmesg) */
#define SYSLOG_ACTION_READ_CLEAR      4  /* Считать весь буфер И очистить его из памяти ядра (dmesg -c) */
#define SYSLOG_ACTION_CLEAR           5  /* Просто очистить кольцевой буфер ядра (dmesg -C) */
#define SYSLOG_ACTION_CONSOLE_OFF     6  /* Запретить ядру выводить printk на физическую консоль/экран */
#define SYSLOG_ACTION_CONSOLE_ON      7  /* Разрешить ядру выводить printk на физическую консоль/экран */
#define SYSLOG_ACTION_CONSOLE_LEVEL   8  /* Установить уровень логирования консоли (аргумент len = уровень от 1 до 8) */
#define SYSLOG_ACTION_SIZE_UNREAD     9  /* Получить количество байт, готовых к чтению в /proc/kmsg */
#define SYSLOG_ACTION_SIZE_BUFFER    10  /* Получить полный физический размер кольцевого буфера ядра */

#if 1
#include <sys/un.h>
void vsyslog(int priority, const char *format, va_list ap) {
    char buf[BUFSIZ];
    int offs = 0;
    
    // 1. Формируем стандартный заголовок приоритета syslog: "<%d>"
    buf[offs++] = '<'; 
    // Защита маской, как у вас, захватываем Facility + Severity 
    // (обычно priority & 0xff, но если только Severity, то priority & 7)
    int prio = priority & 0xff; 
    if (prio > 99) {
        buf[offs++] = '0' + (prio / 100);
        buf[offs++] = '0' + ((prio / 10) % 10);
    } else if (prio > 9) {
        buf[offs++] = '0' + (prio / 10);
    }
    buf[offs++] = '0' + (prio % 10);
    buf[offs++] = '>'; 
    
    // 2. Форматируем пользовательскую строку лога
    offs += vsnprintf(buf + offs, BUFSIZ - 2 - offs, format, ap);
    
    // 3. Syslog-демоны любят, когда строка заканчивается на \n (не обязательно, но желательно)
    if (offs > 0 && buf[offs - 1] != '\n' && offs < BUFSIZ - 1) {
        buf[offs++] = '\n';
    }
    buf[offs] = '\0';

    // 4. Низкоуровневая отправка через Unix Socket без привязки к стандартной glibc
    // Создаем Unix Domain Socket для датаграмм (SOCK_DGRAM)
    // Используем ваш внутренний аналог системного вызова socket (например, через _syscall)
    int fd = (int)_syscall(SYS_socket, AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return;

    struct sockaddr_un addr;
    __builtin_bzero(&addr, sizeof(addr));
    addr.sun_family = AF_UNIX;
    
    // Записываем путь к системному сокету логов. 
    // Поскольку strncpy у вас кастомный, используем его или инлайн-копирование
    // У вас в кодовой базе заявлен r3_core_strncpy.c
    char *dst = addr.sun_path;
    const char *src = "/dev/log";
    while (*src) *dst++ = *src++;
    *dst = '\0';

    // Для SOCK_DGRAM не обязательно делать connect(), можно слать через sendto(),
    // но connect() + write() эффективнее, если бы сокет жил долго.
    // Для атомарного "выстрелил и забыл" делаем connect на системный /dev/log
    if (_syscall(SYS_connect, (long)fd, (uintptr_t)&addr, sizeof(addr)) == 0) {
        // Делаем прямой системный вызов SYS_write в сокет логов
        _syscall(SYS_write, (long)fd, (uintptr_t)buf, offs);
    }
    
    // Закрываем дескриптор сокета
    _syscall(SYS_close, fd, 0, 0);
}
void syslog(int priority, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    vsyslog(priority, format, ap);
    va_end(ap);
}
#endif
/**
 * @brief Стандартный musl/glibc аналог для чтения буфера printk ядра Linux.
 * Полностью соответствует "гражданству POSIX" и не конфликтует с syslog().
 */
int klogctl(int type, char *bufp, int len) {
    if (!bufp || len <= 0) return -1;
    return (int)_syscall(SYS_syslog, (long)type, (uintptr_t)bufp, (long)len);
}
