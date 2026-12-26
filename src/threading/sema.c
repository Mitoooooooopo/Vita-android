#include "../func_resolver.h"
#include <stdint.h>   
#include <pthread.h>  
#include <stddef.h>  


typedef struct { int used, count, max; pthread_mutex_t m; pthread_cond_t c; } Sema;
static Sema s[64];               // id = index + 1
#define SEMA(id) (((id) >= 1 && (id) <= 64 && s[(id)-1].used) ? &s[(id)-1] : NULL)

uint32_t sceKernelCreateSema(HleArgs *args) {   // name, attr, init, max
    for (int i = 0; i < 64; i++) if (!s[i].used) {
        s[i] = (Sema){ .used = 1, .count = args->r2, .max = args->r3 };
        pthread_mutex_init(&s[i].m, NULL);
        pthread_cond_init(&s[i].c, NULL);
        return i + 1;
    }
    return -1;
}

uint32_t sceKernelWaitSema(HleArgs *args) {     // id, need, timeout (ignored for now)
    Sema *x = SEMA(args->r0); if (!x) return -1;
    pthread_mutex_lock(&x->m);
    while (x->count < (int)args->r1) pthread_cond_wait(&x->c, &x->m);
    x->count -= args->r1;
    pthread_mutex_unlock(&x->m);
    return 0;
}

uint32_t sceKernelSignalSema(HleArgs *args) {   // id, count
    Sema *x = SEMA(args->r0); if (!x) return -1;
    pthread_mutex_lock(&x->m);
    x->count += args->r1;
    pthread_cond_broadcast(&x->c);
    pthread_mutex_unlock(&x->m);
    return 0;
}
