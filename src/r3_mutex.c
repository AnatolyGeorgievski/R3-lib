#include <stdatomic.h>
#include <stdint.h>
#include <time.h>
#include <signal.h>
#include <errno.h>
#include "r3_syscall.h"
#include "r3_runtime.h"

// Системные константы Linux для работы с подсистемой Futex
#define FUTEX_WAIT 0
#define FUTEX_WAKE 1

typedef struct {
    volatile int count; // 1 - свободен, 0 - занят
} mtx_t;
/* =====================================================================
 * ⚖️ C11 threads compliance (ISO/IEC 9899:2011 §7.26)
 * ===================================================================== */

int  mtx_init(mtx_t *mtx, int type);
int  mtx_lock(mtx_t *mtx);
int  mtx_unlock (mtx_t *mtx);
int  mtx_trylock(mtx_t *mtx);
int  mtx_timedlock(mtx_t *mtx, const struct timespec *restrict ts);
void mtx_destroy(mtx_t *mtx);

enum {
    mtx_plain     = 0,  /* Простой нерекурсивный мьютекс */
    mtx_timed     = 1   /* Мьютекс с поддержкой таймаутов */
};
enum {
    thrd_success  = 0,  /* Успешное выполнение функции */
    thrd_timedout = 1,  /* Выход по таймауту */
    thrd_busy     = 2,  /* Ресурс занят */
    thrd_error    = 3   /* Системная ошибка */
};

int mtx_init(mtx_t *mtx, int type) {
    (void)type;
    if (!mtx) return thrd_error;
    
    atomic_store_explicit(&mtx->count, 1, __ATOMIC_RELEASE);
    return thrd_success;
}

int mtx_trylock(mtx_t *mtx) {
    register int count;
    do {
        count = atomic_int_get(&mtx->count);
        if (count == 0) {
			atomic_free(); 
			return thrd_busy; // Мьютекс уже занят потоком
		}
    } while (!atomic_int_compare_and_exchange(&mtx->count, count, count - 1));
    return thrd_success; // Успешно захвачен (переведен из 1 в 0)
}
int mtx_unlock(mtx_t *mtx) {
    if (!mtx) return -1;

    int prev_count = atomic_fetch_add_explicit(&mtx->count, 1, __ATOMIC_RELEASE);
    if (prev_count <= 0)
        _syscall(SYS_futex, (uintptr_t)&mtx->count, FUTEX_WAKE, 1, (uintptr_t)NULL, (uintptr_t)NULL, 0);
    return thrd_success;
}
void mtx_destroy(mtx_t *mtx) {
    (void)mtx;
}
int mtx_timedlock(mtx_t *mtx, const struct timespec *restrict ts) {
    if (!mtx) return thrd_error;

    while (mtx_trylock(mtx) != thrd_success) {
        long res = _syscall(SYS_futex, (uintptr_t)&mtx->count, FUTEX_WAIT, 0, (uintptr_t)ts, (uintptr_t)NULL, 0);
        if (res < 0) {
            if (res == -ETIMEDOUT) return thrd_timedout; 
            return thrd_error;
        }
    }
    return thrd_success;
}
int mtx_lock(mtx_t *mtx) {
    return mtx_timedlock(mtx, NULL); // Передаем NULL в качестве бесконечного ожидания
}
