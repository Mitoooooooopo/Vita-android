#include "gxm.h"
#include "textures.h"
#include "../func_resolver.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <GLES3/gl3.h>
uint32_t frame_id = 1;

typedef struct {
    uint32_t gxm;
    GLint internal;
    GLenum format, type;
    uint32_t bpp;
    GLint swizzle[4];
} TexFormat;

static const TexFormat formats[] = {
    { 0x0C000000, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4,
      { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA } },
    { 0x02000000, GL_RGBA4, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, 2,
      { GL_ALPHA, GL_BLUE, GL_GREEN, GL_RED } },
    // U5U6U5_RGB
    { 0x05001000, GL_RGB565, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, 2,
      { GL_RED, GL_GREEN, GL_BLUE, GL_ONE } },

    { 0x0C001000, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4,   // U8U8U8U8_ARGB
      { GL_BLUE, GL_GREEN, GL_RED, GL_ALPHA } },
};

static const TexFormat *find_format(uint32_t gxm) {
    for (size_t i = 0; i < sizeof(formats) / sizeof(formats[0]); i++)
        if (formats[i].gxm == gxm) return &formats[i];
    return NULL;
}

static uint32_t wrap_bits(uint32_t m) { return m == 0 ? 1 : m == 1 ? 2 : 0; }
static const GLint wraps[] = { GL_CLAMP_TO_EDGE, GL_REPEAT,
                               GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE };

static uint32_t swz(uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
    uint32_t out = 0, shift = 0;
    for (uint32_t b = 1; b < w || b < h; b <<= 1) {
        if (b < h) out |= ((y & b) ? 1u : 0u) << shift++;
        if (b < w) out |= ((x & b) ? 1u : 0u) << shift++;
    }
    return out;
}

#define TEX_CACHE_SIZE 256
typedef struct {
    uint32_t data, format, hash;
    uint16_t width, height;
    uint32_t frame;
    GLuint id;
} TexEntry;
static TexEntry cache[TEX_CACHE_SIZE];

static uint32_t hash_pixels(const uint8_t *p, uint32_t w, uint32_t h,
                            uint32_t pitch, uint32_t bpp) {
    uint32_t hash = 2166136261u;
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t *row = p + (size_t)y * pitch * bpp;
        uint32_t n = w * bpp, i = 0;
        for (; i + 4 <= n; i += 4)
            hash = (hash ^ *(const uint32_t *)(row + i)) * 16777619u;
        for (; i < n; i++)
            hash = (hash ^ row[i]) * 16777619u;
    }
    return hash;
}

void bind_texture_cached(const HleTexture *t) {

    int swizzled = t->format & 1;
    const TexFormat *f = find_format(t->format & ~1u);
    if(!t->data || f == NULL) {
        printf("[HLE] unhandled texture format 0x%08X\n", t->format);
        return;
    }
    
    uint32_t pitch = swizzled ? t->width : (t->width + 7) & ~7;
    static uint32_t next;
    TexEntry *e = NULL;
    for (int i = 0; i < TEX_CACHE_SIZE; i++)
        if (cache[i].id && cache[i].data == t->data &&
            cache[i].format == t->format &&
            cache[i].width == t->width && cache[i].height == t->height) {
            e = &cache[i];
            break;
        }
    
    uint32_t hash = e ? e->hash : 0;
    if (!e || e->frame != frame_id)
        hash = hash_pixels((const uint8_t *)(uintptr_t)t->data,
                           t->width, t->height, pitch, f->bpp);
    int upload = !e || e->hash != hash;
    
    if (!e) {
        e = &cache[next++ % TEX_CACHE_SIZE];
        if (!e->id) glGenTextures(1, &e->id);
        e->data = t->data;   e->format = t->format;
        e->width = t->width; e->height = t->height;
    }
    e->frame = frame_id;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, e->id);

    if (upload) {
        e->hash = hash;
        //for swizzle
        const uint8_t *src = (const uint8_t *)(uintptr_t)t->data;
        const uint8_t *pixels = src;
        uint8_t *tmp = NULL;
        if (swizzled && (tmp = malloc((size_t)t->width * t->height * f->bpp))) {
            for (uint32_t y = 0; y < t->height; y++)
                for (uint32_t x = 0; x < t->width; x++)
                    memcpy(tmp + (y * t->width + x) * f->bpp,
                           src + swz(x, y, t->width, t->height) * f->bpp, f->bpp);
            pixels = tmp;
        }
        //end
        
        glPixelStorei(GL_UNPACK_ROW_LENGTH, pitch);                     
        glTexImage2D(GL_TEXTURE_2D, 0, f->internal, t->width, t->height, 0,
                     f->format, f->type, pixels);
        free(tmp); //siwzzle
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_R, f->swizzle[0]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, f->swizzle[1]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, f->swizzle[2]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, f->swizzle[3]);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wraps[(t->flags >> 2) & 3]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wraps[(t->flags >> 4) & 3]);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    (t->flags & 1) ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                    (t->flags & 2) ? GL_LINEAR : GL_NEAREST);


}

uint32_t sceGxmTextureInitLinear(HleArgs *args) {
    HleTexture *t = (HleTexture *)(uintptr_t)args->r0;
    if (!t) return 0x805B0004;
    t->data = args->r1;
    t->format = args->r2;
    t->width = args->r3;
    t->height = args->sp0;
    t->flags = 0;
    TRACE("[TEX] data=%08X fmt=%08X width=%u height=%u\n",
           args->r1, args->r2, args->r3, args->sp0);
                         
    TRACE("[TEX] fmt=0x%08X %ux%u data=0x%08X\n",
           args->r2, args->r3, args->sp0, args->r1);
    return 0;
}

uint32_t sceGxmTextureInitSwizzled(HleArgs *args) {
    uint32_t r = sceGxmTextureInitLinear(args);
    if (!r) ((HleTexture *)(uintptr_t)args->r0)->format |= 1;
    return r;
}


uint32_t sceGxmSetFragmentTexture(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    if (!ctx || args->r1 >= 16) return 0x805B0004;
    ctx->fragment_textures[args->r1] = args->r2;

    uint32_t *w = (uint32_t *)(uintptr_t)args->r2;
    
    TRACE("[TEX-DESC] ptr=%08X words=%08X %08X %08X %08X\n",
           args->r2, w[0], w[1], w[2], w[3]);

    TRACE("[TEX-BIND] unit=%u texture=%08X\n",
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
uint32_t sceGxmTextureGetFormat(HleArgs *args) { return TEX(args)->format & ~1u; }

#define TEXW(args) ((HleTexture *)(uintptr_t)(args)->r0)

uint32_t sceGxmTextureSetMinFilter(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~1u) | (args->r1 ? 1 : 0); return 0;
}
uint32_t sceGxmTextureSetMagFilter(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~2u) | (args->r1 ? 2 : 0); return 0;
}


uint32_t sceGxmTextureGetMinFilter(HleArgs *args) { return TEX(args)->flags & 1u; }
uint32_t sceGxmTextureGetMagFilter(HleArgs *args) { return (TEX(args)->flags >> 1) & 1u; }

// palette is 64-byte aligned, so it can share flags with the low 6 bits
uint32_t sceGxmTextureSetPalette(HleArgs *args) {
    TEXW(args)->flags = (args->r1 & ~63u) | (TEXW(args)->flags & 63u);
    return 0;
}
uint32_t sceGxmTextureGetPalette(HleArgs *args) {
    return TEX(args)->flags & ~63u;
}


uint32_t sceGxmTextureSetUAddrMode(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~0x0Cu) | (wrap_bits(args->r1) << 2);
    return 0;
}
uint32_t sceGxmTextureSetVAddrMode(HleArgs *args) {
    TEXW(args)->flags = (TEXW(args)->flags & ~0x30u) | (wrap_bits(args->r1) << 4);
    return 0;
}
