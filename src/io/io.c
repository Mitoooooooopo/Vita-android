
#include "io.h"
#include "../func_resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <time.h>
#include <limits.h>
#define VITA_TTY_FD 1000

static void convert_time(time_t timestamp, VitaDateTime *out) {
    struct tm t;

    if (localtime_r(&timestamp, &t) == NULL) {
        memset(out, 0, sizeof(*out));
        return;
    }

    out->year = (uint16_t)(t.tm_year + 1900);
    out->month = (uint16_t)(t.tm_mon + 1);
    out->day = (uint16_t)t.tm_mday;
    out->hour = (uint16_t)t.tm_hour;
    out->minute = (uint16_t)t.tm_min;
    out->second = (uint16_t)t.tm_sec;
    out->microsecond = 0;
}


int translate_vita_path(const char *vita_path, char *out, size_t out_size) {
    for (int i = 0; i < sizeof(device_map)/sizeof(device_map[0]); i++) {
        size_t plen = strlen(device_map[i].vita_prefix);
        if (strncmp(vita_path, device_map[i].vita_prefix, plen) == 0) {
            snprintf(out, out_size, "%s/%s",
                     device_map[i].host_root,
                     vita_path + plen); // skip past "ux0:" etc.
            return 0;
        }
    }
    return -1; // unknown device, let it fail or log it
}

static int vita_open_flags_to_host(int flags) {
    int result = 0;

    switch (flags & 0x0003) {
        case 0x0001:
            result |= O_RDONLY;
            break;

        case 0x0002:
            result |= O_WRONLY;
            break;

        case 0x0003:
            result |= O_RDWR;
            break;

        default:
            errno = EINVAL;
            return -1;
    }

    if (flags & 0x0100)
        result |= O_APPEND;

    if (flags & 0x0200)
        result |= O_CREAT;

    if (flags & 0x0400)
        result |= O_TRUNC;

    if (flags & 0x0800)
        result |= O_EXCL;

    if (flags & 0x0004)
        result |= O_NONBLOCK;

    return result;
}

uint32_t sceIoOpen(HleArgs *args) {
    const char *path = (const char *)(uintptr_t)args->r0;

    int vita_flags = (int)args->r1;
    uint32_t vita_mode = args->r2;

    if (strcmp(path, "tty0:") == 0) {
        TRACE("[HLE] sceIoOpen: redirecting tty0: to host stdout\n");
        return VITA_TTY_FD;
    }

    char host_path[PATH_MAX];
    if (translate_vita_path(path, host_path, sizeof(host_path)) != 0) {
        printf("[HLE] sceIoOpen: unknown device for path '%s'\n", path);  // fix #3
        return SCE_ERROR_ERRNO_ENOENT;
    }

    int host_flags = vita_open_flags_to_host(vita_flags);
    if (host_flags < 0) {
        TRACE("[HLE] sceIoOpen: invalid flags 0x%X\n", vita_flags);
        return (uint32_t)-1;
    }

    mode_t host_mode = 0;
    if (vita_mode & 0400) host_mode |= S_IRUSR;
    if (vita_mode & 0200) host_mode |= S_IWUSR;
    if (vita_mode & 0100) host_mode |= S_IXUSR;
    if (vita_mode & 0004) host_mode |= S_IROTH;
    if (vita_mode & 0002) host_mode |= S_IWOTH;
    if (vita_mode & 0001) host_mode |= S_IXOTH;

    int fd = open(host_path, host_flags, host_mode);  // fix #2

    if (fd < 0) {
        printf("[HLE] sceIoOpen failed: path='%s' (host='%s') errno=%d\n",
               path, host_path, errno);
        return (uint32_t)-1;
    }

    TRACE("[HLE] sceIoOpen: path='%s' -> host='%s' flags=0x%X fd=%d\n",
           path, host_path, vita_flags, fd);
    return (uint32_t)fd;
}

static void convert_stat_mode(
    const struct stat *host,
    VitaIoStat *vita
) {
    uint32_t mode = 0;
    uint32_t attr = 0;

    // File type
    if (S_ISDIR(host->st_mode)) {
        mode |= 0010000;
        attr |= 0x0010; // SCE_SO_IFDIR
    }
    else if (S_ISREG(host->st_mode)) {
        mode |= 0020000;
        attr |= 0x0020; // SCE_SO_IFREG
    }
    else if (S_ISLNK(host->st_mode)) {
        mode |= 0040000;
        attr |= 0x0008; // SCE_SO_IFLNK
    }

    // User permissions
    if (host->st_mode & S_IRUSR) mode |= 0400;
    if (host->st_mode & S_IWUSR) mode |= 0200;
    if (host->st_mode & S_IXUSR) mode |= 0100;

    // Other/system permissions
    if (host->st_mode & S_IROTH) mode |= 0004;
    if (host->st_mode & S_IWOTH) mode |= 0002;
    if (host->st_mode & S_IXOTH) mode |= 0001;

    vita->st_mode = mode;
    vita->st_attr = attr;
}

uint32_t sceIoGetstatByFd(HleArgs *args) {
    int fd = (int)args->r0;

    VitaIoStat *out =
        (VitaIoStat *)(uintptr_t)args->r1; 


     if (fd == VITA_TTY_FD) {
         memset(out, 0, sizeof(*out));
     
         out->st_mode = 0020000 | 0666; // Character device
     
         TRACE("[HLE] GetstatByFd: virtual tty0 success\n");
         return 0;
     }

    struct stat host_stat;

    if (fstat(fd, &host_stat) < 0) {
        printf("[HLE] sceIoGetstatByFd failed: "
               "fd=%d errno=%d\n",
               fd, errno);

        return (uint32_t)-1;
    }

    memset(out, 0, sizeof(*out));

    convert_stat_mode(&host_stat, out);

    out->st_size = (int64_t)host_stat.st_size;

    convert_time(host_stat.st_ctim.tv_sec, &out->ctime);
    convert_time(host_stat.st_atim.tv_sec, &out->atime);
    convert_time(host_stat.st_mtim.tv_sec, &out->mtime);
    
    TRACE("[HLE] sceIoGetstatByFd: fd=%d size=%lld\n",
           fd, (long long)out->st_size);

    return 0;
}

uint32_t sceIoWrite(HleArgs *args) {
    int fd = (int)args->r0;
    const char *buf = (const char *)(uintptr_t)args->r1;
    size_t size = (size_t)args->r2;

    if (fd == VITA_TTY_FD) {
        size_t written = fwrite(buf, 1, size, stdout);
        fflush(stdout);
        return (uint32_t)written;
    }

    ssize_t written = write(fd, buf, size);
    if (written < 0) {
        printf("[HLE] sceIoWrite failed: fd=%d errno=%d\n", fd, errno);
        return (uint32_t)-1;
    }

    TRACE("[HLE] sceIoWrite: fd=%d size=%u written=%zd\n", fd, size, written);
    return (uint32_t)written;
}
    //return (uint32_t)-1;


uint32_t sceIoClose(HleArgs *args) {
    int fd = (int)args->r0;

    if (fd == VITA_TTY_FD) {
        // nothing to close for stdout passthrough
        return 0;
    }

    int ret = close(fd);
    if (ret < 0) {
        printf("[HLE] sceIoClose failed: fd=%d errno=%d\n", fd, errno);
        return (uint32_t)-1;
    }

    TRACE("[HLE] sceIoClose: fd=%d\n", fd);
    return 0;
}


uint32_t sceIoLseek(HleArgs *args) {
    int64_t off = (int64_t)(((uint64_t)args->r3 << 32) | args->r2);
    return hle_ret64((int64_t)lseek((int)args->r0, off, (int)args->sp0));
}

uint32_t sceIoRead(HleArgs *args) {
    int fd = (int)args->r0;
    if (fd == VITA_TTY_FD) return 0;
    ssize_t n = read(fd, (void *)(uintptr_t)args->r1, args->r2);
    if (n < 0) {
        printf("[HLE] sceIoRead failed: fd=%d errno=%d\n", fd, errno);
        return (uint32_t)-1;
    }
    return (uint32_t)n;
}

uint32_t sceIoLseek32(HleArgs *args) {
    off_t p = lseek((int)args->r0, (int32_t)args->r1, (int)args->r2);
    return p < 0 ? (uint32_t)-1 : (uint32_t)p;
}
