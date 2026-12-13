#include "p4pc/dt.h"

/* kwlnTaskRunUpdate: the task's update with its input snapshot. Delta-time mode (include/p4pc/dt.h): on a sub-tick update only the converted tasks
 * run (the others wait for the tick, nothing of theirs is skipped, it happens one tick later) and they see the live pad; the task's age is a
 * counter of ticks. With the mode off p4_dt_ticks is 1 and this is the retail function. */
s32 kwlnTaskRunUpdate(KwlnTask* task)
{
    SdkTaskUpdate fn;
    u8* ptr;
    s32 result;
    s32 i;

    if (task->flags & 0x20)
    {
        return 1;
    }
    if (p4_dt_active && p4_dt_ticks == 0 && !p4dt_task_runs_sub((const char *)task))
    {
        return 1;
    }
    iGpffffba10 = task;
    if (task->flags & 0x10)
    {
        memset(D_008C0240, 0, 0x94);
        for (i = 0; i < 2; i++)
        {
            ptr = (u8*)D_008C0240 + i * 0x4A;
            ((SdkPadRecord*)ptr)->directions = 0x80;
            ((SdkPadRecord*)ptr)->directionPressed = 0x80;
            ((SdkPadRecord*)ptr)->previousDirections = 0x80;
            ((SdkPadRecord*)ptr)->leftX = 0x80;
            ((SdkPadRecord*)ptr)->leftY = 0x80;
            ((SdkPadRecord*)ptr)->rightX = 0x80;
            ((SdkPadRecord*)ptr)->rightY = 0x80;
        }
    }
    else if (p4_dt_active && p4_dt_ticks == 0)
    {
        p4dt_pad_live((u8 *)D_008C0240);
    }
    else
    {
        memcpy(D_008C0240, D_008C02E0, 0x94);
    }
    fn = task->unk30;
    if (fn != 0 && fn != (SdkTaskUpdate)-1)
    {
        p4dt_probe_task_begin(task);
        result = fn((u8 *)task);
        p4dt_probe_task_end(task);
        if (result != 0)
        {
            task->unk30 = (SdkTaskUpdate)result;
        }
        if (result == -1 && (task->flags & 0xF) == 2)
        {
            kwlnTaskMoveToDying(task);
            kwlnTaskKillSiblingChain(task->childList);
            iGpffffba10 = 0;
            return 0;
        }
    }
    task->unk28 += p4_dt_ticks;
    if (p4_dt_active && task->unk28 == 0)
    {
        task->unk28 = 1;
    }
    iGpffffba10 = 0;
    return 1;
}
