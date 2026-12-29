#ifndef IO_H
#define IO_H

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define SCE_ERROR_ERRNO_ENOENT 0x80010002

typedef struct {
    uint16_t year;
    uint16_t month;
    uint16_t day;
    uint16_t hour;
    uint16_t minute;
    uint16_t second;
    uint32_t microsecond;
} VitaDateTime;

typedef struct {
    uint32_t st_mode;
    uint32_t st_attr;
    int64_t st_size;

    VitaDateTime ctime;
    VitaDateTime atime;
    VitaDateTime mtime;

    uint32_t st_private[6];
} VitaIoStat;

typedef struct {
    const char *vita_prefix; // e.g. "ux0:"
    const char *host_root;   // e.g. "./vita_fs/ux0"
} DeviceMapping;

static const DeviceMapping device_map[] = {
    { "ux0:",  "./vita_fs/ux0" },
    { "ur0:",  "./vita_fs/ur0" },
    { "uma0:", "./vita_fs/uma0" },
    { "app0:", "./vita_fs/app0" },
    { "savedata0:", "./vita_fs/savedata0" },
};

int translate_vita_path(const char *vita_path, char *out, size_t out_size);

_Static_assert(sizeof(VitaDateTime) == 0x10,
               "Incorrect VitaDateTime size");

_Static_assert(sizeof(VitaIoStat) == 0x58,
               "Incorrect VitaIoStat size");


#endif
