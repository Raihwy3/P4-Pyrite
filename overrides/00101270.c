#include "p4pc/dt.h"

/* kwlnRunFrame: one update. Delta-time mode (include/p4pc/dt.h): the per-tick services (disc requests, sprite loads, sound decode, the pad read and its edges,
 * the frame counters) run on a tick update only; a sub-tick update runs the task frame alone. With the mode off p4_dt_ticks is 1: retail. */
s32 kwlnRunFrame(void)
{
    s32 counter0;
    s32 counter1;

    if (iGpffff85b8 != 0) {
        iGpffff85b8 = 0;
        *(u32 *)0x10000000 = 0;
        *(u32 *)0x10000010 = 0x83;
        goto block_5;
    }
    iGpffffb194 = *(u32 *)0x10000000;
    if (p4_dt_ticks != 0) {
#ifdef __3DS__
        extern void p4_3ds_frame_phase(int phase);
        p4_3ds_frame_phase(1);
#endif
        H_Cdvd_UpdateRequests();
        resourceLoadSprites();
#ifdef __3DS__
        p4_3ds_frame_phase(2);
#endif
        sdkSndUpdateDecodeSlots();
        sdkSndUpdate();
#ifdef __3DS__
        p4_3ds_frame_phase(0);
#endif
        sdkPadUpdateAll();
    }
    if (kwlnTaskRunFrame() == 0) {
        return 0;
    }
    if (p4_dt_ticks != 0) {
        hsfdSuspendWorker();
    }
    func_003e5510(1);
block_5:
    if (p4_dt_ticks != 0) {
        counter0 = iGpffffb1a0;
        if (counter0 != -1) {
            iGpffffb1a0 = counter0 + 1;
        }
        counter1 = iGpffffb19c;
        if (counter1 != -1) {
            iGpffffb19c = counter1 + 1;
        }
    }
    return 1;
}
