#ifndef THREADING_MUTEX_H
#define THREADING_MUTEX_H

#include "../func_resolver.h"
#include <pthread.h>

#define MAX_MUTEXES 1024
#define MAX_HEAVY_MUTEXES 256

typedef struct {
    void *vita_handle;
    pthread_mutex_t real_mutex;
    int in_use;
} MutexEntry;

typedef struct {
    uint32_t vita_uid;
    pthread_mutex_t real_mutex;
    int in_use;
} HeavyMutexEntry;

#endif
