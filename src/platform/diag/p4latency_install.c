/* Connects the latency trace (p4latency.c) to the render thread's stage hook and the pad reader's hook. A separate file so the trace itself links without
 * either (the diagnostics test). Only P4PC_LATENCY_TRACE runs install anything. */
#include <stdio.h>
#include <stdlib.h>

#include "p4latency.h"

#include "../pad/pad_sdl.h"
#include "../../render/p4gl_rt.h"

static void rt_stage(int stage, uint64_t a, uint64_t b)
{
    switch (stage) {
    case P4GL_RT_STAGE_START: p4lat_rt_start(); break;
    case P4GL_RT_STAGE_HANDOFF: p4lat_handoff(a); break;
    case P4GL_RT_STAGE_BEGIN: p4lat_rt_begin(a); break;
    case P4GL_RT_STAGE_PRESWAP: p4lat_pre_swap(); break;
    case P4GL_RT_STAGE_SWAP: p4lat_rt_swap(a, b); break;
    case P4GL_RT_STAGE_END: p4lat_rt_end(a); break;
    case P4GL_RT_STAGE_INLINE: p4lat_inline_swap(a, a, b); break;
    default: break;
    }
}

void p4lat_install(void)
{
    if (!p4lat_enabled()) {
        return;
    }
    p4gl_rt_stage_hook = rt_stage;
    p4pc_pad_read_hook = p4lat_pad_read;
    fprintf(stderr, "p4lat: latency trace on (P4PC_LATENCY_TRACE=%s)\n", getenv("P4PC_LATENCY_TRACE"));
}
