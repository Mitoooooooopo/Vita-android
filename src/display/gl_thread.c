#include <pthread.h>
#include <time.h>
#include "gl_thread.h"


static pthread_mutex_t g_one = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_work = PTHREAD_COND_INITIALIZER;
static pthread_cond_t g_done = PTHREAD_COND_INITIALIZER;
static void (*g_job)(void *);
static void *g_arg;


void gl_call(void (*fn)(void *), void *arg) { // blocks until done
    pthread_mutex_lock(&g_one);
    pthread_mutex_lock(&g_m);
    g_job = fn; g_arg = arg;
    pthread_cond_signal(&g_work);
    while (g_job) pthread_cond_wait(&g_done, &g_m);
    pthread_mutex_unlock(&g_m);
    pthread_mutex_unlock(&g_one);
}

void gl_serve(long ms) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_nsec += ms * 1000000L;
    t.tv_sec += t.tv_nsec / 1000000000L;
    t.tv_nsec %= 1000000000L;

    pthread_mutex_lock(&g_m);
    for (;;) {
        if (g_job) {
            g_job(g_arg);
            g_job = NULL;
            pthread_cond_signal(&g_done);
            continue;
        }
        if (pthread_cond_timedwait(&g_work, &g_m, &t) != 0) break;
    }
    pthread_mutex_unlock(&g_m);
}
