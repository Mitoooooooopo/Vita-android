#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <elf.h>
#include "fself.h"

#define SCE_MAGIC 0x00454353 // 'SCE\0'

typedef struct { uint64_t offset, length, compression, encryption; } SegInfo;

static uint8_t *fself_to_elf(const uint8_t *f, size_t *out_size) {
    uint64_t elf_off, phdr_off, seg_off;
    memcpy(&elf_off,  f + 0x40, 8);
    memcpy(&phdr_off, f + 0x48, 8);
    memcpy(&seg_off,  f + 0x58, 8);

    Elf32_Ehdr eh;
    memcpy(&eh, f + elf_off, sizeof(eh));
    const Elf32_Phdr *ph = (const Elf32_Phdr *)(f + phdr_off);
    const SegInfo *si = (const SegInfo *)(f + seg_off);

    size_t size = eh.e_phoff + eh.e_phnum * sizeof(*ph);
    for (int i = 0; i < eh.e_phnum; i++)
        if ((size_t)ph[i].p_offset + ph[i].p_filesz > size)
            size = (size_t)ph[i].p_offset + ph[i].p_filesz;

    uint8_t *out = calloc(1, size);
    if (!out) return NULL;
    eh.e_shoff = 0; eh.e_shnum = 0; eh.e_shstrndx = 0;
    memcpy(out, &eh, sizeof(eh));
    memcpy(out + eh.e_phoff, ph, eh.e_phnum * sizeof(*ph));

    for (int i = 0; i < eh.e_phnum; i++) {
        if (!ph[i].p_filesz) continue;
        if (si[i].compression == 2) {
            uLongf n = ph[i].p_filesz;
            if (uncompress(out + ph[i].p_offset, &n,
                           f + si[i].offset, si[i].length) != Z_OK) {
                free(out);
                return NULL;
            }
        } else {
            size_t n = si[i].length < ph[i].p_filesz ? si[i].length : ph[i].p_filesz;
            memcpy(out + ph[i].p_offset, f + si[i].offset, n);
        }
    }
    *out_size = size;
    return out;
}

uint8_t *fself_extract_velf(const uint8_t *fself_data, size_t fself_size, size_t *out_size) {
    if (!fself_data || fself_size < sizeof(SCE_header)) {
        fprintf(stderr, "[fself] input too small for header\n");
        return NULL;
    }

    SCE_header hdr;
    memcpy(&hdr, fself_data, sizeof(hdr));

    if (hdr.magic != SCE_MAGIC) {
        fprintf(stderr, "[fself] bad magic 0x%08X — not a SELF/fself\n", hdr.magic);
        return NULL;
    }

    printf("[fself] header_len=0x%llX elf_filesize=0x%llX self_offset=0x%llX\n",
           (unsigned long long)hdr.header_len,
           (unsigned long long)hdr.elf_filesize,
           (unsigned long long)hdr.self_offset);

    
    uint64_t velf_offset = hdr.header_len;
    uint64_t velf_size   = hdr.elf_filesize;

    if (velf_offset + velf_size > fself_size) {
        // payload is smaller than the ELF, so it's compressed
        uint8_t *elf = fself_to_elf(fself_data, out_size);
        if (!elf) {
            fprintf(stderr, "[fself] decompression failed\n");
            return NULL;
        }
        printf("[fself] rebuilt %zu byte VELF\n", *out_size);
        return elf;
    }
    

    uint8_t *velf_buf = malloc(velf_size);
    if (!velf_buf) {
        fprintf(stderr, "[fself] alloc failed for %llu bytes\n", (unsigned long long)velf_size);
        return NULL;
    }

    memcpy(velf_buf, fself_data + velf_offset, velf_size);
    *out_size = velf_size;

    printf("[fself] extracted %llu byte VELF\n", (unsigned long long)velf_size);
    return velf_buf;
}
