#include "gxm_format.h"
#include "gxm.h"
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL_video.h>
#include <GLES3/gl32.h>

#include "../memory/memblock.h"
#include "../display/gl_thread.h"

#include "../shader_iface/vita3k_shader_recompiler_iface_c.h"

// Simple fixed-size shader cache: program_ptr -> compiled GLSL source.
// TODO: replace with a real hash map once more than a handful of shaders exist.
#define MAX_CACHED_SHADERS 64
typedef struct {
    uint32_t program_ptr;
    char *glsl_source;
} CachedShader;
static CachedShader g_shader_cache[MAX_CACHED_SHADERS];
static int g_shader_cache_count = 0;
static uint8_t fake_patcher[64];

static const char *compile_and_cache_shader(uint32_t program_ptr, const SceGxmProgram *prog) {
    for (int i = 0; i < g_shader_cache_count; i++) {
        if (g_shader_cache[i].program_ptr == program_ptr) {
            return g_shader_cache[i].glsl_source;
        }
    }

    if (g_shader_cache_count >= MAX_CACHED_SHADERS) {
        TRACE("[HLE]   shader cache full, not compiling program=0x%08X\n", program_ptr);
        return NULL;
    }

    char shader_name[32];
    snprintf(shader_name, sizeof(shader_name), "shader_%08X", program_ptr);

    char *glsl = NULL;
    bool ok = convert_gxp_to_glsl_c(
        &glsl,
        (const void *)prog,
        shader_name,
        false,  // support_shader_interlock
        false,  // support_texture_barrier
        false,  // direct_fragcolor
        false,  // spirv_shader (false since we want GLSL path)
        NULL,   // hint_attributes - not known yet at registration time
        0,      // num_hint_attributes
        false,  // maskupdate
        false,  // force_shader_debug
        NULL    // dumper
    );

    if (!ok || !glsl) {
        printf("[HLE]   shader compile FAILED for program=0x%08X\n", program_ptr);
        return NULL;
    }

    g_shader_cache[g_shader_cache_count].program_ptr = program_ptr;
    g_shader_cache[g_shader_cache_count].glsl_source = glsl;
    g_shader_cache_count++;

    TRACE("[HLE]   compiled program=0x%08X -> %zu bytes GLSL\n", program_ptr, strlen(glsl));
    TRACE("[HLE]   --- GLSL start ---\n%s\n[HLE]   --- GLSL end ---\n", glsl);

    return glsl;
}

static const char *get_cached_shader_glsl(uint32_t program_ptr) {
    for (int i = 0; i < g_shader_cache_count; i++) {
        if (g_shader_cache[i].program_ptr == program_ptr) {
            return g_shader_cache[i].glsl_source;
        }
    }
    return NULL;
}

uint32_t sceGxmShaderPatcherCreate(HleArgs *args) {
    uint32_t *out = (uint32_t *)(uintptr_t)args->r1;
    if (!out) return 0x805B0004;
    *out = (uint32_t)(uintptr_t)fake_patcher;
    TRACE("[HLE] sceGxmShaderPatcherCreate: patcher=%p\n", (void *)fake_patcher);
    return 0;
}

uint32_t sceGxmShaderPatcherRegisterProgram(HleArgs *args) {
    uint32_t patcher_ptr = args->r0;
    uint32_t program_ptr = args->r1;
    uint32_t out_id_ptr  = args->r2;

    const SceGxmProgram *prog = (const SceGxmProgram *)(uintptr_t)program_ptr;

    TRACE("[HLE] sceGxmShaderPatcherRegisterProgram: patcher=0x%08X program=0x%08X out_id=0x%08X\n",
           patcher_ptr, program_ptr, out_id_ptr);
    TRACE("[HLE]   magic=0x%08X size=0x%X parameter_count=%u\n",
           prog->magic, prog->size, prog->parameter_count);

    if (prog->magic == GXP_MAGIC && prog->size > 0 && prog->size < 1024 * 1024) {
        compile_and_cache_shader(program_ptr, prog);
    } else {
        printf("[HLE]   WARNING: magic mismatch or implausible size, not compiling "
               "(magic=0x%08X size=0x%X) — struct layout may be wrong\n", prog->magic, prog->size);
    }

    if (out_id_ptr) {
        *(uint32_t *)(uintptr_t)out_id_ptr = program_ptr;
    }

    return 0;
}

uint32_t sceGxmProgramCheck(HleArgs *args) {
    TRACE("[HLE] sceGxmProgramCheck: program=0x%08X\n", args->r0);
    return 0;
}

uint32_t sceGxmShaderPatcherGetProgramFromId(HleArgs *args) {
    uint32_t program_id = args->r0;

    TRACE("[HLE] sceGxmShaderPatcherGetProgramFromId: id=0x%08X\n", program_id);

    // Our fake programId IS the program's address (set in
    // sceGxmShaderPatcherRegisterProgram), so resolving it back
    // to a SceGxmProgram* is just the identity function.
    TRACE("[HLE]   resolved id=0x%08X -> program=0x%08X\n", program_id, program_id);

    return program_id;  // returned in r0, which the guest reads as const SceGxmProgram*
}

static SceGxmProgramParameter *gxp_get_parameters(
    const SceGxmProgram *program)
{
    if (!program)
        return NULL;

    const uint32_t *offset_field =
        (const uint32_t *)((uintptr_t)program +
        offsetof(SceGxmProgram, parameters_offset));

    if (*offset_field == 0)
        return NULL;

    return (SceGxmProgramParameter *)
        ((uintptr_t)offset_field + *offset_field);
}

uint32_t sceGxmProgramParameterGetName(HleArgs *args) {
    const SceGxmProgramParameter *p =
        (const SceGxmProgramParameter *)(uintptr_t)args->r0;
    if (!p) return 0;
    return (uint32_t)((uintptr_t)p + p->name_offset);
}

uint32_t sceGxmProgramGetParameter(HleArgs *a)
{
    const SceGxmProgram *program =
        (const SceGxmProgram *)(uintptr_t)a->r0;

    uint32_t index = a->r1;

    if (!program)
        return 0;

    if (index >= program->parameter_count)
        return 0;

    SceGxmProgramParameter *params =
        gxp_get_parameters(program);

    if (!params)
        return 0;

    return (uint32_t)(uintptr_t)&params[index];
}



uint32_t sceGxmProgramFindParameterByName(HleArgs *args) {
    uint32_t program_ptr = args->r0;
    uint32_t name_ptr = args->r1;

    const SceGxmProgram *prog = (const SceGxmProgram *)(uintptr_t)program_ptr;
    const char *name = (const char *)(uintptr_t)name_ptr;

    TRACE("[HLE] sceGxmProgramFindParameterByName: program=0x%08X name=\"%s\"\n",
           program_ptr, name);

    if (!prog || !name) {
        TRACE("[HLE]   null program or name\n");
        return 0;
    }

    // parameters_offset is relative to the field itself (per GXP format),
    // so the base address is &prog->parameters_offset, not prog itself.
    const uint8_t *params_base = (const uint8_t *)&prog->parameters_offset + prog->parameters_offset;

    for (uint32_t i = 0; i < prog->parameter_count; i++) {
        const SceGxmProgramParameter *param =
            (const SceGxmProgramParameter *)(params_base + i * sizeof(SceGxmProgramParameter));

        // name_offset is relative to the parameter's own name_offset field.
        const char *param_name = (const char *)((const uint8_t *)&param->name_offset + param->name_offset);

        if (strcmp(param_name, name) == 0) {
            TRACE("[HLE]   found parameter \"%s\" at index %u -> 0x%08X\n",
                   name, i, (uint32_t)(uintptr_t)param);
            return (uint32_t)(uintptr_t)param;
        }
    }

    TRACE("[HLE]   parameter \"%s\" NOT FOUND\n", name);
    return 0;
}

uint32_t sceGxmProgramParameterGetResourceIndex(HleArgs *args) {
    uint32_t param_ptr = args->r0;
    const SceGxmProgramParameter *param = (const SceGxmProgramParameter *)(uintptr_t)param_ptr;

    TRACE("[HLE] sceGxmProgramParameterGetResourceIndex: param=0x%08X\n", param_ptr);

    if (!param) return 0;

    TRACE("[HLE]   resource_index=%u\n", param->resource_index);
    return param->resource_index;
}

uint32_t sceGxmMapMemory(HleArgs *args) {
    uint32_t base = args->r0;
    uint32_t size = args->r1;
    uint32_t attr = args->r2;

    TRACE("[HLE] sceGxmMapMemory: base=0x%08X size=0x%08X attr=0x%08X (no-op, unified address space)\n",
           base, size, attr);

    return 0;
}


uint32_t sceGxmShaderPatcherCreateVertexProgram(HleArgs *args) {
    uint32_t shader_patcher = args->r0;
    uint32_t program_id = args->r1;
    uint32_t attributes_ptr = args->r2;
    uint32_t attribute_count = args->r3;
    uint32_t streams_ptr = args->sp0;
    uint32_t stream_count = args->sp1;
    uint32_t out_vertex_program_ptr = args->sp2;

    TRACE("[HLE] sceGxmShaderPatcherCreateVertexProgram: patcher=0x%08X id=0x%08X "
           "attrs=0x%08X count=%u streams=0x%08X count=%u out=0x%08X\n",
           shader_patcher, program_id, attributes_ptr, attribute_count,
           streams_ptr, stream_count, out_vertex_program_ptr);

    if (attribute_count > MAX_VERTEX_ATTRIBUTES || stream_count > MAX_VERTEX_STREAMS) {
        TRACE("[HLE]   attribute/stream count exceeds fixed limit (%u/%u)\n",
               attribute_count, stream_count);
        return 0x805B0003; // SCE_GXM_ERROR_INVALID_VALUE
    }

    SceUID handle;
    SceGxmVertexProgram *vp = (SceGxmVertexProgram *)host_alloc_tracked(
        "gxm_vertex_program", 0, sizeof(SceGxmVertexProgram), &handle);
    if (!vp) {
        printf("[HLE]   alloc failed\n");
        return 0x805B0002; // SCE_GXM_ERROR_OUT_OF_MEMORY
    }

    // Our fake programId IS the SceGxmProgram*, per the existing scheme.
    vp->program = (const SceGxmProgram *)(uintptr_t)program_id;

    const SceGxmVertexAttribute *src_attrs =
        (const SceGxmVertexAttribute *)(uintptr_t)attributes_ptr;
    memcpy(vp->attributes, src_attrs, attribute_count * sizeof(SceGxmVertexAttribute));
    vp->attribute_count = attribute_count;

    const SceGxmVertexStream *src_streams =
        (const SceGxmVertexStream *)(uintptr_t)streams_ptr;
    memcpy(vp->streams, src_streams, stream_count * sizeof(SceGxmVertexStream));
    vp->stream_count = stream_count;

    if (out_vertex_program_ptr) {
        *(uint32_t *)(uintptr_t)out_vertex_program_ptr = (uint32_t)(uintptr_t)vp;
    }

    TRACE("[HLE]   created vertex program at 0x%08X (handle=%d)\n",
           (uint32_t)(uintptr_t)vp, handle);

    return 0;
}


static GLuint compile_gl_shader(GLenum type, const char *source) {
    GLuint shader = glCreateShader(type);
    if (!shader) {
        TRACE("[HLE]   glCreateShader=0, err=0x%X, ctx=%p\n",
               glGetError(), (void *)SDL_GL_GetCurrentContext());
        return 0;
    }
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[4096] = {0};
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        printf("[HLE]   %s shader FAILED, err=0x%X\nLOG: %s\nSOURCE:\n%s\n",
               type == GL_VERTEX_SHADER ? "vertex" : "fragment",
               glGetError(), log, source);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}


typedef struct {
    const char *vs_src, *fs_src;
    GLuint program; // 0 on failure
} LinkJob;

static void do_link(void *p) {
    LinkJob *j = p;
    GLuint vs = compile_gl_shader(GL_VERTEX_SHADER, j->vs_src);    
    GLuint fs = compile_gl_shader(GL_FRAGMENT_SHADER, j->fs_src);
    
    if (vs && fs) {
        GLuint prog = glCreateProgram();
        glAttachShader(prog, vs);
        glAttachShader(prog, fs);
        glLinkProgram(prog);

        GLint ok = 0;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (ok) {
            j->program = prog;
        } else {
            char log[2048] = {0};
            glGetProgramInfoLog(prog, sizeof(log), NULL, log);
            printf("[HLE]   GL program link FAILED:\n%s\n", log);
            glDeleteProgram(prog);
        }
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
}

static void do_delete_program(void *p) {
    glDeleteProgram(*(GLuint *)p);
}

uint32_t sceGxmShaderPatcherCreateFragmentProgram(HleArgs *args) {
    uint32_t shader_patcher = args->r0;
    uint32_t program_id = args->r1;
    uint32_t output_format = args->r2;
    uint32_t multisample_mode = args->r3;
    uint32_t blend_info_ptr = args->sp0;
    uint32_t vertex_program_id = args->sp1;
    uint32_t out_fragment_program_ptr = args->sp2;

    TRACE("[HLE] sceGxmShaderPatcherCreateFragmentProgram: patcher=0x%08X id=0x%08X "
           "fmt=%u msaa=%u blend=0x%08X vertex=0x%08X out=0x%08X\n",
           shader_patcher, program_id, output_format, multisample_mode,
           blend_info_ptr, vertex_program_id, out_fragment_program_ptr);

    const SceGxmProgram *frag_prog = (const SceGxmProgram *)(uintptr_t)program_id;
    const SceGxmProgram *vert_prog = (const SceGxmProgram *)(uintptr_t)vertex_program_id;

    const char *vert_glsl = get_cached_shader_glsl((uint32_t)(uintptr_t)vert_prog);
    const char *frag_glsl = get_cached_shader_glsl((uint32_t)(uintptr_t)frag_prog);

    if (!vert_glsl || !frag_glsl) {
        TRACE("[HLE]   missing cached GLSL (vert=%p frag=%p) — was RegisterProgram called for both?\n",
               (void *)vert_glsl, (void *)frag_glsl);
        return 0x805B0003;
    }

    LinkJob job = { vert_glsl, frag_glsl, 0 };
    gl_call(do_link, &job);
    if (!job.program) return 0x805B0003;
    GLuint gl_program = job.program;
    
    SceUID handle;
    SceGxmFragmentProgram *fp = (SceGxmFragmentProgram *)host_alloc_tracked(
        "gxm_fragment_program", 0, sizeof(SceGxmFragmentProgram), &handle);
        
    if (!fp) {
        gl_call(do_delete_program, &gl_program);
        return 0x805B0002;
    }

    fp->program = frag_prog;
    fp->gl_program = gl_program;
    if (blend_info_ptr) {
        fp->blend_info = *(const SceGxmBlendInfo *)(uintptr_t)blend_info_ptr;
    } else {
        memset(&fp->blend_info, 0, sizeof(fp->blend_info));
        fp->blend_info.colorMask = 0xF;
    }

    if (out_fragment_program_ptr) {
        *(uint32_t *)(uintptr_t)out_fragment_program_ptr = (uint32_t)(uintptr_t)fp;
    }

    TRACE("[HLE]   linked GL program %u (handle=%d)\n", gl_program, handle);

    return 0;
}

uint32_t sceGxmReserveFragmentDefaultUniformBuffer(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    void **out = (void **)(uintptr_t)args->r1;
    if (!ctx || !out) return 0x805B0004;
    *out = ctx->fragment_uniform_buffer;
    return 0;
}

uint32_t sceGxmSetUniformDataF(HleArgs *args) {
    uint8_t *buf = (uint8_t *)(uintptr_t)args->r0;
    const uint8_t *param = (const uint8_t *)(uintptr_t)args->r1;
    uint32_t comp_offset = args->r2, count = args->r3;
    const float *src = (const float *)(uintptr_t)args->sp0;
    if (!buf || !param || !src) return 0x805B0004;

    int32_t index; // resource_index, at byte 12 of the parameter
    memcpy(&index, param + 12, sizeof(index));

    //memcpy(buf + (index + comp_offset) * 4, src, count * 4);

    int32_t name_off; uint16_t bits;
    memcpy(&name_off, param, 4);
    memcpy(&bits, param + 4, 2);
    uint32_t type = (bits >> 4) & 0xF;   // 0 = float, 1 = half
    uint32_t comps = (bits >> 8) & 0xF;
    if (!comps) comps = 4;
    uint32_t stride = comps == 3 ? 4 : comps;
    
    for (uint32_t i = 0; i < count; i++) {
        uint32_t c = comp_offset + i;
        uint32_t slot = index + (c / comps) * stride + c % comps;
        memcpy(buf + slot * 4, src + i, 4);
    }
    
    TRACE("[UNI] %s type=%u comps=%u idx=%d n=%u v=%f\n",
           (const char *)param + name_off, type, comps, index, count, src[0]);
    return 0;
}

uint32_t sceGxmReserveVertexDefaultUniformBuffer(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    void **out = (void **)(uintptr_t)args->r1;
    if (!ctx || !out) return 0x805B0004;
    *out = ctx->vertex_uniform_buffer;
    return 0;
}


