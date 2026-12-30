cmake_minimum_required(VERSION 3.22)
project(vitacore_android C CXX ASM)

set(REPO ${CMAKE_CURRENT_SOURCE_DIR}/../../../../..)
set(S ${REPO}/src)

add_subdirectory(${REPO}/android/SDL SDL)

# makes <SDL2/SDL.h> work as it does in Termux
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/inc)
file(CREATE_LINK ${REPO}/android/SDL/include ${CMAKE_BINARY_DIR}/inc/SDL2 SYMBOLIC)

# keep in step with SRCS in makefile.sdl2
add_library(vitacore SHARED
    android_main.c hash_shim.c crash.c
    ${S}/elf.c ${S}/nidtable.c ${S}/hle.c ${S}/wrappers.c
    ${S}/gxm/gxm_format.c ${S}/gxm/gxm.c ${S}/gxm/draw.c ${S}/gxm/textures.c
    ${S}/vpk/vpk_loader.c ${S}/vpk/fself.c ${S}/vpk/temp_file.c
    ${S}/vpk/resolve_input.c
    ${S}/threading/mutex.c ${S}/threading/thread.c ${S}/threading/sema.c
    ${S}/memory/memblock.c ${S}/io/io.c
    ${S}/input/input.c
    ${$}/audio/ngs.c
    ${S}/display/display.c ${S}/display/gl_thread.c)

target_include_directories(vitacore PRIVATE
    ${CMAKE_BINARY_DIR}/inc ${REPO}/android/SDL/include)
target_compile_definitions(vitacore PRIVATE _GNU_SOURCE VITA_APP)
target_compile_definitions(vitacore PRIVATE $<$<CONFIG:Debug>:HLE_TRACE>)
target_compile_options(vitacore PRIVATE -include ${S}/log.h)
set_target_properties(vitacore PROPERTIES LINKER_LANGUAGE CXX)

# TODO: build third_party/vita3k-shader here and link it to vitacore

target_link_libraries(vitacore PRIVATE
    ${REPO}/android/prebuilt/libvita3k_shader.a
    SDL2 log android EGL GLESv3 z m)
