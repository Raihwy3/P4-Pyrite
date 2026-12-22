#include "p4pc/vu0.h"
#include "p4pc/settings_native.h"
#include "p4pc/mod_status.h"
#include "p4pc/ui_overlay.h"

/* 0012c510..0012cc4c: retail Camp dispatcher, verified against the ELF.
 * An accepted field request selects the real enabled System command only after
 * the native title has settled; all task, nLine, SFX and exit paths stay native. */
s32 cmpMainTaskStep(u8 *unusedTask) {
    u8 *work;
    CmpMainWork *menu;
    u32 state;
    s32 result;
    s32 itemChanged;
    s32 recipientChanged;
    s32 equipmentChanged;
    s32 personaChanged;
    s32 otherChanged;
    s32 systemChanged;
    s32 communityChanged;
    s32 commandOffset;
    u32 commandAddress;
    u8 inputState[0x30];
#ifdef __3DS__
    extern void p4_3ds_camp_begin(u32 owner);
    extern s32 p4_3ds_camp_cursor(s32 physical, s32 count);
    extern s32 p4_3ds_camp_select(s32 logical, s32 count);
    extern void p4_3ds_camp_enter_system(u32 system);
    extern s32 p4_3ds_camp_touch(u32 owner, s32 selected, s32 count, const u32 *ids, s32 ready);
#endif

    work = iGpffffb1ec;
    menu = (CmpMainWork *)work;
    menu->nodeNext = 0;
    menu->nodeTail = 0;
    PrimAppendNode((u8 *)D_00793E80 + menu->tableIndex * 0x30, work + 0x970C);
    state = menu->state.value;
    switch (state) {
    case 0:
#ifdef __3DS__
        p4_3ds_camp_begin((u32)work);
#endif
        *(s32 *)&menu->title.x = 0;
        *(s32 *)&menu->title.y = 0;
        menu->title.alpha = 0xFF;
        menu->title.selection = 0;
        menu->state.signedValue = 1;
        sdkSndStartStream(0, 2, 0, 3);
        break;
    case 1:
        menu->activeMenus = 1;
        menu->state.signedValue = 2;
        titleSlotTableInit(work + 0x18);
        nLineSelectSet(1);
        p4_ui_overlay_context_begin(P4_UI_CONTEXT_CAMP);
        break;
    case 2: {
        menu->activeMenus = 1;
        const s32 settled = titleSlotsSettled(work + 0x18) != 0 && menu->activeMenus == 1;
        s32 touched = -1;
        s32 count = menu->title.slotCount;
        s32 cursor = menu->title.selection;
#ifdef __3DS__
        /* Quest and System share the final retail task. Never hand a logical
         * eighth index to the seven-slot animation or command arrays. */
        cursor = p4_3ds_camp_cursor(cursor, count);
        touched = p4_3ds_camp_touch((u32)work, cursor, count, menu->title.commandIds, settled);
        ++count;
#endif
        if (settled) {
            s32 shortcut = 0;
            if (touched >= 0 && touched < count) {
#ifdef __3DS__
                touched = p4_3ds_camp_select(touched, menu->title.slotCount);
#endif
                titleSelectSlot(work + 0x18, touched);
                shortcut = 1;
            }
            p4_mod_status_draw();
            p4_ui_overlay_draw(P4_UI_CONTEXT_CAMP);
            if (p4_settings_native_camp_route((u32)work)) {
                for (s32 slot = 0; slot < menu->title.slotCount; ++slot) {
                    if (menu->title.commandIds[slot] == 6) {
                        titleSelectSlot(work + 0x18, slot);
                        shortcut = 1;
                        break;
                    }
                }
            }
            if (shortcut || (D_008C024E[0] & 0x40)) {
                menu->detailState = 0;
                menu->state.signedValue = 3;
                commandOffset = menu->title.selection * 4;
                commandAddress = commandOffset + (u32)work;
                switch (((CmpMainWork *)commandAddress)->title.commandIds[0]) {
                case 1:
                    menu->nextState = 4;
                    break;
                case 0:
                    menu->nextState = 5;
                    datGridEffectCreate(0, iGpffff9cb0, 0x14, 8, 1, 2, 0xC7, 0xB1);
                    break;
                case 2:
                    menu->nextState = 6;
                    break;
                case 3:
                    menu->nextState = 7;
                    break;
                case 4:
                    menu->nextState = 8;
                    break;
                case 5:
                    menu->nextState = 9;
                    datGridEffectCreate(0, iGpffff9cb4, 0x14, 8, 1, 2, 0xC7, 0xB1);
                    break;
                case 6:
#ifdef __3DS__
                    p4_3ds_camp_enter_system((u32)(work + 0x9000));
#endif
                    menu->nextState = 0xA;
                    break;
                default:
                    kAssertFail(D_005E5890, 0xFD);
                    break;
                }
                titleSlotSetMode(work + 0x18, 3);
                nLineSelectSet(2);
                sdkSndStartStream(0, 2, 0, 3);
            } else if (touched == -2 || (D_008C024E[0] & 0x20) || (D_008C024E[0] & 0x10)) {
                titleSlotSetMode(work + 0x18, 3);
                menu->state.signedValue = 3;
                menu->nextState = 0xD;
                menu->closingDone = 0;
                nLineSelectSet(2);
                sdkSndStartStream(0, 2, 0, 4);
            } else {
                sdkListStateConfigure(&inputState, count, count, cursor, 0);
                sdkListStateSetSecondaryMasks(&inputState, 0x4000, 0x1000, 0, 0);
                if (sdkListStateHandleInput(&inputState) != 0) {
                    s32 next = ((SdkListState *)&inputState)->cursor;
#ifdef __3DS__
                    next = p4_3ds_camp_select(next, menu->title.slotCount);
                    if (next == menu->title.selection)
                        sdkSndStartStream(0, 1, 0, 0);
#endif
                    titleSelectSlot(work + 0x18, next);
                }
            }
        }
        break;
    }
    case 13:
        if ((titleSlotFramesElapsed(work + 0x18) != 0) && (menu->closingDone != 0)) {
            return -1;
        }
        break;
    case 3:
        result = menu->nextState;
        if ((result < 4) || (result > 0xD)) {
            kAssertFail(D_005E5890, 0x133);
        }
        if (titleSlotFramesElapsed(work + 0x18) != 0) {
            titleFreeSpriteNodes(work + 0x18);
            menu->state.signedValue = menu->nextState;
        }
        break;
    case 4:
        result = radarItemMenuUpdate(work + 4, &itemChanged, work + 0x2BC);
        switch (result) {
        case 0:
            if (itemChanged != 0) {
                menu->activeMenus = 2;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 5:
        result = radarRecipientMenuUpdate((u32 *)(work + 4), &recipientChanged, work + 0x1EA4);
        switch (result) {
        case 0:
            if (recipientChanged != 0) {
                menu->activeMenus = 4;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 6:
        result = radarTransferMenuUpdate(work + 4, &equipmentChanged, work + 0x31DC);
        switch (result) {
        case 0:
            if (equipmentChanged != 0) {
                menu->activeMenus = 0x10;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 7:
        result = radarPersonaMenuUpdate(work + 4, &personaChanged, work + 0x5A8C);
        switch (result) {
        case 0:
            if (personaChanged != 0) {
                menu->activeMenus = 0x20;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 8:
        result = radarUpdateState((u32 *)(work + 4), &otherChanged, work + 0x7750);
        switch (result) {
        case 0:
            if (otherChanged != 0) {
                menu->activeMenus = 0x40;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 10:
        result = cmpSystemMenuUpdate((u32 *)(work + 4), &systemChanged, work + 0x9000);
        switch (result) {
        case 0:
            if (systemChanged != 0) {
                menu->activeMenus = 0x80;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    case 9:
        result = datCommunityMenuStep(work + 4, &communityChanged, work + 0x4774);
        switch (result) {
        case 0:
            if (communityChanged != 0) {
                menu->activeMenus = 8;
            }
            break;
        case 1:
            menu->detailState = 0;
            menu->state.signedValue = 1;
            break;
        case 2:
            menu->activeMenus = 0;
            return -1;
        }
        break;
    }
    return 0;
}
