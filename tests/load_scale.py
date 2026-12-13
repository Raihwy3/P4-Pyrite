"""Time limits for tests that run real process trees (git, ssh stubs, bash, containers' tools).

A limit in such a test only has to tell a stuck child from a slow one. The land hosts run lane checks at nice 15
beside builds and other agents' receipts (load several times the core count), where a child that takes 12 s idle can
take 40 s: a fixed `timeout=30` then fails a land check for a candidate that did nothing wrong (land checks 8127,
3849, 2026-11-25/26). `scaled(seconds)` stretches a limit with the host's load and never shrinks it, so a hung child
still fails, only later; a passing test never waits for it.

P4PC_TEST_TIMEOUT_SCALE=<n> pins the factor (CI hosts that want a fixed bound, or a local run that wants it tight).
"""
import os

FLOOR = 4.0     # the smallest factor: idle hosts too see 3x swings between a cold and a warm page cache
CEILING = 24.0  # a child still stuck after 24x its idle limit is not slow


def factor():
    pinned = os.environ.get("P4PC_TEST_TIMEOUT_SCALE")
    if pinned:
        return max(1.0, float(pinned))
    try:
        load = os.getloadavg()[0]
    except (AttributeError, OSError):
        return FLOOR
    return min(CEILING, max(FLOOR, 2.0 * load / (os.cpu_count() or 1)))


def scaled(seconds):
    return seconds * factor()
