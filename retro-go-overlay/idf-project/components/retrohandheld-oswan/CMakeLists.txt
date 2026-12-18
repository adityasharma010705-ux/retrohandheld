# Oswan WonderSwan core from the pinned GPL-2.0 Retro-Go Nano-S3 port.
set(RH_EXTRA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../retrohandheld-extra")
set(RH_OSWAN_DIR "${RH_EXTRA_ROOT}/components/oswan")
if(EXISTS "${RH_OSWAN_DIR}/WS.c")
    file(GLOB_RECURSE RH_OSWAN_SOURCES "${RH_OSWAN_DIR}/*.c" "${RH_OSWAN_DIR}/*.cpp")
    idf_component_register(SRCS ${RH_OSWAN_SOURCES}
                           INCLUDE_DIRS "${RH_OSWAN_DIR}" "${RH_OSWAN_DIR}/cpu"
                           REQUIRES retro-go)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -O3 -Wno-error=stringop-truncation -Wno-error=format-overflow
        -Wno-implicit-fallthrough -Wno-unused-but-set-variable
        -Wno-unused-variable)
else()
    idf_component_register()
endif()
