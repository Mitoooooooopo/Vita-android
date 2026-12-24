#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "temp_file.h"

char *write_temp_velf(const uint8_t *buf, size_t size) {
    char template[] = "temp/vita_run_XXXXXX.velf";
    char *path = strdup(template);
    int fd = mkstemps(path, 5); // 5 = strlen(".velf")
    if (fd < 0) {
        perror("mkstemps");
        fprintf(stderr, "[tmp] tried relative dir: temp/ (must already exist "
                         "next to the executable)\n");
        free(path);
        return NULL;
    }

    FILE *f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        free(path);
        return NULL;
    }

    if (fwrite(buf, 1, size, f) != size) {
        fprintf(stderr, "[tmp] short write to %s\n", path);
        fclose(f);
        free(path);
        return NULL;
    }
    fclose(f);

    printf("[tmp] wrote extracted VELF -> %s (%zu bytes)\n", path, size);
    return path;
}
