/* The guest heap uses the retail EE newlib allocator in ee_heap.c. Chunk
 * headers, bins, alignment, splitting, coalescing and reuse use guest words,
 * never host pointer-sized dlmalloc metadata. RW retains its matched chkmem
 * wrapper and original checked-header/backpointer layout above that heap.
 *
 * overrides/00100230.c supplies the mapped EE arena. Only the sbrk syscall
 * boundary is modeled here; all allocator decisions are the original code. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "p4pc/os.h"
#include "p4pc/guest.h"
#include "p4pc/gmem.h"
#include "p4pc/platform.h"
#include "p4pc/ps2_libc.h"
#include "ee_heap.h"

static uint32_t heap_base, heap_end;
static void heap_report_auto(void);
static P4HeapObserver heap_observer;
int p4pc_heap_observer(P4HeapObserver observer)
{
    if (observer && heap_observer && observer!=heap_observer) return -1;
    heap_observer=observer;
    return 0;
}

int32_t p4pc_heap_init(void *base, size_t capacity) {
    if (heap_end != 0) return -1;
    heap_base = P4_H2G(base);
    heap_end = heap_base + (uint32_t)capacity;
    fprintf(stderr, "p4pc: heap_init base=0x%08x end=0x%08x cap=0x%08x\n", heap_base, heap_end, (unsigned)capacity);
    P4_G32(0x0070c5d4u) = heap_base;
    /* Original av_[0..257] initializer: 128 self-linked bins and top. */
    P4_G32(0x00710080u) = P4_G32(0x00710084u) = 0;
    for (uint32_t i = 0; i < 128; ++i) {
        uint32_t bin = 0x00710080u + 8u * i;
        P4_G32(bin + 8u) = P4_G32(bin + 12u) = bin;
    }
    memset(P4_G2H(0x00710488u), 0, 0x58);
    P4_G32(0x00710488u) = 0x20000u; /* trim threshold */
    P4_G32(0x00710498u) = UINT32_MAX; /* no sbrk region yet */
    return 0;
}

int p4pc_heap_guest_span(uint32_t *begin, uint32_t *end) {
    if (begin == NULL || end == NULL || heap_base == 0 || heap_end <= heap_base)
        return -1;
    *begin = heap_base;
    *end = heap_end;
    return 0;
}

/* Diagnostic (P4PC_GOLDEN_BF_TRACE): bytes between the heap base and the current break (the high-water of the retail heap, fragmentation included), and the capacity. */
uint32_t p4pc_heap_break_used(uint32_t *capacity) {
    if (capacity) *capacity = heap_end - heap_base;
    return heap_end ? P4_G32(0x0070c5d4u) - heap_base : 0;
}

static uint32_t heap_reent(void) {
    if (heap_end == 0) {
        fprintf(stderr, "p4pc: heap used before p4pc_heap_init\n");
        abort();
    }
    return P4_G32(0x00710070u);
}

/* Retail 00421ee0: old break is returned, addition is EE-width, only the
 * syscall-reported upper heap boundary is compared, and ENOMEM is guest errno. */
uint64_t p4pc_ee_heap_sbrk(int32_t increment) {
    uint32_t old = P4_G32(0x0070c5d4u);
    uint32_t next = old + (uint32_t)increment;
    if (next > heap_end) {
        P4_G32(heap_reent()) = 12;
        return UINT64_MAX;
    }
    P4_G32(0x0070c5d4u) = next;
    heap_report_auto();
    return (uint64_t)(int64_t)(int32_t)old;
}


/* ---- overflow arena (Golden mode) -------------------------------------------------------------------------------------------------------------------
 * The retail EE heap is the PS2's 22 MB. Golden's models, textures and scripts are larger than the PS2's, and the native model builders keep their vertex data in
 * guest memory, so a Golden scene can exhaust it (the allocator then returns 0 and the game dereferences it). When the loader enables the arena
 * (p4pc_heap_overflow_enable, Golden mode only), an allocation the retail allocator cannot satisfy is taken from a host block mapped as a guest window at
 * P4PC_OVF_GUEST instead; the retail allocator keeps every request it can satisfy, so PS2 mode and the allocation pattern of a scene that fits are unchanged. A boundary-tag
 * first-fit allocator: 16-byte header {prev size, size | used, -, usable + 4 (the word the heap observer reads at p - 4)}, 16-byte aligned payload. */
#ifdef P4_GUEST64
#define P4PC_OVF_GUEST 0x20000000u
typedef struct OvfBlock { uint32_t prev, size, pad, usable4; } OvfBlock;
static uint8_t *ovf_host;
static size_t ovf_bytes;
static size_t ovf_used_peak, ovf_used;
static size_t ovf_blocks, ovf_blocks_peak, ovf_biggest_peak, ovf_last_report, ovf_alloc_total;   /* diagnostics (P4PC_HEAP_REPORT) */
static OvfBlock *ovf_at(size_t off) { return (OvfBlock *)(ovf_host + off); }
/* An extra range that counts as asset memory (guest.c): the overflow arena, a guest window. Declared here, not in guest.h, which every decomp unit includes. */
extern int (*p4_guest_asset_extra)(const void *pointer, size_t size);
static int ovf_contains(const void *p, size_t size);
int p4pc_heap_overflow_enable(size_t bytes) {
    if (ovf_host || bytes < 65536u) return -1;
    bytes &= ~(size_t)15;
    ovf_host = malloc(bytes);
    if (!ovf_host) return -1;
    ovf_bytes = bytes;
    OvfBlock *first = ovf_at(0);
    first->prev = 0; first->size = (uint32_t)bytes; first->pad = 0; first->usable4 = (uint32_t)bytes - 16u + 4u;
    p4_guest_window(P4PC_OVF_GUEST, ovf_host, bytes);
    p4_guest_asset_extra = ovf_contains;
    fprintf(stderr, "p4pc: guest heap overflow arena enabled: %u MiB at guest 0x%08x (Golden mode)\n", (unsigned)(bytes >> 20), (unsigned)P4PC_OVF_GUEST);
    return 0;
}
static int ovf_contains(const void *p, size_t size) {
    return ovf_host && (const uint8_t *)p >= ovf_host && (const uint8_t *)p + size <= ovf_host + ovf_bytes && size;
}
static int ovf_owns(const void *p) {
    return ovf_host && (const uint8_t *)p > ovf_host && (const uint8_t *)p < ovf_host + ovf_bytes;
}
static void ovf_trace(const char *op, const void *p, size_t usable) {   /* P4PC_HEAP_TRACE_ARENA=min: every arena block of at least min bytes */
    static long min = -2;
    if (min == -2) { const char *e = getenv("P4PC_HEAP_TRACE_ARENA"); min = e && *e ? atol(e) : -1; }
    if (min >= 0 && usable >= (size_t)min) fprintf(stderr, "p4pc: arena %s 0x%08x %zu bytes%c", op, (unsigned)(P4PC_OVF_GUEST + (size_t)((const uint8_t *)p - ovf_host)), usable, 10);
}
static void *ovf_alloc(size_t n) {
    if (!ovf_host || n == 0 || n > ovf_bytes) return NULL;
    const size_t need = (n + 15u) / 16u * 16u + 16u;
    for (size_t off = 0; off < ovf_bytes;) {
        OvfBlock *b = ovf_at(off);
        const size_t size = b->size & ~1u;
        if (!(b->size & 1u) && size >= need) {
            if (size - need >= 48u) {                                            /* split: the tail stays free */
                OvfBlock *rest = ovf_at(off + need);
                rest->prev = (uint32_t)need; rest->size = (uint32_t)(size - need); rest->pad = 0; rest->usable4 = (uint32_t)(size - need) - 16u + 4u;
                if (off + size < ovf_bytes) ovf_at(off + size)->prev = (uint32_t)(size - need);
                b->size = (uint32_t)need | 1u; b->usable4 = (uint32_t)need - 16u + 4u;
            } else b->size = (uint32_t)size | 1u;
            ovf_used += b->size & ~1u;
            ++ovf_blocks; ++ovf_alloc_total; if (ovf_blocks > ovf_blocks_peak) ovf_blocks_peak = ovf_blocks; if ((b->size & ~1u) - 16u > ovf_biggest_peak) ovf_biggest_peak = (b->size & ~1u) - 16u;
            if (ovf_used > ovf_used_peak) { ovf_used_peak = ovf_used; if ((ovf_used_peak >> 20) != ((ovf_used_peak - (b->size & ~1u)) >> 20)) fprintf(stderr, "p4pc: guest heap overflow arena: %u MiB in use\n", (unsigned)(ovf_used_peak >> 20)); }
            heap_report_auto();
            ovf_trace("alloc", (uint8_t *)b + 16, (b->size & ~1u) - 16u);
            return (uint8_t *)b + 16;
        }
        off += size;
    }
    return NULL;
}
static size_t ovf_usable(const void *p) { return (((const OvfBlock *)((const uint8_t *)p - 16))->size & ~1u) - 16u; }
/* Grow an overflow block in place when the block after it is free and big enough (dlmalloc extends a block into a free neighbour or the top; a relocated file keeps its absolute
 * pointers only while it does not move). 1 = the block now holds n bytes. */
static int ovf_grow(void *p, size_t n) {
    const size_t need = (n + 15u) / 16u * 16u + 16u, off = (size_t)((uint8_t *)p - 16 - ovf_host);
    OvfBlock *b = ovf_at(off);
    const size_t size = b->size & ~1u;
    if (need <= size) return 1;
    if (off + size >= ovf_bytes) return 0;
    OvfBlock *next = ovf_at(off + size);
    const size_t next_size = next->size & ~1u;
    if ((next->size & 1u) || size + next_size < need) return 0;
    size_t total = size + next_size;
    if (total - need >= 48u) {                                                   /* split: the tail stays free */
        OvfBlock *rest = ovf_at(off + need);
        rest->prev = (uint32_t)need; rest->size = (uint32_t)(total - need); rest->pad = 0; rest->usable4 = (uint32_t)(total - need) - 16u + 4u;
        if (off + total < ovf_bytes) ovf_at(off + total)->prev = (uint32_t)(total - need);
        total = need;
    } else if (off + total < ovf_bytes) ovf_at(off + total)->prev = (uint32_t)total;
    ovf_used += total - size;
    b->size = (uint32_t)total | 1u; b->usable4 = (uint32_t)total - 16u + 4u;
    if (ovf_used > ovf_used_peak) ovf_used_peak = ovf_used;
    return 1;
}
static void ovf_free(void *p) {
    size_t off = (size_t)((uint8_t *)p - 16 - ovf_host);
    OvfBlock *b = ovf_at(off);
    if (!(b->size & 1u)) return;                                                 /* a double free is ignored */
    ovf_trace("free", p, (b->size & ~1u) - 16u);
    b->size &= ~1u;
    ovf_used -= b->size; if (ovf_blocks) --ovf_blocks;
    size_t size = b->size;
    if (off + size < ovf_bytes && !(ovf_at(off + size)->size & 1u)) {            /* merge with the next free block */
        size += ovf_at(off + size)->size;
        b->size = (uint32_t)size;
    }
    if (off > 0) {                                                               /* merge with the previous free block */
        OvfBlock *prev = ovf_at(off - b->prev);
        if (!(prev->size & 1u)) {
            size += prev->size;
            prev->size = (uint32_t)size;
            b = prev;
            off = (size_t)((uint8_t *)b - ovf_host);
        }
    }
    b->usable4 = (uint32_t)size - 16u + 4u;
    if (off + size < ovf_bytes) ovf_at(off + size)->prev = (uint32_t)size;
    heap_report_auto();
}
#else
/* 32-bit host: no guest windows, no overflow arena. */
static int ovf_contains(const void *p, size_t size);
int p4pc_heap_overflow_enable(size_t bytes) { (void)bytes; return -1; }
static int ovf_owns(const void *p) { (void)p; return 0; }
static void *ovf_alloc(size_t n) { (void)n; return NULL; }
static size_t ovf_usable(const void *p) { (void)p; return 0; }
static int ovf_grow(void *p, size_t n) { (void)p; (void)n; return 0; }
static void ovf_free(void *p) { (void)p; }
static void *ovf_host;
#endif

/* Diagnostic (P4PC_HEAP_REPORT=1; P4PC_GOLDEN_BF_TRACE also enables the throttled tick): the retail EE heap (current break, peak break, capacity) next to the Golden overflow arena
 * (bytes in use now/peak, blocks now/peak, largest block now/peak, largest free block, total allocations). Printed whenever the arena use or the retail break moved by
 * 1 MiB / 512 KiB since the last line, at exit, and by tick() at most every 15 s of wall time, so a witness log carries the numbers between its scene markers. */
static uint32_t rep_break_peak, rep_break_last;
static int rep_enabled = -1;
static int heap_report_on(void) {
    if (rep_enabled < 0) { const char *e = getenv("P4PC_HEAP_REPORT"); rep_enabled = (e && *e && *e != '0') || getenv("P4PC_GOLDEN_BF_TRACE") != NULL; }
    return rep_enabled;
}
static void heap_report_print(const char *tag) {
    uint32_t cap = heap_end - heap_base, brk = heap_end ? P4_G32(0x0070c5d4u) - heap_base : 0;
    if (brk > rep_break_peak) rep_break_peak = brk;
    size_t biggest_now = 0, biggest_free = 0;
#ifdef P4_GUEST64
    for (size_t off = 0; ovf_host && off < ovf_bytes;) {
        OvfBlock *b = ovf_at(off); const size_t size = b->size & ~1u;
        if (!size) break;
        if (b->size & 1u) { if (size - 16u > biggest_now) biggest_now = size - 16u; } else if (size - 16u > biggest_free) biggest_free = size - 16u;
        off += size;
    }
    fprintf(stderr, "p4pc: heap report %s: retail break %u KiB (peak %u) of %u KiB | overflow in use %zu KiB (peak %zu KiB) blocks %zu (peak %zu) largest block %zu KiB (peak %zu KiB) largest free %zu KiB, %zu allocations%c",
            tag, (unsigned)(brk / 1024), (unsigned)(rep_break_peak / 1024), (unsigned)(cap / 1024), ovf_used / 1024, ovf_used_peak / 1024, ovf_blocks, ovf_blocks_peak, biggest_now / 1024, ovf_biggest_peak / 1024, biggest_free / 1024, ovf_alloc_total, 10);
#else
    fprintf(stderr, "p4pc: heap report %s: retail break %u KiB (peak %u) of %u KiB | no overflow arena%c", tag, (unsigned)(brk / 1024), (unsigned)(rep_break_peak / 1024), (unsigned)(cap / 1024), 10);
#endif
    (void)biggest_now; (void)biggest_free;
}
static void heap_report_exit(void) { heap_report_print("exit"); }
static void heap_report_auto(void) {
    if (!heap_report_on()) return;
    static int hooked;
    if (!hooked) { hooked = 1; atexit(heap_report_exit); }
    uint32_t brk = heap_end ? P4_G32(0x0070c5d4u) - heap_base : 0;
    int moved = 0;
#ifdef P4_GUEST64
    moved = (ovf_used > ovf_last_report ? ovf_used - ovf_last_report : ovf_last_report - ovf_used) >= (1u << 20);
    if (moved) ovf_last_report = ovf_used;
#endif
    if (!moved && (brk > rep_break_last ? brk - rep_break_last : rep_break_last - brk) >= (512u << 10)) { moved = 1; rep_break_last = brk; }
    if (moved) heap_report_print("step");
}
void p4pc_heap_report_tick(const char *tag) {
    static unsigned long long last;
    if (!heap_report_on()) return;
    unsigned long long now = (unsigned long long)time(NULL);
    if (now < last + 15u) return;
    last = now; heap_report_print(tag ? tag : "tick");
}

/* Diagnostic (P4PC_HEAP_TRACE=lo-hi): every allocation of lo..hi bytes and the free of the pointers it returned, with the arena/heap place (a record that lands in the
 * wrong place after the guest relocated it). */
static size_t trace_lo, trace_hi; static int trace_on = -1; static uint32_t traced[64];
static int heap_trace_on(void) {
    if (trace_on < 0) { const char *e = getenv("P4PC_HEAP_TRACE"); trace_on = e && sscanf(e, "%zu-%zu", &trace_lo, &trace_hi) == 2; }
    return trace_on;
}
static void heap_trace_alloc(const char *op, void *p, size_t size) {
    if (!heap_trace_on() || size < trace_lo || size > trace_hi || !p) return;
    for (unsigned i = 0; i < 64; ++i) if (!traced[i]) { traced[i] = P4_H2G(p); break; }
    fprintf(stderr, "p4pc: heap trace %s %zu bytes -> 0x%08x (%s)%c", op, size, (unsigned)P4_H2G(p), ovf_owns(p) ? "arena" : "retail", 10);
}
static void heap_trace_free(void *p) {
    if (!trace_on || !p) return;
    for (unsigned i = 0; i < 64; ++i) if (traced[i] == P4_H2G(p)) { traced[i] = 0; fprintf(stderr, "p4pc: heap trace free 0x%08x (%s)%c", (unsigned)P4_H2G(p), ovf_owns(p) ? "arena" : "retail", 10); return; }
}
#ifdef __3DS__
/* Fast O(1) out-of-band 16-byte-aligned allocator inside PS2 guest RAM [heap_base, heap_end).
 * Keeping metadata in host RAM makes the allocator immune to guest overruns and avoids both
 * interpreting MIPS ee_heap.c and O(N) segment-array shifts on every allocation/free. */
#define P4_3DS_MAX_BLOCKS 8192
#define P4_3DS_HASH_SIZE  8192
#define P4_3DS_NUM_BINS   24

typedef struct P43dsSeg {
    uint32_t addr;
    uint32_t size;
    int16_t  phys_prev;
    int16_t  phys_next;
    int16_t  free_prev;
    int16_t  free_next;
    int16_t  hash_next;
    uint8_t  is_free;
    uint8_t  bin;
} P43dsSeg;

static P43dsSeg s_3ds_segs[P4_3DS_MAX_BLOCKS];
static int16_t  s_3ds_hash[P4_3DS_HASH_SIZE];
static int16_t  s_3ds_free_heads[P4_3DS_NUM_BINS];
static uint32_t s_3ds_free_bitmap;
static int16_t  s_3ds_node_free = -1;
static int      s_3ds_node_hwm;
static int      s_3ds_inited;
static int      s_3ds_live_segs;

static inline uint32_t seg_hash(uint32_t addr) {
    return (((addr >> 4) * 2654435761u) >> (32 - 13)) & (P4_3DS_HASH_SIZE - 1);
}

static inline int seg_bin_of(uint32_t sz) {
    uint32_t u = sz >> 4;
    if (u <= 1u) return 0;
    int b = 31 - __builtin_clz(u);
    return b < P4_3DS_NUM_BINS ? b : (P4_3DS_NUM_BINS - 1);
}

static inline int16_t seg_alloc_node(void) {
    if (s_3ds_node_free >= 0) {
        int16_t idx = s_3ds_node_free;
        s_3ds_node_free = s_3ds_segs[idx].phys_next;
        s_3ds_live_segs++;
        return idx;
    }
    if (s_3ds_node_hwm < P4_3DS_MAX_BLOCKS) {
        s_3ds_live_segs++;
        return (int16_t)(s_3ds_node_hwm++);
    }
    return -1;
}

static inline void seg_free_node(int16_t idx) {
    s_3ds_segs[idx].phys_next = s_3ds_node_free;
    s_3ds_node_free = idx;
    s_3ds_live_segs--;
}

static inline void seg_free_insert(int16_t idx) {
    P43dsSeg *s = &s_3ds_segs[idx];
    int b = seg_bin_of(s->size);
    int16_t head = s_3ds_free_heads[b];
    s->is_free = 1;
    s->bin = (uint8_t)b;
    s->free_prev = -1;
    s->free_next = head;
    if (head >= 0) s_3ds_segs[head].free_prev = idx;
    s_3ds_free_heads[b] = idx;
    s_3ds_free_bitmap |= (1u << b);
}

static inline void seg_free_remove(int16_t idx) {
    P43dsSeg *s = &s_3ds_segs[idx];
    int b = s->bin;
    int16_t prv = s->free_prev;
    int16_t nxt = s->free_next;
    if (prv >= 0) s_3ds_segs[prv].free_next = nxt;
    else s_3ds_free_heads[b] = nxt;
    if (nxt >= 0) s_3ds_segs[nxt].free_prev = prv;
    if (s_3ds_free_heads[b] < 0) s_3ds_free_bitmap &= ~(1u << b);
    s->is_free = 0;
}

static inline void seg_hash_insert(int16_t idx) {
    uint32_t h = seg_hash(s_3ds_segs[idx].addr);
    s_3ds_segs[idx].hash_next = s_3ds_hash[h];
    s_3ds_hash[h] = idx;
}

static inline int16_t seg_hash_find(uint32_t addr) {
    int16_t idx = s_3ds_hash[seg_hash(addr)];
    while (idx >= 0) {
        if (s_3ds_segs[idx].addr == addr) return idx;
        idx = s_3ds_segs[idx].hash_next;
    }
    return -1;
}

static inline int16_t seg_hash_remove(uint32_t addr) {
    uint32_t h = seg_hash(addr);
    int16_t prev = -1;
    int16_t idx = s_3ds_hash[h];
    while (idx >= 0) {
        if (s_3ds_segs[idx].addr == addr) {
            if (prev >= 0) s_3ds_segs[prev].hash_next = s_3ds_segs[idx].hash_next;
            else s_3ds_hash[h] = s_3ds_segs[idx].hash_next;
            return idx;
        }
        prev = idx;
        idx = s_3ds_segs[idx].hash_next;
    }
    return -1;
}

static void seg_3ds_init(void) {
    memset(s_3ds_hash, 0xFF, sizeof s_3ds_hash);
    memset(s_3ds_free_heads, 0xFF, sizeof s_3ds_free_heads);
    s_3ds_free_bitmap = 0;
    s_3ds_node_free = -1;
    s_3ds_node_hwm = 0;
    s_3ds_live_segs = 0;
    int16_t idx = seg_alloc_node();
    uint32_t start = (heap_base + 15u) & ~15u;
    s_3ds_segs[idx].addr = start;
    s_3ds_segs[idx].size = (heap_end - start) & ~15u;
    s_3ds_segs[idx].phys_prev = -1;
    s_3ds_segs[idx].phys_next = -1;
    seg_free_insert(idx);
#if defined(P4_GUEST64)
    /* Use the upper 12 MiB of the already-allocated 64 MiB guest block
     * (0x03400000..0x04000000; gport is capped at 0x03400000 on 3DS) so
     * raster shadow buffers do not exhaust the 22 MiB PS2 retail heap. */
    if (heap_end <= 0x03400000u && P4_GUEST_SIZE > 0x03400000u) {
        int16_t extra = seg_alloc_node();
        if (extra >= 0) {
            s_3ds_segs[extra].addr = 0x03400000u;
            s_3ds_segs[extra].size = (P4_GUEST_SIZE - 0x03400000u) & ~15u;
            s_3ds_segs[extra].phys_prev = -1;
            s_3ds_segs[extra].phys_next = -1;
            seg_free_insert(extra);
        }
    }
#endif
    s_3ds_inited = 1;
}

static void *heap_raw_malloc(size_t size) {
    if (heap_end == 0 || size > UINT32_MAX - 63u) return NULL;
    if (size == 0) size = 16;
    uint32_t need = ((uint32_t)size + 63u) & ~15u; /* +48B safety guard, 16B aligned */
    if (!s_3ds_inited) seg_3ds_init();

    int b = seg_bin_of(need);
    int16_t chosen = -1;
    /* Check same size-class bin first (bounded scan for tight fit). */
    int16_t cur = s_3ds_free_heads[b];
    for (int steps = 0; cur >= 0 && steps < 8; steps++, cur = s_3ds_segs[cur].free_next) {
        if (s_3ds_segs[cur].size >= need) { chosen = cur; break; }
    }
    /* Otherwise take the head of the smallest strictly larger non-empty bin (guaranteed >= need). */
    if (chosen < 0 && b + 1 < P4_3DS_NUM_BINS) {
        uint32_t mask = s_3ds_free_bitmap & (~0u << (b + 1));
        if (mask) {
            int nb = __builtin_ctz(mask);
            chosen = s_3ds_free_heads[nb];
        }
    }
    /* Fallback: finish scanning bin b if all larger bins were empty. */
    if (chosen < 0) {
        for (; cur >= 0; cur = s_3ds_segs[cur].free_next) {
            if (s_3ds_segs[cur].size >= need) { chosen = cur; break; }
        }
    }
    if (chosen < 0) {
        fprintf(stderr, "p4pc: 3DS guest heap OOM size=0x%zx (segs=%d)\n", size, s_3ds_live_segs);
        fflush(stderr);
        return NULL;
    }

    seg_free_remove(chosen);
    P43dsSeg *seg = &s_3ds_segs[chosen];
    uint32_t addr = seg->addr;
    uint32_t rem = seg->size - need;
    if (rem >= 32u) {
        int16_t ridx = seg_alloc_node();
        if (ridx >= 0) {
            P43dsSeg *rseg = &s_3ds_segs[ridx];
            rseg->addr = addr + need;
            rseg->size = rem;
            rseg->phys_prev = chosen;
            rseg->phys_next = seg->phys_next;
            if (seg->phys_next >= 0) s_3ds_segs[seg->phys_next].phys_prev = ridx;
            seg->phys_next = ridx;
            seg->size = need;
            seg_free_insert(ridx);
        }
    }
    seg_hash_insert(chosen);
    uint32_t end_g = addr + seg->size;
    if (end_g <= heap_end && end_g > P4_G32(0x0070c5d4u)) P4_G32(0x0070c5d4u) = end_g;
    void *p = P4_G2H(addr);
    heap_trace_alloc("malloc", p, size);
    return p;
}

static void heap_raw_free(void *pointer) {
    if (!pointer || !s_3ds_inited) return;
    heap_trace_free(pointer);
    uint32_t g = ((uintptr_t)pointer >= heap_base && (uintptr_t)pointer < heap_end)
                     ? (uint32_t)(uintptr_t)pointer
                     : P4_H2G(pointer);
    int16_t idx = seg_hash_remove(g);
    if (idx < 0) return;

    P43dsSeg *seg = &s_3ds_segs[idx];
    int16_t nxt = seg->phys_next;
    if (nxt >= 0 && s_3ds_segs[nxt].is_free) {
        seg_free_remove(nxt);
        seg->size += s_3ds_segs[nxt].size;
        int16_t nn = s_3ds_segs[nxt].phys_next;
        seg->phys_next = nn;
        if (nn >= 0) s_3ds_segs[nn].phys_prev = idx;
        seg_free_node(nxt);
    }
    int16_t prv = seg->phys_prev;
    if (prv >= 0 && s_3ds_segs[prv].is_free) {
        seg_free_remove(prv);
        s_3ds_segs[prv].size += seg->size;
        int16_t nn = seg->phys_next;
        s_3ds_segs[prv].phys_next = nn;
        if (nn >= 0) s_3ds_segs[nn].phys_prev = prv;
        seg_free_node(idx);
        idx = prv;
    }
    seg_free_insert(idx);
}

static void *heap_raw_realloc_3ds(void *pointer, size_t size) {
    if (size > UINT32_MAX - 63u) return NULL;
    if (!pointer) return heap_raw_malloc(size);
    if (size == 0) { heap_raw_free(pointer); return NULL; }
    uint32_t g = ((uintptr_t)pointer >= heap_base && (uintptr_t)pointer < heap_end)
                     ? (uint32_t)(uintptr_t)pointer
                     : P4_H2G(pointer);
    uint32_t old_sz = 0;
    int16_t idx = s_3ds_inited ? seg_hash_find(g) : -1;
    if (idx >= 0) {
        old_sz = s_3ds_segs[idx].size;
        if (old_sz >= size + 48u) return pointer;
    }
    void *np = heap_raw_malloc(size);
    if (!np) return NULL;
    if (old_sz) memcpy(np, pointer, old_sz < size ? old_sz : size);
    heap_raw_free(pointer);
    return np;
}
#else
static void *heap_raw_malloc(size_t size) {
    void *p = P4_G2H(p4pc_ee_heap_malloc(heap_reent(), (uint32_t)size));
    if (!p) p = ovf_alloc(size);
    if (!p) {
        static unsigned oom_log;
        if (++oom_log <= 5) {
            uint32_t top = P4_G32(0x00710088u);
            uint32_t top_sz = (top >= 0x00100000u && top < 0x02000000u) ? P4_G32(top + 4u) : 0xDEADu;
            fprintf(stderr, "p4pc: heap OOM size=0x%zx break=0x%08x end=0x%08x top=0x%08x top_sz=0x%08x\n",
                    size, (unsigned)P4_G32(0x0070c5d4u), (unsigned)heap_end, top, top_sz);
        }
    }
    heap_trace_alloc("malloc", p, size);
    return p;
}

static void heap_raw_free(void *pointer) {
    heap_trace_free(pointer);
    if (ovf_owns(pointer)) { ovf_free(pointer); return; }
    p4pc_ee_heap_free(heap_reent(), P4_H2G(pointer));
}
#endif

/* P4PC_HEAP_CHECK=1: an explicitly perturbing debugging layer over the retail heap. Every block gets a 48-byte header (magic, size, the three
 * return addresses that allocated it, links) and a 16-byte tail guard, both pattern-filled; a freed block is poisoned
 * and kept in a quarantine of 8192 blocks before its memory is really freed. Every block is verified when it is freed
 * and the whole list once per presented frame (p4pc_heap_verify, called from the flip): a header or guard that was
 * written, or a freed block written to (a use after free), is reported with its address, size and allocation sites
 * (resolve them with gdb `info symbol`) and the program aborts. P4PC_HEAP_CHECK=2 also fills new blocks with 0xCD.
 * P4PC_HEAP_CHECK=3 also makes the whole pages of a freed block of 4 KB or more inaccessible while it is quarantined, so
 * the first stale read or write of such a block faults at the user (the gdb report names it); smaller blocks stay poisoned. */

/* The debug header holds host pointers (return addresses, links): 48 bytes on i386, 80 on a 64-bit host. */
enum { HDR = sizeof(void *) == 4 ? 48 : 80, GUARD = 16, QUARANTINE = 8192 };
typedef struct hdr {
    uint32_t magic, size;
    void *site[3];
    struct hdr *prev, *next;
    uint32_t state, protected_pages; /* mode 3: the block's whole pages are PROT_NONE while quarantined */
    void *freed_by[3]; /* the callers of the free that poisoned the block (frame-pointer walk) */
} hdr;

_Static_assert(sizeof(hdr) <= HDR, "header fits");
static int dbg_mode = -1;
static hdr *dbg_all;
static hdr *quarantine[QUARANTINE];
static unsigned qhead, qcount;
static size_t qbytes;
#define QUARANTINE_BYTES (2u << 20)

int p4pc_heap_guest_host_overlap(uint32_t address, size_t size) {
    if (size == 0 || dbg_mode <= 0) return 0;
    if (size > UINT64_C(0x100000000) - address) return 1;
    uint64_t end = (uint64_t)address + size;
    for (const hdr *h = dbg_all; h != NULL; h = h->next) {
        uint64_t begin = P4_H2G(h);
        uint64_t payload = begin + HDR;
        uint64_t tail = payload + h->size;
        if ((address < payload && begin < end) ||
            (address < tail + GUARD && tail < end) ||
            (h->state == 1 && address < tail && payload < end))
            return 1;
    }
    return 0;
}

#ifdef __3DS__
extern void (*p4pc_heap_write_check)(void *, uint32_t, void *);
static void dbg_write_check(void *destination, uint32_t count, void *caller);
#endif
static int dbg_on(void) {
    if (dbg_mode < 0) {
        const char *e = getenv("P4PC_HEAP_CHECK");
        dbg_mode = (e != NULL && *e != '\0') ? atoi(e) : 0;
        if (dbg_mode) {
            fprintf(stderr, "p4pc: heap check on (mode %d)\n", dbg_mode);
#ifdef __3DS__
            p4pc_heap_write_check = dbg_write_check;
#endif
        }
    }
    return dbg_mode;
}

static void dbg_fail(const hdr *h, const char *what) {
    fprintf(stderr, "p4pc: HEAP CORRUPTION: %s: block %p size %u allocated by %p %p %p (state %u)\n", what,
            (const void *)((const uint8_t *)h + HDR), h->size, h->site[0], h->site[1], h->site[2], h->state);
    if (h->state == 1) {
        fprintf(stderr, "p4pc: freed by %p %p %p\n", h->freed_by[0], h->freed_by[1], h->freed_by[2]);
    }
    fflush(stderr);
    abort();
}

#ifdef __3DS__
static void dbg_write_check(void *destination, uint32_t count, void *caller)
{
    const uint64_t start = (uintptr_t)destination, end = start + count;
    if (!count) return;
    for (const hdr *h = dbg_all; h; h = h->next) {
        const uint64_t base = (uintptr_t)h, payload = base + HDR, tail = payload + h->size;
        if ((start < payload && base < end) || (start < tail + GUARD && tail < end) ||
            (h->state == 1 && start < tail && payload < end)) {
            fprintf(stderr, "p4pc: heap write rejected: dst=%p count=%u caller=%p block_guest=0x%08x\n",
                    destination, count, caller, (unsigned)P4_H2G((const uint8_t *)h + HDR));
            dbg_fail(h, "byte operation crosses guard or freed payload");
        }
    }
}
#endif

static void dbg_check(const hdr *h) {
    const uint8_t *raw = (const uint8_t *)h, *user = raw + HDR;
    uint32_t i;

    if (h->magic != 0xC0FFEE01u) {
        dbg_fail(h, "header magic");
    }
    for (i = sizeof(hdr); i < HDR; i++) {
        if (raw[i] != 0xA5) {
            dbg_fail(h, "header padding written");
        }
    }
    for (i = 0; i < GUARD; i++) {
        if (user[h->size + i] != 0xA5) {
            fprintf(stderr, "p4pc: first overflow at +%u; guest payload=0x%08x; tail:",
                    h->size + i, (unsigned)P4_H2G(user));
            for (unsigned j = 0; j < GUARD; j++) fprintf(stderr, " %02x", user[h->size + j]);
            fprintf(stderr, "\n");
            dbg_fail(h, "tail guard written (overflow)");
        }
    }
    if (h->state == 1 && !h->protected_pages) {
        for (i = 0; i < h->size; i++) {
            if (user[i] != 0xDD) {
                fprintf(stderr, "p4pc: first stale write at block offset %u (%02x), block holds:", i, user[i]);
                for (uint32_t k = 0; k < 16 && i + k < h->size; k++) {
                    fprintf(stderr, " %02x", user[i + k]);
                }
                fprintf(stderr, "\n");
                dbg_fail(h, "freed block written (use after free)");
            }
        }
    }
}

static void dbg_link(hdr *h) {
    h->prev = NULL;
    h->next = dbg_all;
    if (dbg_all != NULL) {
        dbg_all->prev = h;
    }
    dbg_all = h;
}

static void dbg_unlink(hdr *h) {
    if (h->prev != NULL) {
        h->prev->next = h->next;
    } else {
        dbg_all = h->next;
    }
    if (h->next != NULL) {
        h->next->prev = h->prev;
    }
}

void p4pc_heap_verify(void) {
    hdr *h;

    if (dbg_on()) {
        for (h = dbg_all; h != NULL; h = h->next) {
            dbg_check(h);
        }
    }
}

static void *dbg_malloc(size_t n, void *s0, void *s1, void *s2) {
    static unsigned count;

    if ((++count & 31) == 0) {
        p4pc_heap_verify();                           /* narrows a corruption to a few allocations */
    }
    uint8_t *raw = heap_raw_malloc(HDR + n + GUARD);
    hdr *h = (hdr *)raw;

    if (raw == NULL) {
        {
            fprintf(stderr, "p4pc: heap check: allocation of %lu bytes failed (caller %p): footprint %lu\n", (unsigned long)n, s0,
                    (unsigned long)(P4_G32(0x0070c5d4u) - heap_base));
        }
        return NULL;
    }
    memset(raw, 0xA5, HDR);                       /* leave fresh payload bytes as the retail heap supplied them */
    memset(raw + HDR + n, 0xA5, GUARD);
    h->magic = 0xC0FFEE01u;
    h->size = (uint32_t)n;
    h->site[0] = s0;
    h->site[1] = s1;
    h->site[2] = s2;
    h->state = 0;
    h->protected_pages = 0;
    dbg_link(h);
    if (dbg_mode >= 2) {
        memset(raw + HDR, 0xCD, n);
    }
    return raw + HDR;
}

static void dbg_free(void *p, void *ra) {
    hdr *h;
    void **fp = (void **)__builtin_frame_address(0);
    unsigned k;

    if (p == NULL) {
        return;
    }
    h = (hdr *)((uint8_t *)p - HDR);
    if (h->state == 1) {
        dbg_fail(h, "double free");
    }
    dbg_check(h);
    h->state = 1;
    h->freed_by[0] = ra;                         /* func_0043ed08's caller, then the frames above it while the chain is sane */
    h->freed_by[1] = h->freed_by[2] = NULL;
    for (k = 1; k < 3; k++) {
        void **next = (void **)fp[0];

        if (next <= fp || (uintptr_t)next - (uintptr_t)fp > (1u << 20) || ((uintptr_t)next & 3) != 0) {
            break;
        }
        fp = next;
        h->freed_by[k] = fp[1];
    }
    memset(p, 0xDD, h->size);
    if (dbg_mode >= 3 && h->size >= 4096) {
        h->protected_pages = p4_os_protect_pages(p, h->size, 0) == 0;
    }
    quarantine[(qhead + qcount++) % QUARANTINE] = h;
    qbytes += h->size + HDR + GUARD;
    while (qcount == QUARANTINE || qbytes > QUARANTINE_BYTES) {      /* release the oldest, verified, as fresh memory */
        hdr *old = quarantine[qhead];
        if (old->protected_pages) {
            p4_os_protect_pages((uint8_t *)old + HDR, old->size, 1);
            old->protected_pages = 0;
        }
        dbg_check(old);
        dbg_unlink(old);
        qbytes -= old->size + HDR + GUARD;
        qhead = (qhead + 1) % QUARANTINE;
        qcount--;
        memset((uint8_t *)old + HDR, 0, old->size);
        heap_raw_free(old);
    }
}

static inline __attribute__((always_inline)) void *p4_malloc(size_t n) {
    return dbg_on() ? dbg_malloc(n, __builtin_return_address(0), 0, 0)
                    : heap_raw_malloc(n);
}

/* Attribution is host-only metadata. Forget before poisoning/protecting/freeing
 * bytes; never change the EE allocator's chunk headers or allocation choices. */
static void forget_content_allocation(void *p)
{
    if (heap_observer && p) {
        if (dbg_on()) {
            hdr *h=(hdr *)((uint8_t *)p-HDR);
            heap_observer(p,h->size);
        } else {
            /* Retail free 0043e194 reads chunk size at user-4. The next
             * chunk's prev_size word is usable while this chunk is live. */
            uint32_t size=P4_G32(P4_H2G(p)-4u)&~3u;
            if (size>=8u) heap_observer(p,size-4u);
        }
    }
}

static inline __attribute__((always_inline)) void p4_free(void *p) {
    forget_content_allocation(p);
    if (dbg_on()) {
        dbg_free(p, __builtin_return_address(0));
    } else {
        heap_raw_free(p);
    }
}

static inline __attribute__((always_inline)) void *p4_realloc(void *p, size_t n) {
    void *q;
    forget_content_allocation(p);

    if (!dbg_on()) {
        if (ovf_owns(p)) {                                                     /* an overflow block: it stays where it is when it already holds n bytes (retail
                                                                                  * realloc never moves a block that shrinks; relocated files keep absolute pointers into it) */
            if (n != 0 && n <= ovf_usable(p)) return p;
            if (n != 0 && ovf_grow(p, n)) return p;                              /* grown in place into a free neighbour, as dlmalloc does */
            void *moved = heap_raw_malloc(n);
            if (moved) {
                const size_t keep = ovf_usable(p);
                static unsigned logged;
                if (logged < 16) { ++logged; fprintf(stderr, "p4pc: realloc moved an overflow block 0x%08x (%zu bytes) to 0x%08x (%zu bytes): absolute pointers inside it are stale%c", (unsigned)P4_H2G(p), keep, (unsigned)P4_H2G(moved), n, 10); }
                memcpy(moved, p, keep < n ? keep : n); ovf_free(p);
            }
            return moved;
        }
#ifdef __3DS__
        void *grown = heap_raw_realloc_3ds(p, n);
#else
        void *grown = P4_G2H(p4pc_ee_heap_realloc(heap_reent(), P4_H2G(p), (uint32_t)n));
#endif
        if (grown && grown != p) { heap_trace_free(p); heap_trace_alloc("realloc-moved", grown, n); }
        if (grown || !ovf_host || !p || n == 0) return grown;
        {                                                                       /* the retail heap cannot grow it: copy into the arena */
            void *moved = ovf_alloc(n);
            if (moved) {
                const size_t old = (P4_G32(P4_H2G(p) - 4u) & ~3u) - 4u;
                memcpy(moved, p, old < n ? old : n);
                heap_raw_free(p);
            }
            return moved;
        }
    }
    if (p == NULL) {
        return p4_malloc(n);
    }
    q = dbg_malloc(n, __builtin_return_address(0), 0, 0);
    if (q != NULL) {
        uint32_t old = ((hdr *)((uint8_t *)p - HDR))->size;
        memcpy(q, p, old < n ? old : n);
        dbg_free(p, __builtin_return_address(0));
    }
    return q;
}

static inline __attribute__((always_inline)) void *p4_calloc(size_t count, size_t size) {
#ifndef __3DS__
    if (!dbg_on()) {
        void *zeroed = P4_G2H(p4pc_ee_heap_calloc(heap_reent(), (uint32_t)count, (uint32_t)size));
        if (zeroed || !ovf_host) return zeroed;
        zeroed = ovf_alloc((size_t)(uint32_t)((uint32_t)count * (uint32_t)size));
        if (zeroed) memset(zeroed, 0, (size_t)(uint32_t)((uint32_t)count * (uint32_t)size));
        return zeroed;
    }
#endif
    void *p = p4_malloc(count * size);

    if (p != NULL) {
        memset(p, 0, count * size);
    }
    return p;
}

/* malloc(n): returns the block, or 0. */
uint8_t *func_0043ece8(int32_t n) {
    return p4_malloc((size_t)(uint32_t)n);
}

/* free(p). */
void func_0043ed08(uint8_t *p) {
    p4_free(p);
}
/* 0043c710 -> 0043c738: mult a1,a1,a2 at 0043c748 passes the low
 * 32-bit product to _malloc_r, not a host-size_t product or checked multiply.
 * The raw core also clears the original chunk's usable bytes, including padding. */
void *func_0043c710(uint32_t count, uint32_t size) {
    return p4_calloc(1, (uint32_t)(count * size));
}

/* 00441558 forwards (active reent, pointer, 32-bit size) to 00441580.
 * A null pointer allocates; zero size retains a minimum allocation rather
 * than implicitly freeing it (004415b4..00441620). */
void *func_00441558(void *pointer, uint32_t size) {
    return p4_realloc(pointer, size);
}


/* Native adapters that explicitly need guest-visible storage, not the host heap. */
void *p4pc_heap_realloc(void *p, size_t n) {
    return p4_realloc(p, n);
}

void *p4pc_heap_calloc(size_t count, size_t size) {
    return p4_calloc(count, size);
}

void *p4pc_heap_malloc(size_t n) {
    return p4_malloc(n);
}

void p4pc_heap_free(void *p) {
    p4_free(p);
}

/* _malloc_r(reent, n). */
uint8_t *func_0043ef80(void *reent, int32_t n) {
#ifdef __3DS__
    (void)reent;
    return p4_malloc((uint32_t)n);
#else
    if (dbg_on()) return p4_malloc((uint32_t)n);
    uint8_t *p = P4_G2H(p4pc_ee_heap_malloc(P4_H2G(reent), (uint32_t)n));
    return p ? p : ovf_alloc((size_t)(uint32_t)n);
#endif
}

/* _free_r(reent, p). */
void func_0043e170(void *reent, uint8_t *p) {
#ifdef __3DS__
    (void)reent;
    p4_free(p);
#else
    if (dbg_on()) p4_free(p);
    else if (ovf_owns(p)) ovf_free(p);
    else p4pc_ee_heap_free(P4_H2G(reent), P4_H2G(p));
#endif
}
