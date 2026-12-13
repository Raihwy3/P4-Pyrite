#include "p4pc/dt.h"

/* kwlnTaskRunFrame: the start and close delays count ticks (delta-time mode: not on a sub-tick update). With the mode off p4_dt_ticks is 1: retail. */
s32 kwlnTaskRunFrame(void)
{
    KwlnTask* node1;
    KwlnTask* cur1;
    KwlnTask* node2;
    KwlnTask* cur2;
    s32 timer;

    node1 = iGpffffb9ec;
    while (node1 != 0)
    {
        timer = node1->unk2C;
        if (timer > 0 && p4_dt_ticks != 0)
        {
            node1->unk2C = timer - 1;
        }
        cur1 = node1;
        node1 = node1->listNext;
        if (cur1->unk2C == 0)
        {
            kwlnTaskUnlinkFromList(cur1);
            cur1->flags = (cur1->flags & ~0xF) | 2;
            kwlnTaskLinkToList(cur1);
            cur1->unk24 = 0;
            cur1->unk28 = 0;
        }
    }
    kwlnTaskRunList();
    node2 = iGpffffb9f8;
    while (node2 != 0)
    {
        timer = node2->unk2E;
        if (timer > 0 && p4_dt_ticks != 0)
        {
            node2->unk2E = timer - 1;
        }
        cur2 = node2;
        node2 = node2->listNext;
        if (cur2->unk2E == 0)
        {
            kwlnTaskFinalize(cur2);
        }
    }
    return 1;
}
