#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include <stdint.h> 
#include <elf.h>
#include <unistd.h>
#include "vitaelf.h"
#include "func_resolver.h"
#include "global.h"
#include "io/io.h"
#include "gxm/gxm.h"
#include "display/display.h"
#include "vpk/resolve_input.h"   

int g_smb_workaround = 0;                              
#define GUEST_STACK_SIZE (1 * 1024 * 1024)

ResolvedStub *g_resolved = NULL;
int g_resolved_count = 0;

__attribute__((pcs("aapcs-vfp")))
int direct_SetViewport(SceGxmContext *ctx, float xo, float xs,
                       float yo, float ys, float zo, float zs) {
    if (!ctx) return 0;
    float w = 2 * (xs < 0 ? -xs : xs), h = 2 * (ys < 0 ? -ys : ys);
    ctx->vp_x = xo - w / 2;
    ctx->vp_y = yo - h / 2;
    ctx->vp_w = w;
    ctx->vp_h = h;
    printf("[VIEWPORT] x=%.0f y=%.0f w=%.0f h=%.0f\n",
           ctx->vp_x, ctx->vp_y, w, h);
    return 0;
}

static void patch(uint32_t code, uint32_t p, uint32_t val) {
    uint32_t *w = (uint32_t *)(uintptr_t)p;
    uint16_t *h = (uint16_t *)(uintptr_t)p;
    uint32_t i = (code == 44 || code == 48) ? val >> 16 : val & 0xFFFF;

    switch (code) {
    case 2: case 38: *w = val; break;              // absolute
    case 3: case 41: *w = val - p; break;          // relative
    case 42: *w = (*w & 0x80000000) | ((val - p) & 0x7FFFFFFF); break;
    case 43: case 44:                              // ARM MOVW/MOVT
        *w = (*w & 0xFFF0F000) | ((i & 0xF000) << 4) | (i & 0xFFF); break;
    case 47: case 48:                              // Thumb MOVW/MOVT
        h[0] = (h[0] & 0xFBF0) | (i >> 12) | ((i & 0x800) >> 1);
        h[1] = (h[1] & 0x8F00) | ((i & 0x700) << 4) | (i & 0xFF); break;
    case 0: case 10: case 28: case 29: case 30: case 40: break; // unchanged
    default: printf("[RELOC] unhandled code %u\n", code);
    }
}

// base[n] = address where program header n was actually loaded
void apply_relocs(const uint8_t *r, size_t size, const uint32_t *base) {
    const uint8_t *end = r + size;

    for (int k = 0; k < 8 && (size_t)k * 4 + 4 <= size; k++) {
        uint32_t w; memcpy(&w, r + k * 4, 4);
        TRACE("[RELOC] word%d=0x%08X\n", k, w);
    }
    size_t zeros = 0;
    for (size_t k = 0; k < size; k++) zeros += r[k] == 0;
    TRACE("[RELOC] zero bytes: %zu of %zu\n", zeros, size);
    
    while (r + 8 <= end) {
        uint32_t a, b, c;
        memcpy(&a, r, 4); memcpy(&b, r + 4, 4);
        uint32_t fmt = a & 0xF, sym = (a >> 4) & 0xF;
        uint32_t code = (a >> 8) & 0xFF, dat = (a >> 16) & 0xF;
        uint32_t s = sym == 0xF ? 0 : base[sym];

        static unsigned seen;
        if (code == 2 && seen++ < 5)
            TRACE("[RELOC] abs32 fmt=%u sym=%u dat=%u b=0x%X next=0x%08X\n",
                   fmt, sym, dat, b, *(const uint32_t *)(r + 8));
                   
        if (fmt == 1) {
            uint32_t off = (a >> 20) | ((b & 0x3FF) << 12);
            patch(code, base[dat] + off, s + (b >> 10));
            r += 8;
        } else if (fmt == 0 && r + 12 <= end) {
            memcpy(&c, r + 8, 4);
            uint32_t p = base[dat] + c, code2 = (a >> 20) & 0xFF;
            patch(code, p, s + b);
            if (code2) patch(code2, p + (a >> 28) * 2, s + b);
            r += 12;
        } else {
            printf("[RELOC] unknown format %u\n", fmt);
            return;
        }
    }
}

void sigill_handler(int sig, siginfo_t *info, void *ucontext_raw) {
    ucontext_t *uc = (ucontext_t *)ucontext_raw;
    printf("[CRASH] SIGILL at pc=0x%08X cpsr=0x%08X (thumb=%d) r12(ip)=0x%08X\n",
           (unsigned)uc->uc_mcontext.arm_pc,
           (unsigned)uc->uc_mcontext.arm_cpsr,
           (int)((uc->uc_mcontext.arm_cpsr >> 5) & 1),
           (unsigned)uc->uc_mcontext.arm_ip);
    exit(1);
}
void patch_stubs(ResolvedStub *out, int first, int count) {
    for (int i = first; i < first + count; i++) {
        uint32_t *patch = (uint32_t *)out[i].stub_addr;
        patch[0] = 0xE59FC000;              // ldr r12, [pc]
        patch[1] = 0xE12FFF1C;              // bx r12
        patch[2] = (uint32_t)wrappers[i] & ~1u;  // literal: wrapper address, ARM (no thumb bit)
       __builtin___clear_cache((char *)patch, (char *)(patch + 3));
           
    }
}


static void *guest_to_host(LoadedImage *img, uint32_t va)
{
    if (!img || !img->base)
        return NULL;

    // already a real address (patched by relocation)
    uint32_t base = (uint32_t)(uintptr_t)img->base;
    if (va >= base && va - base < img->span)
        return (void *)(uintptr_t)va;

    if (va < img->native_base)
        return NULL;

    uint64_t offset = (uint64_t)va - img->native_base;

    if (offset >= img->span)
        return NULL;

    return (uint8_t *)img->base + offset;
}

static struct { uint32_t lib, nid; uint32_t *stub; } pending[2048];
static int pending_count;
static struct { uint32_t lib, nid, addr; } exports[4096];
static int export_count;
static uint32_t next_base = 0x82000000;
static uint32_t next_uid = 0x10001;

static void write_stub(uint32_t *s, uint32_t target) {
    s[0] = 0xE59FC000;  // ldr r12, [pc]
    s[1] = 0xE12FFF1C;  // bx r12
    s[2] = target;
    __builtin___clear_cache((char *)s, (char *)(s + 3));
}

static int link_from_exports(uint32_t lib, uint32_t nid, uint32_t *stub) {
    for (int i = 0; i < export_count; i++)
        if (exports[i].lib == lib && exports[i].nid == nid) {
            write_stub(stub, exports[i].addr);
            return 1;
        }
    return 0;
}

static uint32_t unknown_import(uint32_t nid) {
    printf("[MISSING] NID 0x%08X\n", nid);
    return 0;
}

static void write_trap(uint32_t *s, uint32_t nid) {
    uint32_t lo = nid & 0xFFFF, hi = nid >> 16;
    s[0] = 0xE3000000 | ((lo >> 12) << 16) | (lo & 0xFFF); // movw r0
    s[1] = 0xE3400000 | ((hi >> 12) << 16) | (hi & 0xFFF); // movt r0
    s[2] = 0xE51FF004;                                     // ldr pc,[pc,#-4]
    s[3] = (uint32_t)(uintptr_t)unknown_import;
    __builtin___clear_cache((char *)s, (char *)(s + 4));
}

int fresolver(SceModuleInfo *sceinfo, LoadedImage *img, ResolvedStub *out, int max_out) {

    int count = 0;
    DBG_PRINT("niddata_count = %d\n", niddata_count);
    // lets convert imports start and end to real memory pointers
    uint32_t import_start_va = img->native_base + sceinfo->import_top;
    uint32_t import_end_va   = img->native_base + sceinfo->import_end;
    
    void *import_start = guest_to_host(img, import_start_va);
    void *import_end   = guest_to_host(img, import_end_va);	
    
	printf("Import region:\n");
	printf("  Guest start: 0x%08X\n", sceinfo->import_top);
	printf("  Guest end:   0x%08X\n", sceinfo->import_end);
	printf("  Host start:  %p\n", import_start);
	printf("  Host end:    %p\n", import_end);
	fflush(stdout);

    
	if (!import_start || !import_end) {
	    printf("Invalid import region addresses\n");
	    return -1;
	}
	
	uintptr_t start = (uintptr_t)import_start;
	uintptr_t end   = (uintptr_t)import_end;
	uintptr_t base  = (uintptr_t)img->base;
	
	if (end < start || end - base > img->span) {
	    printf("Import region outside mapped image\n");
	    return -1;
	}
	
	printf("Import region size: 0x%lX bytes\n",
	       (unsigned long)(end - start)); 

	//lets read abd walk through import table

	uint8_t *cursor = import_start;
	uint8_t *end1 = import_end;
	SceModuleImports_libent entry; 

	TRACE("[RESOLVER] import_top=0x%X import_end=0x%X region_size=0x%X\n",
	       sceinfo->import_top, sceinfo->import_end,
	       sceinfo->import_end - sceinfo->import_top);
	

	int entry_index = 0;
	while (cursor < end1) {
	    // Read descriptor from mapped memory 
	    if (entry_index >= max_out) {
	            TRACE("[RESOLVER] ABORT: hit %d entries without reaching end — "
	                   "import_end is almost certainly wrong for this binary\n", max_out);
	            break;
	    }
	        
	    memcpy(&entry, cursor, sizeof(entry));  

	    if (entry.size == 0) {
	        TRACE("[RESOLVER] ERROR: zero-size import descriptor at offset 0x%lX — "
	               "stopping (likely read past real import table, check import_end)\n",
	               (unsigned long)(cursor - (uint8_t*)import_start));
	        break;
	    } 

	    if (entry.num_syms_vars)
	        printf("[RESOLVER] %u VAR imports, lib=%08X\n",
	               entry.num_syms_vars, entry.library_nid);
	    
	    if (entry.num_syms_funcs == 0) {   // nothing to patch here
	        cursor += entry.size;
	        entry_index++;
	        continue;
	    }

	    TRACE("[RESOLVER] entry %d: size=0x%X nid=0x%08X funcs=%u (cursor=%p)\n",
	               entry_index, entry.size, entry.library_nid, entry.num_syms_funcs, cursor);

	   

	    DBG_PRINT("\nImport Entry %d\n", entry_index);
        DBG_PRINT("Size:             0x%X\n", entry.size);
        DBG_PRINT("Version:          0x%X\n", entry.version);
        DBG_PRINT("Flags:            0x%X\n", entry.flags);

        DBG_PRINT("Num Func Syms:    %u\n", entry.num_syms_funcs);
        DBG_PRINT("Num Var Syms:     %u\n", entry.num_syms_vars);
        DBG_PRINT("Reserved 1:       0x%08X\n", entry.reserved1);
        DBG_PRINT("Library NID:      0x%08X\n", entry.library_nid);
        DBG_PRINT("Library Name:     0x%08X\n", entry.library_name);
        DBG_PRINT("Reserved 2:       0x%08X\n", entry.reserved2);

        DBG_PRINT("Func NID Table:   0x%08X\n", entry.func_nid_table);
        DBG_PRINT("Func Entry Table: 0x%08X\n", entry.func_entry_table);

        DBG_PRINT("Var NID Table:    0x%08X\n", entry.var_nid_table);
        DBG_PRINT("Var Entry Table:  0x%08X\n", entry.var_entry_table);

        DBG_PRINT("Unk NID Table:    0x%08X\n", entry.unk_nid_table);
        DBG_PRINT("Unk Entry Table:  0x%08X\n", entry.unk_entry_table);

	    
	    // Validate entry.size
	
	    // Process descriptor
	
	    // Advance by entry.size 

	    //convert func nid tables and and entry tables to pointers 

	    uint32_t nid_va = entry.func_nid_table;
	    uint32_t stub_va = entry.func_entry_table;
	    
	    uint32_t *nid_ptr = guest_to_host(img, nid_va);
	    uint32_t *stub_ptr = guest_to_host(img, stub_va);
	    
	    if (!nid_ptr || !stub_ptr) {
	        printf("Invalid function table address\n");
	        return -1;
	    }  

	    //size_t table_size = (size_t)entry.num_syms_funcs * sizeof(uint32_t);
	    
	    for (uint32_t i = 0; i < entry.num_syms_funcs; i++) {
	        uint32_t nid = nid_ptr[i];
	        uint32_t stub_vaddr = stub_ptr[i];
	    
	        DBG_PRINT(
	            "[%u] NID: 0x%08X | Stub: 0x%08X\n",
	            i, nid, stub_vaddr
	        ); 
	        int found = 0;
	        for (int table_idx = 0; table_idx < niddata_count; table_idx++) {
	            if (niddata[table_idx].NID == nid) {
	                if (count >= max_out) break;
	                out[count].stub_addr = guest_to_host(img, stub_vaddr);
	               // out[count].stub_addr = (void*)(img->base + (stub_vaddr - img->native_base));
	                out[count].handler   = niddata[table_idx].handler;
	                out[count].nid       = niddata[table_idx].NID;
	                out[count].name      = niddata[table_idx].name;
	                count++;
	                found = 1;
	                break;
	            }
	        }
	        
	        if (!found) {
                if (nid == 0x8CBA03D5) {   // sceClibSnprintf , a special case 
                    write_stub((uint32_t *)(uintptr_t)stub_vaddr,
                               (uint32_t)(uintptr_t)snprintf);
                    continue;
                }
                if (nid == 0x3EB3380B) {
                    write_stub((uint32_t *)(uintptr_t)stub_vaddr,
                               (uint32_t)(uintptr_t)direct_SetViewport);
                    continue;
                }
                write_trap((uint32_t *)(uintptr_t)stub_vaddr, nid);
	            printf("[RESOLVER] WARNING: no handler registered for NID 0x%08X (stub=0x%08X)\n",
	                   nid, stub_vaddr);

	            if (!link_from_exports(entry.library_nid, nid,
	                                   (uint32_t *)(uintptr_t)stub_vaddr) 
	                && pending_count < 2048) {
	                pending[pending_count].lib  = entry.library_nid;
	                pending[pending_count].nid  = nid;
	                pending[pending_count].stub = (uint32_t *)(uintptr_t)stub_vaddr;
	                pending_count++;
	            }
	            // intentionally not touching out[] or count here —
	            // wrappers[] in patch_stubs is positionally coupled to out[],
	            // so leave an unmatched NID's stub unpatched rather than shift anything.
	        }
	   }
	   entry_index++;
	   cursor += entry.size;
	}      // closes the while(cursor < end1) loop
	return count;	        

}

LoadedImage loader(Elf32_Ehdr e, int phnum,  FILE *elf, uint32_t want_base) {
    Elf32_Phdr *phdrs = malloc(sizeof(Elf32_Phdr) * e.e_phnum);
    
    fseek(elf, e.e_phoff, SEEK_SET);
    
    uint32_t lowest_vaddr  = UINT32_MAX;
    uint32_t highest_vaddr = 0;

    
    for (int i = 0; i < e.e_phnum; i++) {
        if (fread(&phdrs[i], 1, sizeof(Elf32_Phdr), elf) != sizeof(Elf32_Phdr)) {
            printf("failed to read phdr %d\n", i);
            break;
        }
    
        if (phdrs[i].p_type != 0x1) continue; // 0x1 = PT_LOAD
    
        if (phdrs[i].p_vaddr < lowest_vaddr)
            lowest_vaddr = phdrs[i].p_vaddr;
    
        uint32_t end = phdrs[i].p_vaddr + phdrs[i].p_memsz;
        if (end > highest_vaddr)
            highest_vaddr = end; 
        
    } 

    size_t span = highest_vaddr - lowest_vaddr;

    void *base = mmap(
    	(void *)(want_base ? want_base : lowest_vaddr),
    	span,
    	PROT_READ | PROT_WRITE,
    	MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
       -1,
    	0
    );

    if(base == MAP_FAILED) {
    	printf("allocating memory failed\n");
    	free(phdrs); 
    	fclose(elf);
    	return (LoadedImage){0};
    }

    printf("Memory Allocated\n");

    
    for (int i = 0; i < e.e_phnum; i++) {
        if (phdrs[i].p_type == PT_LOAD) {
    
            uint32_t offset = phdrs[i].p_vaddr - lowest_vaddr;
    
            void *segment = (char *)base + offset;
    
            if(fseek(elf, phdrs[i].p_offset, SEEK_SET) != 0) {
            	printf("failed to locate to program header offset");
            	free(phdrs);
            	fclose(elf);
            	return (LoadedImage){0};
            }
    
            fread(segment, 1, phdrs[i].p_filesz, elf);

            if (phdrs[i].p_memsz > phdrs[i].p_filesz) {
                size_t bss_size = phdrs[i].p_memsz - phdrs[i].p_filesz;
            
                void *bss = (char *)segment + phdrs[i].p_filesz;
            
                memset(bss, 0, bss_size);
            }
        }
    }

    // SCE relocation handler
    uint32_t seg_base[16] = {0};
    
    for (int i = 0; i < e.e_phnum && i < 16; i++) {
        if (phdrs[i].p_type == PT_LOAD)
            seg_base[i] = (uint32_t)(uintptr_t)base +
                          (phdrs[i].p_vaddr - lowest_vaddr);
    }
    
    for (int i = 0; i < e.e_phnum; i++) {
        if (phdrs[i].p_type != 0x60000000)
            continue;
    
        uint8_t *rel = malloc(phdrs[i].p_filesz);
    
        if (!rel || fseek(elf, phdrs[i].p_offset, SEEK_SET) != 0 ||
            fread(rel, 1, phdrs[i].p_filesz, elf) != phdrs[i].p_filesz) {
            printf("failed to read relocations\n");
            free(rel);
            free(phdrs);
            fclose(elf);
            munmap(base, span);
            return (LoadedImage){0};
        }
    
        apply_relocs(rel, phdrs[i].p_filesz, seg_base);
    
        TRACE("[RELOC] applied %u bytes\n",
               (unsigned)phdrs[i].p_filesz);
    
        free(rel);
    }
    
    __builtin___clear_cache((char *)base, (char *)base + span);
    
    unsigned char *bytes = (unsigned char *)base;
        
    for (int i = 0; i < e.e_phnum; i++) {
        if (phdrs[i].p_type != PT_LOAD)
            continue;
    
        uint32_t offset = phdrs[i].p_vaddr - lowest_vaddr;
    
        DBG_PRINT("Mapped segment:\n");
        DBG_PRINT("  Guest VA: 0x%08X\n", phdrs[i].p_vaddr);
        DBG_PRINT("  Host ptr: %p\n", (char *)base + offset);
        DBG_PRINT("  File size: 0x%X\n", phdrs[i].p_filesz);
        DBG_PRINT("  Memory size: 0x%X\n", phdrs[i].p_memsz);
        
    } 

    LoadedImage img = {
    	.base = base,
    	.native_base = lowest_vaddr,
    	.span = span,
    	.phnum = phnum,
    	.phdrs = phdrs
    };
    
    return img;
    		
} 


typedef struct {
    uint8_t size, aux; uint16_t version, flags, num_funcs;
    uint32_t num_vars, num_tls, lib_nid, lib_name, nid_table, entry_table;
} Export;


static uint32_t process_param;

static void find_process_param(uint8_t *p, uint8_t *end) {
    while (p < end) {
        Export *x = (Export *)p;
        if (!x->size) break;
        uint32_t *nids = (uint32_t *)(uintptr_t)x->nid_table;
        uint32_t *addr = (uint32_t *)(uintptr_t)x->entry_table;
        for (uint32_t i = x->num_funcs; i < x->num_funcs + x->num_vars; i++)
            if (nids[i] == 0x70FBA1E7) process_param = addr[i];
        p += x->size;
    }
}

uint32_t sceKernelGetProcessParam(HleArgs *args) { return process_param; }

static void link_exports(uint8_t *p, uint8_t *end) {
    while (p < end) {
        Export *x = (Export *)p;
        if (!x->size) break;

        uint32_t *nids = (uint32_t *)(uintptr_t)x->nid_table;
        uint32_t *funcs = (uint32_t *)(uintptr_t)x->entry_table;

        for (int i = 0; i < x->num_funcs; i++) {
            if (export_count < 4096) {
                exports[export_count].lib = x->lib_nid;
                exports[export_count].nid = nids[i];
                exports[export_count].addr = funcs[i];
                export_count++;
            }

            for (int j = 0; j < pending_count; j++) {
                if (pending[j].lib != x->lib_nid ||
                    pending[j].nid != nids[i])
                    continue;

                uint32_t *s = pending[j].stub;

                s[0] = 0xE59FC000;
                s[1] = 0xE12FFF1C;
                s[2] = funcs[i];

                __builtin___clear_cache((char *)s, (char *)(s + 3));

                printf("[MOD] linked %08X -> %08X\n",
                       nids[i], funcs[i]);
            }
        }

        p += x->size;
    }
}

uint32_t sceKernelLoadStartModule(HleArgs *args) {
    char host[512];
    const char *path = (const char *)(uintptr_t)args->r0;
    if (translate_vita_path(path, host, sizeof(host))) return 0x80010002;

    char *velf = resolve_to_velf_path(host);
    FILE *f = velf ? fopen(velf, "rb") : NULL;
    free(velf);
    if (!f) return 0x80010002;

    Elf32_Ehdr e;
    if (fread(&e, sizeof(e), 1, f) != 1) { fclose(f); return 0x80010002; }
    LoadedImage m = loader(e, e.e_phnum, f, next_base);
    printf("[MOD] base=%p span=0x%X native=%08X entry=%08X phnum=%d\n",
           m.base, (unsigned)m.span, (unsigned)m.native_base,
           (unsigned)e.e_entry, e.e_phnum);
    if (!m.base) return 0x80010002;   // loader already closed f
    next_base = ((uint32_t)(uintptr_t)m.base + m.span + 0xFFFFF) & ~0xFFFFFu;
    fclose(f);
    mprotect(m.base, m.span, PROT_READ | PROT_WRITE | PROT_EXEC);

    uint8_t *seg = NULL;
    for (int i = 0, n = 0; i < e.e_phnum; i++)
        if (m.phdrs[i].p_type == PT_LOAD && n++ == (int)(e.e_entry >> 30))
            seg = (uint8_t *)m.base + (m.phdrs[i].p_vaddr - m.native_base);
    free(m.phdrs);
    printf("[MOD] seg=%p\n", seg);
    if (!seg) return 0x80010002;
    SceModuleInfo *info = (SceModuleInfo *)(seg + (e.e_entry & 0x3FFFFFFF));

    link_exports((uint8_t *)m.base + info->export_top,
                 (uint8_t *)m.base + info->export_end);

    int first = g_resolved_count;
    int n = fresolver(info, &m, g_resolved + first, WRAPPER_COUNT - first);
    if (n < 0) return 0x80010002;
    g_resolved_count += n;
    patch_stubs(g_resolved, first, n);
    
    int (*start)(unsigned, const void *) = (void *)
        (((uintptr_t)m.base + info->module_start) | 1);
    start(args->r1, (const void *)(uintptr_t)args->r2);
    return next_uid++;                  // any positive ID
}

#ifdef VITA_APP
int run_vita(int argv, const char *filename[])
#else
int main(int argv, const char *filename[])
#endif
 {
    char *real_path = resolve_to_velf_path(filename[1]);   // new
     if (!real_path) {                                       // new
             printf("Failed to resolve input to a VELF\n");  // new
             return 1;                                        // new
     }                                                        // new

	FILE *elf = fopen(real_path, "rb");

	if(elf == NULL) {
		printf("Failed to open File\n");
		return 1;
	}
	else {
		printf("File opened\n");
	} 

	Elf32_Ehdr details;

	size_t read = fread(&details, 1, sizeof(details), elf);

    if(memcmp(details.e_ident, ELFMAG, SELFMAG) == 0) {
    	printf("Its Seems to be a Valid elf\n");
    }
    else{
    	printf("magic number mismatch invalid elf\n");
    	fclose(elf);
    	return 1;
    }
    
    printf("Magic: %02x %02x %02x %02x\n",
            details.e_ident[0],
            details.e_ident[1],
            details.e_ident[2],
            details.e_ident[3]);   


   Elf32_Phdr *phdrs = malloc(
       details.e_phnum * sizeof(Elf32_Phdr)
   );
   
   if (!phdrs) {
       printf("PHDR allocation failed\n");
       fclose(elf);
       return 1;
   }
   
   if (fseek(elf, details.e_phoff, SEEK_SET) != 0) {
       printf("Failed to locate PHDR table\n");
       free(phdrs);
       fclose(elf);
       return 1;
   }
   
   Elf32_Phdr *load_segments[4];
   int load_count = 0;
   
   for (int i = 0; i < details.e_phnum; i++) {
   
       if (fread(&phdrs[i], sizeof(Elf32_Phdr), 1, elf) != 1) {
           printf("Failed to read PHDR %d\n", i);
           free(phdrs);
           fclose(elf);
           return 1;
       }
   
       Elf32_Phdr *p = &phdrs[i];
   
       printf("\nProgram Header %d\n", i);
       printf("Type:    0x%X\n", p->p_type);
       printf("Offset:  0x%X\n", p->p_offset);
       printf("VAddr:   0x%X\n", p->p_vaddr);
       printf("File:    0x%X\n", p->p_filesz);
       printf("Memory:  0x%X\n", p->p_memsz);
   
       if (p->p_type == PT_LOAD) {
           if (load_count >= 4) {
               printf("Too many PT_LOAD segments\n");
               free(phdrs);
               fclose(elf);
               return 1;
           }
   
           load_segments[load_count++] = p;
       }
   }
   // lets locate sce_module_info 

   printf("\nsce_module_info");

   // extract upper 2 bits
   uint32_t segment = (details.e_entry >> 30) & 0x03;
   uint32_t offset  = details.e_entry & 0x3FFFFFFF;
   
   if (segment >= (uint32_t)load_count) {
       printf("Invalid module-info segment index: %u\n", segment);
       free(phdrs);
       fclose(elf);
       return 1;
   }
   
   Elf32_Phdr *selected = load_segments[segment];
   
   if (offset > selected->p_filesz ||
       sizeof(SceModuleInfo) > selected->p_filesz - offset) {
       printf("sce_module_info exceeds segment file data\n");
       free(phdrs);
       fclose(elf);
       return 1;
   }
   
   uint32_t module_info_file_offset =
       selected->p_offset + offset;
   
   printf("Selected PT_LOAD: %u\n", segment);
   printf("Segment VA:       0x%08X\n", selected->p_vaddr);
   printf("Segment offset:   0x%08X\n", selected->p_offset);
   printf("Module info file: 0x%08X\n", module_info_file_offset);
   
   if (fseek(elf, module_info_file_offset, SEEK_SET) != 0) {
       printf("Failed to locate sce_module_info\n");
       free(phdrs);
       fclose(elf);
       return 1;
   }
   
   SceModuleInfo sceinfo;
   
   if (fread(&sceinfo, sizeof(sceinfo), 1, elf) != 1) {
       printf("Failed to read sce_module_info\n");
       free(phdrs);
       fclose(elf);
       return 1;
   }
   if (sceinfo.module_nid == 0xDEE3DC20) {
           g_smb_workaround = 1;
           printf("[WORKAROUND] Super Meat Boy enabled\n");
       }
    //lets print SceModuleInfo
    
   //char buffer[92];

   //size_t readsize = fread(&sceinfo, 1, 92, elf); 

   printf("Structure size: 0x%zX\n", sizeof(SceModuleInfo));

   printf("Name: %s\n", sceinfo.name);
   
   printf("GP value:     0x%08X\n", sceinfo.gp_value);
   
   printf("Export top:   0x%08X\n", sceinfo.export_top);
   printf("Export end:   0x%08X\n", sceinfo.export_end);
   
   printf("Import top:   0x%08X\n", sceinfo.import_top);
   printf("Import end:   0x%08X\n", sceinfo.import_end);
   
   printf("Module NID:   0x%08X\n", sceinfo.module_nid);
   
   printf("Module start: 0x%08X\n", sceinfo.module_start);
   printf("Module stop:  0x%08X\n", sceinfo.module_stop);
   
   printf("EXIDX top:    0x%08X\n", sceinfo.exidx_top);
   printf("EXIDX end:    0x%08X\n", sceinfo.exidx_end);
   
   printf("EXTAB top:    0x%08X\n", sceinfo.extab_top);
   printf("EXTAB end:    0x%08X\n", sceinfo.extab_end);


   // lets locate and see import table
   
   uint8_t import_buf[0x1A0]; 
   uint32_t import_file_offset = 0x1000 + sceinfo.import_top;  // phdr[0].p_offset + import_top
   uint32_t import_size = sceinfo.import_end - sceinfo.import_top; // 0x1A0
               
   if (fseek(elf, import_file_offset, SEEK_SET) != 0) {
       printf("failed to seek to import table\n");
       fclose(elf);
       return 1;
   }
   
   uint32_t bytes_read_so_far = 0;
   int entry_index = 0; 

   printf("Import structure size: 0x%zX\n",
          sizeof(SceModuleImports_libent));
   
   while (bytes_read_so_far < import_size) {
       SceModuleImports_libent entry;
       memset(&entry, 0, sizeof(entry)); // zero first, in case struct > actual read
   
       long entry_start_pos = ftell(elf);
   
       // read just the fields you're confident about -- don't rely on
       // sizeof(entry) matching the real on-disk size
       if (fread(&entry, 1, sizeof(entry), elf) != sizeof(entry)) {
           printf("failed to read import entry %d\n", entry_index);
           break;
       } 

       if (entry.size == 0) {
           printf("[IMPORT PARSE] ERROR: zero-size entry %d at file offset 0x%lX — "
                  "stopping (corrupt data or import_size wrong)\n",
                  entry_index, entry_start_pos);
           break;
       }
       if (entry.size < 0x20 || entry.size > 0x100) {
           // sanity bound — real entries are small, fixed-ish structures;
           // anything wildly outside this range means we're reading garbage
           printf("[IMPORT PARSE] ERROR: implausible entry.size=0x%X at entry %d "
                  "(offset 0x%lX) — stopping\n", entry.size, entry_index, entry_start_pos);
           break;
       }
       

       DBG_PRINT("\nImport Entry %d\n", entry_index);
       
       DBG_PRINT("Size:             0x%X\n", entry.size);
       DBG_PRINT("Version:          0x%X\n", entry.version);
       DBG_PRINT("Flags:            0x%X\n", entry.flags);
       
       DBG_PRINT("Num Func Syms:    %u\n", entry.num_syms_funcs);
       DBG_PRINT("Num Var Syms:     %u\n", entry.num_syms_vars);
       DBG_PRINT("Num Unk Syms:     %u\n", entry.num_syms_unk);
       
       DBG_PRINT("Reserved 1:       0x%08X\n", entry.reserved1);
       DBG_PRINT("Library NID:      0x%08X\n", entry.library_nid);
       DBG_PRINT("Library Name:     0x%08X\n", entry.library_name);
       DBG_PRINT("Reserved 2:       0x%08X\n", entry.reserved2);
       
       DBG_PRINT("Func NID Table:   0x%08X\n", entry.func_nid_table);
       DBG_PRINT("Func Entry Table: 0x%08X\n", entry.func_entry_table);
       
       DBG_PRINT("Var NID Table:    0x%08X\n", entry.var_nid_table);
       DBG_PRINT("Var Entry Table:  0x%08X\n", entry.var_entry_table);
       
       DBG_PRINT("Unk NID Table:    0x%08X\n", entry.unk_nid_table);
       DBG_PRINT("Unk Entry Table:  0x%08X\n", entry.unk_entry_table);
       // CRITICAL: advance by entry.size (authoritative, from the file),
       // not by sizeof(entry) (your guessed struct, which is 0x24 vs real 0x34)
       if (fseek(elf, entry_start_pos + entry.size, SEEK_SET) != 0) {
           printf("failed to seek to next import entry\n");
           break;
       }
   
       bytes_read_so_far += entry.size;
       entry_index++;
   }

   // lets read NID for entry 1

   //uint32_t func_nid_table_vaddr = 0x81003A9C;
   
   //uint32_t func_nid_file_offset =
       //0x1000 + (func_nid_table_vaddr - 0x81000000);
   
   //uint32_t func_nids[1];
   
   //fseek(elf, func_nid_file_offset, SEEK_SET);
   
   //fread(func_nids, sizeof(uint32_t), 1, elf);
   
   //printf("Function NIDs:\n");
   
   //for (int i = 0; i < 1; i++) {
     //  printf("[%2d] 0x%08X\n", i, func_nids[i]);
//   }

   // lets read Func Table 

  // uint32_t func_entry_vaddr = 0x81003B64;
   
  // uint32_t func_entry_file_offset = 0x1000 + (func_entry_vaddr - 0x81000000);

   //uint32_t func_entries[1];

   //if(fseek(elf, func_entry_file_offset, SEEK_SET) != 0) {
   //	printf("failed to seek func table");
  // 	fclose(elf);
 //  	return 1;
//   } 

//   fread(func_entries, sizeof(uint32_t),1, elf);

//  printf("Function stub adress:\n");
   
 //  for(int i = 0; i < 1; i++) {
 //  	printf("[%2d] 0x%08X\n", i, func_entries[i]);
 //  }


   LoadedImage l = loader(details, details.e_phnum, elf, 0);
   fclose(elf);
   elf = NULL;
   free(real_path);
   real_path = NULL;
   //mprotect(l.base, l.span, PROT_READ | PROT_WRITE | PROT_EXEC);
   
   
   ResolvedStub *out = malloc(sizeof(ResolvedStub) * WRAPPER_COUNT);
   int count = fresolver(&sceinfo, &l, out, WRAPPER_COUNT); 

   printf("%d\n", count); 
   
   g_resolved = out;
   g_resolved_count = count;

   patch_stubs(out, 0, count);
   mprotect(l.base, l.span, PROT_READ | PROT_WRITE | PROT_EXEC); 

   //load module

   find_process_param((uint8_t *)l.base + sceinfo.export_top,
                      (uint8_t *)l.base + sceinfo.export_end);
   printf("[BOOT] process param = %08X\n", process_param);

   static const char *mods[] = {
       "app0:sce_module/libfios2.suprx",
       "app0:sce_module/libc.suprx",
       "app0:sce_module/libult.suprx",
   };
   for (int i = 0; i < 3; i++) {
       HleArgs a = {0};
       a.r0 = (uint32_t)(uintptr_t)mods[i];
       uint32_t r = sceKernelLoadStartModule(&a);
       printf("[MOD] %s -> %08X\n", mods[i], r);
   }
   //end
   
   void *guest_stack = malloc(GUEST_STACK_SIZE);
   uintptr_t guest_sp = ((uintptr_t)guest_stack + GUEST_STACK_SIZE) & ~0x7;
   
   uint32_t entry_vaddr = l.native_base + sceinfo.module_start;
   void *entry_ptr = guest_to_host(&l, entry_vaddr);
   
   if (!entry_ptr) {
       printf("Invalid module_start address\n");
       return 1;
   }
   
   //struct sigaction sa = {0};
  // sa.sa_sigaction = sigill_handler;
   //sa.sa_flags = SA_SIGINFO;
   //sigemptyset(&sa.sa_mask);
  // sigaction(SIGILL, &sa, NULL);

  display_start(); 
  
   TRACE("[BOOT] Jumping to confirmed entry point: 0x%08X\n", entry_vaddr);
   TRACE("[BOOT] branching to: 0x%08lX (with thumb bit)\n", (unsigned long)((uintptr_t)entry_ptr | 1));
   __asm__ volatile (
          "mov sp, %0\n\t"
          "bx  %1\n\t"
          :
          : "r" (guest_sp), "r" ((uintptr_t)entry_ptr | 1)
          : "sp"
      );
         
   TRACE("[BOOT] Returned from entry — should not print if sceKernelExitProcess ran\n");

	return 0;
}
