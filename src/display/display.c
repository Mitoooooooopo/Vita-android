#include <SDL2/SDL.h>
#include <GLES3/gl32.h>
#include <stdio.h>
#include <unistd.h>
#include "display.h"
#include "gl_thread.h"

FrameBufState g_fb = { .lock = PTHREAD_MUTEX_INITIALIZER };
volatile int g_should_exit = 0;

static int g_inited = 0;
static SDL_Window   *g_window = NULL;
static SDL_GLContext g_gl_ctx = NULL;

static int display_init(int width, int height) {
    if (g_inited) return 0;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("[SDL ERROR] SDL_Init failed: %s\n", SDL_GetError());
        return -1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    g_window = SDL_CreateWindow("vita-native", SDL_WINDOWPOS_CENTERED,
                                 SDL_WINDOWPOS_CENTERED, width, height,
                                 SDL_WINDOW_SHOWN | SDL_WINDOW_OPENGL);
    if (!g_window) {
        printf("[SDL ERROR] Window creation failed: %s\n", SDL_GetError());
        return -1;
    }

    g_gl_ctx = SDL_GL_CreateContext(g_window);
    if (!g_gl_ctx) {
        printf("[SDL ERROR] GL context creation failed: %s\n", SDL_GetError());
        return -1;
    }

    SDL_GL_MakeCurrent(g_window, g_gl_ctx);
    SDL_GL_SetSwapInterval(1);

    printf("[GL] Vendor:   %s\n", glGetString(GL_VENDOR));
    printf("[GL] Renderer: %s\n", glGetString(GL_RENDERER));
    printf("[GL] Version:  %s\n", glGetString(GL_VERSION));

    g_inited = 1;
    return 0;
}

static GLuint g_fb_texture = 0;
static GLuint g_fb_program = 0;
static GLuint g_fb_vao = 0, g_fb_vbo = 0;

// Minimal fullscreen-quad shader to blit g_fb's raw pixels via GL,
// so the CPU-framebuffer path (sceDisplaySetFrameBuf) and the future
// GXM/GL draw-call path can coexist under the same GL context.
static const char *fb_vertex_shader =
    "#version 300 es\n"
    "layout(location = 0) in vec2 position;"
    "out vec2 uv;"
    "void main() {"
    "    uv = position * 0.5 + 0.5;"
    "    uv.y = 1.0 - uv.y;"
    "    gl_Position = vec4(position, 0.0, 1.0);"
    "}";

static const char *fb_fragment_shader =
    "#version 300 es\n"
    "precision mediump float;"
    "in vec2 uv;"
    "out vec4 color;"
    "uniform sampler2D tex;"
    "void main() {"
    "    color = texture(tex, uv);"
    "}";

static GLuint fb_compile_shader(GLenum type, const char *source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        printf("[GL] fb shader compile failed: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}


static void fb_blit_init(void) {
    glGenTextures(1, &g_fb_texture);
    glBindTexture(GL_TEXTURE_2D, g_fb_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLuint vs = fb_compile_shader(GL_VERTEX_SHADER, fb_vertex_shader);
    GLuint fs = fb_compile_shader(GL_FRAGMENT_SHADER, fb_fragment_shader);
    g_fb_program = glCreateProgram();
    glAttachShader(g_fb_program, vs);
    glAttachShader(g_fb_program, fs);
    glLinkProgram(g_fb_program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLfloat quad[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f,
    };
    glGenVertexArrays(1, &g_fb_vao);
    glBindVertexArray(g_fb_vao);
    glGenBuffers(1, &g_fb_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_fb_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(0);
}

static void fb_blit_draw(const void *pixels, int width, int height, int pitch_pixels) {
    glBindTexture(GL_TEXTURE_2D, g_fb_texture);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, pitch_pixels);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

    glUseProgram(g_fb_program);
    glBindVertexArray(g_fb_vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static GLuint g_fbo[2], g_tex[2]; // 0 = drawing, 1 = finished frame
static int g_have_frame;

static void scene_init(void) { // call after display_init
    glGenTextures(2, g_tex);
    glGenFramebuffers(2, g_fbo);
    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, g_tex[i]);
        glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 960, 544);
        glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, g_tex[i], 0);
    }
    GLuint depth;
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 960, 544);
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[0]);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                              GL_RENDERBUFFER, depth);
                              
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


int display_prepare(void)
{
    if (display_init(960, 544) != 0) {
        printf("[GL] display_init failed\n");
        return -1;
    }

    printf("[GL] Initializing scene\n");
    scene_init();

    SDL_GL_SetSwapInterval(0);

    printf("[GL] Initializing framebuffer blitter\n");
    fb_blit_init();

    printf("[GL] Renderer ready\n");
    return 0;
}
void scene_bind(void) {
    glBindFramebuffer(GL_FRAMEBUFFER, g_fbo[0]);
    glViewport(0, 0, 960, 544);
}

void scene_present(void *unused) {
    (void)unused;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_fbo[0]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_fbo[1]);
    glBlitFramebuffer(0, 0, 960, 544, 0, 0, 960, 544, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    g_have_frame = 1;
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
}

static void *sdl_main_loop(void *arg) {
    (void)arg;

    //if (display_init(960, 544) != 0) {
       // printf("[GL] display_init failed, aborting render loop\n");
       // exit(1);
   // } 
    
  //  scene_init();
   // SDL_GL_SetSwapInterval(0);
    
  //  fb_blit_init();

    if (!g_inited) {
        printf("[GL] Renderer was not initialized\n");
        return NULL;
    }
    
    while (!g_should_exit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) g_should_exit = 1;
        }

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        FrameBufState local;
        pthread_mutex_lock(&g_fb.lock);
        local = g_fb;
        pthread_mutex_unlock(&g_fb.lock);

        int w, h;
        SDL_GL_GetDrawableSize(g_window, &w, &h);
        glViewport(0, 0, w, h);
        if (g_have_frame) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, g_fbo[1]);
            glBlitFramebuffer(0, 0, 960, 544, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        } else if (local.valid) {
            fb_blit_draw((const void *)(uintptr_t)local.base,
                         local.width, local.height, local.pitch);
        }
        
        // TODO: GXM/GL draw-call output (sceGxmDraw) will also render into
        // this same frame once that path is wired in, likely before or
        // instead of the CPU blit above depending on what the guest used.

        SDL_GL_SwapWindow(g_window);
        gl_serve(16);
    }

    exit(0);
    return NULL;
}

int display_start(void) {
#ifdef VITA_APP
    return 0; // SDL_main owns the rendering loop
#else
    pthread_t tid;

    if (pthread_create(&tid, NULL, sdl_main_loop, NULL) != 0)
        return -1;

    pthread_detach(tid);
    return 0;
#endif

}

typedef struct {
    uint32_t size;
    uint32_t base;
    uint32_t pitch;
    uint32_t pixelformat;
    uint32_t width;
    uint32_t height;
} SceDisplayFrameBuf;

static SceDisplayFrameBuf g_pending_fb;
static int g_pending_valid = 0;
static pthread_mutex_t g_pending_lock = PTHREAD_MUTEX_INITIALIZER;

uint32_t sceDisplaySetFrameBuf(HleArgs *args) {
    const SceDisplayFrameBuf *fb = (const SceDisplayFrameBuf *)(uintptr_t)args->r0;
    uint32_t sync_mode = args->r1;

    if (!fb || fb->base == 0) {
        printf("[HLE] sceDisplaySetFrameBuf: null framebuffer, ignoring\n");
        return 0;
    }

    if (sync_mode == 0) {
        pthread_mutex_lock(&g_fb.lock);
        g_fb.base = fb->base; g_fb.pitch = fb->pitch;
        g_fb.pixelformat = fb->pixelformat;
        g_fb.width = fb->width; g_fb.height = fb->height;
        g_fb.valid = 1;
        pthread_mutex_unlock(&g_fb.lock);
    } else {
        pthread_mutex_lock(&g_pending_lock);
        g_pending_fb = *fb;
        g_pending_valid = 1;
        pthread_mutex_unlock(&g_pending_lock);
    }
    return 0;
}

uint32_t sceDisplayWaitVblankStart(HleArgs *args) {
    (void)args;
    pthread_mutex_lock(&g_pending_lock);
    if (g_pending_valid) {
        pthread_mutex_lock(&g_fb.lock);
        g_fb.base        = g_pending_fb.base;
        g_fb.pitch       = g_pending_fb.pitch;
        g_fb.pixelformat = g_pending_fb.pixelformat;
        g_fb.width       = g_pending_fb.width;
        g_fb.height      = g_pending_fb.height;
        g_fb.valid       = 1;
        pthread_mutex_unlock(&g_fb.lock);
        g_pending_valid = 0;
    }
    pthread_mutex_unlock(&g_pending_lock);
    usleep(16666);
    return 0;
}

#ifdef VITA_APP
void display_run_loop(void)
{
    sdl_main_loop(NULL);
}
#endif
