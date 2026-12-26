#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h> 
#include "func_resolver.h"

__thread uint32_t g_ret_hi;

#define MAKE_WRAPPER(N) \
uint64_t wrapper_##N(uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3, \
                     uint32_t sp0, uint32_t sp1, uint32_t sp2) { \
    HleArgs args = {r0, r1, r2, r3, sp0, sp1, sp2}; \
    TRACE("[HLE] calling %s (NID 0x%08X): r0=0x%08X r1=0x%08X r2=0x%08X r3=0x%08X\n", \
          g_resolved[N].name, g_resolved[N].nid, r0, r1, r2, r3); \
    g_ret_hi = 0; \
    if (g_resolved[N].handler == hle_unimplemented) { \
        static atomic_int seen; \
        if (!atomic_exchange(&seen, 1)) \
            printf("[HLE] unimplemented: %s (0x%08X)\n", \
                   g_resolved[N].name, g_resolved[N].nid); \
    } \
    uint32_t lo = g_resolved[N].handler(&args); \
    return ((uint64_t)g_ret_hi << 32) | lo; \
}

        
#include "wrappers.inc"
