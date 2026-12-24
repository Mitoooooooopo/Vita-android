#include <SDL.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int run_vita(int argv, const char *filename[]); /* main() in elf.c */
int display_prepare(void);
void display_run_loop(void);                    /* display.c */

static const char *g_args[3] = { "elf", NULL, NULL };

static void *guest_thread(void *unused)
{
    (void)unused;

    int rc = run_vita(2, g_args);

    printf("[GUEST] Returned: %d\n", rc);
    fflush(NULL);
     _exit(rc);
    return NULL;
}

/* argv: [0]=app, [1]=vpk, [2]=storage root, [3]=log file */
/* argv: [0]=app, [1]=vpk, [2]=storage root, [3]=log file */
int SDL_main(int argc, char **argv)
{
if (argc < 4)
return 1;

/* Redirect logs first */
int fd = open(argv[3], O_WRONLY | O_CREAT | O_TRUNC, 0600);

if (fd >= 0) {
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);
    close(fd);
}

setvbuf(stdout, NULL, _IOLBF, 0);
setvbuf(stderr, NULL, _IOLBF, 0);

/* Prepare Vita working directory */
if (chdir(argv[2]) != 0) {
    perror("[ANDROID] chdir");
    return 1;
}

mkdir("temp", 0700);

g_args[1] = argv[1];

/* Initialize renderer on SDL main thread */
printf("[ANDROID] Preparing renderer\n");

if (display_prepare() != 0) {
    printf("[ANDROID] Renderer initialization failed\n");
    return 1;
}

printf("[ANDROID] Renderer ready\n");

/* Start guest only after GL initialization */
pthread_attr_t at;
pthread_attr_init(&at);
pthread_attr_setstacksize(&at, 8 * 1024 * 1024);

pthread_t guest;

if (pthread_create(&guest, &at, guest_thread, NULL) != 0) {
    printf("[ANDROID] Guest thread creation failed\n");
    pthread_attr_destroy(&at);
    return 1;
}

pthread_attr_destroy(&at);

printf("[ANDROID] Guest started\n");

/* Keep SDL event loop on GL-context-owning thread */
display_run_loop();

return 0;

}
