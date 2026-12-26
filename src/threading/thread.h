#ifndef THREAD_H
#define THREAD_H

#include <stdio.h>
#include <stdint.h>
#include <pthread.h>

#include "../func_resolver.h"


#define MAX_THREADS 32


typedef struct {
    int in_use;
    SceUID uid;
    pthread_t host_thread;
    uint32_t entry_addr;      // guest function pointer (identity-mapped, so directly callable)
    uint32_t arg_addr;        // guest arg pointer passed to entry
    uint32_t arg_size;
    uint32_t tls[0x100];
    char name[32];
    int exit_status;
} ThreadEntry;

//static ThreadEntry g_threads[MAX_THREADS];
//static int g_next_thread_uid = 1; 

#endif
