/*! \file r3_socket.c
 *  Минимальный сетевой слой поверх Linux syscall'ов без использования libc.

    Номера подфункций для sys_socketcall:
    #define SYS_X_SOCKET      1
    #define SYS_X_BIND        2
    #define SYS_X_CONNECT     3
    #define SYS_X_LISTEN      4
    #define SYS_X_ACCEPT      5
    #define SYS_X_GETSOCKNAME 6
    #define SYS_X_GETPEERNAME 7
    #define SYS_X_SOCKETPAIR  8
    #define SYS_X_SEND        9
    #define SYS_X_RECV        10
    #define SYS_X_SENDTO      11
    #define SYS_X_RECVFROM    12
    #define SYS_X_SHUTDOWN    13
    #define SYS_X_SETSOCKOPT  14
    #define SYS_X_GETSOCKOPT  15
    #define SYS_X_SENDMSG     16
    #define SYS_X_RECVMSG     17
    #define SYS_X_ACCEPT4     18

 */
#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include "r3_syscall.h"
#include <netinet/in.h>
#include <unistd.h>

int socket(int domain, int type, int protocol) {
    long res = _syscall(SYS_socket, domain, type, protocol);
    return _posix_return(res);
}
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    long res = _syscall(SYS_connect, sockfd, (uintptr_t)addr, addrlen);
    return _posix_return(res);
}
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    long res = _syscall(SYS_bind, sockfd, (uintptr_t)addr, addrlen);
    return _posix_return(res);
}
int listen(int sockfd, int backlog) {
    long res = _syscall(SYS_listen, sockfd, backlog);
    return _posix_return(res);
}
int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen) {
    long res = _syscall(SYS_setsockopt, sockfd, level, optname, (uintptr_t)optval, optlen);
    return _posix_return(res);
}
int getsockopt(int sockfd, int level, int optname, void *restrict optval, socklen_t *restrict optlen) {
    long res = _syscall(SYS_getsockopt, sockfd, level, optname, (uintptr_t)optval, (uintptr_t)optlen);
    return _posix_return(res);
}
int shutdown(int sockfd, int how) {
    long res = _syscall(SYS_shutdown, sockfd, how);
    return _posix_return(res);
}
int accept(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen) {
    long res = _syscall(SYS_accept4, sockfd, (uintptr_t)addr, (uintptr_t)addrlen, 0);
    return _posix_return(res);
}
int accept4(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen, int flags) {
    long res = _syscall(SYS_accept4, sockfd, (uintptr_t)addr, (uintptr_t)addrlen, flags);
    return _posix_return(res);
}
ssize_t send(int sockfd, const void *buf, size_t len, int flags) {
    long res = _syscall(SYS_sendto, sockfd, (uintptr_t)buf, len, flags, (uintptr_t)NULL, 0);
    return _posix_return_size(res);
}
ssize_t recv(int sockfd, void *buf, size_t len, int flags) {
    long res = _syscall(SYS_recvfrom, sockfd, (uintptr_t)buf, len, flags, (uintptr_t)NULL, (uintptr_t)NULL);
    return _posix_return_size(res);
}
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen) {
    long res = _syscall(SYS_sendto, sockfd, (uintptr_t)buf, len, flags, (uintptr_t)dest_addr, addrlen);
    return _posix_return_size(res);
}
ssize_t recvfrom(int sockfd, void *restrict buf, size_t len, int flags,
                 struct sockaddr *restrict src_addr, socklen_t *restrict addrlen) {
    long res = _syscall(SYS_recvfrom, sockfd, (uintptr_t)buf, len, flags, (uintptr_t)src_addr, (uintptr_t)addrlen);
    return _posix_return_size(res);
}

int getpeername(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen) {
    long res = _syscall(SYS_getpeername, sockfd, (uintptr_t)addr, (uintptr_t)addrlen);
    return _posix_return(res);
}

int getsockname(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen) {
    long res = _syscall(SYS_getsockname, sockfd, (uintptr_t)addr, (uintptr_t)addrlen);
    return _posix_return(res);
}
/// в отдельный файл
#include <netdb.h>
// ТАБЛИЦА ОТСОРТИРОВАНА ПО УБЫВАНИЮ: от -1 до -105
static const struct _r3_gai_err_map {
    int  code;
    char* msg;
} _r3_gai_errs[] = {
    { EAI_BADFLAGS,     "Invalid value for 'ai_flags' field" },    // -1
    { EAI_NONAME,       "NAME or SERVICE is unknown" },           // -2
    { EAI_AGAIN,        "Temporary failure in name resolution" }, // -3
    { EAI_FAIL,         "Non-recoverable failure in name res" },  // -4
    { EAI_NODATA,       "No address associated with NAME" },      // -5
    { EAI_FAMILY,       "ai_family not supported" },              // -6
    { EAI_SOCKTYPE,     "ai_socktype not supported" },            // -7
    { EAI_SERVICE,      "SERVICE not supported for ai_socktype" },// -8
    { EAI_ADDRFAMILY,   "Address family for NAME not supported" },// -9
    { EAI_MEMORY,       "Memory allocation failure" },            // -10
    { EAI_SYSTEM,       "System error returned in errno" },       // -11
    { EAI_OVERFLOW,     "Argument buffer overflow" },             // -12
    { EAI_INPROGRESS,   "Processing request in progress" },       // -100
    { EAI_CANCELED,     "Request canceled" },                     // -101
    { EAI_NOTCANCELED,  "Request not canceled" },                 // -102
    { EAI_ALLDONE,      "All requests done" },                    // -103
    { EAI_INTR,         "Interrupted by a signal" },              // -104
    { EAI_IDN_ENCODE,   "IDN encoding failed" }                   // -105
};
/**
 * @brief Поиск индекса ошибки в числовой таблице, отсортированной по убыванию
 * @return Точный индекс в массиве, либо -1, если ошибка не найдена
 */
static int _bsearch_eai(int target_code, const struct _r3_gai_err_map base[], int num) {
    int l = 0, u = num, mid;
    
    while (l < u) {
        mid = (l + u) >> 1; // Ваш быстрый сдвиг вместо деления
        register int element_code = base[mid].code;
      
        // Поскольку массив отсортирован по убыванию (-1, -2, ... -105), 
        // логика знаков инвертируется по сравнению со строками
        if (target_code > element_code)
            u = mid;
        else if (target_code < element_code)
            l = mid + 1;
        else
            return mid; // Возвращаем чистый точный индекс для выборки .msg
    }
    return -1; // Четкий маркер: элемент не найден
}
const char *gai_strerror(int errnum) {
    int num_elements = sizeof(_r3_gai_errs) / sizeof(_r3_gai_errs[0]);
    // Вызываем вашу адаптированную функцию бинарного поиска
    int idx = _bsearch_eai(errnum, _r3_gai_errs, num_elements);
    return (idx != -1) ? _r3_gai_errs[idx].msg : "Unknown getaddrinfo error";
}
#include <sys/ioctl.h>
#include <net/if.h>
#include <fcntl.h>
#include <stdio.h>
#include "r3_runtime.h"
#ifndef SIOCGIFNAME
#define SIOCGIFNAME 0x8910
#endif

char *if_indextoname(unsigned int index, char *name)
{
	struct ifreq ifr;
	int fd, r;
	fd = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (fd < 0) return 0;
	ifr.ifr_ifindex = index;
	r = ioctl(fd, SIOCGIFNAME, &ifr);
	close(fd);
	if (r < 0) return 0;
	return __builtin_strncpy(name, ifr.ifr_name, IF_NAMESIZE);
}
unsigned int if_nametoindex(const char *ifname) {
    char path[128];
    char buf[32];
    snprintf(path, sizeof(path), "/sys/class/net/%s/ifindex", ifname);
    int fd = openat(AT_FDCWD, path, O_RDONLY);
    if (fd < 0) return -1;
    ssize_t r = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (r <= 0) return -1;
    buf[r] = '\0';
    return (int)_strtoul(buf, NULL, 10);
}