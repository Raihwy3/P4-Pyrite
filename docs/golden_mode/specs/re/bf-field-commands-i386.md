# Golden BF field bank (group 1) from the original 32-bit Steam build

Status: **OBSERVED static reading of the 2020 i386 executable**; not a Steam/Switch behavior proof, not an implementation, not a lifted refusal. Written for the M11 field slice (`M11a`..`M11c`). Prose and address citations only: no code, data or listing is reproduced.

## 1. Why this build, and what it adds

The current Steam executable keeps most field-command helpers inside its protected `.arch` section, and the Switch NSO needs its own decompile for every body. The original 32-bit Steam executable (PE32 i386, PE timestamp 2020-06-29, SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`) has plain `.text`/`.rdata`/`.data`: no `.bind` section, no packed or encrypted code. It was read with RomWright's headless importer and decompiler (24,275 functions found; spec bundle: the x86 default language), plus a linear disassembler to settle every width and sign question. Nothing was executed, unpacked or emulated, and no key was touched. All addresses below are **virtual addresses of that image** (image base `0x400000`), not RVAs and not Switch or 64-bit Steam addresses.

What this reading contributes that the earlier handler specs did not have:

* the dispatcher contract of the retail interpreter (section 2), including what happens to an unresolved command ID;
* the registry layout and a mechanical cross-check against the 64-bit Steam and Switch registries (section 3);
* plain-code bodies for field helpers whose 64-bit Steam counterparts jump into `.arch` (command 4160 and its twin, section 5.1).

The 2020 build predates the 2023 Steam build that M11 pins. A body read here is therefore **corroboration and a way to fill protected gaps**, never an override: where the pinned Steam or Switch body is known and differs, that body wins and the difference is listed (section 6).

## 2. Dispatcher contract (retail i386 interpreter)

OBSERVED at `0x79A170` (the COMM opcode body; its address sits in the opcode dispatch table at `0xA622F8`):

* The COMM operand's low 16 bits form the packed command ID. `group = (id >> 12) & 0xFF`, `index = id & 0xFFF`.
* The group headers are an array of `{records pointer, record count}` pairs at `0xA5A790`. Group 0 = common (189 records), group 1 = field (80), group 2 = battle AI (294), group 3 = event (76), group 4 = facility (7). The records are 8 bytes: `{native function pointer, argument count}`. The same eight-byte pairs are the whole descriptor; there is no name, type or flag field.
* The command is **called straight through its record**: there is no `index < count` check, no null-pointer check and no group-range check in the COMM body. Count and presence helpers exist (`0x7999F0`, `0x799960`) but nothing in the image calls them (linear scan of every `call`/`jmp` rel32 in `.text`: zero callers; each is a dead helper).
* If the command returns zero the interpreter yields (result code 2) and does not advance or pop anything. Otherwise it subtracts the record's argument count from the stack depth and, only if the command left the PC alone, advances the PC by one word. The current-context pointer used by all argument accessors is stored in a global (`0x4E1CE1C` as an address in the image's data) just before the call.
* The integer argument accessor `0x79B510` takes an index in `ecx`: it reads slot `depth - index`, so index 0 is the **topmost** argument, and converts by tag (0 and 4: stored integer; 1: float truncated; 2: integer-bank load; 3: float-bank load, truncated; other tags: 0). Integer cells in this build are **32-bit**; the Switch and 64-bit Steam carriers are 64-bit (see `bf-vm-values.md`).
* A command publishes its BF result by writing the context's result tag byte (offset `+0x53`, set to 0 = integer) and the result integer (offset `+0x110`). A command that does not write them leaves the previous result in place.

Consequences for the M11 refusals:

1. **A script that actually executes a command whose record is null or outside its group faults in the retail build** (null call, or a read past the group array). So the 100 IDs with no descriptor anywhere (95 outside the registry and 5 with null functions) can only be reached by retail scripts on paths that never execute; they are not hidden features of the 2020 build. This is not proof that the 2023 build behaves the same (its dispatcher was not read here), and static presence in a script is still not proof of deadness, so the per-ID `pending:M11-unresolved-command-<id>` refusals stay. What it supports: **when the port meets an unresolved ID at run time, a clean abort with the ID named is a faithful outcome, and a silent no-op is not**.
2. The port's own dispatch must keep the retail yield/consume rule above (zero result = yield, otherwise consume exactly the registry argument count) and must not invent a bounds rule that retail lacks; the load-time scan (`golden_bf_scan.h`) is the place where an unimplemented ID is refused.

## 3. Registry cross-check against the M11 census

The 2020 i386 registry was read mechanically (the five group headers above) and compared with the census of the 227 IDs that the PS2 tables lack:

| Census class | IDs | In the 2020 i386 registry |
| --- | ---: | --- |
| nonnull in both current registries (127) | 127 | 122 have a function **and the identical argument count**; 5 have none (IDs 189, 190, 191, 12364, 12365: they are newer than the 2020 build) |
| outside the native descriptor tables (95) | 95 | outside here too |
| null native handler (5) | 5 | null here too |

So the descriptor tables agree on all 122 shared IDs (arity 122/122), which also corroborates that the 64-bit Steam and Switch arities listed in the M11 catalogs are real call arities and not artifacts of those registries.

## 4. Reading conventions for the commands below

* "Result" means the BF result register of section 2; "yield" means returning 0. Every command below returns 1 unless stated.
* `i0` is the topmost argument (accessor index 0). A command with N arguments consumes N slots by the dispatcher rule, whether or not it read them.
* Field objects: `0xA08D9C` holds a pointer to the field-scene root; its `+0x08` member is the current field map object (null outside a field map). The map object keeps per-kind entity lists (`+0x0C`, `+0x28`, `+0x30` are the heads of three of them), each entity linked through `+0x13C`. The entity lookup `0x757DD0` takes a 16-bit key whose bits 10..15 select a list (valid kinds 1..21) and walks it for the entity whose first halfword equals the key.
* `0xAF1AA0` is the controlled (player) entity; entity positions are three floats at `+0x270/+0x274/+0x278` (x, y, z). `0xDCABC0` is the current dungeon floor task (validity is tested by looking it up in the three live task lists, `0x82BCE0`); the floor keeps a 16 x 16 grid of 16-byte cells at `0xDCAC20`, addressed by `(z + 600) / 1200` and `(x + 600) / 1200` (1200 world units per cell).
* Named tasks are found by their string name with `0x82BC20` (hash plus compare over the task lists); the task's private data block hangs off `+0x40`.
* Labels like "costume" come from the task name strings the image itself contains (`party costume talk`, `RoomRack Setting`). They are the build's own names, not a claim about gameplay beyond what the body does.

## 5. The 27 field-bank commands

Argument counts are the registry values. Uses are all-installed script uses from the M11 census. Status values: **READ** = behavior read end to end here; **READ-PARTIAL** = the command body is read but named helper bodies are not; **OPEN** = not yet analysed beyond the shape listed.

| ID (hex) | Args | Uses | Handler | Behavior | Result | Status |
| --- | ---: | ---: | --- | --- | --- | --- |
| 4147 (0x1033) | 0 | 171 | `0x68C0C0` | Walks the map's entity list at `+0x28`. For each entity whose model block has bit 7 of byte `+0xDFC`: sets bit 1 of the dword at model `+0x318`, then tests 11 consecutive global flags starting at flag `0xCC0` (the flag bitmap is the dword array at `0x4E1CE40`); for a set flag, compares `flag - 0xCBF` with the byte at `+0x5C` of the matching 0x70-byte party record and clears bit 1 again on a match. The counter indexing the party record advances once per list entity. | none | READ-PARTIAL (party record layout, flag meaning) |
| 4149 (0x1035) | 0 | 9 | `0x68C1D0` | Copies a 0xA344-byte block from `0x4DE66F8` over the block at `0x4DDC3B0`. | none | READ (what the block is: OPEN) |
| 4150 (0x1036) | 0 | 90 | `0x68C200` | If the floor task is gone: result 0. Otherwise scans 24 rows x 16 slots of the floor's object table (`+0x118`, row-major by `row * 16 + slot`) for a live slot whose object has byte `+0xA8` equal to 1 **and** whose bit is set in the row's 16-bit mask (halfword array at `0x4E0A8B8`). Result 1 on the first hit, else 0. | 0/1 | READ |
| 4151 (0x1037) | 0 | 18 | `0x68C300` | Same scan as 4150 but the object test is byte `+0x04` equal to 6. | 0/1 | READ |
| 4152 (0x1038) | 0 | 63 | `0x68C400` | If the floor task is gone: 0. Otherwise takes the player's cell, maps it through the floor-cell neighbour finder `0x7703C0` to a representative cell, then scans the 15 resident actor slots (stride `0x750` from `0xAF37D8`): an actor with both pointers set whose cell maps to the same representative cell, whose floor cell has type in 9..14 and the high nibble of its flag byte equal to 2, and whose row/bit is **not** set in the 16-bit mask table, yields result 1. Otherwise 0. | 0/1 | READ-PARTIAL (cell types) |
| 4153 (0x1039) | 0 | 63 | `0x68C5B0` | If the floor task is gone: 0. Otherwise looks for an entry among 8 records (stride `0x16C` from `0x21EB3E20`) that is live and in the same representative cell as the player; result 1 if that record's second dword is 0, result 0 if it is nonzero; no match: 0. | 0/1 | READ-PARTIAL |
| 4154 (0x103A) | 0 | 99 | `0x68C720` | If the floor task exists: result 1 when the representative cell (via `0x7703C0`) of the player's own cell equals the representative cell of the cell whose coordinates are the two bytes stored at `0xDCAC12` and `0xDCAC13` (just before the 16 x 16 grid); otherwise 0. Result 0 when the floor task is gone. | 0/1 | READ-PARTIAL (what the two stored bytes are) |
| 4155 (0x103B) | 0 | 36 | `0x68C9D0` | Result 1 when the dword at `0xDDBE48` equals 1, else 0. | 0/1 | READ |
| 4156 (0x103C) | 0 | 36 | `0x68CCC0` | For 27 consecutive entity keys (list 0 of the map, via the lookup) clears bit 1 of the entity's dword `+0x28`. Then walks the list at map `+0x30`; each entity with bit 1 of its own `+0x28` set has its party animation record rebuilt: for six consecutive animation ids starting at 0x14 present in the entity's model slot table (`+0xDF8` list of 0x70-byte records) the record's 16-word transform is copied to a scratch transform, then a model refresh (`0x8339E0(0)`, `0x8338C0(2)`) is requested and the entity's bit 1 is set again. | none | READ-PARTIAL (transform and refresh helpers) |
| 4158 (0x103E) | 0 | 36 | `0x68D150` | Calls `0x696D90`, which allocates a task and starts the room/party selection work: it stores the byte 0x17, the current slot count, and a bit mask plus count of up to six party-member availability bytes (halfword stride from `0xDD854DC + 0x4D3`). | none | READ-PARTIAL |
| 4159 (0x103F) | 0 | 36 | `0x68D170` | Returns 1 (continue) when no task named `RoomRack Setting` exists, 0 (yield) while it does. | none | READ |
| 4160 (0x1040) | 2 | 3614 | `0x68D190` | See 5.1. | none | READ |
| 4161 (0x1041) | 1 | 3546 | `0x68D210` | See 5.1. | none | READ |
| 4162 (0x1042) | 0 | 63 | `0x68C810` | As 4152, but the scan covers the map's list at `+0x0C` instead of the resident actor slots. | 0/1 | READ-PARTIAL |
| 4163 (0x1043) | 1 | 36 | `0x68B940` | Reads `i0` and walks the map list at `+0x28` for entities whose key equals it; for each match a transform helper runs (`0x8280E0`), and if the scene root has a floor-side record (`+0xB8`) the animation slot id from `0x641FB0` is set to 5 in that record's table (or the default slot `+0x1C` when the helper returns a negative id). | none | READ-PARTIAL |
| 4164 (0x1044) | 2 | 324 | `0x68D270` | `i0` = entity key (low 16 bits, resolved as in 4160), `i1` = selector. With the entity's controller state block `S` (`controller + 0x40`): the owner task is entry `S+0x50` of the task table at `0xDCABE0`; its private block receives a flag dword: selector 0 stores 1, selector 1 stores 0, at owner-block `+0x74` when `S+0x54` is -1, otherwise at `+0x78 + 4 * S[+0x54]`. Any other selector, a missing field map or a missing entity does nothing. No bounds check on `S+0x50` or `S+0x54`. | none | READ-PARTIAL (the owner table's meaning) |
| 4165 (0x1045) | 1 | 162 | `0x68D330` | Resolves an entity like 4160 (key from `i0`, kind list as above); if found calls `0x673460` on its controller: the heavy path that picks an animation/action for the entity from the 36-byte rows at `0x21EB4A40` (matching the current map pair and the entity's two reference dwords), the global flags it names (rows `+0x18` and `+0x1C`), applies offsets 175.0 and 30.0 to a start height, and writes the chosen action id and slot back into the controller's state block. | none | READ-PARTIAL |
| 4166 (0x1046) | 0 | 463 | `0x689730` | Result = a signed byte from the per-day table of 6-byte rows at `0x9D2630` (three two-byte cells per row; only the low byte of a cell is read). The row is the signed halfword `A` at the start of the structure pointed to by `0xD85418` (the current day index); the cell is `+2` when the phase byte `B` at `+0x02` of that structure is 0 or 1 and `+4` when `B` is 2..5 (any other `B` behaves like 0..1). The same table is read by common 136 (cells `+0` and `+4`), so this is a per-day, per-time-of-day class (weather-like; the name is an inference). | s8 from table | READ |
| 4167 (0x1047) | 4 | 77 | `0x68CA10` | If a task named `party costume talk` already exists: nothing. Otherwise reads `i3 -> u16`, `i2 -> u16`, `i1 -> s32`, `i0 -> u16` (in accessor order 3, 2, 1, 0), allocates the 24-byte private block, creates the task, and stores: the mode `i0` mapped 0..6 -> 5..11 (any other value stores nothing and the block keeps its initial mode) into halfword `+0x0C`; `i1` into dword `+0x10` only when nonzero; `i2` into `+0x14`; `i3` into `+0x16`. | none | READ |
| 4168 (0x1048) | 0 | 136 | `0x68CB30` | Returns 1 when no task named `party costume talk` exists, 0 (yield) while it does. | none | READ |
| 4169 (0x1049) | 0 | 181 | `0x68CB50` | Result = halfword at task block `+0x16` of `party costume talk`; 0 when the task does not exist. **In this build the loaded halfword is zero-extended and then sign-extended from 16 bits again before it is stored: the BF value is a signed 16-bit number.** | s16 | READ |
| 4170 (0x104A) | 1 | 545 | `0x68CB90` | Writes the low halfword of `i0` into block `+0x16` when the task exists. | none | READ |
| 4171 (0x104B) | 0 | 86 | `0x68CBD0` | As 4169 for halfword `+0x14` (signed 16-bit result, 0 when absent). | s16 | READ |
| 4172 (0x104C) | 1 | 45 | `0x68CC10` | As 4170 for halfword `+0x14`. | none | READ |
| 4173 (0x104D) | 0 | 189 | `0x68CC50` | Result = dword at block `+0x10`; 0 when the task does not exist. | s32 | READ |
| 4174 (0x104E) | 1 | 36 | `0x68CC90` | Writes `i0` (32 bits) into block `+0x10` when the task exists. | none | READ |
| 4175 (0x104F) | 0 | 18 | `0x68D380` | Result = the dword stored in the structure referenced by `+0x20` of the private block of the task object at `0xDCABB0`; 0 when that object, or the referenced structure, is absent. | s32 | READ |

### 5.1 Commands 4160 and 4161 (the two most-used field commands, 7,160 uses)

OBSERVED. 4160 reads `i0` (low 16 bits only) and `i1` (full integer). It does nothing unless the field map object exists. It resolves the entity with key `0xC00 | (i0 & 0x3FF)`; if there is none it does nothing. Then:

* `i1 == 0`: call the controller helper **A** (`0x672D10`) with the entity's controller (`entity + 0x294`);
* `i1 == 1`: call helper **B** (`0x672FB0`) with the same controller;
* any other `i1`: nothing.

The controller's private state block (`controller + 0x40`) starts with a state number. Helper A snapshots the owning model's 16-float transform (model `+0x240..+0x27C`) into the state block (`+0x60..+0x9C`), normalizes the model's forward row (`+0x260..+0x268`) into a unit vector at `+0x30..+0x38` (the zero vector is replaced by length 1 before the square root), computes the unit vector from the entity towards the player (`0xAF1AA0`, using the position floats) into `+0x3C..+0x44`, and takes the dot product of the two. If it is **at least 0.2**: requests action pair (3, 8, 0), sets the model's scale-like float `+0x334` to 1.0 and sets the state to **7**. Otherwise it stores a value read through `model + 0x04 -> +0x188 -> +0x28C` (0 if either link is null) at `+0x24`, requests action (1, 4, 1), sets `+0x334` to 1.0 and sets the state to **5**. Helper B tests the dot product of the stored vectors **below 0.2**: if so it copies the forward vector over the player-direction vector, requests (1, 4, 1), sets `+0x334` to 1.0 and the state to **6**; otherwise it requests (0, 8, 1), sets `+0x334` to 1.0 and the state to **4**.

4161 reads `i0`, does nothing without a field map, resolves the entity as above and then **yields (returns 0) while the controller state is 5 or 6, otherwise returns 1**. So the pair is "start a turn towards the player or away from them" and "wait until that turn has finished"; the wait predicate (state 5 or 6, not only 5) is the same as in the pinned Steam reading (`4161`: object work state 5 or 6), so for this command the 2020 build and the current Steam build agree.

This closes the protected-boundary hypothesis in the earlier envelope for 4160: the two Steam helpers that jump into `.arch` are the counterparts of helpers A and B above. Their 2023 bodies are still not read; helper A and B are therefore **corroborating, not authoritative**, and the black-box card for 4160 stays the sign-off gate.

## 6. Differences against the pinned builds that matter for the port

| Item | 2020 i386 (this document) | Pinned reading (M11 catalogs) | Rule |
| --- | --- | --- | --- |
| 4169, 4171 result width | the halfword is loaded zero-extended and then sign-extended (`movzx` followed by `cwde`): **signed 16-bit** | Steam 2023: zero-extended u16; NSO: sign-extended | the 2023 Steam value wins for Golden; keep both readings in the vector set |
| 4161 wait predicate | state 5 or 6 | Steam: 5 or 6; NSO: only 5 | Steam wins (agreement) |
| Integer cell width | 32-bit | 64-bit (Steam 2023, Switch) | model the 64-bit carrier as specified; no behavior depends on the narrow cells for the 27 commands read |

## 7. Not done here

* Helpers named READ-PARTIAL above (the party record layout, the floor-cell neighbour finder's cell types, the action/animation request `0x827250`, the model refresh pair, the controller table `0xDCABE0`) still need their own contracts; none of this closes a persistent-write or save question (M11m).
* The other 95 handler IDs with an i386 body (common 64 minus 3 newer, event 14 minus 2, facility 5, battle 17) are not covered by this document.
* No emulation or run was performed; every statement is a static reading and carries the evidence level of section 1.
