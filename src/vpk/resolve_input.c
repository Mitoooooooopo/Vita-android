#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vpk_loader.h"
#include "fself.h"
#include "temp_file.h"
#include "resolve_input.h"

char *resolve_to_velf_path(const char *input_path) {
    size_t len = strlen(input_path);

    if (len > 4 && strcmp(input_path + len - 4, ".vpk") == 0) {
        size_t eboot_size;
        uint8_t *eboot_buf = vpk_extract_eboot(input_path, &eboot_size);
        if (!eboot_buf) return NULL;

        size_t velf_size;
        uint8_t *velf_buf = fself_extract_velf(eboot_buf, eboot_size, &velf_size);
        free(eboot_buf);
        if (!velf_buf) return NULL;

        char *tmp_path = write_temp_velf(velf_buf, velf_size);
        free(velf_buf);
        return tmp_path;

    } else if ((len > 6 && strcmp(input_path + len - 6, ".suprx") == 0) ||
               (len > 5 && strcmp(input_path + len - 5, ".self") == 0) ||
               (len > 4 && strcmp(input_path + len - 4, ".bin") == 0)) {
        FILE *f = fopen(input_path, "rb");
        if (!f) return NULL;
        fseek(f, 0, SEEK_END);
        long fsize = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *self_buf = malloc(fsize);
        fread(self_buf, 1, fsize, f);
        fclose(f);

        size_t velf_size;
        uint8_t *velf_buf = fself_extract_velf(self_buf, fsize, &velf_size);
        free(self_buf);
        if (!velf_buf) return NULL;

        char *tmp_path = write_temp_velf(velf_buf, velf_size);
        free(velf_buf);
        return tmp_path;

    } else {
        // already a .velf (or unknown) — pass through unchanged
        return strdup(input_path);
    }
}
