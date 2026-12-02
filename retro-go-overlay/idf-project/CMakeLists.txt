cmake_minimum_required(VERSION 3.16)
# The custom target is compile-only until all board and peripheral wiring is verified.
# The standalone ESP-IDF job remains independent when the upstream checkout is absent.
set(RG_BUILD_TARGET RG_TARGET_RETROHANDHELD)
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go/CMakeLists.txt")
    set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(retrohandheld_idf_scaffold)
