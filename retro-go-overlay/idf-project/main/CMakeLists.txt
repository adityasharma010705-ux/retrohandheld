# Compile-test the pinned Retro-Go component in CI; hardware drivers remain uninitialized.
# The compile-only upstream target is NOT the handheld's confirmed pinout.
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")

set(RG_COMPONENT_DIR "${CMAKE_CURRENT_LIST_DIR}/../components/retro-go-upstream/components/retro-go")
set(RH_INPUT_SOURCES "input_mapper.c" "joystick_mapper.c" "controller_state.c" "controller_polling.c" "controller_repeat.c" "controller_debounce.c" "controller_input.c" "controller_runtime.c" "launcher_controller.c" "rom_catalog.c" "ili9488_spi.c" "ili9488_spi_espidf.c")
if(EXISTS "${RG_COMPONENT_DIR}/CMakeLists.txt")
    idf_component_register(SRCS "app_main.c" "launcher.c" "ui_renderer.c" ${RH_INPUT_SOURCES}
                         INCLUDE_DIRS "."
                         REQUIRES driver spi_flash retro-go)
else()
    # Standalone scaffold CI compiles all portable input logic without upstream.
    idf_component_register(SRCS "app_main.c" "launcher.c" ${RH_INPUT_SOURCES}
                            INCLUDE_DIRS "."
                            REQUIRES driver spi_flash)
endif()
