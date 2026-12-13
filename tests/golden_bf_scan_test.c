/* Load-time BF compatibility scan and gated-refusal log (owner ruling G-D1): synthetic scripts only. */
#include "../src/platform/golden/golden_bf_scan.h"
#include "../src/platform/golden/golden_gate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
/* One procedure at word 0; code words are {opcode, argument}. */
static size_t build(uint8_t *out, const uint16_t (*code)[2], unsigned words)
{
    const uint32_t proc = 112, ins = proc + 32;
    memset(out, 0, ins + words * 4u);
    memcpy(out + 8, "FLW0", 4);
    put32(out + 16, 5);
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t *row = out + 32 + i * 16;
        put32(row, i);
        put32(row + 4, i == 0 ? 32 : i == 2 ? 4 : 1);
        put32(row + 8, i == 0 ? 1 : i == 2 ? words : 0);
        put32(row + 12, i == 0 ? proc : i == 2 ? ins : ins + words * 4u);
    }
    put32(out + proc + 24, 0);
    for (unsigned i = 0; i < words; ++i) { put16(out + ins + i * 4u, code[i][0]); put16(out + ins + i * 4u + 2, code[i][1]); }
    return ins + words * 4u;
}
static int present(void *context, unsigned group, unsigned index)
{
    (void)context;
    /* group 0 implements commands 0..120; group 1 implements 0..50 except 7. */
    return (group == 0 && index < 121) || (group == 1 && index < 51 && index != 7);
}
int main(void)
{
    uint8_t buffer[512];
    P4GoldenBfScan scan;
    const uint16_t good[][2] = {{0, 5}, {5, 0}, {8, 3}, {8, 0x1000 | 2}, {9, 0}};
    size_t n = build(buffer, good, 5);
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_OK);
    CHECK(scan.commands == 2 && !scan.missing_commands && !scan.bad_opcodes && scan.instructions == 5);
    /* The immediate word after opcode 0 is data: an immediate that looks like a command call is not scanned. */
    const uint16_t immediate[][2] = {{0, 5}, {8, 0x2fff}, {9, 0}};
    n = build(buffer, immediate, 3);
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_OK && !scan.commands);
    /* A call to a command the PS2 tables do not implement is reported with its first position. */
    const uint16_t missing[][2] = {{8, 1}, {8, 0x1007}, {8, 148}, {8, 0x3000}};
    n = build(buffer, missing, 4);
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_OK);
    CHECK(scan.commands == 4 && scan.missing_commands == 3 && scan.first_missing_command == 0x1007 && scan.first_missing_pc == 1);
    /* A negative argument is never a valid command. */
    const uint16_t negative[][2] = {{8, 0xffff}};
    n = build(buffer, negative, 1);
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_OK && scan.missing_commands == 1);
    /* Non-PS2 opcodes (12 and >= 35) are counted as script features. */
    const uint16_t opcodes[][2] = {{12, 0}, {35, 0}, {34, 0}};
    n = build(buffer, opcodes, 3);
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_OK && scan.bad_opcodes == 2 && scan.first_bad_opcode == 12);
    /* Framing errors: refused, never scanned. */
    n = build(buffer, good, 5);
    buffer[8] = 'X';
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_MALFORMED);
    buffer[8] = 'F';
    CHECK(p4_golden_bf_scan(buffer, n - 1, present, NULL, &scan) == P4_GOLDEN_BF_MALFORMED); /* section runs off the end */
    CHECK(p4_golden_bf_scan(buffer, 20, present, NULL, &scan) == P4_GOLDEN_BF_MALFORMED);
    CHECK(p4_golden_bf_scan(buffer, n, NULL, NULL, &scan) == P4_GOLDEN_BF_MALFORMED);
    const uint16_t truncated[][2] = {{0, 5}};
    n = build(buffer, truncated, 1); /* opcode 0 needs an immediate word that is not there */
    CHECK(p4_golden_bf_scan(buffer, n, present, NULL, &scan) == P4_GOLDEN_BF_MALFORMED);
    /* The gate logs each distinct (capability, subject) once. */
    CHECK(p4_golden_gate_log(P4_GOLDEN_GATE_BF, "a.bf", "x") == 1);
    CHECK(p4_golden_gate_log(P4_GOLDEN_GATE_BF, "a.bf", "x") == 0);
    CHECK(p4_golden_gate_log(P4_GOLDEN_GATE_ASSET, "a.bf", "x") == 1);
    CHECK(p4_golden_gate_log(P4_GOLDEN_GATE_BF, "b.bf", NULL) == 1);
    puts("golden_bf_scan: ok");
    return 0;
}
