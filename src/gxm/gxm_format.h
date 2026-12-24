// Credit: Vita3K project (GPLv2) — https://github.com/Vita3K/Vita3K
#ifndef GXP_FORMAT_H
#define GXP_FORMAT_H

#include <stdint.h>
#include "../func_resolver.h"

#define GXP_MAGIC 0x00505847 // "GXP\0" little-endian

// program_flags bit meanings (from Vita3K's gxm/include/gxm/types.h / consts)
#define SCE_GXM_PROGRAM_FLAG_FRAGMENT          0x01
#define SCE_GXM_PROGRAM_FLAG_DISCARD_USED      0x02
#define SCE_GXM_PROGRAM_FLAG_DEPTH_USED        0x04
#define SCE_GXM_PROGRAM_FLAG_SPRITECOORD_USED  0x08
#define SCE_GXM_PROGRAM_FLAG_NATIVECOLOR_USED  0x10
#define SCE_GXM_PROGRAM_FLAG_FRAGCOLOR_USED    0x20
#define SCE_GXM_PROGRAM_FLAG_OUTPUT_UNDEFINED  0x40
// NOTE: exact bit values for these flags were not in the pasted source —
// verify against Vita3K's gxm/include/gxm/types.h consts section before relying on them.

typedef enum GxmParameterCategory {
    GXP_PARAM_CATEGORY_ATTRIBUTE = 0,
    GXP_PARAM_CATEGORY_UNIFORM = 1,
    GXP_PARAM_CATEGORY_SAMPLER = 2,
    GXP_PARAM_CATEGORY_AUXILIARY_SURFACE = 3,
    GXP_PARAM_CATEGORY_UNIFORM_BUFFER = 4
} GxmParameterCategory;

typedef enum GxmParameterType {
    GXP_PARAM_TYPE_F32 = 0,
    GXP_PARAM_TYPE_F16 = 1,
    GXP_PARAM_TYPE_C10 = 2,
    GXP_PARAM_TYPE_U32 = 3,
    GXP_PARAM_TYPE_S32 = 4,
    GXP_PARAM_TYPE_U16 = 5,
    GXP_PARAM_TYPE_S16 = 6,
    GXP_PARAM_TYPE_U8  = 7,
    GXP_PARAM_TYPE_S8  = 8,
    GXP_PARAM_TYPE_AGGREGATE = 9
} GxmParameterType;

typedef enum GxmParameterSemantic {
    GXP_SEMANTIC_NONE = 0,
    GXP_SEMANTIC_ATTR,
    GXP_SEMANTIC_BCOL,
    GXP_SEMANTIC_BINORMAL,
    GXP_SEMANTIC_BLENDINDICES,
    GXP_SEMANTIC_BLENDWEIGHT,
    GXP_SEMANTIC_COLOR,
    GXP_SEMANTIC_DIFFUSE,
    GXP_SEMANTIC_FOGCOORD,
    GXP_SEMANTIC_NORMAL,
    GXP_SEMANTIC_POINTSIZE,
    GXP_SEMANTIC_POSITION,
    GXP_SEMANTIC_SPECULAR,
    GXP_SEMANTIC_TANGENT,
    GXP_SEMANTIC_TEXCOORD,
    GXP_SEMANTIC_INDEX,
    GXP_SEMANTIC_INSTANCE
} GxmParameterSemantic;

// --- SceGxmProgram: main GXP header ---
// Field order/sizes preserved exactly from Vita3K source.
typedef struct SceGxmProgram {
    uint32_t magic; // should be "GXP\0"

    uint8_t  major_version;
    uint8_t  minor_version;
    uint16_t sdk_version;

    uint32_t size;

    uint32_t binary_guid;
    uint32_t source_guid;

    uint32_t program_flags;
    uint32_t buffer_flags;
    uint32_t texunit_flags[2];

    uint32_t parameter_count;
    uint32_t parameters_offset; // relative to this field
    uint32_t varyings_offset;   // relative to this field

    uint16_t primary_reg_count;
    uint16_t secondary_reg_count;
    uint32_t temp_reg_count1;
    uint16_t temp_reg_count2;

    uint16_t primary_program_phase_count;
    uint32_t primary_program_instr_count;
    uint32_t primary_program_offset;

    uint32_t secondary_program_instr_count;
    uint32_t secondary_program_offset;
    uint32_t secondary_program_offset_end;

    uint32_t scratch_buffer_count;
    uint32_t thread_buffer_count;
    uint32_t literal_buffer_count;

    uint32_t data_buffer_count;
    uint32_t texture_buffer_count;
    uint32_t default_uniform_buffer_count;

    uint32_t literal_buffer_data_offset;

    uint32_t compiler_version;

    uint32_t literals_count;
    uint32_t literals_offset;
    uint32_t uniform_buffer_count;
    uint32_t uniform_buffer_offset;

    uint32_t dependent_sampler_count;
    uint32_t dependent_sampler_offset;
    uint32_t texture_buffer_dependent_sampler_count;
    uint32_t texture_buffer_dependent_sampler_offset;
    uint32_t container_count;
    uint32_t container_offset;
    uint32_t sampler_query_info_offset;
} SceGxmProgram;

typedef struct SceGxmProgramParameter {
    int32_t  name_offset;
    uint8_t  packed_byte1; // category (low nibble) | type (high nibble)
    uint8_t  packed_byte2; // component_count (low nibble) | container_index (high nibble)
    uint8_t  semantic;
    uint8_t  semantic_index;
    uint32_t array_size;
    uint32_t resource_index;
} SceGxmProgramParameter;


_Static_assert(sizeof(SceGxmProgramParameter) == 16, "SceGxmProgramParameter must be 16 bytes — fix bitfield packing for your compiler");

static inline uint8_t gxp_param_category(const SceGxmProgramParameter *p) { return p->packed_byte1 & 0xF; }
static inline uint8_t gxp_param_type(const SceGxmProgramParameter *p)     { return (p->packed_byte1 >> 4) & 0xF; }
static inline uint8_t gxp_param_component_count(const SceGxmProgramParameter *p) { return p->packed_byte2 & 0xF; }
static inline uint8_t gxp_param_container_index(const SceGxmProgramParameter *p) { return (p->packed_byte2 >> 4) & 0xF; }

typedef struct SceGxmProgramLiteral {
    uint32_t offset;
    float data;
} SceGxmProgramLiteral;


typedef enum SceGxmAttributeFormat {
    SCE_GXM_ATTRIBUTE_FORMAT_U8 = 0,
    SCE_GXM_ATTRIBUTE_FORMAT_S8,
    SCE_GXM_ATTRIBUTE_FORMAT_U16,
    SCE_GXM_ATTRIBUTE_FORMAT_S16,
    SCE_GXM_ATTRIBUTE_FORMAT_U8N,
    SCE_GXM_ATTRIBUTE_FORMAT_S8N,
    SCE_GXM_ATTRIBUTE_FORMAT_U16N,
    SCE_GXM_ATTRIBUTE_FORMAT_S16N,
    SCE_GXM_ATTRIBUTE_FORMAT_F16,
    SCE_GXM_ATTRIBUTE_FORMAT_F32,
    SCE_GXM_ATTRIBUTE_FORMAT_UNTYPED
} SceGxmAttributeFormat;

#pragma pack(push, 1)
typedef struct SceGxmVertexAttribute {
    uint16_t streamIndex;
    uint16_t offset;
    uint8_t  format;        // SceGxmAttributeFormat — stored as uint8_t to match real 1-byte enum width
    uint8_t  componentCount;
    uint16_t regIndex;      // from sceGxmProgramParameterGetResourceIndex()
} SceGxmVertexAttribute;
#pragma pack(pop)
_Static_assert(sizeof(SceGxmVertexAttribute) == 8, "SceGxmVertexAttribute must be 8 bytes");

typedef struct SceGxmVertexStream {
    uint16_t stride;
    uint16_t indexSource;
} SceGxmVertexStream;
_Static_assert(sizeof(SceGxmVertexStream) == 4, "SceGxmVertexStream must be 4 bytes");

// Real Vita3K enum values, replacing earlier placeholder guesses
typedef enum SceGxmErrorCode {
    SCE_GXM_ERROR_UNINITIALIZED       = 0x805B0000,
    SCE_GXM_ERROR_ALREADY_INITIALIZED = 0x805B0001,
    SCE_GXM_ERROR_OUT_OF_MEMORY       = 0x805B0002,
    SCE_GXM_ERROR_INVALID_VALUE       = 0x805B0003,
    SCE_GXM_ERROR_INVALID_POINTER     = 0x805B0004,
    SCE_GXM_ERROR_INVALID_ALIGNMENT   = 0x805B0005
} SceGxmErrorCode;

// Bitfield order here follows the real struct's declaration order exactly;
// C bitfield packing order is implementation-defined but GCC/clang on
// ARM agree with this layout in practice (matches the 4-byte static_assert).
typedef struct SceGxmBlendInfo {
    uint32_t colorMask : 8;
    uint32_t colorFunc : 4;
    uint32_t alphaFunc : 4;
    uint32_t colorSrc  : 4;
    uint32_t colorDst  : 4;
    uint32_t alphaSrc  : 4;
    uint32_t alphaDst  : 4;
} SceGxmBlendInfo;
_Static_assert(sizeof(SceGxmBlendInfo) == 4, "SceGxmBlendInfo must be 4 bytes");
#endif // GXP_FORMAT_H
