# Compile-test the pinned Retro-Go component in CI; hardware drivers remain uninitialized.
# The compile-only upstream target is NOT the handheld's confirmed pinout.
set(RG_PROJECT_APP "retrohandheld-ci")
set(RG_PROJECT_VER "ci")

idf_component_register(SRCS "app_main.c"
                    INCLUDE_DIRS "."
                    REQUIRES retro-go)
