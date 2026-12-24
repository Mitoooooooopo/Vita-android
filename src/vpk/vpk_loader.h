#ifndef VPK_LOADER_H
#define VPK_LOADER_H

#include <stdint.h>
#include <stddef.h>

// Extracts eboot.bin from a VPK into a malloc'd buffer.
// Caller owns the returned buffer (free() when done).
uint8_t *vpk_extract_eboot(const char *vpk_path, size_t *out_size);

#endif
