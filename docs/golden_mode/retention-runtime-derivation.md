# Can the retained PS2 values be derived at run time from the player's own executables? (study for decision D-A)

Status: **measured, aggregate counts only**. No object bytes, offsets or listings are recorded here.

Question (decision D-A): the 2,951 code-referenced guest-image objects whose Steam value could not be matched (L0 class
OPEN-retain, 175,165 B; see `golden-deviations.md`) need a value from somewhere. Committing PS2 bytes into the build is not
approved. Could the player's own `P4G.exe` supply them, located at run time?

Method: each object's PS2 bytes (from the developer's `SLUS_217.82`) were searched byte for byte in the file-backed
data and code sections of the original 32-bit 2020 `P4G.exe` (`.text`, `.rdata`, `.data`) and of the current 64-bit Steam
`P4G.exe` (`.shared`, `.sdata`, `.xpdata`, `.rdata`; the protected `.arch` section is not readable as data), and afterwards in the
read-only and data segments of the Switch update NSO (decompressed in memory; 1,870,824 B and 1,606,720 B).

| Result | Objects | Bytes | Share of bytes |
| --- | ---: | ---: | ---: |
| Searched | 2,951 | 175,165 | 100 % |
| Any identical copy in either executable | 848 | 10,356 | 5.9 % |
| Identical copy, object of at least 16 B | 129 | 6,719 | 3.8 % |
| ... and the copy is unique in one executable | 95 | 3,901 | 2.2 % |

Adding the Switch NSO changes the picture by one object: objects of at least 16 B with a copy in at least one of the three images are
130 (6,919 B, 4.0 % of the retained bytes); in the NSO alone 63 objects / 3,901 B, of which PRESENTATION 26 / 2,017 B.

Hits below 16 B are mostly coincidence (a 4-byte constant occurs somewhere in 8 MB of code). By class of the G-D2 list (objects of at
least 16 B with a copy): PRESENTATION 32 objects / 2,129 B of 38,513 B (5.5 %), BALANCE 40 / 928 B, PLATFORM 14 / 264 B,
UNRESOLVED 43 / 3,398 B.

Reading: **a run-time byte-identical lookup covers roughly 4 to 6 percent of the retained bytes.** The 231 objects above 64 B hold
117,705 B and are PS2-layout tables (pointers, MIPS struct layout, rows the Golden build widened or reordered); their bytes do not occur
in either Golden build. Getting their values needs per-table structural analysis or authored Golden-native drivers, not a
lookup. This study therefore does not change the finding in `golden-deviations.md`: retention without a disc needs the PS2 bytes in
the build (D-A) or the structural work (D-B), and a run-time search of the player's executables is not a substitute.
