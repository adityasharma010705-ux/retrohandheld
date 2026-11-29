idf_component_register(SRCS "app_main.c"
                    INCLUDE_DIRS ".")

# Compile-test the pinned Retro-Go component in CI; hardware drivers remain uninitialized.
# The selected upstream target is for compile compatibility only, not this handheld's pinout.
set(RG_BUILD_TARGET RG_TARGET_ESP32_S3_DEVKIT)
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")

idf_component_register(SRCS "app_main.c"
                    INCLUDE_DIRS "."
                    REQUIRES retro-go)
