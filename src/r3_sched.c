
#ifndef _GNU_SOURCE 
#define _GNU_SOURCE 
#endif

#include <time.h>
#include <stdint.h>
#include <stdarg.h>
#include <sched.h>
#include <unistd.h>
#include <sys/types.h>
#include "r3_syscall.h"
#include "r3_runtime.h"

int sched_yield(void) {
    long res = _syscall(SYS_sched_yield);
    return _posix_return(res);
}
int sched_setaffinity(pid_t pid, size_t cpusetsize, const cpu_set_t *mask) {
    long res = _syscall(SYS_sched_setaffinity, pid, cpusetsize, (uintptr_t)mask);
    return _posix_return(res);
}
int sched_getaffinity(pid_t pid, size_t cpusetsize, cpu_set_t *mask) {
    long res = _syscall(SYS_sched_getaffinity, pid, cpusetsize, (uintptr_t)mask);
    return _posix_return(res);
}
int sched_setparam(pid_t pid, const struct sched_param *param) {
    long res = _syscall(SYS_sched_setparam, pid, (uintptr_t)param);
    return _posix_return(res);
}
int sched_getparam(pid_t pid, struct sched_param *param) {
    long res = _syscall(SYS_sched_getparam, pid, (uintptr_t)param);
    return _posix_return(res);
}
int sched_setscheduler(pid_t pid, int policy, const struct sched_param *param) {
    long res = _syscall(SYS_sched_setscheduler, pid, policy, (uintptr_t)param);
    return _posix_return(res);
}
int sched_getscheduler(pid_t pid) {
    long res = _syscall(SYS_sched_getscheduler, pid);
    return _posix_return(res); // Внимание: при успехе возвращает policy (0, 1, 2 и т.д.)
}
int sched_get_priority_max(int policy) {
    long res = _syscall(SYS_sched_get_priority_max, policy);
    return _posix_return(res); // При успехе возвращает значение приоритета (например, 99)
}
int sched_get_priority_min(int policy) {
    long res = _syscall(SYS_sched_get_priority_min, policy);
    return _posix_return(res); // При успехе возвращает значение приоритета (например, 1)
}
pid_t gettid(void) {
    return (pid_t)_syscall(SYS_gettid);
}
