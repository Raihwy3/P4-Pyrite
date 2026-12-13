/* Golden hang watchdog decision step and limit parsing (owner ruling D-D): pure, no thread. */
#include "../src/platform/golden/golden_watchdog.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(void)
{
    P4GoldenWatchdog w = {0, 0, 0};
    /* Not armed while no frame was produced: boot and loading never trip it. */
    CHECK(!p4_golden_watchdog_step(&w, 0, 0, 1000));
    CHECK(!p4_golden_watchdog_step(&w, 0, 5000000, 1000));
    CHECK(!w.armed);
    CHECK(!p4_golden_watchdog_step(&w, 7, 10000, 1000));
    CHECK(w.armed);
    CHECK(!p4_golden_watchdog_step(&w, 7, 10999, 1000));
    CHECK(p4_golden_watchdog_step(&w, 7, 11000, 1000));
    /* Any frame progress rearms the window. */
    CHECK(!p4_golden_watchdog_step(&w, 8, 11500, 1000));
    CHECK(!p4_golden_watchdog_step(&w, 8, 12499, 1000));
    CHECK(p4_golden_watchdog_step(&w, 8, 12500, 1000));
    /* Limit 0 disables; a NULL state never fires. */
    CHECK(!p4_golden_watchdog_step(&w, 8, 99999999, 0));
    CHECK(!p4_golden_watchdog_step(NULL, 8, 99999999, 1000));
    /* The 32-bit frame counter wrapping is progress, not a stall. */
    P4GoldenWatchdog v = {0, 0, 0};
    CHECK(!p4_golden_watchdog_step(&v, 0xffffffffu, 100, 1000));
    CHECK(!p4_golden_watchdog_step(&v, 0u, 600, 1000));
    CHECK(!p4_golden_watchdog_step(&v, 0u, 1599, 1000));
    CHECK(p4_golden_watchdog_step(&v, 0u, 1600, 1000));
    /* Override parsing: only plain decimal seconds; 0 disables; junk and absurd values keep the default. */
    CHECK(p4_golden_watchdog_limit_seconds(NULL) == P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS);
    CHECK(p4_golden_watchdog_limit_seconds("") == P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS);
    CHECK(p4_golden_watchdog_limit_seconds("0") == 0);
    CHECK(p4_golden_watchdog_limit_seconds("45") == 45);
    CHECK(p4_golden_watchdog_limit_seconds("4x") == P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS);
    CHECK(p4_golden_watchdog_limit_seconds("-3") == P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS);
    CHECK(p4_golden_watchdog_limit_seconds("99999999999999999999") == P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS);
    return 0;
}
