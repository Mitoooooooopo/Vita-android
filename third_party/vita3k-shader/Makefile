PREFIX   := /data/data/com.termux/files/usr
TARGET   := armv7a-linux-androideabi24
CXX      := clang++

VITA3K_DIR      := shader
FEATURES_DIR    := features
GXM_DIR         := gxm
UTIL_DIR        := util
SPIRV_CROSS_DIR := spirv-cross-src
GLSLANG_DIR     := glslang-src
TRACY_DIR       := tracy-src/public
FMT_DIR         := fmt-src/include
SHIM_DIR        := shim
IFACE_DIR       := ../../src/shader_iface

CXXFLAGS := --target=$(TARGET) \
            --sysroot=$(PREFIX) \
            -isystem $(PREFIX)/include/arm-linux-androideabi \
            -isystem $(PREFIX)/include/c++/v1 \
            -stdlib=libc++ \
            -std=c++23 \
            -O2 \
            -fPIC \
            -DFMT_HEADER_ONLY \
            -I$(SHIM_DIR) \
            -I$(VITA3K_DIR)/include \
            -I$(FEATURES_DIR)/include \
            -I$(GXM_DIR)/include \
            -I$(UTIL_DIR)/include \
            -I$(SPIRV_CROSS_DIR) \
            -I$(GLSLANG_DIR) \
            -I$(TRACY_DIR) \
            -I$(FMT_DIR) \
            -I$(IFACE_DIR)

VITA3K_SRCS := $(VITA3K_DIR)/src/gxp_parser.cpp \
               $(VITA3K_DIR)/src/spirv_recompiler.cpp \
               $(VITA3K_DIR)/src/usse_decode_helpers.cpp \
               $(VITA3K_DIR)/src/usse_disasm.cpp \
               $(VITA3K_DIR)/src/usse_program_analyzer.cpp \
               $(VITA3K_DIR)/src/usse_translator_entry.cpp \
               $(VITA3K_DIR)/src/usse_utilities.cpp \
               $(VITA3K_DIR)/src/translator/alu.cpp \
               $(VITA3K_DIR)/src/translator/ialu.cpp \
               $(VITA3K_DIR)/src/translator/illegal.cpp \
               $(VITA3K_DIR)/src/translator/branch_cond.cpp \
               $(VITA3K_DIR)/src/translator/data.cpp \
               $(VITA3K_DIR)/src/translator/special.cpp \
               $(VITA3K_DIR)/src/translator/texture.cpp \
               $(VITA3K_DIR)/src/translator/utils.cpp

GXM_SRCS := $(GXM_DIR)/src/attributes.cpp \
            $(GXM_DIR)/src/color.cpp \
            $(GXM_DIR)/src/gxp.cpp \
            $(GXM_DIR)/src/stream.cpp \
            $(GXM_DIR)/src/textures.cpp \
            $(GXM_DIR)/src/transfer.cpp

UTIL_SRCS := $(UTIL_DIR)/src/float_to_half.cpp \
             $(UTIL_DIR)/src/fs_utils.cpp

SPIRV_CROSS_SRCS := $(SPIRV_CROSS_DIR)/spirv_cross.cpp \
                     $(SPIRV_CROSS_DIR)/spirv_cross_parsed_ir.cpp \
                     $(SPIRV_CROSS_DIR)/spirv_cfg.cpp \
                     $(SPIRV_CROSS_DIR)/spirv_glsl.cpp \
                     $(SPIRV_CROSS_DIR)/spirv_cross_util.cpp \
                     $(SPIRV_CROSS_DIR)/spirv_parser.cpp

GLSLANG_SRCS := $(GLSLANG_DIR)/SPIRV/SpvBuilder.cpp \
                $(GLSLANG_DIR)/SPIRV/disassemble.cpp \
                $(GLSLANG_DIR)/SPIRV/doc.cpp \
                $(GLSLANG_DIR)/SPIRV/InReadableOrder.cpp \
                $(GLSLANG_DIR)/SPIRV/Logger.cpp
                
IFACE_SRCS := $(IFACE_DIR)/iface.cpp

ALL_SRCS := $(VITA3K_SRCS) $(GXM_SRCS) $(UTIL_SRCS) $(SPIRV_CROSS_SRCS) $(GLSLANG_SRCS) $(IFACE_SRCS)
ALL_OBJS := $(ALL_SRCS:.cpp=.o)

OUT := build/libvita3k_shader.a

all: $(OUT)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT): $(ALL_OBJS)
	mkdir -p build
	llvm-ar rcs $(OUT) $(ALL_OBJS)

clean:
	rm -f $(ALL_OBJS) $(OUT)

.PHONY: all clean
