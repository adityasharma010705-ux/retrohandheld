cmake_minimum_required(VERSION 3.16)
# Retro-Go's ESP-IDF component is nested inside the pinned upstream repository.
# Keep the scaffold build independent when the optional upstream checkout is absent.
set(RG_BUILD_TARGET RG_TARGET_ESP32_S3_DEVKIT)
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go/CMakeLists.txt")
    set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/components/retro-go-upstream/components/retro-go")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(retrohandheld_idf_scaffold)
