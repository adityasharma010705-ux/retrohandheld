#pragma once
#include <stddef.h>
#define MALLOC_CAP_DMA 1
void *heap_caps_malloc(size_t size, unsigned caps);
void heap_caps_free(void *ptr);
