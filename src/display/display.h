#ifndef DISPLAY_H
#define DISPLAY_H
#include <stdint.h>
#include <pthread.h>
#include <unistd.h>
#include "../func_resolver.h"

//void display_present(const void *pixels, int width, int height, int pitch_pixels, uint32_t pixelformat);
//void display_shutdown(void);


typedef struct {
    pthread_mutex_t lock;
    uint32_t base;
    uint32_t pitch;
    uint32_t pixelformat;
    uint32_t width;
    uint32_t height;
    int valid;
} FrameBufState;

extern FrameBufState g_fb;
extern volatile int g_should_exit;

int display_start(void); // spawns the SDL-owning thread, call once at kernel init

#endif
