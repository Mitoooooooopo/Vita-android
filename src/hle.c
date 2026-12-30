#include "func_resolver.h"
#include "io/io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
//#define TLS_BUFFER_SIZE 0x1000
//static uint8_t tls_buffer[TLS_BUFFER_SIZE];
#include <pthread.h>
#include <time.h>
#include <sys/time.h>


uint32_t sceRtcGetTime_t(HleArgs *args) {
    VitaDateTime *date = (VitaDateTime *)(uintptr_t)args->r0;
    time_t *result = (time_t *)(uintptr_t)args->r1;

    if (!date || !result)
        return (uint32_t)-1;

    struct tm tm_time = {0};

    tm_time.tm_year = date->year - 1900;
    tm_time.tm_mon  = date->month - 1;
    tm_time.tm_mday = date->day;
    tm_time.tm_hour = date->hour;
    tm_time.tm_min  = date->minute;
    tm_time.tm_sec  = date->second;

    *result = mktime(&tm_time);

    return 0;
}

uint32_t sceClibMemset(HleArgs *args) {
	void *dst = (void *)(uintptr_t)args->r0;
	int value = (int)args->r1;
	size_t size = (size_t)args->r2;

	memset(dst, value, size);

	return args->r0;
}

uint32_t sceClibMemmove(HleArgs *args) {
    void *dst = (void *)(uintptr_t)args->r0;
    const void *src = (const void *)(uintptr_t)args->r1;
    size_t size = (size_t)args->r2;

    memmove(dst, src, size);

    return args->r0;
}

uint32_t sceClibMemcmp(HleArgs *args) {
    return memcmp((const void *)(uintptr_t)args->r0,
                  (const void *)(uintptr_t)args->r1, args->r2);
}

uint32_t sceKernelExitProcess(HleArgs *args) {
    TRACE("[HLE] sceKernelExitProcess(code=%u)\n", args->r0);
    exit(args->r0);
}


uint32_t sceClibMemcpy(HleArgs *args) {
    memmove((void *)(uintptr_t)args->r0,
            (const void *)(uintptr_t)args->r1,
            args->r2);
    return args->r0;
}



static uint64_t now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

uint32_t sceKernelLibcGettimeofday(HleArgs *args) {   
    struct timeval tv;
    gettimeofday(&tv, NULL);
    uint32_t *out = (uint32_t *)(uintptr_t)args->r0;
    if (out) { out[0] = tv.tv_sec; out[1] = tv.tv_usec; }
    return 0;
}

uint32_t sceRtcGetCurrentTick(HleArgs *args) {        
    uint64_t *out = (uint64_t *)(uintptr_t)args->r0;
    if (out) *out = now_us();
    return 0;
}

uint32_t sceRtcGetTickResolution(HleArgs *args) {     
    return 1000000;
}

uint32_t hle_unimplemented(HleArgs *args) {
    (void)args;
    //printf("[HLE] unimplemented stub called: r0=0x%08X r1=0x%08X r2=0x%08X r3=0x%08X\n",
      //     args->r0, args->r1, args->r2, args->r3);
    return 0;
}


uint32_t sceKernelGetProcessTimeWide(HleArgs *args) {   
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return hle_ret64((uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000);
}

uint32_t sceKernelGetProcessTimeLow(HleArgs *args) {
    static uint64_t start;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    uint64_t us = (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
    if (!start) start = us;
    return (uint32_t)(us - start);
}


static struct { pthread_mutex_t m; pthread_cond_t c; uint32_t bits; } evf[128];
static int evf_count;
#define EVF(id) (&evf[(id) - 0x20001])

uint32_t sceKernelCreateEventFlag(HleArgs *args) {  // name, attr, bits
    if (evf_count >= 128) return 0x80020000;
    int i = evf_count++;
    pthread_mutex_init(&evf[i].m, NULL);
    pthread_cond_init(&evf[i].c, NULL);
    evf[i].bits = args->r2;
    return 0x20001 + i;
}

uint32_t sceKernelSetEventFlag(HleArgs *args) {     // id, bits
    pthread_mutex_lock(&EVF(args->r0)->m);
    EVF(args->r0)->bits |= args->r1;
    pthread_cond_broadcast(&EVF(args->r0)->c);
    pthread_mutex_unlock(&EVF(args->r0)->m);
    return 0;
}

uint32_t sceKernelClearEventFlag(HleArgs *args) {   // id, bits to keep
    pthread_mutex_lock(&EVF(args->r0)->m);
    EVF(args->r0)->bits &= args->r1;
    pthread_mutex_unlock(&EVF(args->r0)->m);
    return 0;
}

uint32_t sceKernelWaitEventFlag(HleArgs *args) {    // id, bits, mode, out, timeout
    uint32_t want = args->r1, mode = args->r2;
    uint32_t *out = (uint32_t *)(uintptr_t)args->r3;
    uint32_t *us  = (uint32_t *)(uintptr_t)args->sp0;
    struct timespec end;
    if (us) {
        clock_gettime(CLOCK_REALTIME, &end);
        end.tv_sec  += *us / 1000000;
        end.tv_nsec += (*us % 1000000) * 1000;
        if (end.tv_nsec >= 1000000000) { end.tv_sec++; end.tv_nsec -= 1000000000; }
    }
    uint32_t ret = 0;
    pthread_mutex_lock(&EVF(args->r0)->m);
    while (!((mode & 1) ? (EVF(args->r0)->bits & want) != 0
                        : (EVF(args->r0)->bits & want) == want)) {
        if (!us) pthread_cond_wait(&EVF(args->r0)->c, &EVF(args->r0)->m);
        else if (pthread_cond_timedwait(&EVF(args->r0)->c, &EVF(args->r0)->m, &end)) {
            ret = 0x80028005;                    // timeout
            break;
        }
    }
    if (out) *out = EVF(args->r0)->bits;
    if (!ret && (mode & 2)) EVF(args->r0)->bits = 0;
    if (!ret && (mode & 4)) EVF(args->r0)->bits &= ~want;
    pthread_mutex_unlock(&EVF(args->r0)->m);
    return ret;
}


uint32_t sceFiosOverlayResolveWithRangeSync02(HleArgs *args) {
	const char *in = (const char *)(uintptr_t)args->r2;
	 char *out = (char *)(uintptr_t)args->r3;
	 uint32_t max = args->sp0;
	 TRACE("[FIOS] resolve '%s' out=%p max=%u\n",
	        in ? in : "(null)", (void *)out, max);

	 char fixed[512];
	 if (in && !strncmp(in, "app0:/pc/", 9)) {
	     snprintf(fixed, sizeof(fixed), "app0:/gamedata_files/%s", in + 6);
	     in = fixed;
	 }
	 if (!in || !out || !max || max > 0x10000 || strlen(in) >= max)
	     return (uint32_t)-1;
	 strcpy(out, in);
	 return 0;
}

uint32_t sceRtcGetTime64_t(HleArgs *args) { 
    const VitaDateTime *d = (const VitaDateTime *)(uintptr_t)args->r0;
    uint64_t *out = (uint64_t *)(uintptr_t)args->r1;
    if (!d || !out) return (uint32_t)-1;
    struct tm t = {0};
    t.tm_year = d->year - 1900;
    t.tm_mon  = d->month - 1;
    t.tm_mday = d->day;
    t.tm_hour = d->hour;
    t.tm_min  = d->minute;
    t.tm_sec  = d->second;
    *out = (uint64_t)timegm(&t);
    return 0;
}
