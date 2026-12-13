/* SPDX-License-Identifier: LicenseRef-reconstructed */
/* The delta-time mode (docs/platform/delta_time.md, include/p4pc/dt.h): the update loop at display rate for the converted parts of the game.
 *
 * One update of the game is one kwlnRunFrame. In the mode an update is either a tick update (a 30 Hz tick has been crossed: everything the PS2
 * does per update runs, as it does today) or a sub-tick update (nothing discrete runs: only the tasks that are converted to continuous state, and the
 * flip). The mode is on for an update only while every task alive is known (the roster below): a game state with an unknown task (a menu, a
 * battle, a shop) runs at the PS2's own 30 Hz update, exactly as the pinned game. */
#include "p4pc/dt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4pc/gmem.h"
#include "p4pc/os.h"
#include "p4pc/platform.h"
#include "config/p4cfg.h"
#include "p4pc/settings.h"

float p4_dt = 1.0f;
int32_t p4_dt_ticks = 1;
int32_t p4_dt_active = 0;

extern int32_t p4pc_pad_peek_packet(uint8_t *out) __attribute__((weak));

/* ---- configuration ---- */

static uint32_t sRate;
static int sRateInit;

/* The Config row: Frame rate cycles 30 (the PS2's own update everywhere) and the rates the mode supports; the choice is saved and takes effect at the
 * next update. */
static const uint32_t kRates[] = {30, 60, 90, 120, 144};

static void rateFormat(char *value, size_t capacity, void *unused)
{
    (void)unused;
    snprintf(value, capacity, "%u", (unsigned)p4dt_rate());
}

static void rateAdjust(int direction, void *unused)
{
    const uint32_t cur = p4dt_rate();
    size_t i = 0, n = sizeof kRates / sizeof kRates[0];
    char text[16];

    (void)unused;
    for (size_t k = 0; k < n; k++)
        if (kRates[k] <= cur)
            i = k;
    if (direction == 0)
        direction = 1;
    i = (i + n + (size_t)(direction > 0 ? 1 : n - 1)) % n;
    snprintf(text, sizeof text, "%u", (unsigned)kRates[i]);
    if (p4cfg_set_str("video.framerate", text) == 0) {
        sRate = kRates[i];
        fprintf(stderr, "p4pc dt: frame rate %u (Config)\n", (unsigned)sRate);
    } else {
        p4_settings_message("Save failed. Nothing changed.");
    }
}

uint32_t p4dt_rate(void)
{
    if (!sRateInit) {
        static const P4SettingsEntry row = {.label = "Frame rate", .format = rateFormat, .adjust = rateAdjust, .flags = 0,
                                            .description = "Updates a second where the game runs on delta time (the field so far); the rest stays at 30."};
        const char *v = p4cfg_get("video.framerate");

        sRateInit = 1;
        /* Opt-in: with no setting every run (player, tests, gates, captures, the lockstep) gets the PS2's 30. */
        sRate = p4dt_parse_rate(v, P4DT_RATE_PLAYER_DEFAULT);
        if (sRate > P4DT_RATE_MIN)
            fprintf(stderr, "p4pc dt: delta-time mode, %u updates/s where the roster allows (video.framerate)\n", (unsigned)sRate);
        if (p4cfg_player_run())
            p4_settings_register(&row);
    }
    return sRate;
}

/* ---- the roster ----
 * CONT: a task that runs on every update of the mode: converted (its continuous state advances by p4_dt, its counters by p4_dt_ticks) or with no
 *       per-tick state at all. Everything that draws each update is here, because the ordering table is rebuilt every update.
 * OK:   a task with no drawing that runs on the 30 Hz tick only (its update is skipped on a sub-tick update): a state machine, a loader, a service.
 * Anything else alive turns the mode off for the update. P4PC_DT_CONT / P4PC_DT_OK add names (';' separated), P4PC_DT_ANY=1 admits every task
 * as OK: experiments, never a player. */
static const char *const kCont[] = {
    /* the frame itself */
    "clear ot", "mainDraw(drawOt)", "--- showraster ---", "draw scene(linkOt)", "effect_after", "shadow map camera", "renderTex for shadow",
    /* the player, the collision world and the camera */
    "field event", "rotate pc", "collision controler", "collision update", "field camera controler", "SceneManager Task", "SceneManager Draw",
    /* what the field draws every update */
    "field filter", "field 2d panel", "player icon draw", "DayMonDraw", "fadeDraw", "CalcMsgMng", "itfMsgEff", "bustup",
    /* the NPCs of the field: path walks and turns (slice 1b) */
    "npc control",
    NULL,
};
static const char *const kOk[] = {
    "fontMan", "MsgAssist", "sequence observer", "loadingProc", "fadeCalc", "effect_crossfade", "effect_epl", "nLine", "fclBank", "DayMonMain",
    "field root", "draw cylinder", "epl(kosaka)",
    NULL,
};

static int nameIn(const char *const *table, const char *name)
{
    int i;

    for (i = 0; table[i] != NULL; i++)
        if (strncmp(table[i], name, 0x18) == 0)
            return 1;
    return 0;
}

static int envList(const char *env, const char *name)
{
    const char *p = getenv(env);
    size_t n = strnlen(name, 0x18);

    while (p != NULL && *p != '\0') {
        const char *e = strchr(p, ';');
        size_t len = e != NULL ? (size_t)(e - p) : strlen(p);

        if (len == n && strncmp(p, name, n) == 0)
            return 1;
        p = e != NULL ? e + 1 : p + len;
    }
    return 0;
}

#define TASK_PRIORITY 0x20u
#define TASK_NEXT_IN_LIST 0x3Cu

static uint32_t g32(uint32_t guest, uint32_t off)
{
    return P4_G32(guest + off);
}

/* A task on the roster that is only idle part of the time: the mode is on only while it is idle (the fade is not fading, no icon, no effect plays). */
static int idleFade(uint32_t node)
{
    uint32_t work = P4_GPDATA(uint32_t, 0xB1CC);

    (void)node;
    return work == 0 || P4_G32(work) == 0;
}

static int idleIcon(uint32_t node)
{
    uint32_t work = g32(node, 0x38);

    return work == 0 || P4_G32(work + 4) == 0;
}

static int idleEpl(uint32_t node)
{
    uint32_t work = g32(node, 0x38);

    return work == 0 || P4_G32(work) != 2;
}

static const struct {
    const char *name;
    int (*idle)(uint32_t node);
} kIdle[] = {
    {"fadeCalc", idleFade},
    {"player icon draw", idleIcon},
    {"epl(kosaka)", idleEpl},
};

static int taskCont(const char *name)
{
    return nameIn(kCont, name) || envList("P4PC_DT_CONT", name);
}

static int taskOk(const char *name)
{
    static int any = -1;

    if (any < 0)
        any = getenv("P4PC_DT_ANY") != NULL && getenv("P4PC_DT_ANY")[0] == '1';
    return any || nameIn(kOk, name) || envList("P4PC_DT_OK", name);
}

int p4dt_task_runs_sub(const char *name)
{
    return taskCont(name);
}

/* ---- the task lists ---- */

#define LIST_RUNNING 0x00764AF4u /* iGpffffba04 */
#define LIST_WAITING 0x00764ADCu /* iGpffffb9ec */

/* 1 when every live task is on the roster and the field is running; the names of the others are logged once (P4PC_DT_LOG). */
static int rosterAllows(void)
{
    static int logOn = -1;
    static char seen[64][0x19];
    static int nseen;
    static size_t sLastBusy;
    uint32_t heads[2] = {LIST_RUNNING, LIST_WAITING};
    int field = 0, ok = 1, l;

    if (logOn < 0)
        logOn = getenv("P4PC_DT_LOG") != NULL;
    for (l = 0; l < 2; l++) {
        uint32_t node = g32(heads[l], 0);
        int guard = 0;

        while (node != 0 && guard++ < 2048) {
            const char *name = (const char *)P4_G2H(node);

            if (strncmp(name, "field root", 0x18) == 0)
                field = 1;
            {
                size_t k;

                for (k = 0; k < sizeof kIdle / sizeof kIdle[0]; k++)
                    if (strncmp(kIdle[k].name, name, 0x18) == 0 && !kIdle[k].idle(node)) {
                        ok = 0;
                        if (logOn && sLastBusy != k + 1) {
                            sLastBusy = k + 1;
                            fprintf(stderr, "p4pc dt: task \"%s\" is busy (flip %u)\n", kIdle[k].name, (unsigned)p4pc_flip_count());
                        }
                    }
            }
            if (!taskCont(name) && !taskOk(name)) {
                ok = 0;
                if (logOn && nseen < 64) {
                    int i;

                    for (i = 0; i < nseen; i++)
                        if (strncmp(seen[i], name, 0x18) == 0)
                            break;
                    if (i == nseen) {
                        memcpy(seen[nseen], name, 0x18);
                        seen[nseen][0x18] = 0;
                        nseen++;
                        fprintf(stderr, "p4pc dt: task \"%.24s\" is not on the roster (flip %u)\n", name, (unsigned)p4pc_flip_count());
                    }
                }
            }
            node = g32(node, TASK_NEXT_IN_LIST);
        }
    }
    return field && ok;
}

/* ---- the update loop ---- */

static P4DtClock sMeasure; /* the step of each update, on p4pc_dt_clock_ns */
static P4DtClock sGrid;    /* the deadlines of the flips, on the scheduler's time */
static int sOn;
static uint64_t sUpdates, sSubs, sTicks, sOffUpdates;

void p4dt_begin_update(void)
{
    const uint32_t rate = p4dt_rate();

    if (rate <= P4DT_RATE_MIN || !rosterAllows()) {
        if (sOn) {
            sOn = 0;
            p4pc_dt_carry_slack_ns(0);
            if (getenv("P4PC_DT_LOG") != NULL)
                fprintf(stderr, "p4pc dt: off at flip %u after %llu updates (%llu sub-tick)\n", (unsigned)p4pc_flip_count(), (unsigned long long)sUpdates,
                        (unsigned long long)sSubs);
        }
        p4_dt = 1.0f;
        p4_dt_ticks = 1;
        p4_dt_active = 0;
        sOffUpdates++;
        return;
    }
    if (!sOn) {
        sOn = 1;
        p4dtc_reset(&sMeasure, rate);
        p4dtc_reset(&sGrid, rate);
        {
            /* The carried clock keeps its own late limit (kernel_thread.c KT_CARRY_MAX_NS): a shorter one drops scheduler time at every late wait and the audio's
             * stream producers, which run on that clock, fall behind the device (docs/platform/delta_time.md). P4PC_DT_SLACK_MS overrides it for an experiment. */
            const char *sl = getenv("P4PC_DT_SLACK_MS");
            p4pc_dt_carry_slack_ns(sl != NULL ? (uint64_t)(atof(sl) * 1e6) : 0);
        }
        if (getenv("P4PC_DT_LOG") != NULL)
            fprintf(stderr, "p4pc dt: on at flip %u (%u/s)\n", (unsigned)p4pc_flip_count(), (unsigned)rate);
    }
    p4dtc_begin(&sMeasure, p4pc_dt_clock_ns() * P4DT_NS_UNITS, &p4_dt, &p4_dt_ticks);
    p4_dt_active = 1;
    sUpdates++;
    sTicks += (uint64_t)p4_dt_ticks;
    if (p4_dt_ticks == 0)
        sSubs++;
}

void p4dt_end_update(void)
{
}

int p4dt_sub_update(void)
{
    return p4_dt_active != 0 && p4_dt_ticks == 0;
}

void p4dt_probe_frame(unsigned flip);

void p4dt_flip(void)
{
    p4dt_probe_frame(p4pc_flip_count() + 1u);
    if (!p4_dt_active) {
        p4pc_vsync_wait();
        return;
    }
    /* The deadline of the next update: the fixed grid of the rate, on the scheduler's time. */
    p4pc_dt_flip(p4dtc_deadline(&sGrid, p4pc_dt_sched_ns() * P4DT_NS_UNITS) / P4DT_NS_UNITS, p4_dt_ticks != 0);
}

/* ---- the pad of a sub-tick update ---- */

#define PAD_MASTER 0x008C02E0u /* D_008C02E0: two SdkPadRecord of 0x4A bytes */
#define PAD_RECORDS 0x94u

void p4dt_pad_live(uint8_t *out)
{
    uint8_t pkt[32];
    uint8_t *rec = out; /* record 0 */
    uint16_t buttons, cooked;
    uint8_t lx, ly, rx, ry;
    int analog = 0;

    memcpy(out, P4_G2H(PAD_MASTER), PAD_RECORDS);
    memset(pkt, 0, sizeof pkt);
    pkt[0] = 0xFF;
    if (p4pc_pad_peek_packet != NULL && p4pc_pad_peek_packet(pkt) != 0 && pkt[0] == 0 &&
        (pkt[1] == 0x41 || pkt[1] == 0x73 || pkt[1] == 0x79)) {
        analog = pkt[1] != 0x41;
        buttons = (uint16_t)(((uint8_t)~pkt[2] << 8) | (uint8_t)~pkt[3]);
    } else {
        buttons = 0;
    }
    /* SdkPadRecord (include/sdk_pad_record.h): buttons +0x0C, pressed +0x0E, repeat +0x12, directions +0x16, directionPressed +0x18, the sticks +0x1C..0x1F
     * (leftX, leftY, rightX, rightY = packet 6, 7, 4, 5), and sdkPadCookInput's rule for the direction bits. */
    lx = analog ? pkt[6] : 0x80;
    ly = analog ? pkt[7] : 0x80;
    rx = analog ? pkt[4] : 0x80;
    ry = analog ? pkt[5] : 0x80;
    cooked = (uint16_t)(buttons & 0xF0);
    if (lx > 0xA5) cooked |= 0x2000;
    if (lx < 0x5B) cooked |= 0x8000;
    if (ly > 0xA5) cooked |= 0x4000;
    if (ly < 0x5B) cooked |= 0x1000;
    if (rx > 0xA5) cooked |= 0x40;
    if (rx < 0x5B) cooked |= 0x80;
    if (ry > 0xA5) cooked |= 0x20;
    if (ry < 0x5B) cooked |= 0x10;
    memcpy(rec + 0x0C, &buttons, 2);
    memset(rec + 0x0E, 0, 2);  /* pressed: edges belong to the tick */
    memset(rec + 0x12, 0, 2);  /* repeat */
    memcpy(rec + 0x16, &cooked, 2);
    memset(rec + 0x18, 0, 2);  /* directionPressed */
    rec[0x1C] = lx;
    rec[0x1D] = ly;
    rec[0x1E] = rx;
    rec[0x1F] = ry;
}

/* ---- P4PC_DT_PROBE: what each task of the field does per update ---- */

typedef struct {
    char name[0x19];
    uint32_t prio;
    uint64_t calls, nodes, records;
} ProbeRow;

static ProbeRow sProbe[256];
static int sProbeRows;
static int sProbeOn = -1;
static uint32_t sProbeEvery;
static uint32_t sNodesBefore;
static unsigned long long sRecordsBefore;
extern void p4gl_rt_counters(unsigned long long out[6]) __attribute__((weak));

static unsigned long long recordsNow(void)
{
    unsigned long long c[6] = {0, 0, 0, 0, 0, 0};

    if (p4gl_rt_counters != NULL)
        p4gl_rt_counters(c);
    return c[0];
}

#define OT_BUCKETS 0x00793E80u
#define OT_BUCKET_COUNT 0xD8u

static uint32_t otNodes(void)
{
    uint32_t n = 0, b;

    for (b = 0; b < OT_BUCKET_COUNT; b++) {
        uint32_t node = g32(OT_BUCKETS + b * 0x30u, 0);
        int guard = 0;

        while (node != 0 && guard++ < 20000) {
            n++;
            node = g32(node, 0);
        }
    }
    return n;
}

static int probeOn(void)
{
    if (sProbeOn < 0) {
        const char *e = getenv("P4PC_DT_PROBE");

        sProbeOn = e != NULL && e[0] != '\0' && e[0] != '0';
        sProbeEvery = sProbeOn ? (uint32_t)atoi(e) : 0;
        if (sProbeOn && sProbeEvery < 2)
            sProbeEvery = 300;
    }
    return sProbeOn;
}

void p4dt_probe_task_begin(const void *task)
{
    (void)task;
    if (probeOn()) {
        sNodesBefore = otNodes();
        sRecordsBefore = recordsNow();
    }
}

static void probeReport(void)
{
    int i;

    fprintf(stderr, "p4pc dtprobe: flip %u, %d tasks seen (the window since the last report: calls = updates the task ran, nodes = ordering-table nodes it queued, gl = GL records it issued itself)\n",
            (unsigned)p4pc_flip_count(), sProbeRows);
    for (i = 0; i < sProbeRows; i++) {
        if (sProbe[i].calls != 0)
            fprintf(stderr, "p4pc dtprobe: prio %5u  %-26s calls %6llu  nodes/call %6.2f  gl/call %7.2f\n", (unsigned)sProbe[i].prio, sProbe[i].name,
                    (unsigned long long)sProbe[i].calls, (double)sProbe[i].nodes / (double)sProbe[i].calls,
                    (double)sProbe[i].records / (double)sProbe[i].calls);
        sProbe[i].calls = sProbe[i].nodes = sProbe[i].records = 0;
    }
}

void p4dt_probe_task_end(const void *task)
{
    const char *name = (const char *)task;
    uint32_t added, i;

    if (!probeOn())
        return;
    added = otNodes() - sNodesBefore;
    for (i = 0; i < (uint32_t)sProbeRows; i++)
        if (strncmp(sProbe[i].name, name, 0x18) == 0)
            break;
    if (i == (uint32_t)sProbeRows) {
        if (sProbeRows >= 256)
            return;
        memcpy(sProbe[i].name, name, 0x18);
        sProbe[i].name[0x18] = 0;
        sProbe[i].prio = *(const uint32_t *)(name + TASK_PRIORITY);
        sProbeRows++;
    }
    sProbe[i].calls++;
    sProbe[i].nodes += (added & 0x80000000u) ? 0u : added; /* the clear-ot task empties the table */
    sProbe[i].records += recordsNow() - sRecordsBefore;
}

void p4dt_probe_frame(unsigned flip)
{
    if (probeOn() && sProbeEvery != 0 && flip % sProbeEvery == 0)
        probeReport();
}
