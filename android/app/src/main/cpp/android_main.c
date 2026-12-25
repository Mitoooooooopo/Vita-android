#include <SDL.h>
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
    int rc = run_vita(2, g_args);
    fflush(NULL);
    _exit(rc);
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
