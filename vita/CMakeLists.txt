# gta2-vita, phase 1: the port and the portable part of the winrecomp runtime as ONE static library for the Vita.
#   cmake -S vita -B build -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake && cmake --build build
# The game code (sub_*_gen, gta2_recomp_lookup, gta2_dispatch_init) comes from the lifter in phase 2, so the
# executable is NOT linked here: a static library only has to compile. Excluded on purpose (see VENDORED.md):
#   port/src/render/{gbh,vid,bloom}.c  -> Vulkan renderer (replaced by vita_render_stub.c until phase 3)
#   winrecomp vk/, post/, audio/, overlay/  -> Vulkan, SDL audio, status overlay (phase 3)
cmake_minimum_required(VERSION 3.13)
project(gta2_port_vita C)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(WR ${ROOT}/winrecomp)
set(PORT ${ROOT}/port/src)

# GTA2_GIT (the build's commit), as the port expects it
execute_process(COMMAND git -C ${ROOT} rev-parse --short HEAD OUTPUT_VARIABLE GIT_SHA OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT GIT_SHA)
    set(GIT_SHA "unknown")
endif()
file(WRITE ${CMAKE_BINARY_DIR}/gen/gta2_git.h "#define GTA2_GIT \"${GIT_SHA}\"\n")

set(PORT_SOURCES)
file(GLOB PORT_ALL CONFIGURE_DEPENDS ${PORT}/*.c ${PORT}/mods/*.c)
list(APPEND PORT_SOURCES ${PORT_ALL} ${PORT}/render/bink_buffer.c)

set(RT_SOURCES
    ${WR}/runtime/src/wr_core.c
    ${WR}/runtime/src/wr_crash.c
    ${WR}/runtime/src/wr_mem.c
    ${WR}/runtime/src/wr_heap.c
    ${WR}/runtime/src/wr_pe.c
    ${WR}/runtime/src/wr_paths.c
    ${WR}/runtime/src/wr_settings.c
    ${WR}/runtime/src/platform/wr_keys.c
    ${WR}/runtime/src/platform/wr_input_script.c
    ${WR}/runtime/src/platform/wr_pad.c
    ${WR}/runtime/src/platform/wr_net.c
    ${WR}/runtime/src/platform/wr_net_nat.c
    ${WR}/runtime/src/win32/kernel32.c
    ${WR}/runtime/src/win32/misc.c
    ${WR}/runtime/src/win32/dplay.c
    ${WR}/runtime/src/win32/user32.c
    ${WR}/runtime/src/win32/dinput8.c
    ${WR}/runtime/src/libs/miles.c
    ${WR}/runtime/src/libs/miles_bink_silent.c
    ${WR}/runtime/src/media/media_decode.c
    ${WR}/runtime/src/media/media_scan.c
    ${WR}/runtime/src/media/media_playlist.c
    ${WR}/runtime/src/shaderpack/shader_pack.c
    ${WR}/runtime/src/shaderpack/zip_read.c
    ${WR}/runtime/src/shaderpack/third_party/miniz/miniz_tinfl.c)
# the audio module of winrecomp (SDL audio) is replaced by audio/vita_audio_stub.c until phase 3 (sceAudioOut)

add_library(gta2_port_vita STATIC
    ${PORT_SOURCES}
    ${RT_SOURCES}
    ${CMAKE_CURRENT_SOURCE_DIR}/sdl3/src/sdl3_vita.c
    ${CMAKE_CURRENT_SOURCE_DIR}/render/vita_render_stub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/audio/vita_audio_stub.c)

target_include_directories(gta2_port_vita PRIVATE
    ${CMAKE_BINARY_DIR}/gen
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/sdl3/include
    ${WR}/runtime/include
    ${WR}/runtime/src
    ${WR}/runtime/src/overlay
    ${WR}/runtime/src/shaderpack
    ${WR}/runtime/src/shaderpack/third_party/miniz
    ${WR}/runtime/src/media
    ${WR}/runtime/src/media/third_party
    ${WR}/templates/runtime
    ${PORT}
    ${PORT}/render
    ${PORT}/mods)

target_compile_definitions(gta2_port_vita PRIVATE _GNU_SOURCE)
target_compile_options(gta2_port_vita PRIVATE -O2 -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter)
set_target_properties(gta2_port_vita PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

# Phase 2: the executable. Needs the lifted game code (GTA2_GEN_DIR = the lifter's gen/gta2/src). Without it only the
# library above is built. The VPK contains the user's game code: CI never uploads it (see CREDITS.md).
set(GTA2_GEN_DIR "" CACHE PATH "lifted C of gta2.exe (phase 2); empty = library only")
set(GTA2_BINK_GEN_DIR "" CACHE PATH "lifted C of binkw32.dll (phase 2, the Bink video decoder)")
if(GTA2_GEN_DIR)
    include("$ENV{VITASDK}/share/vita.cmake")
    file(GLOB GEN_SOURCES CONFIGURE_DEPENDS ${GTA2_GEN_DIR}/*.c)
    if(GTA2_BINK_GEN_DIR)
        file(GLOB BINK_SOURCES CONFIGURE_DEPENDS ${GTA2_BINK_GEN_DIR}/*.c)
        list(APPEND GEN_SOURCES ${BINK_SOURCES})
    endif()
    if(NOT GEN_SOURCES)
        message(FATAL_ERROR "No generated C in ${GTA2_GEN_DIR}")
    endif()
    add_library(gta2_gen OBJECT ${GEN_SOURCES})
    target_include_directories(gta2_gen PRIVATE ${GTA2_GEN_DIR} ${GTA2_BINK_GEN_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${WR}/templates/runtime ${WR}/runtime/include ${WR}/runtime/src ${PORT})
    target_compile_options(gta2_gen PRIVATE -O2 -w -fwrapv -fno-strict-aliasing)
    set_target_properties(gta2_gen PROPERTIES C_STANDARD 11)

    add_executable(gta2_vita $<TARGET_OBJECTS:gta2_gen>)
    target_link_libraries(gta2_vita gta2_port_vita
        SceDisplay_stub SceCtrl_stub SceProcessmgr_stub SceKernelThreadMgr_stub
        SceKernelModulemgr_stub SceSysmem_stub SceIofilemgr_stub SceRtc_stub
        m pthread)

    # link check (no game code): list the unresolved symbols instead of failing on them
    option(GTA2_LINK_WARN_UNRESOLVED "warn, do not fail, on unresolved symbols (link check)" OFF)
    if(GTA2_LINK_WARN_UNRESOLVED)
        target_link_options(gta2_vita PRIVATE -Wl,--warn-unresolved-symbols)
    endif()

    set(VITA_TITLEID "GTA200001")
    set(VITA_VERSION "01.00")
    vita_create_self(eboot.bin gta2_vita UNSAFE)
    vita_create_vpk(gta2_vita.vpk ${VITA_TITLEID} eboot.bin
        VERSION ${VITA_VERSION}
        NAME "GTA 2"
        FILE ${ROOT}/sce_sys/icon0.png sce_sys/icon0.png
        FILE ${ROOT}/sce_sys/pic0.png sce_sys/pic0.png
        FILE ${ROOT}/sce_sys/livearea/contents/bg0.png sce_sys/livearea/contents/bg0.png
        FILE ${ROOT}/sce_sys/livearea/contents/frame1.png sce_sys/livearea/contents/frame1.png
        FILE ${ROOT}/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
        FILE ${ROOT}/config/defaults.ini config/defaults.ini)
endif()
