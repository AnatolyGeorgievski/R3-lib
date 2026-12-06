/* r3_select.c — plain + time64, три платформы */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <time.h>
#include <poll.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <sys/select.h>
#include "r3_syscall.h"

/* снять редиректы musl */
#undef pselect
#undef select
#undef ppoll
#undef poll
#undef __pselect_time64
#undef __select_time64
#undef __ppoll_time64
#undef __poll_time64

struct _r3_sigmask { const sigset_t *ss; size_t len; };

#if __SIZEOF_POINTER__ == 4
struct __kernel_timespec64 {
    int64_t tv_sec;
    long    tv_nsec;
    int     :32;
} __attribute__((aligned(8)));
#endif

int pselect(int nfds, fd_set *r, fd_set *w, fd_set *e,
            const struct timespec *ts, const sigset_t *mask)
{
    struct _r3_sigmask blk = { .ss = mask, .len = mask ? 8 : 0 };
#if defined(SYS_pselect6_time64) && __SIZEOF_POINTER__ == 4
    struct __kernel_timespec64 kts, *kp = NULL;
    if (ts) {
        kts.tv_sec  = ts->tv_sec;
        kts.tv_nsec = ts->tv_nsec;
        kp = &kts;
    }
    long res = _syscall(SYS_pselect6_time64, nfds,
                        (uintptr_t)r, (uintptr_t)w, (uintptr_t)e,
                        (uintptr_t)kp, (uintptr_t)&blk);
#else
    long res = _syscall(SYS_pselect6, nfds,
                        (uintptr_t)r, (uintptr_t)w, (uintptr_t)e,
                        (uintptr_t)ts, (uintptr_t)&blk);
#endif
    return _posix_return(res);
}

int select(int nfds, fd_set *r, fd_set *w, fd_set *e, struct timeval *tv)
{
#if __SIZEOF_POINTER__ == 4
    struct __kernel_timespec64 ts, *p = NULL;
#else
    struct timespec ts, *p = NULL;
#endif
    if (tv) {
        ts.tv_sec  = tv->tv_sec;
        ts.tv_nsec = tv->tv_usec * 1000L;
        p = &ts;
    }
    return pselect(nfds, r, w, e, (const struct timespec *)p, NULL);
}

int ppoll(struct pollfd *fds, nfds_t nfds,
          const struct timespec *ts, const sigset_t *mask)
{
    size_t slen = mask ? 8 : 0;
#if defined(SYS_ppoll_time64) && __SIZEOF_POINTER__ == 4
    struct __kernel_timespec64 kts, *kp = NULL;
    if (ts) {
        kts.tv_sec  = ts->tv_sec;
        kts.tv_nsec = ts->tv_nsec;
        kp = &kts;
    }
    long res = _syscall(SYS_ppoll_time64, (uintptr_t)fds, nfds,
                        (uintptr_t)kp, (uintptr_t)mask, slen);
#else
    long res = _syscall(SYS_ppoll, (uintptr_t)fds, nfds,
                        (uintptr_t)ts, (uintptr_t)mask, slen);
#endif
    return _posix_return(res);
}

int poll(struct pollfd *fds, nfds_t nfds, int ms)
{
#if __SIZEOF_POINTER__ == 4
    struct __kernel_timespec64 ts, *p = NULL;
#else
    struct timespec ts, *p = NULL;
#endif
    if (ms >= 0) {
        ts.tv_sec  =  ms / 1000;
        ts.tv_nsec = (ms % 1000) * 1000000L;
        p = &ts;
    }
    return ppoll(fds, nfds, (const struct timespec *)p, NULL);
}