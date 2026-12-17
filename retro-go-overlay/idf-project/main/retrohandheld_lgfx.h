#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t rh_lgfx_init(void);
void rh_lgfx_deinit(void);
esp_err_t rh_lgfx_set_window(int left, int top, int width, int height);
esp_err_t rh_lgfx_write_pixels(const uint16_t *pixels, size_t count);
void rh_lgfx_sync(void);

#ifdef __cplusplus
}
#endif
