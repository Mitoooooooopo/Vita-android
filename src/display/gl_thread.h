#pragma once

void gl_call(void (*fn)(void *), void *arg); // from any non-GL thread
void gl_serve(long ms);                      // GL thread only
void scene_present(void *unused);
void scene_bind(void);
