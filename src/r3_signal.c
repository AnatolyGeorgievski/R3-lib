// r3_signal.c
#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#include <signal.h>
#include <stdint.h>
#include <errno.h>
#include "r3_syscall.h"
#include <unistd.h>

// int raise(int sig) {
//     pid_t pid = getpid();
//     return kill(pid, sig);
// }

/* Размер маски, которую ожидает ядро (64 сигнала → 8 байт) _NSIG/8 */
#define _R3_NSIG       64
#define _R3_SIGSET_SIZE (_R3_NSIG / 8)

/* Структура, которую реально принимает ядро через rt_sigaction.
   Layout совпадает с kernel_sigaction на x86_64/aarch64/arm/riscv64. */
struct k_sigaction {
    void (*handler)(int);           /* sa_handler / sa_sigaction */
    unsigned long sa_flags;
    void (*restorer)(void);         /* sa_restorer (нужен на x86_64) */
    unsigned long sa_mask[_R3_SIGSET_SIZE / sizeof(unsigned long)];
};

/* Константы ядра (не из host <signal.h>) */
#ifndef SA_RESTORER
#  define SA_RESTORER  0x04000000
#endif
#ifndef SA_RESTART
#  define SA_RESTART   0x10000000
#endif

/* ---------- Restorer (сигнальный трамплин) ---------- */
#if defined(__x86_64__)
__asm__(
    ".text\n"
    ".global __r3_restore_rt\n"
    ".type   __r3_restore_rt, @function\n"
    "__r3_restore_rt:\n"
    "    movq $15, %rax\n"          /* SYS_rt_sigreturn */
    "    syscall\n"
    "    ud2\n"                     /* на всякий случай */
);
// Объявляем его прототип для Си-кода
extern void __r3_restore_rt(void);
#endif
// Нативный Си-интерфейс sigaction ядра R3, работающий со своими структурами
static int r3_sigaction(int sig, const struct k_sigaction *act, struct k_sigaction *old) {
    long res = _syscall(SYS_rt_sigaction, sig, (uintptr_t)act, (uintptr_t)old, _NSIG/8);
    if (res < 0) {
        _tls_errno = (int)(-res);
        return -1;
    }
    return 0;
}
int sigprocmask(int how, const sigset_t *set, sigset_t *oldset) {
    long res = _syscall(SYS_rt_sigprocmask, how, (uintptr_t)set, (uintptr_t)oldset, _NSIG/8);
    return _posix_return(res);
}
int sigtimedwait(const sigset_t *set, siginfo_t *info, const struct timespec *timeout) {
    long res;
    // do {
        res = _syscall(SYS_rt_sigtimedwait, (uintptr_t)set, (uintptr_t)info, (uintptr_t)timeout, _NSIG/8);
    // } while (res == -EINTR);
    return _posix_return(res);
}
int sigqueue(pid_t pid, int sig, const union sigval value) {
    siginfo_t info = {.si_signo = sig, .si_code  = SI_QUEUE,
        .si_pid   = getpid(), .si_uid   = 0, /* можно не заполнять */
        .si_value = value
    };
    long res = _syscall(SYS_rt_sigqueueinfo, pid, sig, (uintptr_t)&info);
    return _posix_return(res);
}

void (*signal(int sig, void (*func)(int)))(int) {
    struct k_sigaction kact = {
        .handler  = func,
#if defined(__x86_64__)
        .sa_flags = SA_RESTART | SA_RESTORER,
        .restorer = __r3_restore_rt,
#else
        .sa_flags = SA_RESTART,
#endif
    };
    struct k_sigaction kold;

    if (r3_sigaction(sig, &kact, &kold) < 0)
        return SIG_ERR;

    return kold.handler;
}

int sigemptyset(sigset_t *set) {
    unsigned long *bits = (unsigned long *)set;
    bits[0] = 0;
#if _R3_SIGSET_SIZE > __SIZEOF_LONG__
    bits[1] = 0;
#endif
    return 0;
}
int sigfillset(sigset_t *set) {
    unsigned long *bits = (unsigned long *)set;
    bits[0] = ~0UL;
#if _R3_SIGSET_SIZE > __SIZEOF_LONG__
    bits[1] = ~0UL;
#endif
    return 0;
}
int sigaddset(sigset_t *set, int sig) {
    if (sig < 1 || sig > _R3_NSIG) {
        _tls_errno = EINVAL;
        return -1;
    }
    unsigned long *bits = (unsigned long *)set;
    bits[0] |= 1UL << (sig - 1);
    return 0;
}
int sigdelset(sigset_t *set, int sig) {
    if (sig < 1 || sig > _R3_NSIG) {
        _tls_errno = EINVAL;
        return -1;
    }
    unsigned long *bits = (unsigned long *)set;
    bits[0] &= ~(1UL << (sig - 1));
    return 0;
}
int sigismember(const sigset_t *set, int sig) {
    if (sig < 1 || sig > _R3_NSIG) {
        _tls_errno = EINVAL;
        return -1;
    }
    unsigned long *bits = (unsigned long *)set;
    return !!(bits[0] & (1UL << (sig - 1)));
}
// int sigaction(int sig, const struct sigaction *act, struct sigaction *oldact) {
//     struct k_sigaction kact = {0}, kold = {0};

//     if (act) {
//         kact.handler  = act->sa_handler;
//         kact.sa_flags = act->sa_flags;
// #if defined(__x86_64__)
//         kact.sa_flags |= SA_RESTORER;
//         kact.restorer  = __r3_restore_rt;
// #endif
//         /* копируем только kernel-sized маску */
//         kact.sa_mask[0] = ((unsigned long *)&act->sa_mask)[0];
//     }

//     if (r3_sigaction(sig, act ? &kact : NULL, oldact ? &kold : NULL) < 0)
//         return -1;

//     if (oldact) {
//         oldact->sa_handler = kold.handler;
//         oldact->sa_flags   = kold.sa_flags;
//         ((unsigned long *)&oldact->sa_mask)[0] = kold.sa_mask[0];
// #if _R3_SIGSET_SIZE > __SIZEOF_LONG__
//         oldact->sa_mask.__val[1] = 0;
// #endif
//     }
//     return 0;
// }
int sigaction(int sig, const struct sigaction *act, struct sigaction *oldact) {
    struct k_sigaction kact = {0}, kold = {0};

    if (act) {
        kact.handler  = act->sa_handler;
        kact.sa_flags = act->sa_flags;
#if defined(__x86_64__)
        kact.sa_flags |= SA_RESTORER;
        kact.restorer  = __r3_restore_rt;
#endif
        /* копируем только kernel-sized маску */
        kact.sa_mask[0] = ((unsigned long *)&act->sa_mask)[0];
    }

    if (r3_sigaction(sig, act ? &kact : NULL, oldact ? &kold : NULL) < 0)
        return -1;

    if (oldact) {
        oldact->sa_handler = kold.handler;
        oldact->sa_flags   = kold.sa_flags;
        
        // Приводим маску хоста к стандартному указателю на массив
        unsigned long *host_mask = (unsigned long *)&oldact->sa_mask;
        
        host_mask[0] = kold.sa_mask[0];
#if _R3_SIGSET_SIZE > __SIZEOF_LONG__
        // Исправлено: безопасное зануление хвоста маски через указатель,
        // которое работает и на musl (ARMv7), и на glibc (x86_64)
        host_mask[1] = 0;
#endif
    }
    return 0;
}
