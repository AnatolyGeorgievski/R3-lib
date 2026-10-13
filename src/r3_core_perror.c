#include <stdio.h>
#include <errno.h>
#include <stddef.h>
static const char* _r3_errs[] = {
    // --- [Базовые системные ошибки ядра] ---
    [EPERM]           = "Operation not permitted",
    [ENOENT]          = "No such file or directory",
    [ESRCH]           = "No such process",
    [EINTR]           = "Interrupted system call",
    [EIO]             = "Input/output error",
    [ENXIO]           = "No such device or address",
    [E2BIG]           = "Argument list too long",
    [ENOEXEC]         = "Exec format error",
    [EBADF]           = "Bad file descriptor",
    [ECHILD]          = "No child processes",
    [EAGAIN]          = "Resource temporarily unavailable",
#if defined(EWOULDBLOCK) && (EWOULDBLOCK != EAGAIN)
    [EWOULDBLOCK]     = "Operation would block",
#endif
    [ENOMEM]          = "Cannot allocate memory",
    [EACCES]          = "Permission denied",
    [EFAULT]          = "Bad address",
    [EBUSY]           = "Device or resource busy",
    [EEXIST]          = "File exists",
    [EXDEV]           = "Invalid cross-device link",
    [ENODEV]          = "No such device",
    [ENOTDIR]         = "Not a directory",
    [EISDIR]          = "Is a directory",
    [EINVAL]          = "Invalid argument",
    [ENFILE]          = "Too many open files in system",
    [EMFILE]          = "Too many open files",
    [ENOTTY]          = "Inappropriate ioctl for device",
    [EFBIG]           = "File too large",
    [ENOSPC]          = "No space left on device",
    [ESPIPE]          = "Illegal seek",
    [EROFS]           = "Read-only file system",
    [EMLINK]          = "Too many links",
    [EPIPE]           = "Broken pipe",
    [EDOM]            = "Numerical argument out of domain",
    [ERANGE]          = "Numerical result out of range",
    [ENAMETOOLONG]    = "File name too long",
    [ENOLCK]          = "No locks available",
    [ENOSYS]          = "Function not implemented",
    [ENOTEMPTY]       = "Directory not empty",
    [ELOOP]           = "Too many levels of symbolic links",

    // --- [Сетевой стек и IPC (Обязательно по POSIX.1-2024)] ---
    [ENOMSG]          = "No message of desired type",
    [EIDRM]           = "Identifier removed",
    [ENOSTR]          = "Device not a stream",
    [ENODATA]         = "No data available",
    [ETIME]           = "Timer expired",
    [ENOSR]           = "Out of streams resources",
    [ENOLINK]         = "Link has been severed",
    [EPROTO]          = "Protocol error",
#if defined(EMULTIHOP)
    [EMULTIHOP]       = "Multihop attempted",
#endif
    [EBADMSG]         = "Bad message",
    [ENOTSOCK]        = "Socket operation on non-socket",
    [EDESTADDRREQ]    = "Destination address required",
    [EMSGSIZE]        = "Message too long",
    [EPROTOTYPE]      = "Protocol wrong type for socket",
    [ENOPROTOOPT]     = "Protocol not available",
    [EPROTONOSUPPORT] = "Protocol not supported",
    [ENOTSUP]         = "Operation not supported",
#if defined(EOPNOTSUPP) && (EOPNOTSUPP != ENOTSUP)
    [EOPNOTSUPP]      = "Operation not supported on socket",
#endif
    [EAFNOSUPPORT]    = "Address family not supported by protocol",
    [EADDRINUSE]      = "Address already in use",
    [EADDRNOTAVAIL]   = "Cannot assign requested address",
    [ENETDOWN]        = "Network is down",
    [ENETUNREACH]     = "Network is unreachable",
    [ENETRESET]       = "Network dropped connection on reset",
    [ECONNABORTED]    = "Software caused connection abort",
    [ECONNRESET]      = "Connection reset by peer",
    [ENOBUFS]         = "No buffer space available",
    [EISCONN]         = "Transport endpoint is already connected",
    [ENOTCONN]        = "Transport endpoint is not connected",
#if defined(ESHUTDOWN)
    [ESHUTDOWN]       = "Cannot send after transport endpoint shutdown",
#endif
    [ETIMEDOUT]       = "Connection timed out",
    [ECONNREFUSED]    = "Connection refused",
    [EHOSTUNREACH]    = "No route to host",
    [EALREADY]        = "Operation already in progress",
    [EINPROGRESS]     = "Operation now in progress",
#if defined(ESTALE)
    [ESTALE]          = "Stale file handle",
#endif
    // --- [Потоки, синхронизация и виртуальная память] ---
#if defined(EDQUOT)
    [EDQUOT]          = "Disk quota exceeded",
#endif
    [ECANCELED]       = "Operation canceled",
    [EOWNERDEAD]      = "Owner died",
    [ENOTRECOVERABLE] = "State not recoverable",
    [ETXTBSY]         = "Text file busy",
    [EOVERFLOW]       = "Value too large for defined data type",
    [EILSEQ]          = "Invalid or incomplete multibyte or wide character"
};
char *strerror(int err) {
    if (err >= 0 && err < (int)(sizeof(_r3_errs) / sizeof(_r3_errs[0])) && _r3_errs[err] != NULL)
        return (char*)_r3_errs[err];
    return "Unknown error";
}
void perror(const char *domain) {
    int err = errno;
    fprintf(stderr, "%s: %s\n", domain, strerror(err));
}
// ETXTBSY (Text file busy)