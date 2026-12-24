#include <stddef.h>
#include <stdint.h>

/* std::__ndk1::__hash_memory(void const*, unsigned int), FNV-1a */
size_t _ZNSt6__ndk113__hash_memoryEPKvj(const void *p, size_t n)
{
    const uint8_t *b = p;
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}
