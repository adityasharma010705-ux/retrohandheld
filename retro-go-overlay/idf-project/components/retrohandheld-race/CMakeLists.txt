# RACE Neo Geo Pocket core from the pinned GPL-2.0 Retro-Go Nano-S3 port.
set(RH_EXTRA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../retrohandheld-extra")
set(RH_RACE_DIR "${RH_EXTRA_ROOT}/components/race")
if(EXISTS "${RH_RACE_DIR}/tlcs900h.c")
    file(GLOB_RECURSE RH_RACE_SOURCES "${RH_RACE_DIR}/*.c" "${RH_RACE_DIR}/*.cpp")
    idf_component_register(SRCS ${RH_RACE_SOURCES}
                           INCLUDE_DIRS "${RH_RACE_DIR}"
                           REQUIRES retro-go)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE CZ80=1)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -O3 -Wno-error=stringop-truncation -Wno-error=format-overflow
        -Wno-implicit-fallthrough -Wno-unused-but-set-variable
        -Wno-unused-variable -Wno-unused-label -Wno-maybe-uninitialized)
else()
    idf_component_register()
endif()
