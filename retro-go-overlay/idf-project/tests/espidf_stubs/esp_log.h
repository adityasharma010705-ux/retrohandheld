#pragma once
#include <stdarg.h>
#include "esp_err.h"

static inline const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "ESP_ERR_STUB";
}

static inline void rh_test_log(const char *tag, const char *format, ...)
{
    (void)tag;
    (void)format;
}

#define ESP_LOGE(tag, ...) rh_test_log(tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) rh_test_log(tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) rh_test_log(tag, __VA_ARGS__)
#define ESP_LOGD(tag, ...) rh_test_log(tag, __VA_ARGS__)
