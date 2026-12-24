#include <SDL.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int run_vita(int argc, char **argv); /* your old main() */

/* argv: [0]=app, [1]=vpk, [2]=storage root, [3]=log file */
int SDL_main(int argc, char **argv)
{
    if (argc < 4) return 1;

    int fd = open(argv[3], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        close(fd);
    }
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (chdir(argv[2]) != 0) perror("chdir");
    mkdir("temp", 0700);

    char *args[] = { "elf", argv[1], NULL };
    return run_vita(2, args);
}
