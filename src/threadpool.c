// threadpool.c
#include "threadpool.h"
#include <stdlib.h>
#include <stdio.h>

// Worker thread function
static void *ThreadPoolWorker(void *poolArg) {
    ThreadPool_t *pool = (ThreadPool_t *)poolArg;
    while(!pool->shutdown) {
        pthread_mutex_lock(&pool->lock);
        
        while(pool->queue.head == pool->queue.tail && !pool->shutdown) {
            pthread_cond_wait(&(pool->wakeUp), &(pool->lock));
        }
        
        if (pool->shutdown) {
            pthread_mutex_unlock(&pool->lock);
            break;
        }

        void (*function)(void*) = pool->queue.taskQueue[pool->queue.head].function;
        void* arguments = pool->queue.taskQueue[pool->queue.head].arguments;
        pool->queue.head = (pool->queue.head + 1) % pool->queue.size;
        pool->queue.current_size--;
        // unlock so another thread can look for work
        pthread_mutex_unlock(&(pool->lock));

        // call the function with supplied arguments
        (*(function))(arguments);
    }
    return NULL;
}

ThreadPool_t *initThreadpool(int threadCount) {
    if(threadCount <= 0) {
        printf("why is threadcount 0 or less?\n");
        exit(0);
    }
    printf("making %d worker threads\n", threadCount);

    ThreadPool_t *pool;
    pool = malloc(sizeof(ThreadPool_t));
    if (pool == NULL) {
        fprintf(stderr, "Error allocating memory for thread pool\n");
        exit(EXIT_FAILURE);
    }

    pool->threadCount = threadCount;

    pthread_mutex_init(&(pool->lock), NULL);
    pthread_cond_init(&(pool->wakeUp), NULL);

    pool->queue.size = 500; // todo: fix so it is not hardcoded
    pool->queue.taskQueue = malloc(sizeof(Task_t)*pool->queue.size);
    if (pool->queue.taskQueue == NULL) {
        fprintf(stderr, "Error allocating memory for task queue\n");
        free(pool);
        exit(EXIT_FAILURE);
    }

    for(int i = 0; i < pool->queue.size; i++) {
        pool->queue.taskQueue[i].id = i;
        pool->queue.taskQueue[i].arguments = NULL;
        pool->queue.taskQueue[i].function = NULL;
    }
    pool->queue.head = 0;
    pool->queue.tail = 0;
    pool->queue.current_size = 0;
    pool->shutdown = false;

    pool->threads = malloc(sizeof(pthread_t) * threadCount);
    if (pool->threads == NULL) {
        fprintf(stderr, "Error allocating memory for thread array\n");
        free(pool->queue.taskQueue);
        free(pool);
        exit(EXIT_FAILURE);
    }
    
    for (int i = 0; i < threadCount; i++) {
        pthread_create(&(pool->threads[i]), NULL, ThreadPoolWorker, pool);
    }
    return pool;
}

void addTask(ThreadPool_t *pool, void (*function)(void*), int arguments) {
    pthread_mutex_lock(&(pool->lock));
    if(pool->queue.current_size + 1 >= pool->queue.size) {
        // printf("the task queue was filled, allocating more space\n");
        // pool->queue.taskQueue = realloc(pool->queue.taskQueue, sizeof(Task_t) * pool->queue.size * 2);
        // pool->queue.size *= 2; // double the size of the queue
        // printf("new size of task queue: %d\n", pool->queue.size);
        printf("Task queue is full, cannot add new task\n");
        exit(1);
    }
    pool->queue.taskQueue[pool->queue.tail].arguments = arguments;
    pool->queue.taskQueue[pool->queue.tail].function = function;
    pool->queue.tail = (pool->queue.tail + 1) % pool->queue.size;
    pool->queue.current_size++;
    pthread_cond_signal(&(pool->wakeUp));
    pthread_mutex_unlock(&(pool->lock));
    return;
}

void destroyThreadpool(ThreadPool_t *pool) {
    pool->shutdown = true;
    pthread_cond_broadcast(&(pool->wakeUp));
    for(int i = 0; i < pool->threadCount; i++) {
        pthread_join(pool->threads[i], NULL);
    }
    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->wakeUp));
    free(pool->queue.taskQueue);
    free(pool->threads);
    free(pool);
}