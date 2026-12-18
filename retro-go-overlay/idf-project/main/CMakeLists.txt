# Compile-test the pinned Retro-Go custom target; runtime activation remains hardware-gated.
set(RG_PROJECT_APP "retro-core")
set(RG_PROJECT_VER "ci")

set(RG_UPSTREAM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../components/retro-go-upstream")
set(RG_COMPONENT_DIR "${RG_UPSTREAM_ROOT}/components/retro-go")
set(RG_CORE_MAIN "${RG_UPSTREAM_ROOT}/retro-core/main")
set(RG_LAUNCHER_MAIN "${RG_UPSTREAM_ROOT}/launcher/main")
set(RH_TARGET_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../target/retrohandheld")
set(RH_INPUT_SOURCES "input_mapper.c" "joystick_mapper.c" "controller_state.c" "controller_polling.c" "controller_repeat.c" "controller_debounce.c" "controller_input.c" "controller_runtime.c" "launcher_controller.c" "rom_catalog.c" "button_matrix.c" "sd_card_config.c" "launcher_rom_catalog.c" "storage_service.c" "button_matrix_espidf.c" "direct_buttons_espidf.c" "pcf8574_espidf.c" "pcf8574_button_map.c" "max98357_i2s_espidf.c" "joystick_adc_espidf.c" "joystick_axes.c" "controller_runtime_dual.c" "retrohandheld_input_adapter.c" "retrohandheld_input_map.c")
if(EXISTS "${RG_COMPONENT_DIR}/CMakeLists.txt")
    # The custom Retro-Go component compiles the ILI9488 core/adapter from its drivers/display directory.
    idf_component_register(SRCS "app_main.c" "retrohandheld_boot.c" "retrohandheld_core_dispatch.c" "launcher.c" "ui_renderer.c" "sd_card_spi_espidf.c"
                         "${RG_CORE_MAIN}/main_gbc.c" "${RG_CORE_MAIN}/main_nes.c"
                         "${RG_CORE_MAIN}/main_sms.c" "${RG_CORE_MAIN}/main_pce.c"
                         "${RG_CORE_MAIN}/main_gw.c" "${RG_CORE_MAIN}/main_snes.c" "${RG_CORE_MAIN}/main_lynx.cpp"
                         "${CMAKE_CURRENT_LIST_DIR}/../components/retro-go-gba/gbsp/main/main.c"
                         "${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/ngp/main/main.c"
                         "${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/oswan/main/main.c"
                         "${RG_UPSTREAM_ROOT}/gwenesis/main/main.c"
                         "${RG_UPSTREAM_ROOT}/fmsx/main/main.c"
                         "${RG_LAUNCHER_MAIN}/main.c" "${RG_LAUNCHER_MAIN}/applications.c"
                         "${RG_LAUNCHER_MAIN}/bookmarks.c" "${RG_LAUNCHER_MAIN}/browser.c"
                         "${RG_LAUNCHER_MAIN}/gui.c" "${RG_LAUNCHER_MAIN}/images.c"
                         ${RH_INPUT_SOURCES}
                         INCLUDE_DIRS "." "${RG_CORE_MAIN}" "${RG_LAUNCHER_MAIN}" "${RH_TARGET_INCLUDE_DIR}"
                                       "${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/components/race"
                                       "${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/components/oswan"
                                       "${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/components/oswan/cpu"
                                       "${RG_UPSTREAM_ROOT}/gwenesis/components/gwenesis"
                                       "${RG_UPSTREAM_ROOT}/fmsx/components/fmsx"
                                       "${RG_UPSTREAM_ROOT}/fmsx/components/fmsx/src/EMULib"
                                       "${RG_UPSTREAM_ROOT}/fmsx/components/fmsx/src/fMSX"
                                       "${RG_UPSTREAM_ROOT}/fmsx/components/fmsx/src/Z80"
                         REQUIRES driver esp_adc esp_timer spi_flash fatfs sdmmc retro-go gnuboy nofrendo smsplus pce-go handy gw-emulator snes9x gbsp-libretro xjit retrohandheld-race retrohandheld-oswan gwenesis fmsx)
    # Compile the real upstream launcher, but keep app_main() under our guarded entry point.
    set_source_files_properties("${RG_LAUNCHER_MAIN}/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_retro_go_launcher_app_main")
    set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/../components/retro-go-gba/gbsp/main/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_gba_app_main")
    set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/ngp/main/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_ngp_app_main")
    set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/../components/retrohandheld-extra/oswan/main/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_ws_app_main")
    set_source_files_properties("${RG_UPSTREAM_ROOT}/gwenesis/main/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_genesis_app_main")
    set_source_files_properties("${RG_UPSTREAM_ROOT}/fmsx/main/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=rh_msx_app_main")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RETRO_GO=1 RG_TARGET_RETROHANDHELD=1)
else()
    # Standalone scaffold CI compiles the portable driver locally without upstream.
    idf_component_register(SRCS "app_main.c" "launcher.c" ${RH_INPUT_SOURCES}
                            "ili9488_spi.c" "ili9488_spi_espidf.c" "xpt2046_spi_espidf.c" "sd_card_spi_espidf.c"
                            INCLUDE_DIRS "." "${RH_TARGET_INCLUDE_DIR}"
                            REQUIRES driver esp_adc esp_timer spi_flash fatfs sdmmc)
endif()
