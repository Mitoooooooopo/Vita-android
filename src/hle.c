#include "func_resolver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define TLS_BUFFER_SIZE 0x1000
static uint8_t tls_buffer[TLS_BUFFER_SIZE];

#include <time.h>
#include <stdint.h>

typedef struct {
    uint16_t year;
    uint16_t month;
    uint16_t day;
    uint16_t hour;
    uint16_t minute;
    uint16_t second;
    uint32_t microsecond;
} VitaDateTime;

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

uint32_t sceKernelGetThreadId(HleArgs *args) {
    return 1; // fixed "main thread" ID, fine for single-threaded guest
}

uint32_t sceKernelGetTLSAddr(HleArgs *args) {
    uint32_t key = args->r0;
    printf("[HLE] GetTLSAddr: key=0x%X -> %p\n", key, (void*)tls_buffer);
    return (uint32_t)(uintptr_t)tls_buffer;
}

uint32_t sceKernelExitProcess(HleArgs *args) {
    printf("[HLE] sceKernelExitProcess(code=%u)\n", args->r0);
    exit(args->r0);
}


uint32_t sceClibMemcpy(HleArgs *args) {
    memmove((void *)(uintptr_t)args->r0,
            (const void *)(uintptr_t)args->r1,
            args->r2);
    return args->r0;
}

uint32_t hle_unimplemented(HleArgs *args) {
    printf("[HLE] unimplemented stub called: r0=0x%08X r1=0x%08X r2=0x%08X r3=0x%08X\n",
           args->r0, args->r1, args->r2, args->r3);
    return 0;
}

