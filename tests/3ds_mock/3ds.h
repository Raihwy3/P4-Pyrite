#pragma once
#define SYSCLOCK_ARM11 268111856u
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;
#define GX_CMDLIST_FLUSH 1
static inline uint64_t svcGetSystemTick(void) { static uint64_t n; return ++n; }
#define GFX_TOP 0
#define GFX_LEFT 0
#define GX_TRANSFER_FLIP_VERT(x) 0
#define GX_TRANSFER_OUT_TILED(x) 0
#define GX_TRANSFER_RAW_COPY(x) 0
#define GX_TRANSFER_IN_FORMAT(x) 0
#define GX_TRANSFER_OUT_FORMAT(x) 0
#define GX_TRANSFER_SCALING(x) 0
#define GX_TRANSFER_FMT_RGBA8 0
#define GX_TRANSFER_FMT_RGB8 0
#define GX_TRANSFER_SCALE_NO 0
static inline void *linearAlloc(size_t n) { return malloc(n); }
static inline void linearFree(void *p) { free(p); }
static inline void GSPGPU_FlushDataCache(void *p,u32 n) { (void)p;(void)n; }
