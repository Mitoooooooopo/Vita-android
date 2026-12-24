#ifndef FSELF_H
#define FSELF_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint16_t sdk_type;
    uint16_t header_type;
    uint32_t metadata_offset;
    uint64_t header_len;
    uint64_t elf_filesize;
    uint64_t self_filesize;
    uint64_t unknown;
    uint64_t self_offset;
    uint64_t appinfo_offset;
    uint64_t elf_offset;
    uint64_t phdr_offset;
    uint64_t shdr_offset;
    uint64_t section_info_offset;
    uint64_t sceversion_offset;
    uint64_t controlinfo_offset;
    uint64_t controlinfo_size;
    uint64_t padding;
} SCE_header;

// Returns malloc'd buffer containing the raw VELF payload, or NULL on failure.
// Caller owns the returned buffer (free() when done).
uint8_t *fself_extract_velf(const uint8_t *fself_data, size_t fself_size, size_t *out_size);

#endif
