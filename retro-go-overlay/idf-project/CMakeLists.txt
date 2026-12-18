cmake_minimum_required(VERSION 3.16)
# Hardware-enabled RetroHandheld target; flash only after reviewing the generated board-specific bundle.
# The standalone ESP-IDF job remains independent when the upstream checkout is absent.
set(RG_BUILD_TARGET RG_TARGET_RETROHANDHELD)
set(RG_PROJECT_APP "retro-core")
set(RG_PROJECT_VER "ci")

# LovyanGFX is fetched at a pinned revision by the firmware workflow.
set(LGFX_ARDUINO_COMPONENT OFF CACHE BOOL "Do not link Arduino into this ESP-IDF project" FORCE)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go/CMakeLists.txt")
    set(RG_UPSTREAM_ROOT "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream")
    set(EXTRA_COMPONENT_DIRS
        "${RG_UPSTREAM_ROOT}/components/retro-go"
        "${RG_UPSTREAM_ROOT}/retro-core/components/gnuboy"
        "${RG_UPSTREAM_ROOT}/retro-core/components/nofrendo"
        "${RG_UPSTREAM_ROOT}/retro-core/components/smsplus"
        "${RG_UPSTREAM_ROOT}/retro-core/components/pce-go"
        "${RG_UPSTREAM_ROOT}/retro-core/components/handy"
        "${RG_UPSTREAM_ROOT}/retro-core/components/gw-emulator"
        "${RG_UPSTREAM_ROOT}/retro-core/components/snes9x"
        "${RG_UPSTREAM_ROOT}/gwenesis/components/gwenesis"
        "${RG_UPSTREAM_ROOT}/fmsx/components/fmsx"
        "${CMAKE_CURRENT_LIST_DIR}/components/retrohandheld-extra/components/race"
        "${CMAKE_CURRENT_LIST_DIR}/components/retrohandheld-extra/components/oswan"
        "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-gba/gbsp/components/gbsp-libretro"
        "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-gba/gbsp/components/xjit"
    )
    if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/lovyangfx/CMakeLists.txt")
        list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/components/lovyangfx")
    endif()
endif()

# Retro-Go's emulator components expect this macro from its top-level base.cmake.
# This project is an ESP-IDF overlay, so provide the same target/compiler definitions
# without including base.cmake (which would start a second ESP-IDF project).
macro(rg_setup_compile_options)
    component_compile_options(
        -D${RG_BUILD_TARGET}=1
        -DRETRO_GO=1
        -fjump-tables -ftree-switch-conversion
        ${ARGV}
    )
    if(IDF_TARGET STREQUAL "esp32")
        component_compile_options(-mfix-esp32-psram-cache-issue -mfix-esp32-psram-cache-strategy=memw)
    endif()
    if(RG_ENABLE_NETPLAY)
        component_compile_options(-DRG_ENABLE_NETWORKING -DRG_ENABLE_NETPLAY)
    elseif(RG_ENABLE_NETWORKING)
        component_compile_options(-DRG_ENABLE_NETWORKING)
    endif()
    if(RG_ENABLE_PROFILING)
        component_compile_options(-DRG_ENABLE_PROFILING -finstrument-functions)
    endif()
endmacro()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(retrohandheld)
