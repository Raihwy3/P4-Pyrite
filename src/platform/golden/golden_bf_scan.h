#ifndef P4_GOLDEN_BF_SCAN_H
#define P4_GOLDEN_BF_SCAN_H
/* Load-time BF compatibility scan (owner ruling G-D1). Mirrors the measured
 * framing of tools/golden_mode/census_scripts.py script(): FLW0 header, five
 * sections, instruction words {u16 opcode, s16 argument}; opcode 8 calls
 * command (argument >> 12) group, (argument & 0xfff) index; opcodes 0/1 carry
 * one immediate word; opcode 12 and >= 35 are not PS2 VM opcodes. Pure
 * function: no guest memory, no allocation. A script that calls a command the
 * PS2 tables do not implement, or that uses a non-PS2 opcode, is refused whole
 * at load: the PS2 VM would index its command table out of range. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef int (*P4GoldenBfPresent)(void *context, unsigned group, unsigned index);
typedef struct P4GoldenBfScan {
    uint32_t instructions, commands, missing_commands, bad_opcodes;
    int32_t first_missing_command;   /* argument of the first missing call, or -1 */
    uint32_t first_missing_pc;
    uint32_t first_bad_opcode;
} P4GoldenBfScan;
enum { P4_GOLDEN_BF_OK = 0, P4_GOLDEN_BF_MALFORMED = -1 };

static inline uint32_t p4_golden_bf_rd32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static inline int p4_golden_bf_scan(const uint8_t *data, size_t size, P4GoldenBfPresent present, void *context,
                                    P4GoldenBfScan *out)
{
    uint32_t seen = 0, width[5] = {0}, count[5] = {0}, offset[5] = {0};
    memset(out, 0, sizeof *out);
    out->first_missing_command = -1;
    if (!data || !present || size < 112 || memcmp(data + 8, "FLW0", 4) || p4_golden_bf_rd32(data + 16) != 5)
        return P4_GOLDEN_BF_MALFORMED;
    for (unsigned i = 0; i < 5; ++i) {
        const uint8_t *row = data + 32 + i * 16;
        uint32_t type = p4_golden_bf_rd32(row), w = p4_golden_bf_rd32(row + 4),
                 n = p4_golden_bf_rd32(row + 8), o = p4_golden_bf_rd32(row + 12);
        if (type > 4 || (seen & (1u << type)) || o > size || (uint64_t)w * n > size - o) return P4_GOLDEN_BF_MALFORMED;
        seen |= 1u << type; width[type] = w; count[type] = n; offset[type] = o;
    }
    if (seen != 31u || width[0] != 32 || width[2] != 4) return P4_GOLDEN_BF_MALFORMED;
    for (uint32_t i = 0; i < count[0]; ++i)
        if (p4_golden_bf_rd32(data + offset[0] + (size_t)i * 32 + 24) > count[2]) return P4_GOLDEN_BF_MALFORMED;
    const uint8_t *code = data + offset[2];
    uint32_t pc = 0;
    while (pc < count[2]) {
        unsigned opcode = (unsigned)code[pc * 4] | (unsigned)code[pc * 4 + 1] << 8;
        int32_t argument = (int16_t)((unsigned)code[pc * 4 + 2] | (unsigned)code[pc * 4 + 3] << 8);
        if (opcode == 8) {
            ++out->commands;
            if (argument < 0 || !present(context, (unsigned)argument >> 12, (unsigned)argument & 0xfffu)) {
                if (!out->missing_commands++) { out->first_missing_command = argument; out->first_missing_pc = pc; }
            }
        }
        if (opcode >= 35 || opcode == 12) {
            if (!out->bad_opcodes++) out->first_bad_opcode = opcode;
        }
        pc += (opcode == 0 || opcode == 1) ? 2 : 1;
    }
    if (pc != count[2]) return P4_GOLDEN_BF_MALFORMED;
    out->instructions = count[2];
    return P4_GOLDEN_BF_OK;
}
#endif
