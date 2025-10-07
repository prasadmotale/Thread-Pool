#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <pthread.h>
#include <stdbool.h>
#include "task.h"

#define MAX_THREADS 5

struct ThreadPool {
    struct Task* headTaskQueue;
    struct Task* tailTaskQueue;

    pthread_t threads[MAX_THREADS];
    pthread_mutex_t taskQueueMutex;
    pthread_cond_t taskQueueCondition;

    bool kill;
    int threadCount;
    int pending_tasks;
};

struct ThreadPool* create_thread_pool(int threadCount);
void destroy_thread_pool(struct ThreadPool* tp);
void wait_for_tasks_to_complete(struct ThreadPool* tp);

struct Task* get_task(struct ThreadPool *tp);
bool add_task(struct ThreadPool *tp, struct Task* t);
void* thread_worker_function(void* args);

#endif

