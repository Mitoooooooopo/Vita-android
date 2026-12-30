#include "../func_resolver.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static struct { uint32_t setup[5]; } patches[1024];
static uint32_t patch_count;


uint32_t sceNgsSystemGetRequiredMemorySize(HleArgs *args) { // params, size*
    *(uint32_t *)(uintptr_t)args->r1 = 0x10000;
    return 0;
}
uint32_t sceNgsRackGetRequiredMemorySize(HleArgs *args) {   // sys, desc, size*
    *(uint32_t *)(uintptr_t)args->r2 = 0x10000;
    return 0;
}
uint32_t sceNgsSystemInit(HleArgs *args) {  // mem, size, params, handle*
    *(uint32_t *)(uintptr_t)args->r3 = args->r0;
    return 0;
}
uint32_t sceNgsRackInit(HleArgs *args) {    // sys, buffer, desc, rack*
    static uint32_t next = 0x40001;
    *(uint32_t *)(uintptr_t)args->r3 = next++;
    return 0;
}
uint32_t sceNgsRackGetVoiceHandle(HleArgs *args) { // rack, index, voice*
    static uint32_t next = 0x50001;
    *(uint32_t *)(uintptr_t)args->r2 = next++;
    return 0;
}
uint32_t sceNgsVoiceDefGet(HleArgs *args) {  // any definition: non-null
    static uint32_t dummy[64];
    return (uint32_t)(uintptr_t)dummy;
}
uint32_t sceNgsOk(HleArgs *args) { return 0; }


uint32_t sceNgsVoiceLockParams(HleArgs *args) { // voice, module, id, info*
    static uint8_t scratch[4096];
    struct { void *data; uint32_t size; } *info =
        (void *)(uintptr_t)args->r3;
    info->data = scratch;
    info->size = 1024;
    return 0;
}

uint32_t sceNgsPatchCreateRouting(HleArgs *args) { 
    if (patch_count >= 1024) return 0x804A0006;
    memcpy(patches[patch_count].setup, (void *)(uintptr_t)args->r0, 20);
    *(uint32_t *)(uintptr_t)args->r1 = 0x60001 + patch_count++;
    return 0;
}

uint32_t sceGxmProgramGetParameterCount(HleArgs *args) {
    return *(const uint32_t *)(uintptr_t)(args->r0 + 0x24);
}

uint32_t sceNgsVoiceGetStateData(HleArgs *args) { // voice, module, mem, size
    if (args->r2) memset((void *)(uintptr_t)args->r2, 0, args->r3);
    return 0;
}

uint32_t sceNgsPatchGetInfo(HleArgs *args) {  // handle, route*, setup*
    uint32_t i = args->r0 - 0x60001;
    if (i >= patch_count) return 0x804A000C;
    struct { int32_t out, in; float m[2][2]; } *route =
        (void *)(uintptr_t)args->r1;
    if (route) {
        route->out = route->in = 2;
        route->m[0][0] = route->m[1][1] = 1.0f;
        route->m[0][1] = route->m[1][0] = 0.0f;
    }
    if (args->r2)
        memcpy((void *)(uintptr_t)args->r2, patches[i].setup, 20);
    return 0;
}

static uint32_t audio_len = 512, audio_freq = 48000;

uint32_t sceAudioOutOpenPort(HleArgs *args) {  // type, len, freq, mode
    if (args->r1) audio_len = args->r1;
    if (args->r2) audio_freq = args->r2;
    return 1;
}
uint32_t sceAudioOutOutput(HleArgs *args) {
    usleep((uint64_t)audio_len * 1000000 / audio_freq);
    return 0;
}
uint32_t sceAudioOutSetVolume(HleArgs *args) { return 0; }
