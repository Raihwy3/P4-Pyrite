/* 0029ad40: script command call (scrOpCallCommand). Same contract as retail (decomp src/Script/scrTraceCode.c): the operand
 * packs a command id, group = (id >> 12) & 0xFF selects the {cmds, count} header at D_00748530 + group * 8, the low 12 bits the
 * {func, paramCount} entry; a zero result yields, otherwise paramCount arguments are popped and pc advances unless the
 * command moved it. The PS2 tables have four groups. In Golden mode a command id that the PS2 table does not implement
 * is looked up in the Golden-only command table (p4_golden_bf_field_*); every id the PS2 table implements takes the retail
 * path, and PS2 mode never leaves it. A Golden-mode command that neither implements stops by name, never a silent no-op. */
#include "p4pc/golden_bf_field.h"
extern s32 chkmemGetBytes(void);
extern u32 p4pc_heap_break_used(u32 *capacity);
u32 scrOpCallCommand(u8 *context)
{
    ScrScriptWork *ctx;
    s32 groupOffset;
    s32 fullId;
    s32 cmdId;
    s32 result;
    s32 cmdOffset;
    ScrCmdEntry *cmds;
    ScrCmdEntry *entry;
    s32 prevPc;
    s32 currPc;
    s32 hasFunc;
    u32 goldenResult;
    s32 goldenParams;
    s32 inTable;

    ctx = (ScrScriptWork *)context;
    cmdId = ctx->instrContent[ctx->pc].opOperand16.sOperand;
    K_ASSERT(cmdId >= 0, 0x175);
    fullId = cmdId;
    p4_golden_bf_trace(fullId, ctx->scrName, ctx->pc, chkmemGetBytes(), (s32)p4pc_heap_break_used(NULL));
    groupOffset = ((cmdId >> 12) & 0xFF) << 3;
    cmdId &= 0xFFF;
    inTable = 0;
    if ((((fullId >> 12) & 0xFF) < 4) && (((ScrCmdGroupCount *)((u8 *)D_00748534 + groupOffset))->count > cmdId)) {
        cmds = ((ScrCmdGroup *)((u8 *)D_00748530 + groupOffset))->cmds;
        inTable = (((ScrCmdEntry *)((u8 *)cmds + (cmdId << 3)))->func != 0);
    }
    if (!inTable) {
        prevPc = ctx->pc;
        sCurrScript = ctx;
        if (p4_golden_bf_field_call((u32)fullId, &goldenResult, &goldenParams)) {
            if (goldenResult == 0) {
                return CODEFUNC_YIELD;
            }
            ctx->sp -= goldenParams;
            if (prevPc == ctx->pc) {
                ctx->pc++;
            }
            return CODEFUNC_NEXTINSTR;
        }
        if (p4_golden_bf_field_active()) {
            p4_golden_bf_field_missing((u32)fullId, ctx->scrName, ctx->pc);
        }
    }
    K_ASSERT(((ScrCmdGroupCount *)((u8 *)D_00748534 + groupOffset))->count > cmdId, 0x176);
    cmdOffset = cmdId << 3;
    cmds = ((ScrCmdGroup *)((u8 *)D_00748530 + groupOffset))->cmds;
    entry = (ScrCmdEntry *)((u8 *)cmds + cmdOffset);
    hasFunc = (entry->func != 0);
    K_ASSERT(hasFunc != 0, 0x177);
    prevPc = ctx->pc;
    sCurrScript = ctx;
    result = entry->func();
    if (result == 0) {
        return CODEFUNC_YIELD;
    }
    entry = (ScrCmdEntry *)((u8 *)((u32)cmdOffset + (u32)cmds));
    ctx->sp -= entry->paramCount;
    currPc = ctx->pc;
    if (prevPc == currPc) {
        currPc++;
        ctx->pc = currPc;
    }
    return CODEFUNC_NEXTINSTR;
}
