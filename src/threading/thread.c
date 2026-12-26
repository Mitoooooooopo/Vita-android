#include "thread.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>

static uint32_t main_tls[0x100];
static __thread ThreadEntry *self;
//typedef uint32_t (*GuestThreadFunc)(uint32_t arg);

typedef uint32_t (*GuestThreadFunc)(uint32_t size, uint32_t argp);

static void *thread_trampoline(void *arg) {
    ThreadEntry *t = (ThreadEntry *)arg;

    printf("[HLE] thread '%s' (uid=%d) starting at 0x%X\n",
           t->name, t->uid, t->entry_addr);

    self = t;
    GuestThreadFunc guest_func = (GuestThreadFunc)(uintptr_t)t->entry_addr;
    //uint32_t ret = guest_func(t->arg_addr); // call guest code ON this host thread
    uint32_t ret = guest_func(t->arg_size, t->arg_addr);
    
    t->exit_status = (int)ret;
    printf("[HLE] thread '%s' (uid=%d) returned %d\n",
           t->name, t->uid, t->exit_status);

    return NULL;
}

static ThreadEntry *find_thread(uint32_t uid) {
    for (int i = 0; i < MAX_THREADS; i++) {
        if (g_threads[i].in_use && g_threads[i].uid == uid) {
            return &g_threads[i];
        }
    }
    return NULL;
}

uint32_t sceKernelCreateThread(HleArgs *args) {
    const char *name = (const char *)(uintptr_t)args->r0;
    uint32_t entry_addr = args->r1;
    // r2 = priority, r3 = stackSize -- ignored for now

    ThreadEntry *t = NULL;
    int uid = -1;

    
    for (int i = 0; i < MAX_THREADS; i++) {
        if (!g_threads[i].in_use) {
            t = &g_threads[i];
            uid = g_next_thread_uid++;
            break;
        }
    }

    if (!t) {
        printf("[HLE] CreateThread: out of thread slots\n");
        return (uint32_t)-1;
    }

    t->in_use = 1;
    t->uid = uid;
    t->entry_addr = entry_addr;
    strncpy(t->name, name, sizeof(t->name) - 1);

    printf("[HLE] CreateThread: name='%s' entry=0x%X -> uid=%d\n",
           name, entry_addr, uid);

    return (uint32_t)uid; // thread is created but NOT started yet
}

uint32_t sceKernelStartThread(HleArgs *args) {
    uint32_t uid = args->r0;
    uint32_t arg_addr = args->r2; // r1 = argSize, often unused by simple threads

    ThreadEntry *t = find_thread(uid);
    if (!t) {
        printf("[HLE] StartThread: unknown uid=%u\n", uid);
        return (uint32_t)-1;
    }
    t->arg_size = args->r1;
    t->arg_addr = args->r2;
    t->arg_addr = arg_addr;

    int ret = pthread_create(&t->host_thread, NULL, thread_trampoline, t);
    if (ret != 0) {
        printf("[HLE] StartThread: pthread_create failed (%d)\n", ret);
        return (uint32_t)-1;
    }

    printf("[HLE] StartThread: uid=%u launched\n", uid);
    return 0;
}

uint32_t sceKernelDelayThread(HleArgs *args) {
    uint32_t microseconds = args->r0;
    usleep(microseconds);
    return 0;
}


uint32_t sceKernelGetThreadId(HleArgs *args) {
    return self ? self->uid : 1;
}

uint32_t sceKernelGetTLSAddr(HleArgs *args) {
    uint32_t *tls = self ? self->tls : main_tls;
    return (uintptr_t)&tls[args->r0 & 0xFF];
}

uint32_t _sceKernelGetThreadTLSAddr(HleArgs *args) {   // r0=thid, r1=key
    ThreadEntry *t = find_thread(args->r0);
    uint32_t *tls = (args->r0 == 0) ? (self ? self->tls : main_tls)
                  : (args->r0 == 1) ? main_tls
                  : t ? t->tls : NULL;
    return tls ? (uintptr_t)&tls[args->r1 & 0xFF] : 0;
}
