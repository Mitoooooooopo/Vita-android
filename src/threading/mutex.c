#include "mutex.h"
#include <stdio.h>
#include <time.h>

#define MAX_CONDS 512

static MutexEntry mutex_table[MAX_MUTEXES];

static MutexEntry *find_mutex(void *pWork) {
    for (int i = 0; i < MAX_MUTEXES; i++)
        if (mutex_table[i].in_use && mutex_table[i].vita_handle == pWork)
            return &mutex_table[i];
    return NULL;
}

static struct { void *work; MutexEntry *m; pthread_cond_t c; int in_use; } conds[MAX_CONDS];

static int find_cond(uint32_t work) {
    for (int i = 0; i < MAX_CONDS; i++)
        if (conds[i].in_use && conds[i].work == (void *)(uintptr_t)work)
            return i;
    return -1;
}

uint32_t sceKernelCreateLwCond(HleArgs *args) {  // work, name, attr, lwmutex
    MutexEntry *m = find_mutex((void *)(uintptr_t)args->r3);
    if (!m) return -1;
    for (int i = 0; i < MAX_CONDS; i++) {
        if (conds[i].in_use) continue;
        pthread_cond_init(&conds[i].c, NULL);
        conds[i].work = (void *)(uintptr_t)args->r0;
        conds[i].m = m;
        conds[i].in_use = 1;
        return 0;
    }
    printf("[HLE] CreateLwCond: out of slots!\n");
    return -1;
}

uint32_t sceKernelWaitLwCond(HleArgs *args) {    // work, timeout (us)
    int i = find_cond(args->r0);
    if (i < 0) return -1;
    pthread_mutex_t *mx = &conds[i].m->real_mutex;
    uint32_t *us = (uint32_t *)(uintptr_t)args->r1;
    if (!us) return pthread_cond_wait(&conds[i].c, mx) ? -1 : 0;
    struct timespec end;
    clock_gettime(CLOCK_REALTIME, &end);
    end.tv_sec  += *us / 1000000;
    end.tv_nsec += (*us % 1000000) * 1000;
    if (end.tv_nsec >= 1000000000) { end.tv_sec++; end.tv_nsec -= 1000000000; }
    return pthread_cond_timedwait(&conds[i].c, mx, &end) ? 0x80028005 : 0;
}

uint32_t sceKernelSignalLwCond(HleArgs *args) {
    int i = find_cond(args->r0);
    if (i < 0) return -1;
    pthread_cond_signal(&conds[i].c);
    return 0;
}

uint32_t sceKernelSignalLwCondAll(HleArgs *args) {
    int i = find_cond(args->r0);
    if (i < 0) return -1;
    pthread_cond_broadcast(&conds[i].c);
    return 0;
}

uint32_t sceKernelDeleteLwCond(HleArgs *args) {
    int i = find_cond(args->r0);
    if (i < 0) return -1;
    pthread_cond_destroy(&conds[i].c);
    conds[i].in_use = 0;
    return 0;
}

uint32_t sceKernelCreateLwMutex(HleArgs *args) {
    void *pWork = (void *)(uintptr_t)args->r0;
    const char *name = (const char *)(uintptr_t)args->r1;
    uint32_t attr = args->r2;

    for (int i = 0; i < MAX_MUTEXES; i++) {
        if (!mutex_table[i].in_use) {
            pthread_mutexattr_t at;
            pthread_mutexattr_init(&at);
            if (attr & 0x02) // recursive
                pthread_mutexattr_settype(&at, PTHREAD_MUTEX_RECURSIVE);
            pthread_mutex_init(&mutex_table[i].real_mutex, &at);
            pthread_mutexattr_destroy(&at);

            mutex_table[i].vita_handle = pWork;
            mutex_table[i].in_use = 1;
            TRACE("[HLE] CreateLwMutex: pWork=%p name=%s attr=0x%X -> slot %d\n",
                   pWork, name, attr, i);
            return 0;
        }
    }
    printf("[HLE] CreateLwMutex: out of slots!\n");
    return -1;
}

uint32_t sceKernelLockLwMutex(HleArgs *args) {
    MutexEntry *m = find_mutex((void*)args->r0);
    if (!m) { printf("[HLE] LockLwMutex: unknown handle %p\n", (void*)args->r0); return -1; }
    pthread_mutex_lock(&m->real_mutex);
    return 0;
}

uint32_t sceKernelUnlockLwMutex(HleArgs *args) {
    MutexEntry *m = find_mutex((void*)args->r0);
    if (!m) { printf("[HLE] UnlockLwMutex: unknown handle %p\n", (void*)args->r0); return -1; }
    pthread_mutex_unlock(&m->real_mutex);
    return 0;
}

uint32_t sceKernelDeleteLwMutex(HleArgs *args) {
    MutexEntry *m = find_mutex((void*)args->r0);
    if (!m) return -1;
    pthread_mutex_destroy(&m->real_mutex);
    m->in_use = 0;
    return 0;
}

//heavy ones
static HeavyMutexEntry heavy_mutex_table[MAX_HEAVY_MUTEXES];
static uint32_t next_mutex_uid = 1;

static HeavyMutexEntry *find_heavy_mutex(uint32_t uid) {
    for (int i = 0; i < MAX_HEAVY_MUTEXES; i++)
        if (heavy_mutex_table[i].in_use && heavy_mutex_table[i].vita_uid == uid)
            return &heavy_mutex_table[i];
    return NULL;
}

uint32_t sceKernelCreateMutex(HleArgs *args) {
    const char *name = (const char*)args->r0;
    uint32_t attr = args->r1;
    int initCount = (int)args->r2;
    // args->r3 (option) ignored, same precedent as LwMutex

    for (int i = 0; i < MAX_HEAVY_MUTEXES; i++) {
        if (!heavy_mutex_table[i].in_use) {
            heavy_mutex_table[i].vita_uid = next_mutex_uid;
            pthread_mutexattr_t at;
            pthread_mutexattr_init(&at);
            if (attr & 0x02) // recursive
                pthread_mutexattr_settype(&at, PTHREAD_MUTEX_RECURSIVE);
            pthread_mutex_init(&heavy_mutex_table[i].real_mutex, &at);
            pthread_mutexattr_destroy(&at);
            
            for (int c = 0; c < initCount; c++) // start already locked if asked
                pthread_mutex_lock(&heavy_mutex_table[i].real_mutex);
                
            heavy_mutex_table[i].in_use = 1;

            TRACE("[HLE] CreateMutex: name=%s attr=0x%X initCount=%d -> uid=%u\n",
                   name, attr, initCount, next_mutex_uid);

            return next_mutex_uid++;
        }
    }
    printf("[HLE] CreateMutex: out of slots!\n");
    return 0;
}

uint32_t sceKernelLockMutex(HleArgs *args) {
    HeavyMutexEntry *m = find_heavy_mutex(args->r0);
    if (!m) { printf("[HLE] LockMutex: unknown uid %u\n", args->r0); return -1; }
    pthread_mutex_lock(&m->real_mutex);
    return 0;
}

uint32_t sceKernelUnlockMutex(HleArgs *args) {
    HeavyMutexEntry *m = find_heavy_mutex(args->r0);
    if (!m) { printf("[HLE] UnlockMutex: unknown uid %u\n", args->r0); return -1; }
    pthread_mutex_unlock(&m->real_mutex);
    return 0;
}

uint32_t sceKernelDeleteMutex(HleArgs *args) {
    HeavyMutexEntry *m = find_heavy_mutex(args->r0);
    if (!m) return -1;
    pthread_mutex_destroy(&m->real_mutex);
    m->in_use = 0;
    return 0;
}

uint32_t sceKernelUnlockLwMutex2(HleArgs *args) {
    MutexEntry *m = find_mutex((void *)(uintptr_t)args->r0);
    if (!m) return -1;
    for (uint32_t i = 0; i < args->r1; i++)
        pthread_mutex_unlock(&m->real_mutex);
    return 0;
}

uint32_t sceKernelTryLockLwMutex(HleArgs *args) {  
    MutexEntry *m = find_mutex((void *)(uintptr_t)args->r0);
    if (!m) return -1;
    return pthread_mutex_trylock(&m->real_mutex) ? -1 : 0;
}
