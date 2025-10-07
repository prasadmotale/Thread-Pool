#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>

#include "tpool.h"
#include "task.h"

static const int num_threads = 4;
static const int num_items   = 10;

// Increments the argument(int) by 1000
void worker(void *arg){
    int *val = (int*)arg;
    int old = *val;

    printf("tid=%d, starting task for val=%d\n", pthread_self(), old);

    sleep(2);

    *val += 1000;

    printf("tid=%d, completed task, new val=%d\n", pthread_self(), *val);
}

int main(void){
    printf("Main thread %d started:\n", (int)pthread_self());

    struct ThreadPool *tpool = create_thread_pool((int)num_threads);
    if (!tpool) {
        fprintf(stderr, "Failed to create thread pool\n");
        return 1;
    }

    int *vals = (int*)malloc(sizeof(*vals) * num_items);
    if (!vals) {
        perror("malloc");
        destroy_thread_pool(tpool);
        return 1;
    }

    printf("Enqueuing tasks:\n");
    for (int i = 0; i < num_items; i++) {
        vals[i] = (int)i;
        struct Task* t = (struct Task*)malloc(sizeof *t);
        if (!t) {
            perror("malloc");
            break;
        }
        t->function = worker;
        t->args = &vals[i];
        t->next = NULL;

        if (!add_task(tpool, t)) {
            // Pool is shutting down; free the task and stop enqueuing
            free(t);
            break;
        }
    }

    // Wait for all workers to complete and join them
    wait_for_tasks_to_complete(tpool);

    // Now it's safe to inspect results
    printf("\nFinal array:\n");
    for (int i = 0; i < num_items; i++) {
        printf("%d ", vals[i]);
    }
    printf("\n");

    destroy_thread_pool(tpool);
    free(vals);
    printf("Main thread closing:");
    return 0;
}

