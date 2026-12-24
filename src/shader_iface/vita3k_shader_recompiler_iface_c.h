#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*Vita3KShaderDumpCallback)(
    const char *ext,
    const char *dump
);

/*
 * program_data must point to a raw SceGxmProgram header + payload, exactly
 * as it appears in guest memory (same layout the real Vita hardware uses).
 * This file never defines SceGxmProgram itself — iface.cpp casts the raw
 * bytes to Vita3K's own (C++) SceGxmProgram internally. Do not share a
 * duplicate struct definition across this boundary.
 */

bool convert_gxp_to_spirv_c(
    uint32_t **spirv,
    uint32_t *num_instr,
    const void *program_data,
    const char *shader_name,
    bool support_shader_interlock,
    bool support_texture_barrier,
    bool direct_fragcolor,
    bool spirv_shader,
    const void *hint_attributes,   /* array of SceGxmVertexAttribute, or NULL */
    uint32_t num_hint_attributes,
    bool maskupdate,
    bool force_shader_debug,
    Vita3KShaderDumpCallback dumper
);

bool convert_gxp_to_glsl_c(
    char **glsl,
    const void *program_data,
    const char *shader_name,
    bool support_shader_interlock,
    bool support_texture_barrier,
    bool direct_fragcolor,
    bool spirv_shader,
    const void *hint_attributes,   /* array of SceGxmVertexAttribute, or NULL */
    uint32_t num_hint_attributes,
    bool maskupdate,
    bool force_shader_debug,
    Vita3KShaderDumpCallback dumper
);

void free_glsl_c(char *glsl);
void free_spirv_c(uint32_t *spirv);

#ifdef __cplusplus
}
#endif
