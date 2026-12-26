#ifndef MEMORY_MEMBLOCK_H
#define MEMORY_MEMBLOCK_H

#include "../func_resolver.h"

#define MAX_MEMBLOCKS 1024

typedef struct {
    uint32_t vita_handle;   // fake SceUID we hand back to the guest
    void *real_ptr;         // actual host memory backing this block
    uint32_t size;
    int in_use;
} MemBlockEntry;

void *host_alloc_tracked(const char *name, uint32_t type, uint32_t size, SceUID *out_handle);

#endif
