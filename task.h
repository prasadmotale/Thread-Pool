#ifndef TASK_H
#define TASK_H

struct Task {
    void (*function)(void*);  
    void* args;
    struct Task* next;
};

#endif

