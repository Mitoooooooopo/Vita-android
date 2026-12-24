#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vpk_loader.h"

uint8_t *vpk_extract_eboot(const char *vpk_path, size_t *out_size) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "unzip -p '%s' eboot.bin", vpk_path);

    FILE *pipe = popen(cmd, "r");
    if (!pipe) {
        fprintf(stderr, "[vpk] popen failed for unzip\n");
        return NULL;
    }

    size_t cap = 1 * 1024 * 1024;
    size_t len = 0;
    uint8_t *buf = malloc(cap);
    if (!buf) { pclose(pipe); return NULL; }

    size_t n;
    while ((n = fread(buf + len, 1, cap - len, pipe)) > 0) {
        len += n;
        if (len == cap) {
            cap *= 2;
            uint8_t *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); pclose(pipe); return NULL; }
            buf = tmp;
        }
    }

    int status = pclose(pipe);
    if (status != 0 || len == 0) {
        fprintf(stderr, "[vpk] extraction failed (unzip exit=%d, bytes=%zu) — "
                         "check eboot.bin exists in archive\n", status, len);
        free(buf);
        return NULL;
    }

    printf("[vpk] extracted eboot.bin: %zu bytes\n", len);
    *out_size = len;
    return buf;
}
