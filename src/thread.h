/*! C11 thread compatibility layer
Использую совместимые треды чтобы легче переносить на CMSIS-RTOS
Хидер thread.h отсуствует на Linux
 */
#ifndef THREAD_H
#define THREAD_H
#include <stdint.h>
#include <stdio.h>
#include <stdnoreturn.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

#include <pthread.h>
#include <sched.h>
//#include <semaphore.h> -- семафоры от POSIX

#if !defined(__linux__)
//  typedef long clock_t;
#ifndef _CLOCK_T_DEFINED
#define _CLOCK_T_DEFINED
typedef uint32_t clock_t; // [C11] должен быть определен где-то в <time.h>
#endif // _CLOCK_T_DEFINED
#ifndef _SIG_ATOMIC_T_DEFINED

#define _SIG_ATOMIC_T_DEFINED
typedef volatile uint32_t sig_atomic_t; // [C11] должен быть определен где-то в <signal.h>
#endif // _SIG_ATOMIC_T_DEFINED
#endif
typedef struct _Process osProcess_t;

//#define TCB_FROM_QUEUE(lst) ((TCB*)((void*)lst - __builtin_offsetof(TCB, queue_next)))

#if 1 // все это определено в threads.h
typedef pthread_t thrd_t;
typedef pthread_mutex_t mtx_t;
typedef pthread_cond_t cnd_t;
typedef pthread_key_t tss_t;
// typedef pthread_once_t once_flag;

typedef int (*thrd_start_t)(void*);
typedef void (*tss_dtor_t)(void*);

enum {
	mtx_plain		= 0,
	mtx_recursive	= 1,
	mtx_timed		= 2,
};
/*!
	thrd_success =0,
	thrd_timedout= -ETIMEDOUT,
	thrd_error = -EINVAL,
	thrd_busy  = -EBUSY,
	thrd_nomem = -ENOMEM,
	-EINTR
 */
enum {
	thrd_success =0,
	thrd_timedout =-ETIMEDOUT,
	thrd_error = -EINVAL,
	thrd_busy  = -EBUSY,
	thrd_nomem = -ENOMEM,
};

static inline int  thrd_create(thrd_t *thr, thrd_start_t func, void *arg) {
        struct sched_param param;
		int ret;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
        if (ret)
            printf("pthread create joinable failed\n");
#if 1
        /* Set scheduler policy and priority of pthread */
        ret = pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
        if (ret)
            printf("pthread setschedpolicy failed\n");
        /* Use scheduling parameters of attr */
        ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
        if (ret) {
                printf("pthread setinheritsched failed\n");
        }
#endif
out:
    return pthread_create(thr, NULL, (void* (*)(void*))func, arg);

	
}
/*! \brief привязка к CPU 
 */
static inline int  thrd_create_ext(thrd_t *thr, thrd_start_t func, void *arg, int prio, int cpuid) {
        pthread_attr_t attr;
		int ret;
        pthread_attr_init(&attr);
        ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
        if (ret)
            printf("pthread create joinable failed\n");
        /* Set scheduler policy and priority of pthread */
        ret = pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
        if (ret) {
                printf("pthread setschedpolicy failed\n");
        }
#if 0
        struct sched_param param;
        param.sched_priority = prio;
        ret = pthread_attr_setschedparam(&attr, &param);
        if (ret) {
                printf("pthread setschedparam failed\n");
        }
        /* Use scheduling parameters of attr */
        ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
        if (ret) {
                printf("pthread setinheritsched failed\n");
        }
#endif
#if defined(_GNU_SOURCE) && defined(__linux__)
    cpu_set_t cpuset[1];// = CPU_ALLOC(4);

    CPU_ZERO(cpuset);       //clears the cpuset
    CPU_SET (cpuid, cpuset); //set CPU 2 on cpuset

    pthread_attr_setaffinity_np(&attr, sizeof(cpuset), cpuset);
    //CPU_FREE(cpuset);
#endif
out:
    return pthread_create(thr,  &attr, (void* (*)(void*))func, arg);

	
}
static inline thrd_t thrd_current(void){
    return pthread_self();
}
static inline int  thrd_detach(thrd_t thr){
    return pthread_detach(thr);
}
static inline int  thrd_equal(thrd_t thr0, thrd_t thr1){
    return pthread_equal(thr0, thr1);
}
static inline _Noreturn void thrd_exit(int res){
    pthread_exit((void*)(intptr_t)res);
    while(1);
}
static inline int  thrd_join(thrd_t thr, int *res){
    return pthread_join(thr, (void**)res);
}
int  thrd_sleep(const struct timespec *duration, struct timespec *remaining);
static inline void thrd_yield(void){
    sched_yield();
}

int  mtx_init(mtx_t *mtx, int type);
int  mtx_lock(mtx_t *mtx);
void mtx_destroy(mtx_t *mtx);
int  mtx_timedlock(mtx_t *restrict mtx, const struct timespec *restrict ts);
int  mtx_trylock(mtx_t *mtx);
int  mtx_unlock (mtx_t *mtx);

int  cnd_broadcast(cnd_t *cond);
void cnd_destroy(cnd_t *cond);
int  cnd_init(cnd_t *cond);
int  cnd_signal(cnd_t *cond);
int  cnd_timedwait(cnd_t *restrict cond, mtx_t *restrict mtx, const struct timespec *restrict ts);
int  cnd_wait(cnd_t *cond, mtx_t *mtx);
#endif //0
#endif // THREAD_H
