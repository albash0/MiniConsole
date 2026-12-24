#pragma once
#include <stdlib.h>
#include <esp_heap_caps.h>
static inline void *mini_snes_malloc(size_t bytes) {
  return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}
static inline void *mini_snes_calloc(size_t n, size_t bytes) {
  return heap_caps_calloc(n, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}
#define malloc(n) mini_snes_malloc(n)
#define calloc(n,b) mini_snes_calloc(n,b)
