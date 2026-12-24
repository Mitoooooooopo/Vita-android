#ifndef VITAELF_H
#define VITAELF_H

#include <stdint.h>

typedef struct {
    uint16_t attributes;
    uint16_t version;
    char name[27];
    uint8_t type;
    uint32_t gp_value;
    uint32_t export_top;
    uint32_t export_end;
    uint32_t import_top;
    uint32_t import_end;
    uint32_t module_nid;
    uint32_t field_38;
    uint32_t field_3C;
    uint32_t field_40;
    uint32_t module_start;
    uint32_t module_stop;
    uint32_t exidx_top;
    uint32_t exidx_end;
    uint32_t extab_top;
    uint32_t extab_end;
} SceModuleInfo;

typedef struct {
    uint16_t size;
    uint16_t version;
    uint16_t flags;
    uint16_t num_syms_funcs;
    uint16_t num_syms_vars;
    uint16_t num_syms_unk;

    uint32_t reserved1;
    uint32_t library_nid;
    uint32_t library_name;
    uint32_t reserved2;

    uint32_t func_nid_table;
    uint32_t func_entry_table;

    uint32_t var_nid_table;
    uint32_t var_entry_table;

    uint32_t unk_nid_table;
    uint32_t unk_entry_table;
} SceModuleImports_libent;

typedef struct {
    void *base;
    uint32_t native_base;   // lowest_vaddr from the phdrs
    size_t span;            // total mapped size
    int phnum;
    Elf32_Phdr *phdrs;
} LoadedImage;

#endif
