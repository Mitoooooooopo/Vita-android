#include "gxm.h"
#include "gxm_format.h"
#include "textures.h"
#include"../func_resolver.h"
#include "../display/gl_thread.h"

#include <GLES3/gl32.h>

static GLenum gxm_attr_format_to_gl_type(uint8_t format) {
    switch (format) {
        case SCE_GXM_ATTRIBUTE_FORMAT_U8:
        case SCE_GXM_ATTRIBUTE_FORMAT_U8N:  return GL_UNSIGNED_BYTE;
        case SCE_GXM_ATTRIBUTE_FORMAT_S8:
        case SCE_GXM_ATTRIBUTE_FORMAT_S8N:  return GL_BYTE;
        case SCE_GXM_ATTRIBUTE_FORMAT_U16:
        case SCE_GXM_ATTRIBUTE_FORMAT_U16N: return GL_UNSIGNED_SHORT;
        case SCE_GXM_ATTRIBUTE_FORMAT_S16:
        case SCE_GXM_ATTRIBUTE_FORMAT_S16N: return GL_SHORT;
        case SCE_GXM_ATTRIBUTE_FORMAT_F16:  return GL_HALF_FLOAT;
        case SCE_GXM_ATTRIBUTE_FORMAT_F32:  return GL_FLOAT;
        default: return GL_FLOAT;
    }
}

static GLboolean gxm_attr_format_is_normalized(uint8_t format) {
    switch (format) {
        case SCE_GXM_ATTRIBUTE_FORMAT_U8N:
        case SCE_GXM_ATTRIBUTE_FORMAT_S8N:
        case SCE_GXM_ATTRIBUTE_FORMAT_U16N:
        case SCE_GXM_ATTRIBUTE_FORMAT_S16N:
            return GL_TRUE;
        default:
            return GL_FALSE;
    }
}

typedef struct {
    SceGxmContext *ctx;
    SceGxmVertexProgram *vp;
    GLuint program;
    uint32_t prim, index_type, count;
    const void *indices;
} DrawJob;

static void dump_tex(const HleTexture *t) {
    char name[48];
    snprintf(name, sizeof(name), "tex_%08X.pam", t->data);
    FILE *f = fopen(name, "wb");
    if (!f) return;
    fprintf(f, "P7\nWIDTH %u\nHEIGHT %u\nDEPTH 4\nMAXVAL 255\n"
               "TUPLTYPE RGB_ALPHA\nENDHDR\n", t->width, t->height);
    const uint16_t *src = (const uint16_t *)(uintptr_t)t->data;
    uint32_t pitch = (t->width + 7) & ~7;
    for (uint32_t y = 0; y < t->height; y++)
        for (uint32_t x = 0; x < t->width; x++) {
            uint16_t p = src[y * pitch + x];
            for (int k = 0; k < 4; k++)
                fputc(((p >> (k * 4)) & 0xF) * 17, f);
        }
    fclose(f);
}

static void do_draw(void *p) {
    scene_bind();
    DrawJob *d = p;

    uint32_t verts = 0; // highest index + 1
    for (uint32_t i = 0; i < d->count; i++) {
        uint32_t v = d->index_type == 0 ? ((const uint16_t *)d->indices)[i]
                                        : ((const uint32_t *)d->indices)[i];
        if (v + 1 > verts) verts = v + 1;
    }

    GLenum mode = GL_TRIANGLES;
    if (d->prim == 0x04000000) mode = GL_LINES;
    else if (d->prim == 0x08000000) mode = GL_POINTS;
    else if (d->prim == 0x0C000000) mode = GL_TRIANGLE_STRIP;
    else if (d->prim == 0x10000000) mode = GL_TRIANGLE_FAN;

    glUseProgram(d->program);
    static GLuint ubo;
        if (!ubo) glGenBuffers(1, &ubo);
        
        float info[12] = {
            1.0f, 1.0f, 1.0f, 1.0f, // viewport_flip
            1.0f,                   // viewport_flag: position is already clip space
            960.0f, 544.0f,         // screen size
            0.0f, 1.0f,             // z_offset, z_scale
            0.0f
        };
        glBindBuffer(GL_UNIFORM_BUFFER, ubo);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(info), info, GL_STREAM_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, 2, ubo);
            
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    GLuint vbos[MAX_VERTEX_STREAMS] = {0};
    for (uint32_t i = 0; i < d->vp->attribute_count; i++) {
        SceGxmVertexAttribute *a = &d->vp->attributes[i];
        uint32_t s = a->streamIndex;
        if (s >= d->vp->stream_count || !d->ctx->vertex_stream_data[s]) continue;
        uint32_t stride = d->vp->streams[s].stride;

        if (!vbos[s]) {
            glGenBuffers(1, &vbos[s]);
            glBindBuffer(GL_ARRAY_BUFFER, vbos[s]);
            glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)stride * verts,
                         (const void *)(uintptr_t)d->ctx->vertex_stream_data[s],
                         GL_STREAM_DRAW);
        } else {
            glBindBuffer(GL_ARRAY_BUFFER, vbos[s]);
        }
        GLuint loc = a->regIndex / 4;
        glVertexAttribPointer(loc, a->componentCount,
                              gxm_attr_format_to_gl_type(a->format),
                              gxm_attr_format_is_normalized(a->format),
                              stride, (const void *)(uintptr_t)a->offset);
        glEnableVertexAttribArray(loc);        
    } 

    if (d->count == 4110) {
        const uint8_t *b = (const uint8_t *)(uintptr_t)d->ctx->vertex_stream_data[0];
        for (int i = 0; i < 6; i++) {
            uint32_t v = ((const uint16_t *)d->indices)[i];
            const float *f = (const float *)(b + v * 32);
            printf("[Q] pos=%.0f,%.0f uv=%.3f,%.3f angle=%.2f trans=%.0f,%.0f\n",
                   f[0], f[1], f[2], f[3], f[5], f[6], f[7]);
        }
    }
    
    static GLuint ssbo, frag_ubo;
    if (!ssbo) { glGenBuffers(1, &ssbo); glGenBuffers(1, &frag_ubo); }
    
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(d->ctx->fragment_uniform_buffer),
                 d->ctx->fragment_uniform_buffer, GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssbo);
    
    float frag_info[8] = { 0, 0, 0, 0, 1.0f /* res_multiplier */, 0, 0, 0 };
    glBindBuffer(GL_UNIFORM_BUFFER, frag_ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(frag_info), frag_info, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 3, frag_ubo);
    
    static GLuint vert_ssbo;
    if (!vert_ssbo) glGenBuffers(1, &vert_ssbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, vert_ssbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(d->ctx->vertex_uniform_buffer),
                 d->ctx->vertex_uniform_buffer, GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, vert_ssbo);

    static const GLenum funcs[8] = {
        GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL,
        GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS
    };
    glDepthFunc(funcs[(d->ctx->front_depth_func >> 22) & 7]);

    if (d->ctx->fragment_textures[0]) {
        const HleTexture *t =
            (const HleTexture *)(uintptr_t)d->ctx->fragment_textures[0];
         
        static GLuint tex;
        if (!tex) glGenTextures(1, &tex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
    
        uint32_t pitch = (t->width + 7) & ~7;

        if (t->format == 0x02000000) {
            glPixelStorei(GL_UNPACK_ROW_LENGTH, pitch);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA4, t->width, t->height, 0,
                         GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4,
                         (const void *)(uintptr_t)t->data);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_R, GL_ALPHA);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_BLUE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_GREEN);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, GL_RED);
        }
        else if (t->format == 0x0C000000) {
             glPixelStorei(GL_UNPACK_ROW_LENGTH, pitch);
             glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t->width, t->height, 0,
                             GL_RGBA, GL_UNSIGNED_BYTE, (const void *)(uintptr_t)t->data);
             glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        }
        else {
             printf("[HLE] unhandled texture format 0x%08X\n", t->format);
        }    
        // the default min filter needs mipmaps, so without this it samples black
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        (t->flags & 1) ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                        (t->flags & 2) ? GL_LINEAR : GL_NEAREST);
            
    }

    static const GLenum cmp[8] = { GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL,
        GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS };
    static const GLenum op[8] = { GL_KEEP, GL_ZERO, GL_REPLACE, GL_INCR,
        GL_DECR, GL_INVERT, GL_INCR_WRAP, GL_DECR_WRAP };
    SceGxmContext *c = d->ctx;
    glDepthMask(c->depth_write == 0x00100000 ? GL_FALSE : GL_TRUE);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(cmp[(c->st_func >> 25) & 7], c->st_ref, c->st_cmask);
    glStencilOp(op[c->st_fail & 7], op[c->st_zfail & 7], op[c->st_pass & 7]);
    glStencilMask(c->st_wmask);

    
    SceGxmFragmentProgram *fp =
        (SceGxmFragmentProgram *)(uintptr_t)d->ctx->fragment_program;
    uint8_t m = fp->blend_info.colorMask; // A=1, R=2, G=4, B=8
    glColorMask(!!(m & 2), !!(m & 4), !!(m & 8), !!(m & 1));
    
    //glDisable(GL_STENCIL_TEST);   // temporary
    //glDisable(GL_DEPTH_TEST);     // temporary
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uint32_t v0 = d->index_type == 0 ? ((const uint16_t *)d->indices)[0]
                                     : ((const uint32_t *)d->indices)[0];
    const uint8_t *col = (const uint8_t *)(uintptr_t)
        d->ctx->vertex_stream_data[0] + v0 * 32 + 16;
                           
    glDrawElements(mode, d->count,
                   d->index_type == 0 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT,
                   d->indices);
    
    GLenum err = glGetError();
    if (err) printf("[HLE] draw GL error 0x%X\n", err);
    
    for (uint32_t i = 0; i < d->vp->attribute_count; i++)
        glDisableVertexAttribArray(d->vp->attributes[i].regIndex / 4);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(MAX_VERTEX_STREAMS, vbos);
}

uint32_t sceGxmDraw(HleArgs *args) {
    SceGxmContext *ctx = (SceGxmContext *)(uintptr_t)args->r0;
    uint32_t prim_type = args->r1;
    uint32_t index_type = args->r2;
    uint32_t index_data_ptr = args->r3;
    uint32_t index_count = args->sp0;

    if (!ctx) {
        printf("[HLE] sceGxmDraw: null context\n");
        return 0x805B0004;
    }
    if (!ctx->vertex_program || !ctx->fragment_program) {
        printf("[HLE] sceGxmDraw: missing vertex/fragment program (v=0x%08X f=0x%08X)\n",
               ctx->vertex_program, ctx->fragment_program);
        return 0x805B0004;
    }

    SceGxmVertexProgram *vp = (SceGxmVertexProgram *)(uintptr_t)ctx->vertex_program;
    SceGxmFragmentProgram *fp = (SceGxmFragmentProgram *)(uintptr_t)ctx->fragment_program;

    printf("[HLE] sceGxmDraw: ctx=%p prim=%u idx_type=%u idx_data=0x%08X count=%u "
           "(vp=%p fp=%p gl_program=%u)\n",
           ctx, prim_type, index_type, index_data_ptr, index_count,
           (void *)vp, (void *)fp, fp->gl_program);


    // Bind each vertex attribute directly from guest memory. We don't
    // upload to a GL buffer object here — glVertexAttribPointer with
    // client-side memory still works for GLES in a desktop-GL-like way
    // via VBO binding 0, EXCEPT GLES 3.x core profile typically requires
    // a bound ARRAY_BUFFER for this to be legal. We create one ad-hoc VBO
    // per draw for now (simplest correct approach; revisit for performance).
    if (!index_data_ptr || !index_count) return 0;
    
    DrawJob job = { ctx, vp, fp->gl_program, prim_type, index_type, index_count,
                    (const void *)(uintptr_t)index_data_ptr };
    gl_call(do_draw, &job);
    return 0;
}
