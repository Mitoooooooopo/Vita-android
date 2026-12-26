#include "gxm.h"
#include "textures.h"
#include "../func_resolver.h"

#include <stdint.h>

uint32_t sceGxmTextureInitLinear(HleArgs *args) {
    HleTexture *t = (HleTexture *)(uintptr_t)args->r0;
    if (!t) return 0x805B0004;
    t->data = args->r1;
    t->format = args->r2;
    t->width = args->r3;
    t->height = args->sp0;
    t->flags = 0;
    printf("[TEX] data=%08X fmt=%08X width=%u height=%u\n",
           args->r1, args->r2, args->r3, args->sp0);
                         
    printf("[TEX] fmt=0x%08X %ux%u data=0x%08X\n",
           args->r2, args->r3, args->sp0, args->r1);
    return 0;
}

uint32_t sceGxmSetFragmentTexture(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    if (!ctx || args->r1 >= 16) return 0x805B0004;
    ctx->fragment_textures[args->r1] = args->r2;

    uint32_t *w = (uint32_t *)(uintptr_t)args->r2;
    
    printf("[TEX-DESC] ptr=%08X words=%08X %08X %08X %08X\n",
           args->r2, w[0], w[1], w[2], w[3]);

    printf("[TEX-BIND] unit=%u texture=%08X\n",
           args->r1, args->r2);
    return 0;
}

uint32_t sceGxmTextureGetData(HleArgs *args) {
    const HleTexture *t = (const HleTexture *)(uintptr_t)args->r0;
    return t ? t->data : 0;
}

#define TEX(args) ((const HleTexture *)(uintptr_t)(args)->r0)
uint32_t sceGxmTextureGetWidth(HleArgs *args)  { return TEX(args)->width; }   
uint32_t sceGxmTextureGetHeight(HleArgs *args) { return TEX(args)->height; }  
uint32_t sceGxmTextureGetFormat(HleArgs *args) { return TEX(args)->format; }  


#define TEXW(args) ((HleTexture *)(uintptr_t)(args)->r0)

uint32_t sceGxmTextureSetMinFilter(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~1u) | (args->r1 ? 1 : 0); return 0;
}
uint32_t sceGxmTextureSetMagFilter(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~2u) | (args->r1 ? 2 : 0); return 0;
}
