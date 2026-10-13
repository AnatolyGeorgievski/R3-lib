#include <stdatomic.h>
#include <stdint.h>
#include <time.h>
#include "r3_syscall.h"
#include "r3_runtime.h"

// Системные константы Linux для работы с подсистемой Futex
#define FUTEX_WAIT 0
#define FUTEX_WAKE 1

// Структура нашего суверенного семафора (Размер всего 4 байта, malloc равен 0!)
typedef struct {
    volatile int count; // Атомарный счетчик доступных ресурсов
} r3_sem_t;

/**
 * @brief Инициализация семафора
 * @param sem Указатель на структуру семафора (память выделяется статически или на стеке)
 * @param pshared В POSIX задает общую память. У нас всегда 0 (внутри одного процесса/монолита)
 * @param value Начальное значение счетчика (например, block_count для пула памяти)
 */
int sem_init(r3_sem_t *sem, int pshared, unsigned int value) {
    (void)pshared; // Игнорируем неиспользуемый в bare-metal параметр
    if (!sem) return -1;
    
    atomic_store_explicit(&sem->count, (int32_t)value, __ATOMIC_RELEASE);
    return 0;
}

/**
 * @brief Неблокирующий захват ресурса (аналог sem_trywait)
 * @return 0 если ресурс успешно захвачен, -1 если ресурсов нет (errno = EAGAIN)
 */
int sem_trywait(r3_sem_t *sem) {
    register int count;
    do {
        count = atomic_int_get(&sem->count);
        if(count==0) {
			atomic_free(); 
			// __ldrex и __strex идут в паре, надо выполнить операцию __clrex, но кажется не обязательно
			return -1; // Ресурсов нет
		}
    } while(!atomic_int_compare_and_exchange(&sem->count, count, count-1));
    return 0;// ok
}

/**
 * @brief Ожидание и захват ресурса с наносекундным таймаутом (ядерная замена sem_timedwait)
 */
int sem_timedwait(r3_sem_t *sem, const struct timespec *abs_timeout) {
    long res = 0;
    if (sem_trywait(sem)<0) {
        // Если ресурсов нет (c <= 0), отправляем поток спать силами ядра Linux.
        // Сисколл SYS_futex проверит: если sem->count все еще равен 0, поток уснет.
        res = _syscall(SYS_futex, (uintptr_t)&sem->count, FUTEX_WAIT, 0, (uintptr_t)abs_timeout, (uintptr_t)NULL, 0);
    }
    return res;
}

/**
 * @brief Стандартное блокирующее ожидание ресурса без таймаута (аналог sem_wait)
 */
int sem_wait(r3_sem_t *sem) {
    return sem_timedwait(sem, NULL); // Передаем NULL в качестве бесконечного ожидания
}

/**
 * @brief Освобождение ресурса и пробуждение ждущих потоков (аналог sem_post)
 */
int sem_post(r3_sem_t *sem) {
    if (!sem) return -1;

    // Атомарно увеличиваем счетчик доступных ресурсов
    int32_t prev_count = __atomic_fetch_add(&sem->count, 1, __ATOMIC_RELEASE);

    // Если до увеличения значение счетчика было <= 0, это означает, 
    // что в системе есть один или несколько потоков, заснувших внутри SYS_futex.
    if (prev_count <= 0) {
        // Делаем быстрый системный вызов ядра Linux, чтобы разбудить ровно один поток
        _syscall(SYS_futex, (uintptr_t)&sem->count, FUTEX_WAKE, 1, (uintptr_t)NULL, (uintptr_t)NULL, 0);
    }

    return 0;
}
