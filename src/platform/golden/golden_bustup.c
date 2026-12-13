#include "golden_bustup.h"
#include "p4pc/hostmath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Bust-up converter: docs/golden_mode/specs/re/bustup-golden-vs-ps2.md section 5, reference tests/golden_bustup.py (golden_body_to_ps2). */

enum { SRC = 1024, DW = 512, DH = 256, STRIP_DH = 64, STRIP_SRC_H = 256, STRIP_DEST_ROW0 = 62, STRIP_SRC_ROW0 = 200, TMX_HEADER = 0x40, ALPHA_OPAQUE = 0x80, COLOURS = 255 };

static int refuse(char *reason, size_t capacity, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", text);
    return -1;
}
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static void wr16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

/* Per character id: scale in ten-thousandths, x and y offset of the PS2 canvas (the fit of the specification, 47 characters). */
static const struct { uint8_t id; uint16_t s; int16_t tx, ty; } transforms[] = {
    {2, 3825, 80, -31}, {3, 4125, 56, -55}, {4, 4025, 56, -46}, {5, 3950, 58, -38}, {6, 3925, 72, -38}, {7, 3975, 58, -42}, {8, 3975, 51, -42},
    {9, 4175, 52, -51}, {10, 3950, 39, -40}, {11, 3950, 62, -40}, {12, 3925, 58, -38}, {13, 4000, 44, -30}, {14, 3975, 59, -42}, {15, 3950, 59, -35},
    {16, 3875, 49, -35}, {17, 3925, 44, -35}, {18, 3950, 54, -40}, {19, 3725, 75, -23}, {20, 3950, 69, -40}, {21, 3950, 57, -40}, {22, 3950, 49, -40},
    {23, 3825, 66, -23}, {24, 4025, 56, -45}, {25, 3925, 54, -33}, {26, 4000, 58, -37}, {28, 3925, 51, -31}, {29, 4025, 39, -46}, {30, 4025, 51, -46},
    {31, 3800, 50, -29}, {32, 4000, 40, -33}, {33, 4000, 57, -41}, {34, 3950, 43, -40}, {35, 3825, 80, -31}, {36, 4200, 53, -59}, {37, 4000, 57, -44},
    {38, 3950, 59, -38}, {39, 3950, 71, -40}, {40, 3975, 58, -42}, {41, 3950, 46, -35}, {42, 3950, 59, -35}, {43, 4025, 57, -44}, {44, 3925, 58, -38},
    {45, 3950, 58, -35}, {46, 4125, 33, -53}, {47, 4025, 64, -33}, {48, 3975, 61, -58}, {50, 4200, 62, -59}};

void p4_golden_bustup_transform(unsigned character, double *scale, int *tx, int *ty)
{
    *scale = 0.395; *tx = 57; *ty = -40;
    for (size_t i = 0; i < sizeof transforms / sizeof transforms[0]; ++i)
        if (transforms[i].id == character) {
            *scale = transforms[i].s / 10000.0; *tx = transforms[i].tx; *ty = transforms[i].ty;
            return;
        }
}

/* ---- the body placed on the PS2 canvas ---------------------------------------------------------------------------------------------------------------- */

typedef struct Px { uint8_t r, g, b, a; } Px;

/* Bilinear sample at (x, y) in source pixel centres, premultiplied by a / 0x80 (alpha capped at 1), transparent outside the source. */
static void sample(const uint8_t *src, int src_h, double x, double y, double out[4])
{
    out[0] = out[1] = out[2] = out[3] = 0.0;
    if (x < -0.5 || y < -0.5 || x > SRC - 0.5 || y > src_h - 0.5) return;
    const double fx0 = floor(x), fy0 = floor(y);
    const int x0 = (int)fx0, y0 = (int)fy0;
    const double fx = x - fx0, fy = y - fy0;
    for (int dy = 0; dy < 2; ++dy)
        for (int dx = 0; dx < 2; ++dx) {
            int xx = x0 + dx, yy = y0 + dy;
            xx = xx < 0 ? 0 : xx > SRC - 1 ? SRC - 1 : xx;
            yy = yy < 0 ? 0 : yy > src_h - 1 ? src_h - 1 : yy;
            const uint8_t *p = src + 4 * ((size_t)yy * SRC + (size_t)xx);
            const double w = (dx ? fx : 1.0 - fx) * (dy ? fy : 1.0 - fy);
            double a = p[3] / (double)ALPHA_OPAQUE;
            if (a > 1.0) a = 1.0;
            out[0] += p[0] * a * w; out[1] += p[1] * a * w; out[2] += p[2] * a * w; out[3] += a * w;
        }
}
static unsigned rnd(double v, unsigned limit)
{
    if (v <= 0.0) return 0;
    const double r = nearbyint(v);                                        /* half to even like the reference (the caller holds the host rounding mode) */
    return r > (double)limit ? limit : (unsigned)r;
}
/* dest_row0 / src_row0: the strip of docs/golden_mode/specs/re/bustup-strip-golden-vs-ps2.md (PS2 row 62 of the body canvas, 200 Golden texels below the body top); 0, 0 for the body */
static void place(const uint8_t *src, int src_h, double s, int tx, int ty, int dest_row0, int src_row0, int dest_h, Px *out)
{
    const double inv = 1.0 / s;
    for (int Y = 0; Y < dest_h; ++Y)
        for (int X = 0; X < DW; ++X) {
            double acc[4] = {0, 0, 0, 0};
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    double p[4];
                    sample(src, src_h, (X + (i + 0.5) / 2 - tx) * inv - 0.5, (dest_row0 + Y + (j + 0.5) / 2 - ty) * inv - src_row0 - 0.5, p);
                    for (int k = 0; k < 4; ++k) acc[k] += p[k];
                }
            const double a = acc[3] / 4.0;
            Px *o = &out[Y * DW + X];
            if (a <= 0.0) { o->r = o->g = o->b = o->a = 0; continue; }
            o->r = (uint8_t)rnd(acc[0] / 4.0 / a, 255); o->g = (uint8_t)rnd(acc[1] / 4.0 / a, 255); o->b = (uint8_t)rnd(acc[2] / 4.0 / a, 255);
            o->a = (uint8_t)rnd(a * ALPHA_OPAQUE, ALPHA_OPAQUE);
        }
}

/* ---- median cut (stable counting sort per channel, so the palette is the same on every host) ------------------------------------------------------------ */

typedef struct Box { uint32_t first, count; } Box;
static unsigned channel(const Px *p, int c) { return c == 0 ? p->r : c == 1 ? p->g : c == 2 ? p->b : p->a; }
static unsigned half_even_div(uint64_t sum, uint32_t n)
{
    const uint64_t q = sum / n, r = sum % n;
    return (unsigned)(2 * r > n ? q + 1 : 2 * r == n ? q + (q & 1) : q);
}
static int quantize(const Px *px, size_t total, uint8_t *idx, Px palette[256], char *reason, size_t capacity)
{
    uint32_t *order = malloc(total * sizeof *order), *tmp = malloc(total * sizeof *tmp);
    if (!order || !tmp) { free(order); free(tmp); return refuse(reason, capacity, "out of memory"); }
    uint32_t opaque = 0;
    for (size_t i = 0; i < total; ++i) if (px[i].a) order[opaque++] = (uint32_t)i;
    Box boxes[COLOURS];
    unsigned nbox = 0;
    if (opaque) { boxes[0].first = 0; boxes[0].count = opaque; nbox = 1; }
    while (nbox < COLOURS) {
        double best = -1.0;
        int bi = -1, bc = 0;
        for (unsigned b = 0; b < nbox; ++b) {
            if (boxes[b].count < 2) continue;
            for (int c = 0; c < 4; ++c) {
                unsigned lo = 255, hi = 0;
                for (uint32_t k = 0; k < boxes[b].count; ++k) {
                    const unsigned v = channel(&px[order[boxes[b].first + k]], c);
                    if (v < lo) lo = v;
                    if (v > hi) hi = v;
                }
                const double score = (double)(hi - lo) * sqrt((double)boxes[b].count);
                if (score > best) { best = score; bi = (int)b; bc = c; }
            }
        }
        if (bi < 0 || best <= 0.0) break;
        const Box box = boxes[bi];
        uint32_t counts[256];
        memset(counts, 0, sizeof counts);
        for (uint32_t k = 0; k < box.count; ++k) ++counts[channel(&px[order[box.first + k]], bc)];
        uint32_t start[256], run = 0;
        for (int v = 0; v < 256; ++v) { start[v] = run; run += counts[v]; }
        for (uint32_t k = 0; k < box.count; ++k) {
            const uint32_t pixel = order[box.first + k];
            tmp[start[channel(&px[pixel], bc)]++] = pixel;
        }
        memcpy(order + box.first, tmp, (size_t)box.count * sizeof *tmp);
        /* the box leaves its place and its two halves go to the end (the order of the reference) */
        memmove(&boxes[bi], &boxes[bi + 1], (size_t)(nbox - (unsigned)bi - 1) * sizeof boxes[0]);
        --nbox;
        const uint32_t mid = box.count / 2;
        boxes[nbox].first = box.first; boxes[nbox].count = mid; ++nbox;
        boxes[nbox].first = box.first + mid; boxes[nbox].count = box.count - mid; ++nbox;
    }
    memset(palette, 0, 256 * sizeof palette[0]);
    for (unsigned b = 0; b < nbox; ++b) {
        uint64_t sum[4] = {0, 0, 0, 0};
        for (uint32_t k = 0; k < boxes[b].count; ++k) {
            const Px *p = &px[order[boxes[b].first + k]];
            sum[0] += p->r; sum[1] += p->g; sum[2] += p->b; sum[3] += p->a;
        }
        Px *e = &palette[1 + b];
        e->r = (uint8_t)half_even_div(sum[0], boxes[b].count); e->g = (uint8_t)half_even_div(sum[1], boxes[b].count);
        e->b = (uint8_t)half_even_div(sum[2], boxes[b].count);
        const unsigned a = half_even_div(sum[3], boxes[b].count);
        e->a = (uint8_t)(a > ALPHA_OPAQUE ? ALPHA_OPAQUE : a);
    }
    for (size_t i = 0; i < total; ++i) {
        if (!px[i].a) { idx[i] = 0; continue; }
        int64_t best = INT64_C(1) << 60;                                 /* long is 32 bits on Windows */
        unsigned bi = 0;
        for (unsigned b = 0; b < nbox; ++b) {
            /* the palette of the reference holds the box averages; the distance is on the unclamped average (alpha never exceeds 0x80 here) */
            const Px *q = &palette[1 + b];
            const int64_t dr = (int64_t)px[i].r - q->r, dg = (int64_t)px[i].g - q->g, db = (int64_t)px[i].b - q->b, da = (int64_t)px[i].a - q->a;
            const int64_t d = dr * dr + dg * dg + db * db + 2 * da * da;
            if (d < best) { best = d; bi = b; }
        }
        idx[i] = (uint8_t)(1 + bi);
    }
    free(order); free(tmp);
    return 0;
}

/* ---- containers --------------------------------------------------------------------------------------------------------------------------------------- */

static unsigned clut_swizzle(unsigned i) { return (i & 0xE7u) | ((i & 0x08u) << 1) | ((i & 0x10u) >> 1); }

/* One 8-bit TMX0 (CLUT in CSM1 order) from placed pixels, written at t (which holds tmx_total bytes). */
static int write_tmx8(const Px *px, int w, int h, uint8_t *t, char *reason, size_t capacity)
{
    const size_t total = (size_t)w * (size_t)h, tmx_total = TMX_HEADER + 1024 + total;
    uint8_t *idx = malloc(total);
    Px palette[256];
    if (!idx) return refuse(reason, capacity, "out of memory");
    if (quantize(px, total, idx, palette, reason, capacity)) { free(idx); return -1; }
    wr16(t, 2); wr16(t + 2, 0); wr32(t + 4, (uint32_t)tmx_total);
    memcpy(t + 8, "TMX0", 4);
    t[0x10] = 1; t[0x11] = 0; wr16(t + 0x12, (unsigned)w); wr16(t + 0x14, (unsigned)h); t[0x16] = 0x13; t[0x17] = 0;
    t[0x1B] = 0xFF;
    for (unsigned i = 0; i < 256; ++i) {
        uint8_t *e = t + TMX_HEADER + 4 * clut_swizzle(i);
        e[0] = palette[i].r; e[1] = palette[i].g; e[2] = palette[i].b; e[3] = palette[i].a;
    }
    memcpy(t + TMX_HEADER + 1024, idx, total);
    free(idx);
    return 0;
}

int p4_golden_bustup_to_ps2(const uint8_t *bin, size_t size, unsigned character, const char *suffix, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!bin || !out || !out_size || !suffix || !*suffix || strlen(suffix) > 100) return refuse(reason, capacity, "no input or output");
    if (size < 4) return refuse(reason, capacity, "bust-up: too small");
    /* PAK v2: u32 count, then {name[32], u32 size, payload} without padding; the body is the first member named b*.tmx, the blink strip the first named m*.tmx */
    const uint32_t count = rd32(bin);
    size_t at = 4;
    const uint8_t *tmx = NULL, *strip = NULL;
    size_t tmx_size = 0, strip_size = 0;
    for (uint32_t i = 0; i < count && i < 8; ++i) {
        if (at > size || size - at < 36) return refuse(reason, capacity, "bust-up: member header span");
        const uint8_t *name = bin + at;
        const uint32_t member = rd32(bin + at + 32);
        at += 36;
        if (member > size - at) return refuse(reason, capacity, "bust-up: member span");
        if (!tmx && name[0] == 'b') { tmx = bin + at; tmx_size = member; }
        else if (!strip && name[0] == 'm') { strip = bin + at; strip_size = member; }
        at += member;
    }
    if (!tmx) return refuse(reason, capacity, "bust-up: no body member");
    if (tmx_size < TMX_HEADER || memcmp(tmx + 8, "TMX0", 4)) return refuse(reason, capacity, "bust-up: body is not TMX0");
    if (tmx[0x10] != 0 || rd16(tmx + 0x12) != SRC || rd16(tmx + 0x14) != SRC || tmx[0x16] != 0 || tmx_size != TMX_HEADER + (size_t)4 * SRC * SRC) return 1;   /* not a 1024 x 1024 RGBA32 body */
    /* the blink strip (1024 x 256 RGBA32 like all but a few Golden files) is converted with the body's transform; any other shape leaves the portrait body-only */
    if (strip && !(strip_size == TMX_HEADER + (size_t)4 * SRC * STRIP_SRC_H && !memcmp(strip + 8, "TMX0", 4) && strip[0x10] == 0 && rd16(strip + 0x12) == SRC &&
                   rd16(strip + 0x14) == STRIP_SRC_H && strip[0x16] == 0)) strip = NULL;
    double s;
    int tx, ty;
    const unsigned csr = p4pc_fpu_host_enter();
    p4_golden_bustup_transform(character, &s, &tx, &ty);
    Px *px = malloc((size_t)DW * DH * sizeof *px);
    Px *spx = strip ? malloc((size_t)DW * STRIP_DH * sizeof *spx) : NULL;
    int result = -1;
    if (!px || (strip && !spx)) { refuse(reason, capacity, "out of memory"); goto done; }
    place(tmx + TMX_HEADER, SRC, s, tx, ty, 0, 0, DH, px);
    if (strip) place(strip + TMX_HEADER, STRIP_SRC_H, s, tx, ty, STRIP_DEST_ROW0, STRIP_SRC_ROW0, STRIP_DH, spx);
    {
        /* PAK v1 BIN: {name[252], u32 size, payload padded to 64} per member and a zero header: the body, then (when Golden has a strip) the 512 x 64 blink strip: 166,784 bytes */
        const size_t body_total = TMX_HEADER + 1024 + (size_t)DW * DH, body_padded = (body_total + 63) / 64 * 64;
        const size_t strip_total = TMX_HEADER + 1024 + (size_t)DW * STRIP_DH, strip_padded = (strip_total + 63) / 64 * 64;
        const size_t file = 256 + body_padded + (strip ? 256 + strip_padded : 0) + 256;
        uint8_t *pack = calloc(1, file);
        char name[256];
        if (!pack) { refuse(reason, capacity, "out of memory"); goto done; }
        snprintf(name, sizeof name, "b%s.tmx", suffix);
        memcpy(pack, name, strlen(name));
        wr32(pack + 252, (uint32_t)body_total);
        if (write_tmx8(px, DW, DH, pack + 256, reason, capacity)) { free(pack); goto done; }
        if (strip) {
            uint8_t *header = pack + 256 + body_padded;
            snprintf(name, sizeof name, "m%s.tmx", suffix);
            memcpy(header, name, strlen(name));
            wr32(header + 252, (uint32_t)strip_total);
            if (write_tmx8(spx, DW, STRIP_DH, header + 256, reason, capacity)) { free(pack); goto done; }
        }
        *out = pack; *out_size = file;
        result = 0;
    }
done:
    free(px); free(spx);
    p4pc_fpu_host_leave(csr);
    return result;
}
