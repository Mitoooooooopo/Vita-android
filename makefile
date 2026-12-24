PREFIX   := /data/data/com.termux/files/usr
TARGET   := armv7a-linux-androideabi24
CC       := clang

CFLAGS   := --target=$(TARGET) \
            --sysroot=$(PREFIX) \
            -isystem $(PREFIX)/include/arm-linux-androideabi \
            -nostartfiles

LDFLAGS  := -L$(PREFIX)/arm-linux-androideabi/lib \
            -L$(PREFIX)/opt/ndk-multilib/arm-linux-androideabi/lib \
            -lc

CRTBEGIN := $(PREFIX)/arm-linux-androideabi/lib/crtbegin_dynamic.o
CRTEND   := $(PREFIX)/arm-linux-androideabi/lib/crtend_android.o

SRCS     := src/elf.c src/nidtable.c src/hle.c src/wrappers.c src/threading/mutex.c src/threading/thread.c src/memory/memblock.c src/io/io.c src/display/display.c
HDRS     := src/vitaelf.h src/func_resolver.h src/display/display.h
OUT      := build/elf

all: $(OUT)

$(OUT): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(CRTBEGIN) $(SRCS) $(LDFLAGS) $(CRTEND) -o $(OUT)

clean:
	rm -f $(OUT)

.PHONY: all clean
