// threadpool.h
#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <pthread.h>
#include <stdbool.h>

// Data structures for the thread pool
typedef struct {
    int id;
    void (*function)(void*);
    void* arguments;
} Task_t;

typedef struct {
    int size;
    int head;
    int tail;
    int current_size;
    Task_t *taskQueue;
} Queue_t;

typedef struct {
    int threadCount;
    pthread_t *threads;
    pthread_mutex_t lock;
    pthread_cond_t wakeUp;
    Queue_t queue;
    bool shutdown;
} ThreadPool_t;

// Function prototypes
ThreadPool_t *initThreadpool(int threadCount);
void addTask(ThreadPool_t *pool, void (*function)(void*), int arguments);
void destroyThreadpool(ThreadPool_t *pool);

#endif // THREADPOOL_H