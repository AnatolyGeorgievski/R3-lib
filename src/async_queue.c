#include <stdint.h>
#include <stddef.h>
#include "atomic.h"
#include <glib.h>
//#include "r3_slice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#define ASYNC_ATOMICS 1
typedef struct _osAsyncQueue osAsyncQueue_t;
typedef struct _List List_t;

struct _List {
    List_t* next;
    void* data;
};
#ifdef ASYNC_SEMA
struct _osAsyncQueue {
    sem_t sem;
    List_t *head;
    volatile List_t *tail;
};
#elif ASYNC_ATOMICS
struct _osAsyncQueue {
    List_t *head;
    volatile List_t *tail;
};
#endif
/*! \defgroup Очередь асинхронная неблокирующая

Реализация очереди типа FIFO на атомарных операциях
В качестве примитивов синхронизации используются безымянные семафоры POSIX.
Семафоры используются для подсчета числа пакетов в очереди.
Реализация подходит для Windows, Linux и CMSIS RTOS.
*/
void osAsyncQueueInit(osAsyncQueue_t* queue)
{
#ifdef ASYNC_ATOMICS
    queue->head=NULL;
    queue->tail=NULL;
#elif !defined(ASYNC_SEMA)
	return;
#else
    queue->head=NULL;
    queue->tail=NULL;
    if (sem_init(&queue->sem, 0, 0)){
        printf("SEM: init fail\n");
		exit(1);
    }
#endif
}
/*! \brief функция обращения списка */
static List_t * list_reverse(List_t* list)
{
    List_t* top = NULL;
    while (list) {
        List_t* list_next = list->next;
        list->next = top;
        top = list;
        list = list_next;
    }
    return top;
}
/*! \brief Длина очереди */
int   osAsyncQueueLen(osAsyncQueue_t* queue)
{
#ifdef ASYNC_ATOMICS
    return -1;// не ясно
#elif !defined(ASYNC_SEMA)
	return g_async_queue_length(queue);
#else
    int len =0;
    if(sem_getvalue(&queue->sem, &len)){
        printf("SEM: wait list %d\n", -len);
    }
    return len;
#endif
}
/*! \brief Взять данные из очереди
    \param queue - очередь
    \param timeout - таймаут в микросекундах, не более одной секунды
    \return данные или NULL (таймаут), очередь пуста
 */
void* osAsyncQueueGet(osAsyncQueue_t* queue, uint32_t timeout)
{
#ifdef ASYNC_ATOMICS
    void* data = NULL;
    if (queue->head==NULL) {
        queue->head = (List_t*)atomic_pointer_exchange(&queue->tail, NULL);
        if (queue->head) {
            queue->head = list_reverse((List_t*)queue->head);
        }
    }
    if (queue->head) {
        List_t* list = queue->head;
        queue->head = list->next;
        data = list->data;
        g_slice_free1(sizeof(List_t), (void*)list);// а вот это зачем? Надо выделение из массива прикрутить
    }
    return data;
#elif !defined(ASYNC_SEMA)
	return g_async_queue_try_pop(queue);
#else
    if (timeout==0) {
        if(sem_trywait(&queue->sem)){
            return NULL;
        }
    } else {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_nsec+=timeout*1000;
        if (ts.tv_nsec>=1000000000){
            ts.tv_nsec-=1000000000;
            ts.tv_sec++;
        }
        if (sem_timedwait(&queue->sem, &ts)){
            if (errno!=ETIMEDOUT) {
				printf("SEM: wait fail %d %s\n", errno, strerror(errno));
				_Exit(-1);
			}
            return NULL;
        }
    }
    void* data = NULL;
    if (queue->head==NULL) {
// атомарно подменяем стек и переворачиваем последовательность сообщений
        queue->head = (List_t *)atomic_pointer_exchange(&queue->tail, NULL);
        if (queue->head) {
            queue->head = list_reverse((List_t*)queue->head);
        }
    }
    if (queue->head) {
        List_t* list = (List_t*)queue->head;
        queue->head = list->next;
        data = list->data;
        g_slice_free1(sizeof(List_t), (void*)list);
    }
    return data;
#endif
}
/*! \brief Поставить сообщение в очередь
    \param queue - очередь
    \param data - данные
    \return 0 (успешно добавлен) или -1 и код ошибки в errno
 */
int osAsyncQueuePut(osAsyncQueue_t* queue, void* data)
{
#ifdef ASYNC_ATOMICS
    List_t* tr = g_slice_alloc(sizeof(List_t));
    tr->data = data;
    volatile void** ptr = (volatile void**)&queue->tail;
    do {
        tr->next = atomic_pointer_get(ptr);
        atomic_mb();
    } while(!atomic_pointer_compare_and_exchange(ptr, tr->next, tr));
#elif !defined(ASYNC_SEMA)
	g_async_queue_push (queue, data);
	return 0;
#else
    List_t* tr = g_slice_alloc(sizeof(List_t));
    tr->data = data;
    volatile void** ptr = (volatile void**)&queue->tail;
    do {// атомарно кладем на стек
        tr->next = atomic_pointer_get(ptr);
        atomic_mb();
    } while(!atomic_pointer_compare_and_exchange(ptr, tr->next, tr));
    return sem_post(&queue->sem);
#endif
}
// Этот костыль не удаляет данные
void osAsyncQueueClear(osAsyncQueue_t* queue)
{
	//g_async_queue_clear(queue);
	return;
#if 0//ndef ASYNC_SEMA
	if (queue->head) {
		List_t *list = queue->head;
		while (list){
			List_t* next = list->next;
			g_slice_free1(sizeof(List_t), (void*)list);
			list = next;
		}
		queue->head = NULL;
	}
	sem_init(&queue->sem, 0,0);
	if (queue->tail) {
		List_t * list = (List_t *)atomic_pointer_exchange(&queue->tail, NULL);
		while (list){
			List_t* next = list->next;
			g_slice_free1(sizeof(List_t), (void*)list);
			list = next;
		}
	}
#endif
}
osAsyncQueue_t* osAsyncQueueNew (void){
#if defined(ASYNC_ATOMICS) || defined(ASYNC_SEMA)
	osAsyncQueue_t* queue = g_new0(osAsyncQueue_t,1);
	osAsyncQueueInit(queue);
	return queue;
#else // glib
	return g_async_queue_new();
#endif
}