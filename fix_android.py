#!/usr/bin/env python3
"""Run from the repo root: python fix_android.py"""
import re, sys

D = "src/display/display.c"
M = "android/app/src/main/cpp/android_main.c"
s = open(D).read().replace("\r\n", "\n")

# 1. remove the wrongly placed snippet inside display_init
s, n = re.subn(r"#ifdef __ANDROID__[^\n]*\n[^\n]*pthread_create\(guest.*?\n"
               r"[^\n]*sdl_main_loop\(NULL\);[^\n]*\n#else[^\n]*\n", "", s, flags=re.S)
if n:
    s, k = re.subn(r"(g_inited = 1;[^\n]*\n)[ \t]*#endif[^\n]*\n", r"\1", s)
    if k != 1:
        sys.exit("could not find the matching #endif, nothing changed")
# drop leftovers from the earlier attempt
s = re.sub(r"^static void \*sdl_main_loop\(void \*arg\);[^\n]*\n", "", s, flags=re.M)

# 2. on Android, do not start a display thread
if "Android: SDL_main runs the loop" not in s:
    s, k = re.subn(r"^([ \t]*if \(pthread_create\(&tid, NULL, sdl_main_loop.*)$",
                   "#ifdef __ANDROID__\n"
                   "    return 0; // Android: SDL_main runs the loop\n"
                   "#endif\n\\1", s, flags=re.M)
    if k != 1:
        sys.exit("expected one pthread_create of sdl_main_loop, found %d" % k)

# 3. let android_main.c run the loop
if "display_run_loop" not in s:
    s = s.rstrip() + ("\n\n#ifdef __ANDROID__\n"
                      "void display_run_loop(void) { sdl_main_loop(NULL); }\n"
                      "#endif\n")

android_main = r'''#include <SDL.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int run_vita(int argv, const char *filename[]); /* main() in elf.c */
void display_run_loop(void);                    /* display.c */

static const char *g_args[3] = { "elf", NULL, NULL };

static void *guest_thread(void *unused)
{
    (void)unused;
    exit(run_vita(2, g_args));
}

/* argv: [0]=app, [1]=vpk, [2]=storage root, [3]=log file */
int SDL_main(int argc, char **argv)
{
    if (argc < 4) return 1;

    int fd = open(argv[3], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); close(fd); }
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (chdir(argv[2]) != 0) perror("chdir");
    mkdir("temp", 0700);
    g_args[1] = argv[1];

    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 8 * 1024 * 1024);
    pthread_t guest;
    if (pthread_create(&guest, &at, guest_thread, NULL) != 0) return 1;

    display_run_loop();
    return 0;
}
'''

open(D, "w").write(s)
open(M, "w").write(android_main)
print("patched", D, "and", M)
