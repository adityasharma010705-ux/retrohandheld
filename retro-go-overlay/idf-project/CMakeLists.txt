cmake_minimum_required(VERSION 3.16)
# Retro-Go's ESP-IDF component lives in a nested upstream components directory.
set(EXTRA_COMPONENT_DIRS "components/retro-go-upstream/components/retro-go")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(retrohandheld_idf_scaffold)
