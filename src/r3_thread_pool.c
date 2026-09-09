#include <stdbool.h>
#include <stdatomic.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <glib.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <unistd.h>
#include <pthread.h>

typedef struct _GThreadPool GThreadPool;
struct _GThreadPool {
  GFunc func;
  void* user_data;
  bool  exclusive;
  int max_threads;
  volatile int num_threads;
  GSList* threads;
};
GThreadPool* g_thread_pool_new ( GFunc func, void* user_data, int max_threads,
    bool  exclusive, GError** error) 
{
    GThreadPool* thread_pool = g_slice_new0(GThreadPool);
    thread_pool->func = func;
    thread_pool->user_data = user_data;
    thread_pool->exclusive = exclusive;
    thread_pool->max_threads = max_threads;
    thread_pool->num_threads = 0;
    return thread_pool;
}
static unsigned int _max_idle_time = 0;
void         g_thread_pool_set_max_idle_time(unsigned int interval){
    _max_idle_time = interval;
}
unsigned int g_thread_pool_get_max_idle_time(){
    return _max_idle_time;
}
// обертка для вызова треда 
typedef struct _ThreadCtx ThreadCtx_t;
struct _ThreadCtx {
    GFunc func;
    void* user_data;
    void* data;
    uint32_t timestamp; // время постановки в очередь
};
static void* _thread_pool_cb(void* arg) {
    ThreadCtx_t * ctx = arg;
    ctx->func(ctx->data, ctx->user_data);
    return arg;
}

bool g_thread_pool_push (GThreadPool* pool, void* data,  GError** error){
    int ret;
    pthread_t thr;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
    if (ret)
        printf("pthread create joinable failed\n");
    ThreadCtx_t* ctx = g_slice_new0(ThreadCtx_t);
    ctx->data = data;
    ctx->func = pool->func;
    ctx->user_data = pool->user_data;

    ret = pthread_create(&thr, &attr, _thread_pool_cb, ctx);
    g_slist_prepend_atomic(&pool->threads, (void*)(uintptr_t)thr);
    atomic_fetch_add(&pool->num_threads, 1);

    // пробуем отцепить один или несколько тредов
    GSList** prev = &pool->threads;
    GSList* list;
    while (list = *prev) {
        pthread_t thr = (pthread_t)(uintptr_t)list->data;
        void* value=NULL;
        int res = pthread_tryjoin_np(thr, &value);
        if (res == 0){ // есть завершенный тред
            if (value) g_slice_free1(sizeof(ThreadCtx_t), value);
            *prev = list->next;
            g_slist_free_1(list);
            atomic_fetch_sub(&pool->num_threads, 1);
        } else
            prev = &list->next;
    }
    return true;
}
/*! \brief Frees all resources allocated for pool.
    \param if _immediate_ is TRUE, no new task is processed for pool.

    TODO не все треды будут закрыты?
 */
void g_thread_pool_free (GThreadPool* pool, bool immediate, bool wait_){
    int res;
    GSList** prev = &pool->threads;
    GSList* list;
    while (list = *prev) {
        pthread_t thr = (pthread_t)(uintptr_t)list->data;
        void* value=NULL;
        if (wait_) 
            res = pthread_join(thr, &value);
        else 
            res = pthread_tryjoin_np(thr, &value);
        if (res == 0){ // есть завершенный тред
            if (value) g_slice_free1(sizeof(ThreadCtx_t), value);
            *prev = list->next;
            g_slist_free_1(list);
            atomic_fetch_sub(&pool->num_threads, 1);
        } else
            prev = &list->next;
    }
    g_slice_free(GThreadPool, pool);
}
bool g_thread_pool_set_max_threads (GThreadPool* pool, int max_threads, GError** error){

}
unsigned int g_thread_pool_unprocessed (GThreadPool* pool){

}