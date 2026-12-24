#ifndef TEMP_FILE_H
#define TEMP_FILE_H

#include <stdint.h>
#include <stddef.h>

// Writes buf to a temp file, returns a malloc'd path string (caller frees).
// File is left on disk (no auto-cleanup yet — add a --keep-temp flag later
// if you want to make deletion the default instead).
// Returns NULL on failure.
char *write_temp_velf(const uint8_t *buf, size_t size);

#endif
