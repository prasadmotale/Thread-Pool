#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h> 

#include "tpool.h"
#include "task.h"

struct ThreadPool* create_thread_pool(int threadCount) {
    if(threadCount > MAX_THREADS){
        printf("Max thread count supported is: %d", MAX_THREADS);
        return NULL;
    }
    struct ThreadPool* tp = (struct ThreadPool*)malloc(sizeof(struct ThreadPool));

    tp->threadCount = threadCount;
    tp->headTaskQueue = NULL;
    tp->tailTaskQueue = NULL;
    tp->kill = false;
    tp->pending_tasks = 0;

    pthread_mutex_init(&(tp->taskQueueMutex), NULL);
    pthread_cond_init(&(tp->taskQueueCondition), NULL);
    
    for(int i = 0; i < threadCount; i++){
        pthread_create(&tp->threads[i], NULL, thread_worker_function, tp);
    }
    return tp;
}

void destroy_thread_pool(struct ThreadPool* tp){
    printf("Destroying thread pool\n");
    if(!tp) return;

    pthread_mutex_lock(&tp->taskQueueMutex);
    tp->kill = true;
    int discarded = 0;

    // Empty the task queue: free tasks and count them as discarded
    struct Task *current = tp->headTaskQueue;
    struct Task *temp;
    while (current) {
        temp = current;
        current = current->next;
        free(temp);
        discarded++;
    }

    tp->headTaskQueue = NULL;
    tp->tailTaskQueue = NULL;
    tp->pending_tasks -= discarded;
    printf("Discarded %d pending tasks\n", discarded);

    // wake up all threads to let them exit
    pthread_cond_broadcast(&tp->taskQueueCondition);
    pthread_mutex_unlock(&tp->taskQueueMutex);
    
    wait_for_tasks_to_complete(tp);
    for (int i = 0; i < tp->threadCount; i++) {
        pthread_join(tp->threads[i], NULL);
    }

    pthread_mutex_destroy(&(tp->taskQueueMutex));
    pthread_cond_destroy(&(tp->taskQueueCondition));
    free(tp);
    printf("Thread pool destroyed successfully\n");
}

void wait_for_tasks_to_complete(struct ThreadPool* tp){
    if(!tp) return;

    pthread_mutex_lock(&(tp->taskQueueMutex));
    while(tp->pending_tasks > 0 && !tp->kill) {
        pthread_cond_wait(&tp->taskQueueCondition, &tp->taskQueueMutex);
    }
    pthread_mutex_unlock(&(tp->taskQueueMutex));
}

void* thread_worker_function(void* args){
    struct ThreadPool *tp = (struct ThreadPool*)args;
    
    while(1){
        pthread_mutex_lock(&(tp->taskQueueMutex));
        while(tp->headTaskQueue == NULL && !tp->kill) {
            pthread_cond_wait(&tp->taskQueueCondition, &tp->taskQueueMutex);
        }
        if(tp->kill){
            pthread_mutex_unlock(&(tp->taskQueueMutex));
            break;
        }
        struct Task *task = get_task(tp);

        pthread_mutex_unlock(&(tp->taskQueueMutex));
        if(task != NULL){
            task->function(task->args);
            free(task);

            pthread_mutex_lock(&tp->taskQueueMutex);
            tp->pending_tasks--;
            if (tp->pending_tasks == 0) {
                pthread_cond_broadcast(&tp->taskQueueCondition);
            }
            pthread_mutex_unlock(&tp->taskQueueMutex);
        }
    }
    return NULL;
}

struct Task* get_task(struct ThreadPool *tp){
    // check if threadPool has a task
    if(!tp || !tp->headTaskQueue){
        printf("No tasks available to perform or invalid ThreadPool");
        return NULL;
    }
   
    struct Task *task = tp->headTaskQueue;

    // If the queue is empty, broadcast to all waiting threads 
    if (tp->headTaskQueue == NULL) {
        pthread_cond_broadcast(&tp->taskQueueCondition);
    }
    if(tp->headTaskQueue == tp->tailTaskQueue){
        tp->headTaskQueue = NULL;
        tp->tailTaskQueue = NULL;
    }
    else{
        tp->headTaskQueue = tp->headTaskQueue->next;
    }
    task->next = NULL;

    return task;
}

bool add_task(struct ThreadPool *tp, struct Task* t){
        // Add task to the end of queue
       
        if(!tp) {
            printf("Invalid ThreadPool");
            return 0;
        }

        pthread_mutex_lock(&(tp->taskQueueMutex));

        if(!tp->headTaskQueue){
            tp->headTaskQueue = t;
            tp->tailTaskQueue = t;
        }
        else {
            tp->tailTaskQueue->next = t;
            tp->tailTaskQueue = tp->tailTaskQueue->next;
        }

        tp->pending_tasks++;
        
        // inform threads that task is available
        pthread_cond_signal(&(tp->taskQueueCondition));
        pthread_mutex_unlock(&(tp->taskQueueMutex));
        return 1;
}

