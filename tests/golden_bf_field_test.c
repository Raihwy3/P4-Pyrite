/* Golden-only BF command table (include/p4pc/golden_bf_field.h): registration, mode gate, result/params contract and the
 * named stop. Synthetic commands only; the real commands are tested by their own sections once registered. */
#include <setjmp.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "p4pc/game_mode.h"

static P4GameMode test_mode = P4_GAME_MODE_PS2;
static jmp_buf stopped;
static char stop_reason[256];
static int calls, slot_reads, returns;
static int32_t returned;
static int32_t slot_value = -1, slot_value1;
int32_t scrGetParamInt(int32_t index) { ++slot_reads; return index == 0 ? slot_value : index == 1 ? slot_value1 : 0; }
void scrSetReturnInt(int32_t value) { ++returns; returned = value; }
static uint32_t cmd_yield(void) { ++calls; return 0; }
static uint32_t cmd_done(void) { ++calls; return 1; }
#define P4_GOLDEN_BF_FIELD_TEST_COMMANDS \
    {0x1100u, 0, cmd_done, "synthetic-done"}, \
    {0x4100u, 2, cmd_yield, "synthetic-yield"},
#include "../src/platform/golden/golden_bf_field.c"

P4GameMode p4_game_mode(void) { return test_mode; }
void p4_package_boot_runtime_failed(const char *reason)
{
    snprintf(stop_reason, sizeof stop_reason, "%s", reason);
    longjmp(stopped, 1);
}

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "golden_bf_field_test:%d: %s\n", __LINE__, #c); ++failures; } } while (0)

int main(void)
{
    uint32_t result = 7;
    int32_t params = 9;
    /* Registration is mode independent: the load scan and the dispatcher share one authority. */
    CHECK(p4_golden_bf_field_registered(1, 0x33));
    CHECK(p4_golden_bf_field_registered(4, 1));
    CHECK(!p4_golden_bf_field_registered(4, 4) && !p4_golden_bf_field_registered(4, 0));
    for (unsigned id = 1; id <= 3; ++id) CHECK(p4_golden_bf_field_registered(4, id));
    CHECK(!p4_golden_bf_field_registered(0, 143) && !p4_golden_bf_field_registered(0, 148));
    for (unsigned id = 144; id <= 147; ++id) CHECK(p4_golden_bf_field_registered(0, id));
    CHECK(!p4_golden_bf_field_registered(1, 0x33 + 1) && !p4_golden_bf_field_registered(4, 5));
    CHECK(!p4_golden_bf_field_registered(0x100, 0) && !p4_golden_bf_field_registered(0, 0x1000));
    /* PS2 mode never reaches a Golden handler. */
    test_mode = P4_GAME_MODE_PS2;
    CHECK(!p4_golden_bf_field_active());
    CHECK(!p4_golden_bf_field_call(0x1100u, &result, &params) && result == 7 && params == 9 && calls == 0);
    /* Golden mode: handler result and argument count reach the interpreter. */
    test_mode = P4_GAME_MODE_GOLDEN;
    CHECK(p4_golden_bf_field_active());
    CHECK(p4_golden_bf_field_call(0x1100u, &result, &params) && result == 1 && params == 0 && calls == 1);
    CHECK(p4_golden_bf_field_call(0x4100u, &result, &params) && result == 0 && params == 2 && calls == 2);
    /* An unregistered id is left to the retail path; the interpreter then stops by name. */
    result = 7; params = 9;
    CHECK(!p4_golden_bf_field_call(0x0098u, &result, &params) && result == 7 && params == 9 && calls == 2);
    CHECK(!p4_golden_bf_field_call(0x4004u, &result, &params));
    CHECK(!p4_golden_bf_field_call(0x1100u, NULL, &params));
    /* 144..147: start/wait both continue at once; 146 pops its one argument (the slot). */
    {
        static const struct { uint32_t id; int32_t params; } want[] = {{144, 0}, {145, 0}, {146, 1}, {147, 0}};
        for (unsigned i = 0; i < 4; ++i) {
            result = 0; params = -5; slot_reads = 0;
            CHECK(p4_golden_bf_field_call(want[i].id, &result, &params) && result == 1 && params == want[i].params);
            CHECK(slot_reads == (want[i].id == 146 ? 1 : 0));
        }
        p4_golden_bf_field_call(145, &result, &params);
        CHECK(result == 1); /* a wait without a start continues (the 2020 forever-yield is not reproduced) */
        slot_value = 3; p4_golden_bf_field_call(146, &result, &params);
        CHECK(p4_golden_bf_field_stamp_location() == 3); /* the location code of the save header */
    }
    /* 4147: no result, never yields. 16385..16387: bit 16 set by the start, absent query answers 1, the end clears it. */
    result = 0; params = -5; returns = 0;
    CHECK(p4_golden_bf_field_call(4147, &result, &params) && result == 1 && params == 0 && returns == 0);
    CHECK(!p4_golden_bf_field_another_world());
    CHECK(p4_golden_bf_field_call(16385, &result, &params) && result == 1 && params == 0 && p4_golden_bf_field_another_world());
    CHECK(p4_golden_bf_field_call(16386, &result, &params) && result == 1 && params == 0 && returns == 1 && returned == 1);
    CHECK(p4_golden_bf_field_call(16387, &result, &params) && result == 1 && params == 0 && !p4_golden_bf_field_another_world());
    /* The ten Golden-only commands of field.bf: the "object absent" branch of each exact handler; none yields (every return is 1), the three queries answer 0. */
    {
        static const struct { uint32_t id; int32_t params; int answers; } absent[] = {
            {141, 0, 0}, {154, 0, 0}, {155, 0, 0}, {156, 0, 0}, {4149, 0, 0}, {4150, 0, 1}, {4151, 0, 1}, {4155, 0, 1}, {4167, 4, 0}, {4168, 0, 0}};
        for (unsigned i = 0; i < sizeof absent / sizeof absent[0]; ++i) {
            result = 7; params = -5; returns = 0; returned = -1; slot_reads = 0;
            CHECK(p4_golden_bf_field_registered(absent[i].id >> 12, absent[i].id & 0xfff));
            CHECK(p4_golden_bf_field_call(absent[i].id, &result, &params) && result == 1 && params == absent[i].params);
            CHECK(returns == absent[i].answers && (!absent[i].answers || returned == 0) && slot_reads == 0);
        }
    }
    /* The scheduler / dungeon.bf / event-script commands (bf-scheduler-golden-only-commands-table.md section 6): argument counts, results, none yields. */
    {
        static const struct { uint32_t id; int32_t params; int answers; } sched[] = {
            {132, 2, 0}, {150, 2, 0}, {151, 0, 0}, {164, 0, 0}, {188, 0, 0}, {4152, 0, 1}, {4153, 0, 1}, {4154, 0, 1}, {4162, 0, 1}, {4163, 1, 0}, {12363, 0, 0}, {12356, 1, 0}, {12357, 4, 0}};
        for (unsigned i = 0; i < sizeof sched / sizeof sched[0]; ++i) {
            result = 7; params = -5; returns = 0; returned = -1; slot_reads = 0;
            CHECK(p4_golden_bf_field_registered(sched[i].id >> 12, sched[i].id & 0xfff));
            CHECK(p4_golden_bf_field_call(sched[i].id, &result, &params) && result == 1 && params == sched[i].params);
            CHECK(returns == sched[i].answers && (!sched[i].answers || returned == 0) && slot_reads == 0);
        }
        /* the first-days commands (bf-first-days-golden-only-commands.md): argument counts and the absent-object answers; none yields */
        static const struct { uint32_t id; int32_t params; int answers; int32_t value; } first[] = {
            {125, 0, 0, 0}, {126, 0, 0, 0}, {127, 0, 0, 0}, {128, 1, 0, 0}, {130, 0, 0, 0}, {138, 0, 1, 2}, {140, 2, 0, 0}, {176, 0, 1, 0}, {189, 0, 0, 0}, {190, 0, 0, 0}, {191, 2, 0, 0},
            {4156, 0, 0, 0}, {4158, 0, 0, 0}, {4159, 0, 0, 0}, {4160, 2, 0, 0}, {4161, 1, 0, 0}, {4164, 2, 0, 0}, {4165, 1, 0, 0}, {4175, 0, 1, 0}, {12364, 3, 1, 0}};
        for (unsigned i = 0; i < sizeof first / sizeof first[0]; ++i) {
            result = 7; params = -5; returns = 0; returned = -1; slot_reads = 0;
            CHECK(p4_golden_bf_field_registered(first[i].id >> 12, first[i].id & 0xfff));
            CHECK(p4_golden_bf_field_call(first[i].id, &result, &params) && result == 1 && params == first[i].params);
            CHECK(returns == first[i].answers && (!first[i].answers || returned == first[i].value) && slot_reads == 0);
        }
        /* still refused by name: 4166, 12359, 12365, the quiz/channel family */
        static const uint32_t refused[] = {4166, 12359, 12365, 161, 163, 169, 178, 182, 186};
        for (unsigned i = 0; i < sizeof refused / sizeof refused[0]; ++i) CHECK(!p4_golden_bf_field_registered(refused[i] >> 12, refused[i] & 0xfff));
        /* 12355 / 12360: the exact ten-dword array */
        CHECK(p4_golden_bf_field_registered(3, 0x43) && p4_golden_bf_field_registered(3, 0x48));
        slot_value = 3; slot_value1 = 0x1234; returns = 0;
        CHECK(p4_golden_bf_field_call(12355, &result, &params) && result == 1 && params == 2 && returns == 0);
        slot_value = 9; slot_value1 = -77;
        CHECK(p4_golden_bf_field_call(12355, &result, &params) && result == 1);
        slot_value = 10; slot_value1 = 55;                                                   /* index 10 or more does nothing (unsigned compare) */
        CHECK(p4_golden_bf_field_call(12355, &result, &params) && result == 1);
        slot_value = -1; slot_value1 = 66;                                                   /* so does a negative index (huge unsigned) */
        CHECK(p4_golden_bf_field_call(12355, &result, &params) && result == 1);
        slot_value = 3;
        CHECK(p4_golden_bf_field_call(12360, &result, &params) && result == 1 && params == 1 && returned == 0x1234);
        slot_value = 9;
        CHECK(p4_golden_bf_field_call(12360, &result, &params) && returned == -77);
        slot_value = 4;
        CHECK(p4_golden_bf_field_call(12360, &result, &params) && returned == 0);
        slot_value = 10;
        CHECK(p4_golden_bf_field_call(12360, &result, &params) && returned == -1);          /* 0xFFFFFFFF */
        slot_value = -1;
        CHECK(p4_golden_bf_field_call(12360, &result, &params) && returned == 0);           /* the dword before the array reads 0 here */
        slot_value = -1; slot_value1 = 0;
    }
    test_mode = P4_GAME_MODE_PS2;
    CHECK(!p4_golden_bf_field_call(144, &result, &params));
    test_mode = P4_GAME_MODE_GOLDEN;
    if (!setjmp(stopped)) {
        p4_golden_bf_field_missing(0x4004u, "scheduler_12", 30782);
        CHECK(!"missing returned");
    } else {
        CHECK(strstr(stop_reason, "command 16388") && strstr(stop_reason, "group 4 index 4") &&
              strstr(stop_reason, "scheduler_12") && strstr(stop_reason, "30782"));
    }
    if (failures) return 1;
    puts("golden_bf_field_test ok");
    return 0;
}
