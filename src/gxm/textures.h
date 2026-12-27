#ifndef TEXTURES_H
#define TEXTURES_H

#include <stdint.h>

typedef struct { // must stay 16 bytes
    uint32_t data, format;
    uint16_t width, height;
    uint32_t flags; // filters and wrap modes later
} HleTexture;

void bind_texture_cached(const HleTexture *t);

#endif
