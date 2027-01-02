#ifndef GXM_H
#define GXM_H

#include <stdlib.h>
#include <stdint.h>
#include "gxm_format.h"
#include <GLES3/gl32.h>
#include "../func_resolver.h"
#define MAX_VERTEX_STREAMS 16

typedef struct SceGxmInitializeParams {
    uint32_t flags;
    uint32_t displayQueueMaxPendingCount;
    void    *displayQueueCallback;
    uint32_t displayQueueCallbackDataSize;
    uint32_t parameterBufferSize;
} SceGxmInitializeParams;

typedef struct SceGxmRenderTargetParams {
    uint32_t flags;
    uint16_t width;
    uint16_t height;
    uint16_t scenesPerFrame;
    uint8_t  multisampleMode;
    uint8_t  multisampleLocations;
    int      driverMemBlock; // -1 if unused
} SceGxmRenderTargetParams;

// Opaque to the guest; your HLE owns the real contents
typedef struct SceGxmContext SceGxmContext;
typedef struct SceGxmRenderTarget SceGxmRenderTarget;
typedef struct SceGxmSyncObject SceGxmSyncObject;

typedef struct SceGxmColorSurface {
    uint32_t format;
    uint32_t surfaceType;
    uint32_t outputRegisterSize;
    uint32_t width, height, strideInPixels;
    void    *data;
    // real struct has more (gamma, downscale, etc.) — pad/ignore for now
} SceGxmColorSurface;

typedef struct SceGxmContextParams {
    void    *hostMem;
    uint32_t hostMemSize;
    void    *vdmRingBufferMem;
    uint32_t vdmRingBufferMemSize;
    void    *vertexRingBufferMem;
    uint32_t vertexRingBufferMemSize;
    void    *fragmentRingBufferMem;
    uint32_t fragmentRingBufferMemSize;
    void    *fragmentUsseRingBufferMem;
    uint32_t fragmentUsseRingBufferMemSize;
} SceGxmContextParams;


typedef struct SceGxmContext {
    uint32_t vertex_program;     // guest pointer to active SceGxmVertexProgram
    uint32_t fragment_program;   // guest pointer to active SceGxmFragmentProgram
    uint32_t vertex_stream_data[MAX_VERTEX_STREAMS]; // guest pointer per stream index
    uint8_t fragment_uniform_buffer[4096]; // flat scratch buffer for SetUniformDataF
    uint8_t vertex_uniform_buffer[4096];
    uint32_t front_depth_func;
    uint32_t fragment_textures[16];
    uint32_t depth_write, st_ref, st_func, st_fail, st_zfail, st_pass, st_cmask, st_wmask;
    float vp_x, vp_y, vp_w, vp_h;
} SceGxmContext;

#define MAX_VERTEX_ATTRIBUTES 16

typedef struct SceGxmVertexProgram {
    const SceGxmProgram *program;
    SceGxmVertexAttribute attributes[MAX_VERTEX_ATTRIBUTES];
    uint32_t attribute_count;
    SceGxmVertexStream streams[MAX_VERTEX_STREAMS];
    uint32_t stream_count;
} SceGxmVertexProgram;

typedef struct SceGxmFragmentProgram {
    const SceGxmProgram *program;
    GLuint gl_program;
    SceGxmBlendInfo blend_info;
} SceGxmFragmentProgram;

#endif
