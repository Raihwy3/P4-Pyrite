#pragma once
#define SYSCLOCK_ARM11 268111856u
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int32_t s32;typedef int64_t s64;typedef int32_t Result;
#define R_SUCCEEDED(res) ((res) >= 0)
#define R_FAILED(res) ((res) < 0)
#define GX_CMDLIST_FLUSH 1
static inline uint64_t svcGetSystemTick(void) { static uint64_t n; return ++n; }
static inline Result svcGetSystemInfo(s64 *out, u32 type, s32 param) { (void)type;(void)param;if(out)*out=0;return 0; }
#define GFX_TOP 0
#define GFX_BOTTOM 1
#define GFX_LEFT 0
#define GFX_RIGHT 1
#define CFG_MODEL_2DS 3
#define CFG_MODEL_N2DSXL 5
#define GX_TRANSFER_FLIP_VERT(x) 0
#define GX_TRANSFER_OUT_TILED(x) 0
#define GX_TRANSFER_RAW_COPY(x) 0
#define GX_TRANSFER_IN_FORMAT(x) 0
#define GX_TRANSFER_OUT_FORMAT(x) 0
#define GX_TRANSFER_SCALING(x) 0
#define GX_TRANSFER_FMT_RGBA8 0
#define GX_TRANSFER_FMT_RGB8 0
#define GX_TRANSFER_SCALE_NO 0
#define GX_TRANSFER_SCALE_XY 1
#define GX_BUFFER_DIM(w,h) (((u32)(h)<<16)|(u32)(w))
#define GPUREG_TEXUNIT_CONFIG 0x0080
static inline Result cfguInit(void) { return 0; }
static inline Result CFGU_GetSystemModel(u8 *model) { if(model)*model=CFG_MODEL_N2DSXL; return 0; }
static inline void cfguExit(void) {}
static inline void gfxSetWide(bool enable) { (void)enable; }
static inline void gfxSet3D(bool enable) { (void)enable; }
static inline float osGet3DSliderState(void) { return 0.0f; }
static inline u8 *gfxGetFramebuffer(int screen, int side, u16 *w, u16 *h) {
 static u8 fb[400*240*4]; (void)screen;(void)side;if(w)*w=240;if(h)*h=400;return fb;
}
static inline void gfxScreenSwapBuffers(int screen, bool stereo) { (void)screen;(void)stereo; }
static inline void *linearAlloc(size_t n) { return malloc(n); }
static inline void linearFree(void *p) { free(p); }
static inline u32 linearSpaceFree(void) { return 16u * 1024u * 1024u; }
static inline void *vramAlloc(size_t n) { return malloc(n); }
static inline void vramFree(void *p) { free(p); }
static inline u32 vramSpaceFree(void) { return 4u * 1024u * 1024u; }
static inline u32 osConvertVirtToPhys(const void *p) {
 return p ? (0x18000000u + (u32)((uintptr_t)p & 0x07ffffffu)) : 0u;
}
static inline void GSPGPU_FlushDataCache(void *p,u32 n) { (void)p;(void)n; }
static inline Result GX_TextureCopy(u32 *inadr, u32 indim, u32 *outadr, u32 outdim, u32 size, u32 flags) {
 (void)indim;(void)outdim;(void)flags; if(inadr && outadr && size) memcpy(outadr, inadr, size); return 0;
}
static inline void GPUCMD_GetBuffer(u32 **adr, u32 *size, u32 *offset) {
 if(adr)*adr=NULL; if(size)*size=0x40000u; if(offset)*offset=0;
}
static inline void GPUCMD_AddMaskedWrite(u32 reg, u32 mask, u32 val) { (void)reg;(void)mask;(void)val; }
