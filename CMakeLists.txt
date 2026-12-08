cmake_minimum_required(VERSION 3.13)

# Phase 0: stub VPK built with the VitaSDK toolchain (runs only in CI, see .github/workflows/vita.yml).
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    message(FATAL_ERROR "Set -DCMAKE_TOOLCHAIN_FILE=$ENV{VITASDK}/share/vita.toolchain.cmake")
endif()

project(gta2_vita C)
include("$ENV{VITASDK}/share/vita.cmake" OPTIONAL RESULT_VARIABLE _vita_cmake)
if(NOT _vita_cmake)
    message(FATAL_ERROR "VitaSDK cmake helpers not found (VITASDK=$ENV{VITASDK})")
endif()

set(VITA_TITLEID  "GTA200001")
set(VITA_TITLE    "GTA 2")
set(VITA_VERSION  "01.00")

add_executable(gta2_vita src/main.c)
target_link_libraries(gta2_vita SceDisplay_stub SceCtrl_stub SceProcessmgr_stub)

vita_create_self(eboot.bin gta2_vita UNSAFE)
vita_create_vpk(gta2_vita.vpk ${VITA_TITLEID} eboot.bin
    VERSION ${VITA_VERSION}
    NAME ${VITA_TITLE}
    FILE sce_sys/icon0.png sce_sys/icon0.png
    FILE sce_sys/pic0.png sce_sys/pic0.png
    FILE sce_sys/livearea/contents/bg0.png sce_sys/livearea/contents/bg0.png
    FILE sce_sys/livearea/contents/frame1.png sce_sys/livearea/contents/frame1.png
    FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
    FILE config/defaults.ini config/defaults.ini
)

# Phase 1 check: compile the portable part of the winrecomp runtime for Vita (no SDL, no Vulkan).
# Only the compile is checked; the link needs the renderer and input from later phases.
option(VITA_RT_CHECK "compile the portable winrecomp runtime subset (phase 1)" OFF)
if(VITA_RT_CHECK)
    set(WR ${CMAKE_CURRENT_SOURCE_DIR}/winrecomp/runtime)
    add_library(wr_check OBJECT
        ${WR}/src/wr_core.c
        ${WR}/src/wr_crash.c
        ${WR}/src/wr_mem.c
        ${WR}/src/wr_heap.c
        ${WR}/src/wr_pe.c
        ${WR}/src/wr_paths.c
        ${WR}/src/wr_settings.c
        ${WR}/src/platform/wr_keys.c
        ${WR}/src/platform/wr_pad.c
        ${WR}/src/platform/wr_net.c
        ${WR}/src/platform/wr_net_nat.c
        ${WR}/src/win32/misc.c
        ${WR}/src/libs/miles.c)
    target_include_directories(wr_check PRIVATE ${WR}/include ${WR}/src ${WR}/../templates/runtime)
    target_compile_options(wr_check PRIVATE -Wall -Wextra -Wno-unused-parameter -fwrapv -fno-strict-aliasing)
    target_compile_definitions(wr_check PRIVATE _GNU_SOURCE)
    set_target_properties(wr_check PROPERTIES C_STANDARD 11)
endif()
