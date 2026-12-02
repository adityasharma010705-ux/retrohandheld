cmake_minimum_required(VERSION 3.16)
# The custom target is compile-only until all board and peripheral wiring is verified.
# The standalone ESP-IDF job remains independent when the upstream checkout is absent.
set(RG_BUILD_TARGET RG_TARGET_RETROHANDHELD)
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go/CMakeLists.txt")
    set(RG_UPSTREAM_ROOT "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream")
    set(EXTRA_COMPONENT_DIRS
        "${RG_UPSTREAM_ROOT}/components/retro-go"
        "${RG_UPSTREAM_ROOT}/retro-core/components/gnuboy"
        "${RG_UPSTREAM_ROOT}/retro-core/components/nofrendo"
    )
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(retrohandheld_idf_scaffold)
