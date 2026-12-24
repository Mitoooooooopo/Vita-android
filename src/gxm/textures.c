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
    printf("[TEX] fmt=0x%08X %ux%u data=0x%08X\n",
           args->r2, args->r3, args->sp0, args->r1);
    return 0;
}

// add to SceGxmContext: uint32_t fragment_textures[16];
uint32_t sceGxmSetFragmentTexture(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    if (!ctx || args->r1 >= 16) return 0x805B0004;
    ctx->fragment_textures[args->r1] = args->r2;
    return 0;
}
