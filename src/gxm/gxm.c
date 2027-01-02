#include <pthread.h>
#include "../memory/memblock.h"
#include "../display/display.h"   // wherever g_fb / FrameBufState actually live
#include "gxm.h" 
#include "../display/gl_thread.h"

struct SceGxmRenderTarget { uint16_t width, height; };
struct SceGxmSyncObject { int dummy; };
extern uint32_t frame_id;

static int g_gxm_inited = 0;

uint32_t sceGxmInitialize(HleArgs *args) {
    g_gxm_inited = 1;
    TRACE("[HLE] sceGxmInitialize: ok\n");
    return 0;
}


uint32_t sceGxmColorSurfaceInit(HleArgs *args) {
    // pure struct fill-in; the guest already wrote most fields itself via
    // its own SDK-side sceGxmColorSurfaceInit wrapper before this HLE call —
    // nothing for the host to compute, just acknowledge.
    TRACE("[HLE] sceGxmColorSurfaceInit: ok\n");
    return 0;
}


uint32_t sceGxmCreateContext(HleArgs *args) {
    const SceGxmContextParams *params =
        (const SceGxmContextParams *)(uintptr_t)args->r0;
    uint32_t out_ptr_addr = args->r1; 

    if (!params || !out_ptr_addr) {
        TRACE("[HLE] sceGxmCreateContext: bad args (params=%p out=0x%08X)\n",
               (void*)params, out_ptr_addr);
        return 0x805B0000; // placeholder error code — replace with real SCE_GXM_ERROR_INVALID_POINTER once you pull the enum
    }

    SceUID handle;
    SceGxmContext *ctx =
        (SceGxmContext *)host_alloc_tracked("gxm_context", 0, sizeof(SceGxmContext), &handle);
    if (!ctx) {
        printf("[HLE] sceGxmCreateContext: alloc failed\n");
        return 0x805B0001; // placeholder — replace with real SCE_GXM_ERROR_OUT_OF_MEMORY
    } 

    ctx->front_depth_func = 0x00C00000;  
    ctx->st_func = 0x0E000000; // always
    ctx->st_cmask = ctx->st_wmask = 0xFF;
    

    *(uint32_t *)(uintptr_t)out_ptr_addr = (uint32_t)(uintptr_t)ctx;

    TRACE("[HLE] sceGxmCreateContext: ok, handle=%u ptr=%p "
           "(vdm=%u vertex=%u frag=%u fragUsse=%u)\n",
           handle, ctx,
           params->vdmRingBufferMemSize,
           params->vertexRingBufferMemSize,
           params->fragmentRingBufferMemSize,
           params->fragmentUsseRingBufferMemSize);
    return 0;
}

uint32_t sceGxmCreateRenderTarget(HleArgs *args) {
    const SceGxmRenderTargetParams *params =
        (const SceGxmRenderTargetParams *)(uintptr_t)args->r0;

    SceUID handle;
    SceGxmRenderTarget *rt =
        (SceGxmRenderTarget *)host_alloc_tracked("gxm_render_target", 0, sizeof(SceGxmRenderTarget), &handle);
    if (!rt) {
        printf("[HLE] sceGxmCreateRenderTarget: alloc failed\n");
        return 0;
    }

    rt->width  = params->width;
    rt->height = params->height;

    uint32_t out_ptr_addr = args->r1;
    *(uint32_t *)(uintptr_t)out_ptr_addr = (uint32_t)(uintptr_t)rt;

    TRACE("[HLE] sceGxmCreateRenderTarget: %ux%u, handle=%u ptr=%p\n",
           params->width, params->height, handle, rt);
    return 0;
}

uint32_t sceGxmSyncObjectCreate(HleArgs *args) {
    SceUID handle;
    void *sync = host_alloc_tracked("gxm_sync_object", 0, sizeof(SceGxmSyncObject), &handle);
    if (!sync) {
        printf("[HLE] sceGxmSyncObjectCreate: alloc failed\n");
        return 0;
    }

    uint32_t out_ptr_addr = args->r0;
    *(uint32_t *)(uintptr_t)out_ptr_addr = (uint32_t)(uintptr_t)sync;

    TRACE("[HLE] sceGxmSyncObjectCreate: ok, handle=%u ptr=%p\n", handle, sync);
    return 0;
}

static void do_begin_scene(void *unused) {
    (void)unused;
    scene_bind();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFF); 
    glClearDepthf(1.0f);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

uint32_t sceGxmBeginScene(HleArgs *args) {
    (void)args;
    gl_call(do_begin_scene, NULL);
    return 0;
}

uint32_t sceGxmEndScene(HleArgs *args) {
    (void)args;
    gl_call(scene_present, NULL);
    return 0;
}

uint32_t sceGxmDisplayQueueAddEntry(HleArgs *args) {
    // r0 = oldBuffer sync obj, r1 = newBuffer sync obj, r2 = callbackData 
    frame_id++;      
    void *callback_data = (void *)(uintptr_t)args->r2;

    uint8_t *raw = (uint8_t *)callback_data;
    TRACE("[HLE] raw bytes at callback_data=%p: %02X %02X %02X %02X %02X %02X %02X %02X\n",
           callback_data, raw[0], raw[1], raw[2], raw[3], raw[4], raw[5], raw[6], raw[7]);

    // guest passed &fb_ptr — a pointer to the real framebuffer pointer
    uint32_t fb_addr = *(uint32_t *)callback_data;

    pthread_mutex_lock(&g_fb.lock);
    g_fb.base        = fb_addr;
    g_fb.pitch       = 960;
    g_fb.pixelformat = 0;
    g_fb.width       = 960;
    g_fb.height      = 544;
    g_fb.valid       = 1;
    pthread_mutex_unlock(&g_fb.lock);

    TRACE("[HLE] sceGxmDisplayQueueAddEntry: published frame, base=0x%08X\n", fb_addr);
    return 0;
}

uint32_t sceGxmDisplayQueueFinish(HleArgs *args) {
    TRACE("[HLE] sceGxmDisplayQueueFinish: ok\n");
    return 0;
}

uint32_t sceGxmSetVertexProgram(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    uint32_t vertex_program = args->r1;

    if (!ctx) {
        TRACE("[HLE] sceGxmSetVertexProgram: null context\n");
        return 0x805B0004; // SCE_GXM_ERROR_INVALID_POINTER
    }

    ctx->vertex_program = vertex_program;
    TRACE("[HLE] sceGxmSetVertexProgram: ctx=%p program=0x%08X\n", ctx, vertex_program);
    return 0;
}

uint32_t sceGxmSetFragmentProgram(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    uint32_t fragment_program = args->r1;

    if (!ctx) {
        TRACE("[HLE] sceGxmSetFragmentProgram: null context\n");
        return 0x805B0004;
    }

    ctx->fragment_program = fragment_program;
    TRACE("[HLE] sceGxmSetFragmentProgram: ctx=%p program=0x%08X\n", ctx, fragment_program);
    return 0;
}

uint32_t sceGxmSetVertexStream(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    uint32_t stream_index = args->r1;
    uint32_t stream_data  = args->r2;

    if (!ctx) {
        TRACE("[HLE] sceGxmSetVertexStream: null context\n");
        return 0x805B0004;
    }
    if (stream_index >= MAX_VERTEX_STREAMS) {
        printf("[HLE] sceGxmSetVertexStream: stream_index %u out of range\n", stream_index);
        return 0x805B0003;
    }

    ctx->vertex_stream_data[stream_index] = stream_data;
    TRACE("[HLE] sceGxmSetVertexStream: ctx=%p index=%u data=0x%08X\n",
           ctx, stream_index, stream_data);
    return 0;
}

uint32_t sceGxmSetFrontDepthFunc(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    if (ctx) ctx->front_depth_func = args->r1;
    return 0;
}

#define CTX SceGxmContext *c = (SceGxmContext *)(uintptr_t)args->r0; if (!c) return 0x805B0004


uint32_t sceGxmSetFrontDepthWriteEnable(HleArgs *args) { CTX; c->depth_write = args->r1; return 0; }
uint32_t sceGxmSetFrontStencilRef(HleArgs *args) { CTX; c->st_ref = args->r1; return 0; }
uint32_t sceGxmSetFrontStencilFunc(HleArgs *args) {
    CTX;
    c->st_func = args->r1;   c->st_fail = args->r2;
    c->st_zfail = args->r3;  c->st_pass = args->sp0;
    c->st_cmask = args->sp1; c->st_wmask = args->sp2;
    return 0;
}

uint32_t sceGxmMapUsseMemory(HleArgs *args) {
    *(uint32_t *)(uintptr_t)args->r2 = args->r0;
    return 0;
}

#define P8(args) ((const uint8_t *)(uintptr_t)(args)->r0)
#define PINFO(args) (*(const uint16_t *)(P8(args) + 4))

uint32_t sceGxmProgramParameterGetCategory(HleArgs *args) {
    return PINFO(args) & 0xF;
}
uint32_t sceGxmProgramParameterGetComponentCount(HleArgs *args) {
    return (PINFO(args) >> 8) & 0xF;
}
uint32_t sceGxmProgramParameterGetArraySize(HleArgs *args) {
    return *(const uint32_t *)(P8(args) + 8);
}
uint32_t sceGxmProgramParameterGetSemantic(HleArgs *args) {
    return P8(args)[6];
}
