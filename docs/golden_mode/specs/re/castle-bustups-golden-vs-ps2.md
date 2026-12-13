# Castle bust-ups: the request control (F5 86), the descriptor, and what the first dungeon's scenes ask for

Status: **control and descriptor decoded from the PS2 handler; census of the castle scenes in both games; reference module, map, tests**: `tests/golden_castle_bustups.py` (the F5 86 reader over an MSG1 bank, the descriptor, the day-window variant rule, the file names), `tests/golden_castle_bustups_test.py` (`golden_castle_bustups`), `golden-castle-bustups-map.json` (the request triples of both games, counts, the existence and transform checks; ids only). Sources: the PS2 handler `0x270100` (`frFontQueueBankRequestCommand` of `bmd-control-codes.md`) and the bank code `0x2E1030` / `0x2E1230` / `0x104510`; the PM1 message banks of the events E172..E180 and the `dungeon.bf` / `dungeon01.bf` / `dungeon00.bf` banks (`dungeon-floor-entries-golden-vs-ps2.md` section 7) of both games; the bust-up files of `bustup-golden-vs-ps2.md`. Closes the "castle bust-ups" item.

## 1. Result

* **The portrait of a message comes from the text itself**: the control **`F5 86`** (PS2 group 4, slot 6, handler `0x270100`) with four operands `(N, M, K, flag)` requests `bustup/b<N>_<M>_<K>.bin`; N is the character, M the expression / outfit set, K the variant. Golden uses the same control and the same operands (`message-bmd-golden-vs-ps2.md`: `F5 86` is kept as is, "the same request key as Golden's `0x2C58B0`").
* **The first dungeon's scenes (E172, E173, E174, E177, E178, E179, E180) and the floor banks request the identical set in both games: 41 triples = 80 files** (a variant of `0xFFFF` expands to four files), and **all 80 files exist in the PS2 volume and in Golden's install under the same name**: no portrait is missing for stage (a). Every one of the characters has a fitted per-character transform in `golden-bustup-ps2-map.json` (`transforms.by_character`), so the converter of `bustup-golden-vs-ps2.md` covers the castle without its default.

## 2. The control and the descriptor

`0x270100` reads four operands from the text stream (each a byte pair decoded `((lo - 1) & 255) | (hi == 255 ? 0 : ((hi - 1) & 255)) << 8`): **a = N**, **b = M**, **c = K**, **d = flag**. The request key is `(N << 16) | (M << 8) | K` (N, M, K taken as bytes) and the request goes to `fclBankTryQueueRequest(key, flags | 0x200, N)`, flags `0x100` when the fourth operand is 0 (every installed use passes 1). The bank manager (`fclBankQueueRequest` `0x2E1230`, `fclBankAcquire` `0x2E1030`: a free slot of two or a reusable one) hands the key to `fclBankSlotConfigure` (`0x104510`), which formats `bustup/b%d_%d_%d.bin` (format string `0x5DD6C0`). The settle control `F4 87` (`0x270390`) marks the request done.

**K = `0xFFFF` means "by the day window"**: the handler asks `calGetDayWindowFlags(date)` and takes `K = 1` (flags 0), `2` (bit 1 only), `3` (bit 0 only), `4` (both): the same character and set in the outfit of the day. The four files `b<N>_<M>_1..4.bin` must therefore all exist; in the castle's requests they do, in both games.

## 3. What the castle scenes request (map `requests`)

41 triples: character 2 (12 triples: sets 1, 4, 5, 9, 10..15, 17), character 3 (11: sets 1..5, 7, 10..14), character 4 (5: sets 70..74), character 8 (6: sets 1..6), characters 36 (3), 37 (2), 38 (1), 39 (1). The party members ask the by-day variant for the outfit sets 10..15 and a fixed variant 3 for the others; the castle cast (36..39, and 4 with the 70..74 sets) asks variant 0. The set of triples is **identical for the PS2 and the Golden banks** of every event and script, so the Golden dialogs show the same portraits as the PS2 ones.

## 4. Not verified

* The visual identity of the portraits (which character each N is, whether Golden's art for a name is the same character and outfit as the PS2's: `bustup-golden-vs-ps2.md` measured the silhouette fit per character, not the identity of each set).
* Requests created by scripts other than message text (`fclBank*` has one caller path found, the font control `0x270100`).
* The bust-ups of later dungeons.
