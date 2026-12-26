#include "../func_resolver.h"
#include <stdatomic.h>
#include <string.h>
#include <unistd.h>

static _Atomic uint32_t g_buttons;
static _Atomic int g_touch = -1;

#ifdef VITA_APP
#include <jni.h>
JNIEXPORT void JNICALL
Java_dev_vitarunner_VirtualPad_nativeSetState(JNIEnv *env, jobject obj,
                                              jint buttons, jint touch) {
    atomic_store(&g_buttons, (uint32_t)buttons);
    atomic_store(&g_touch, touch);
}
#endif

uint32_t sceCtrlPeekBufferPositive(HleArgs *args) {
    uint8_t *p = (uint8_t *)(uintptr_t)args->r1;
    if (!p) return 0;
    uint32_t b = atomic_load(&g_buttons);
    for (uint32_t i = 0; i < args->r2; i++, p += 32) {
        memset(p, 0, 32);
        memcpy(p + 8, &b, 4);
        memset(p + 12, 128, 4);              // sticks centred
    }
    return args->r2;
}

uint32_t sceTouchPeek(HleArgs *args) {
    uint8_t *p = (uint8_t *)(uintptr_t)args->r1;
    if (!p) return 0;
    int t = atomic_load(&g_touch);
    for (uint32_t i = 0; i < args->r2; i++, p += 144) {
        memset(p, 0, 144);
        if (args->r0 != 0 || t < 0) continue;   // front panel only
        uint32_t one = 1;
        int16_t x = t >> 16, y = t & 0xFFFF;
        memcpy(p + 12, &one, 4);             // reportNum
        p[17] = 128;                         // force
        memcpy(p + 18, &x, 2);
        memcpy(p + 20, &y, 2);
    }
    return args->r2;
}

uint32_t sceCtrlReadBufferPositive(HleArgs *args) {   
    usleep(16000);   
    return sceCtrlPeekBufferPositive(args);
}

uint32_t sceCtrlPeekBufferPositiveExt2(HleArgs *args) {
	return sceCtrlPeekBufferPositive(args);
}
