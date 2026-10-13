#ifndef _R3_SYSCALL_H
#define _R3_SYSCALL_H

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/syscall.h>


#if defined(__x86_64__)
/* --- x86_64 ABI: rdi, rsi, rdx, r10, r8, r9. Syscall number in rax --- */
static inline long __syscall0(long n) {
    long ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall1(long n, long a1) {
    long ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall2(long n, long a1, long a2) {
    long ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall3(long n, long a1, long a2, long a3) {
    long ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall4(long n, long a1, long a2, long a3, long a4) {
    long ret;
    register long r10 __asm__("r10") = a4;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8  __asm__("r8")  = a5;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8) : "rcx", "r11", "memory");
    return ret;
}
static inline long __syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8  __asm__("r8")  = a5;
    register long r9  __asm__("r9")  = a6;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return ret;
}

#elif defined(__aarch64__)

/* --- AArch64 ABI: x0-x5. Syscall number in x8 */
static inline long __syscall0(long n) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0");
    __asm__ volatile ("svc #0" : "=r"(r0) : "r"(r8) : "memory");
    return r0;
}
static inline long __syscall1(long n, long a1) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8) : "memory");
    return r0;
}
static inline long __syscall2(long n, long a1, long a2) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    register long r1 __asm__("x1") = a2;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8), "r"(r1) : "memory");
    return r0;
}
static inline long __syscall3(long n, long a1, long a2, long a3) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    register long r1 __asm__("x1") = a2;
    register long r2 __asm__("x2") = a3;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8), "r"(r1), "r"(r2) : "memory");
    return r0;
}
static inline long __syscall4(long n, long a1, long a2, long a3, long a4) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    register long r1 __asm__("x1") = a2;
    register long r2 __asm__("x2") = a3;
    register long r3 __asm__("x3") = a4;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8), "r"(r1), "r"(r2), "r"(r3) : "memory");
    return r0;
}
static inline long __syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    register long r1 __asm__("x1") = a2;
    register long r2 __asm__("x2") = a3;
    register long r3 __asm__("x3") = a4;
    register long r4 __asm__("x4") = a5;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8), "r"(r1), "r"(r2), "r"(r3), "r"(r4) : "memory");
    return r0;
}
static inline long __syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    register long r8 __asm__("x8") = n;
    register long r0 __asm__("x0") = a1;
    register long r1 __asm__("x1") = a2;
    register long r2 __asm__("x2") = a3;
    register long r3 __asm__("x3") = a4;
    register long r4 __asm__("x4") = a5;
    register long r5 __asm__("x5") = a6;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r8), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory");
    return r0;
}

#elif defined(__arm__)
/* --- armhf / armv7 ABI: r0-r5. Syscall number in r7 --- */
static inline long __syscall0(long n) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0");
    __asm__ volatile ("svc #0" : "=r"(r0) : "r"(r7) : "memory");
    return r0;
}
static inline long __syscall1(long n, long a1) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7) : "memory");
    return r0;
}
static inline long __syscall2(long n, long a1, long a2) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7), "r"(r1) : "memory");
    return r0;
}
static inline long __syscall3(long n, long a1, long a2, long a3) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    register long r2 __asm__("r2") = a3;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2) : "memory");
    return r0;
}
static inline long __syscall4(long n, long a1, long a2, long a3, long a4) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    register long r2 __asm__("r2") = a3;
    register long r3 __asm__("r3") = a4;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3) : "memory");
    return r0;
}
static inline long __syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    register long r2 __asm__("r2") = a3;
    register long r3 __asm__("r3") = a4;
    register long r4 __asm__("r4") = a5;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4) : "memory");
    return r0;
}
static inline long __syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    register long r7 __asm__("r7") = n;
    register long r0 __asm__("r0") = a1;
    register long r1 __asm__("r1") = a2;
    register long r2 __asm__("r2") = a3;
    register long r3 __asm__("r3") = a4;
    register long r4 __asm__("r4") = a5;
    register long r5 __asm__("r5") = a6;
    __asm__ volatile ("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory");
    return r0;
}

#elif defined(__riscv) && __riscv_xlen == 64
/* --- riscv64 ABI: a0-a5. Syscall number in a7 --- */
static inline long __syscall0(long n) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0");
    __asm__ volatile ("ecall" : "=r"(r0) : "r"(r7) : "memory");
    return r0;
}
static inline long __syscall1(long n, long a1) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7) : "memory");
    return r0;
}
static inline long __syscall2(long n, long a1, long a2) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    register long r1 __asm__("a1") = a2;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7), "r"(r1) : "memory");
    return r0;
}
static inline long __syscall3(long n, long a1, long a2, long a3) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    register long r1 __asm__("a1") = a2;
    register long r2 __asm__("a2") = a3;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2) : "memory");
    return r0;
}
static inline long __syscall4(long n, long a1, long a2, long a3, long a4) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    register long r1 __asm__("a1") = a2;
    register long r2 __asm__("a2") = a3;
    register long r3 __asm__("a3") = a4;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3) : "memory");
    return r0;
}
static inline long __syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    register long r1 __asm__("a1") = a2;
    register long r2 __asm__("a2") = a3;
    register long r3 __asm__("a3") = a4;
    register long r4 __asm__("a4") = a5;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4) : "memory");
    return r0;
}
static inline long __syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    register long r7 __asm__("a7") = n;
    register long r0 __asm__("a0") = a1;
    register long r1 __asm__("a1") = a2;
    register long r2 __asm__("a2") = a3;
    register long r3 __asm__("a3") = a4;
    register long r4 __asm__("a4") = a5;
    register long r5 __asm__("a5") = a6;
    __asm__ volatile ("ecall" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory");
    return r0;
}
#endif

#define __R3_GET_MACRO(_1,_2,_3,_4,_5,_6,_7,NAME,...) NAME
#define _syscall(...) __R3_GET_MACRO(__VA_ARGS__, __syscall6, __syscall5, __syscall4, __syscall3, __syscall2, __syscall1, __syscall0)(__VA_ARGS__)

#ifndef _unlikely
#define _unlikely(x)     __builtin_expect(!!(x), 0)
#endif

extern volatile int _tls_errno;
static inline int _posix_return(long res){
    if (_unlikely(res < 0)) {
        _tls_errno = (int)(-res); 
        return -1; // Возвращаем POSIX-совместимый -1
    }
    return (int)res;
}
static inline int _posix_return_ssize(long res){
	if (_unlikely((uintptr_t)res >= (uintptr_t)-4095)) {
		_tls_errno = (int)(-res);
		return -1;
	}
	return (ssize_t)res;
}
static inline ssize_t _posix_return_size(long res){
    if (_unlikely(res < 0)) {
        _tls_errno = (int)(-res); 
        return (ssize_t)-1; // Возвращаем POSIX-совместимый -1
    }
    return (ssize_t)res;
}
static inline void *_posix_return_ptr(intptr_t res, void *buf) {
    if (_unlikely(res < 0)) {
        _tls_errno = (int)(-res);
        return NULL; // Возвращаем POSIX-совместимый NULL
    }
    return buf; // При успехе возвращаем переданный буфер
}
#endif
