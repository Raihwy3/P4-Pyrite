#!/usr/bin/env python3
"""Reference model: the bust-up request control of the message text (F5 86) and the bust-up files a text asks for.

docs/golden_mode/specs/re/castle-bustups-golden-vs-ps2.md and golden-castle-bustups-map.json explain the rules.  Pure functions over bytes.  No game data in this file."""
import golden_message_ps2 as M

REQUEST_CONTROL = 0xF586        # PS2 group 4, slot 6 = handler 0x270100 (frFontQueueBankRequestCommand); four operands
VARIANT_BY_DAY_WINDOW = 0xFFFF  # operand 3 = -1: the handler picks the variant from the date's window flags


def variant_for_window(flags):
    """The variant the handler resolves for `K = 0xFFFF` from calGetDayWindowFlags(date): bit 0 and bit 1 -> 1 plain, 2, 3, 4."""
    if flags & 1:
        return 4 if flags & 2 else 3
    return 2 if flags & 2 else 1


def descriptor(character, set_, variant):
    """The request key `(N << 16) | (M << 8) | K` (N, M, K taken as bytes)."""
    return ((character & 0xFF) << 16) | ((set_ & 0xFF) << 8) | (variant & 0xFF)


def name(character, set_, variant):
    """`bustup/b<N>_<M>_<K>.bin` (fclBankSlotConfigure 0x104510, format string 0x5DD6C0)."""
    return 'bustup/b%d_%d_%d.bin' % (character, set_, variant)


def requests(blob):
    """{(N, M, K, flag): uses} of every F5 86 control in the pages of an MSG1 bank."""
    bank = M.parse_bank(blob)
    out = {}
    for dlg in bank['dialogs']:
        for start, end in dlg['pages']:
            for t in M.tokens(blob, start, end):
                if t[0] == 'ctl' and t[1] == REQUEST_CONTROL:
                    ops = M.operands(t[3])
                    if len(ops) == 4:
                        out[ops] = out.get(ops, 0) + 1
    return out


def files(request):
    """The file names one request needs: K = 0xFFFF expands to the four day-window variants."""
    n, m, k = request[:3]
    return [name(n, m, x) for x in ((1, 2, 3, 4) if k == VARIANT_BY_DAY_WINDOW else (k,))]
