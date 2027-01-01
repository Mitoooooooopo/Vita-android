#include "memblock.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
//#include <signal.h>

static MemBlockEntry memblock_table[MAX_MEMBLOCKS];
static uint32_t next_handle = 1;  // 0 reserved as "invalid"

static MemBlockEntry *find_memblock(uint32_t handle) {
    for (int i = 0; i < MAX_MEMBLOCKS; i++)
        if (memblock_table[i].in_use && memblock_table[i].vita_handle == handle)
            return &memblock_table[i];
    return NULL;
}

// int sceKernelAllocMemBlock(const char *pName, SceKernelMemBlockType type, int size, SceKernelAllocMemBlockOpt *pOpt)
void *host_alloc_tracked(const char *name, uint32_t type, uint32_t size, SceUID *out_handle) {
    for (int i = 0; i < MAX_MEMBLOCKS; i++) {
        if (!memblock_table[i].in_use) {

            // Allocate 4KB-aligned, zero-initialized memory
            void *mem = memalign(0x1000, size);

            if (!mem) {
                printf("[HLE] host_alloc_tracked: host allocation failed for size=0x%X\n", size);
                return NULL;
            }

            memset(mem, 0, size);

            memblock_table[i].vita_handle = next_handle;
            memblock_table[i].real_ptr = mem;
            memblock_table[i].size = size;
            memblock_table[i].in_use = 1;

            TRACE("[HLE] host_alloc_tracked: name=%s type=0x%X size=0x%X -> handle=%u (host ptr=%p)\n",
                  name, type, size, next_handle, mem);

            if (out_handle) *out_handle = next_handle;

            next_handle++;
            return mem;
        }
    }

    printf("[HLE] host_alloc_tracked: out of slots!\n");
    return NULL;
}

uint32_t sceKernelAllocMemBlock(HleArgs *args) {
    const char *name = (const char *)args->r0;
    uint32_t type = args->r1;
    uint32_t size = args->r2;

    SceUID handle;
    void *mem = host_alloc_tracked(name, type, size, &handle);
    if (!mem) {
        uint32_t here, *sp = &here;
        printf("[ALLOC FAIL] size=0x%X callers:", size);
        for (int i = 0, n = 0; i < 400 && n < 16; i++) {
            uint32_t v = sp[i];
            if ((v & 1) && ((v >= 0x81000000 && v < 0x81180000) ||
                            (v >= 0x82100000 && v < 0x82140000))) {
                printf(" %08X", v);
                n++;
            }
        }
        printf("\n");
        fflush(stdout);
       // raise(SIGTRAP);
        return 0x80020190;   // any negative error will do
    }
    return handle;
}

// int sceKernelGetMemBlockBase(SceUID uid, void **ppBase)
uint32_t sceKernelGetMemBlockBase(HleArgs *args) {
    uint32_t handle = args->r0;
    void **ppBase = (void**)args->r1;

    MemBlockEntry *b = find_memblock(handle);
    if (!b) {
        printf("[HLE] GetMemBlockBase: unknown handle %u\n", handle);
        return -1;
    }

    *ppBase = b->real_ptr;
    TRACE("[HLE] GetMemBlockBase: handle=%u -> base=%p\n", handle, b->real_ptr);
    return 0;
}


uint32_t sceKernelFreeMemBlock(HleArgs *args) {
uint32_t handle = args->r0;
MemBlockEntry *b = find_memblock(handle);

if (!b) {
    printf("[HLE] FreeMemBlock: unknown handle %u\n", handle);
    return -1;
}

TRACE("[HLE] FreeMemBlock: handle=%u ptr=%p size=0x%X\n",
       handle, b->real_ptr, b->size);

// Release host memory
free(b->real_ptr);

// Reset entry
b->real_ptr = NULL;
b->size = 0;
b->vita_handle = 0;
b->in_use = 0;

return 0;

}
