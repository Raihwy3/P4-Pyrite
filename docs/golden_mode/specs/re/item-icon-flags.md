# Item icon flags: retail selector and Golden differences

This specification establishes one Golden flag-icon selector and the PS2
counterpart. A Steam default atlas member is identified below; native SPR
support and the icon-resource adapter remain necessary.

## Golden flag-icon selector

For Steam build 10836033, `0x418930` sign-extends the item ID as a 16-bit
integer and reads the `u32` at offset 4 of its 68-byte row. It tests the
following masks in order and returns the sprite index of the **first** match,
or -1 when none matches. The drawing wrapper at `0x418860` skips the draw
when the selector returns -1; otherwise it draws that index using a texture
supplied by its caller. The selector itself performs no item-ID bounds check.
These Golden sprite indices are not PS2 icon modes.

### Steam 10836033 atlas ownership — OBSERVED

The Steam drawing path at `0x417D00`–`0x417DAA` takes an optional
texture/resource pointer from the item display record at `+0x20`. If it is
null, it calls `0x533480` with the name `init/c_main01x2.spr` and passes
the resulting pointer as the fifth argument to `0x418860`; a non-null
record pointer overrides this default. A second caller at `0x105570`–
`0x10563D` searches its resource list for the same name and passes that
resource to the same wrapper. These call paths therefore identify the
default item-icon sprite resource that supplies this selector's sprite
indices; they do not establish that every caller uses the default or that
every index in the numeric interval is selected.

The archive census identifies the English Steam member as
`data_e.cpk::init_free.bin::init/camp.arc::c_main01x2.spr`. This is an
archive-member ownership result, not a specification of the SPR's internal
texture layout or a completed asset decoder.

**CORROBORATED, Switch patch 131072 vs Steam 10836033:** Switch
`0x71002A6CD4`–`0x71002A6D28` likewise uses a record pointer at `+0x20`
when present; otherwise it resolves `init/c_main01x2.spr` via the name
pointer at `0x7100880800`, then invokes selector `0x71002A74B0`. Its
selector uses the same complete ordered mask/index table as Steam
`0x418930` (**CORROBORATED**, Switch `0x71002A74B0`). This removes the
default-resource ownership unknown in R6 but does not implement the
resource adapter or lift the boot refusal.

| Priority | Mask | Golden sprite index |
| ---: | ---: | ---: |
| 1 | `0x00000081` | `0x33` |
| 2 | `0x00000102` | `0x34` |
| 3 | `0x00000204` | `0x35` |
| 4 | `0x00000408` | `0x36` |
| 5 | `0x00000810` | `0x37` |
| 6 | `0x00001020` | `0x38` |
| 7 | `0x00002040` | `0x39` |
| 8 | `0x00004000` | `0x3B` |
| 9 | `0x00008000` | `0x3D` |
| 10 | `0x00010000` | `0x3F` |
| 11 | `0x00020000` | `0x40` |
| 12 | `0x00040000` | `0x3E` |
| 13 | `0x00080000` | `0x50` |
| 14 | `0x00100000` | `0x51` |
| 15 | `0x00400000` | `0x53` |
| 16 | `0x00800000` | `0x4F` |
| 17 | `0x01000000` | `0x52` |
| 18 | `0x02000000` | `0x54` |
| 19 | `0x00200000` | `0x4D` |
| 20 | `0x04000000` | `0x3C` |
| 21 | `0x08000000` | `0x4C` |
| 22 | `0x10000000` | `0x41` |

Synthetic Golden vectors:

| Flags | Result | Reason |
| ---: | ---: | --- |
| `0` | -1 | no matching flag |
| `0x00000104` | `0x34` | priority 2 precedes priority 3 |
| `0x00080000` | `0x50` | expanded bit 19 |
| `0x00200000` | `0x4D` | expanded bit 21 |
| `0x00600000` | `0x53` | bit 22 has priority over bit 21 |
| `0x02000000` | `0x54` | expanded bit 25 |
| `0x20000000` | -1 | bit 29 is not tested |

## Sprite-rectangle adapter

**CORROBORATED runtime lookup**, Switch `0x71002A7430` →
`0x710034C390` and `0x710034DC10`: a sprite resource's signed sprite
count is at `+0x326`; its entry-array pointer is at `+0x308`. Select entry
`array + 0x80 * sprite_index`. The signed 32-bit texture index at entry
`+0x14` selects a texture handle at resource `+0x108 + 8 * texture_index`.
The signed 32-bit coordinates at entry `+0x54`, `+0x58`, `+0x5C`,
`+0x60` are corners `(x0,y0)` and `(x1,y1)` in **logical texture
coordinates**, not necessarily physical TMX pixels. Their difference is the
unscaled logical destination size. Nonzero signed halfwords at `+0x74`,
`+0x76` override the respective destination dimensions, not the source
rectangle. Entry `+0x44/+0x48` contributes position offsets; entry `+0x18`
flag bits 0 and 1 swap texture coordinates (**SWITCH-ONLY**). A non-null
caller resource is an override, so always resolve its entry, not the default's.

**Steam data observation:** The English default member is an `SPR0` file,
with 32 textures and 844 sprites. All 22 selector results have distinct,
in-range sprite records, valid texture indices, increasing rectangle corners,
and neither of the two flip bits set. These counts are not layout assumptions
for caller overrides. On-disk, the 0x20-byte little-endian header contains
signed 16-bit texture and sprite counts at `+0x14` and `+0x16`, and 32-bit
offsets to their respective pointer tables at `+0x18` and `+0x1C`. Each
table element is 8 bytes; its second 32-bit word is a file-relative offset
to a texture or a 0x80-byte sprite entry. Entry fields above use the same
offsets as the runtime entries. This layout is consistent with the public
[PersonaSpriteTools SPR reader](https://github.com/Secre-C/PersonaSpriteTools/tree/main/Sprite/Spr).
The file's texture payloads still require the appropriate texture decoder.
Steam `0x41890F` → `0x253400` → `0x534000` reads the same `+0x308`
array, `0x80` stride, texture index and source corners; `0x533EF0` and
`0x533F60` corroborate the width and height overrides. Do not infer that
every renderer detail is identical.

### Logical coordinates and HD TMX scale

**CORROBORATED:** A TMX has physical width and height as little-endian
halfwords at `+0x12` and `+0x14`. Its little-endian halfword at `+0x02`
selects the HD coordinate rule: value 1 means scale `m = 2`; otherwise
`m = 1`. Switch TMX loader `0x710039A530` copies the physical dimensions
to the runtime texture and sets bit 0 of its `+0x28` flags for value 1.
Texture binding `0x710033B5A0` propagates that bit; shader-uniform setup
`0x7100340F50`–`0x7100340F98` uses logical dimensions `(W/m,H/m)` and
reciprocals `(m/W,m/H)`. Steam `0x537FE0`–`0x538067` propagates the same
runtime flag, and ordinary routines `0x52E750`–`0x52E7C0` and
`0x58FC50`–`0x58FC8F` report the dimensions multiplied by `0.5` when it
is set; the float constant at Steam RVA `0x964C38` is `0.5`.

For a decoded physical `W × H` TMX, a sprite rectangle therefore covers
physical pixel corners `(m*x0,m*y0)`–`(m*x1,m*y1)`, with normalized UV
corners `(m*x0/W,m*y0/H)`–`(m*x1/W,m*y1/H)`. This is a texture-wide
scale, not a change to the destination width/height override. No
per-texture coordinate offset is applied by the cited sprite/texture path.
In particular, cropping an HD texture directly at the unscaled record
coordinates extracts the wrong fragment. The public
[PersonaSpriteTools SPR disassembler](https://github.com/Secre-C/PersonaSpriteTools/blob/main/SprDisassembler.py)
independently calls for multiplier 2 on P4G PC.

The sprite index is zero-based and directly selects the sprite-directory
entry: there is no `0x33` subtraction or one-based adjustment. The signed
texture index at entry `+0x14` is likewise zero-based and directly selects
the texture-directory entry; it is not the sprite index. Switch
`0x710034BC70`–`0x710034BCC0` copies each 0x80-byte sprite entry in directory
order; `0x710034BD14`–`0x710034BD94` populates texture slots in texture
directory order. Steam's indexed lookups are cited above.

**Steam data observation:** All 22 item-selector sprites and the four arcana
sprites `0x6C`, `0x251`, `0x252`, `0x253` select TMXs with HD field 1 and
have in-bounds source rectangles after multiplication by 2. Across these 26
records, 24 select texture-directory entry 2 and two select entry 18. These
are measurements for this exact English atlas, not a rule for overrides.

| Synthetic texture | Logical sprite corners | Physical crop corners | Logical destination size |
| --- | --- | --- | --- |
| `128×128`, TMX `+0x02 = 1` | `(8,16)`–`(24,40)` | `(16,32)`–`(48,80)` | `16×24` |
| `128×128`, TMX `+0x02 = 0` | `(8,16)`–`(24,40)` | `(8,16)`–`(24,40)` | `16×24` |

Apply flips to the selected rectangle, validate the **scaled** pixel corners
against the selected physical texture, and retain logical positioning and
destination dimensions separately.

For a bounded adapter, validate the selected sprite index, pointer-table and
entry ranges, texture index and source rectangle against the decoded texture.
Preserve the actual resource, texture selection, source corners and flip and
position metadata; do not substitute a fixed-size grid or assume the selector
index is a texture number. Synthetic vectors below use a texture with
TMX `+0x02 = 0` (scale 1):

| Selector index | Sprite count | Entry texture index | Source corners | Result |
| ---: | ---: | ---: | --- | --- |
| `-1` | 100 | — | — | no draw |
| `0x33` | 100 | 2 | `(8,16)`–`(24,40)` | texture 2, source 16×24 |
| `0x33` | 51 | — | — | reject: index equals count |
| `0x34` | 100 | 4, with 4 textures | `(0,0)`–`(8,8)` | reject: texture index equals count |
| `0x33` | 100 | 2 | `(8,16)`–`(24,40)`, destination overrides 32×12 | same source 16×24, destination 32×12 |

## Arcana badge sprites, including 24–27

**CORROBORATED selector:** Switch `0x71002A7B40` and Steam `0x4190B0`
select the sprite from an unsigned arcana ID. On Switch the caller asserts
the valid range is 1–31. First, if the platform's special state is active,
replace ID 25 with 26; otherwise leave it unchanged. Switch obtains that
state by querying game flag `0x815` at `0x710012EA50`; Steam tests bit
`0x200000` at offset `0x100` of its referenced state object
(`0x4190C5`–`0x4190E6`). The equivalence of these state-storage
representations is not assumed. Then, for the resulting ID `a`, select
sprite `0x54 + a` when `a <= 24`, or `0x238 + a` when `a >= 25`.
This is not the PS2 `0x20 + a` index.

**SWITCH-ONLY ownership and drawing:** The persona screen initializes its
resource from `init/c_main01x2.spr` at `0x71002A8730`–`0x71002A8744`.
It forwards that resource through `0x71002B0804` → `0x71002ADB80` →
`0x710017C1B0`. The latter obtains the sprite index from the selector,
then uses the same `0x710034C390`/`0x710034DC10` rectangle and texture
lookup described above. Thus the adapter must resolve the selected record,
not infer a grid position. For the English Steam default atlas, all four
records in the table below exist, have distinct entry pointers, in-range
texture indices and increasing source corners. These are data observations,
not copies of the atlas.

| Synthetic arcana | Special state | Effective ID | Sprite index |
| ---: | --- | ---: | ---: |
| 24 | either | 24 | `0x6C` |
| 25 | off | 25 | `0x251` |
| 25 | on | 26 | `0x252` |
| 26 | either | 26 | `0x252` |
| 27 | either | 27 | `0x253` |

P9's index and default-atlas lookup are specified; rendering still depends on
the atlas decoder, state binding and resource adapter.

### P9 addendum (2026-11-13): flag binding, writers and Steam ownership

This addendum supersedes the unbound-state qualification above, **not** the
requirement to implement the resource adapter. Evidence is offline static
analysis only; the game was not executed and `.arch` was not decoded.
Steam addresses below are RVAs in build 10836033's `.shared` section
(RVA `0x1000`, file offset `0x600`, size `0x885600`, SHA-256
`c4a56941449dab7acf2aff2cd37a7df4e3d18c523007e90008149faff9909175`).
Switch addresses refer to patch 131072's NSO, SHA-256
`854c7a1e33de1619abf009fa7f32b8c012960d685c8bf1bf99a92a6a4d0bda1c`.
Instruction captures and archive measurements are retained at
`<scratch>/GoldenRE-notes/p9-evidence.txt` and `p9-atlas.json`;
the native address ranges below are the primary citations.

#### Proven binding: game flag `0x815`

**OBSERVED, Steam:** flag reader `0x46AF60`–`0x46AF98` loads its
array base pointer from RVA `0x51FF7A0`, reads a 32-bit word at
`base + 4*(signed_flag_index >> 5)`, and tests bit `flag_index & 31`.
The load at `0x46AF75` resolves to that pointer slot:
`0x46AF75 + 7 + 0x4D94824 = 0x51FF7A0`.
The badge selector's load at `0x4190C5` resolves to **the same slot**:
`0x4190C5 + 7 + 0x4DE66D4 = 0x51FF7A0`.
There is no intervening object-header or array-base adjustment
(`0x4190C5`–`0x4190D6`).

Consequently `0x815 >> 5 = 0x40`, `4*0x40 = 0x100`,
`0x815 & 31 = 21`, and `1 << 21 = 0x200000`. The Steam badge
test is exactly the flag accessor's storage for **game flag `0x815`**,
not merely a numerically similar mask. Set and clear implementations
`0x46B080`–`0x46B0FE` use that same base and word/bit calculation.

**CORROBORATED, Switch:** `0x710012EA50`–`0x710012EA6C`
passes literal `0x815` to `0x71002E2FD0`; that reader loads the
pointer at `0x7104A89FF0`, uses signed index `>>5`, a four-byte
word stride, and a variable right shift followed by `&1`
(`0x71002E2FD0`–`0x71002E2FE8`). ARM64's 32-bit variable shift
uses the low five index bits. Thus its offset/mask is also
`+0x100`/`0x200000`. This proves the cross-image flag-number binding;
it does not equate the platforms' absolute pointer addresses.

#### Observed producers and lifetime

These are concrete native writers, not an inferred narrative flag name:

* **Steam rebuild/update path:** `0x1AE320`–`0x1AE3B7` scans
  0x10-byte records and calls `0x1AD7D0`. After handling record type
  `0x20`, `0x1AE35E` clears the flag with
  `word &= 0xFFDFFFFF`; after handling type `0x1F`, `0x1AE3AE`
  sets it with `word |= 0x200000`. Both load the base from
  `0x51FF7A0`. These are state-changing writes, not draw-local copies.
* **Switch code also has explicit state-changing writers:**
  `0x710011B270`–`0x710011B274` calls clear `0x71002E3060`
  for `0x815`; the path continuing at `0x710011B29C`–
  `0x710011B2A0` calls set `0x71002E2FF0` for `0x815`.
  `0x710011C910`–`0x710011C928` sets `0x815` before invoking
  `0x710011B850` and `0x710011C570`.
  Set/clear accessor bodies are at `0x71002E2FF0`–`0x71002E3050`
  and `0x71002E3060`–`0x71002E30C4`.
* **Temporary clear around alternate resource creation, Steam:**
  `0x1C1539`–`0x1C163E` tests the flag and a table byte against
  `0x19`. In the flagged path it clears bit 21 at `0x1C15B6`,
  calls `0x15B780` with ID `0x1A`, then sets the bit at `0x1C15CF`.
  In the flagged/table-ID-25/substate-13 path, it clears at
  `0x1C160A`, calls the same routine with ID `0x19`, then sets at
  `0x1C1621`. These are temporary **global** clears across calls.
  Switch independently shows clear/create/set sequences at
  `0x7100124D58`–`0x7100124D7C` (ID 25) and
  `0x71001252F4`–`0x710012533C` (ID 26).
* **Additional Switch branch writers:** `0x71000D423C`–
  `0x71000D4244`, `0x71000D4300`–`0x71000D4308`,
  `0x71000D434C`–`0x71000D4354`, and
  `0x71000D437C`–`0x71000D4384` pass `0x815` and respectively
  `0,1,0,1` to `0x71002E30D0`. Its body clears for zero and sets
  for nonzero (`0x71002E30D0`–`0x71002E3168`).
  Steam's corresponding literal-index branch calls are visible at
  `0x14DE37`, `0x14DE66`, `0x14DEA4`, `0x14DEE0`, and
  `0x14DF27`; their destination `0x46AFA0` immediately jumps away
  from the readable body. No decoding of that destination is claimed.

**Implementation consequence:** query the live flag namespace when selecting
the badge. Do not latch the bit at atlas load or permanently remap arcana 25:
native code both changes it and temporarily clears/restores it across calls
(citations above). The observed selectors are readers, not its owners.
**OPEN:** a complete writer census (including indirect/BF-script writes),
BF command/event identities, the narrative meaning, save/new-game persistence,
and the precise gameplay conditions reaching the unsymbolized native writers.
No claim that a particular story event sets it, that it is monotonic, or that
the listed writers are exhaustive is justified by these captures.

#### Proven Steam persona-screen badge ownership

**OBSERVED, Steam:** screen initialization at `0x41BDD6`–`0x41BE16`
searches the loaded resource list by the name pointer at `0xA66898`
and stores the found resource (or null if absent) in screen slot `+0x448`.
That is the same name pointer used by the established
`init/c_main01x2.spr` lookup at `0x417D62`–`0x417D69`;
the generic name resolver there is `0x533480`. Initialization does not
call that resolver directly: it walks list links at resource `+0x348`
and compares the name at resource `+0x80`.

The Steam draw path takes the **address of slot `+0x448`** at
`0x41EAE3`, passes it as the stack argument at `rsp+0x30` to
`0x41A1D0` at `0x41EC84` and `0x41ED4F`, and that callee
dereferences it into `rbx` (`0x41A1DD`, `0x41A22B`).
It passes the actual resource to badge drawing `0x2555E0`
at `0x41A296`–`0x41A299`. The latter independently inlines the
same flag-`0x815` special-state and sprite-index selection
(`0x255612`–`0x255689`) and forwards that resource and index to
sprite drawing `0x253400` at `0x2556A6`–`0x2556B3`.
This closes ownership on Steam itself, rather than assuming the
Switch `0x71002A8730` → `0x71002B0804` → `0x71002ADB80` →
`0x710017C1B0` chain is its implementation.

The owned English archive member is
`data_e.cpk::init_free.bin::init/camp.arc::c_main01x2.spr`
(41,443,072 bytes; SHA-256
`edca8715c9aadde997fbc72be49f2b779e83cdd31bab4a0dcc3ea2c95b31b141`).
A fresh archive read measured these zero-based entries using the directory
and rectangle fields specified above:

| Arcana sprite | Entry file offset | Texture index | Logical corners |
| --- | --- | ---: | --- |
| `0x6C` (24) | `0x5180` | 2 | `(314,230)`–`(416,260)` |
| `0x251` (25, flag clear) | `0x14400` | 18 | `(285,120)`–`(387,150)` |
| `0x252` (26, or 25 with flag set) | `0x14480` | 18 | `(285,151)`–`(387,181)` |
| `0x253` (27) | `0x14500` | 2 | `(106,230)`–`(208,260)` |

The archive observation and native resource forwarding jointly establish
the Steam default badge owner. They do not establish that every badge caller
uses this resource, nor prove a global archive-loading schedule or that an
absent resource may be replaced by an unrelated atlas.

### P9 follow-on: identified BF producers and saved lifetime

This follows the OPEN items in the preceding addendum; the binding and source
image identities there are unchanged. It closes **specific** BF producer
identities and raw save persistence, not an unrestricted every-writer proof.

#### Script-to-native producer binding

Switch's command-bank installer at `0x71002A6C90`–`0x71002A6C98`
registers descriptor array `0x71007954D8`. COMM extracts bank
`command>>12` and ordinal `command&0xFFF`, selects a 16-byte bank
descriptor and then a 16-byte command record, and calls its first pointer
(`0x71002E19BC`–`0x71002E19CC`,
`0x71002E1A00`–`0x71002E1A2C`). Bank 3's descriptor is at
`0x7100795508`, pointing to `0x7100794F78`, with 78 entries.
Its observed relevant command bindings are:

| BF COMM ID | Native handler | Flag-changing path |
| --- | --- | --- |
| `0x3001` | `0x710012C540` | Reads argument 0; after its existing guards, calls `0x710011AF70` with that record ID (`0x710012C54C`–`0x710012C590`). |
| `0x303D` | `0x710012EA20` | When its guard permits, passes record ID 31 to `0x710011C860` (`0x710012EA28`–`0x710012EA40`). That routine creates record 32 through `0x710011AF70` (`0x710011C88C`–`0x710011C8E4`). |
| `0x304B` | `0x710011C940` | If record 32 is absent, copies record 31 and creates record 32 through `0x710011AF70` (`0x710011C950`–`0x710011C9B4`). |

In `0x710011AF70`, the byte jump table at `0x71006316C7` uses
base `0x710011AFD0` and index `record_id-3`
(`0x710011AFA8`–`0x710011AFCC`). Record 31 selects
`0x710011B250`, ending in **clear `0x815`** at
`0x710011B270`–`0x710011B274`; record 32 selects
`0x710011B27C`, ending in **set `0x815`** at
`0x710011B29C`–`0x710011B2A0`. Preserve the guards at
`0x710011AF84`–`0x710011AFA4`: merely invoking a command is
not proof that the write executes when the record already exists.
This is the native record-31/32 transition underlying the earlier Steam
record-type writes, without assigning an unsupported story-state name.

The following **actual Steam archive scripts** contain the producer calls.
PCs below are zero-based four-byte instruction-word indices, **not** byte
offsets; procedure numbers are zero-based FLW0 procedure-directory indices.
Their section/procedure and opcode decoding follows `tools/physsplit.py`
`flow_code` and is independently consistent with the native COMM ABI above.

| Archive member | Procedure number/name | PC | Producer call |
| --- | --- | ---: | --- |
| `data.cpk::event_data/script/E730_573A.bf` | 0, `730_commu_change` | 11 | `COMM 0x303D` (set through record 32, subject to guards) |
| `data.cpk::field/script/comu80.bf` | 36, `SCR_ONLY_NPC_ADACHI` | 1246 | `PUSHIS 31` at PC 1245; `COMM 0x3001` (clear through record 31, subject to guards) |

The first member has SHA-256
`c4f088834fe2103f9ee5a27f2a92a419b987f4b47aa921ca0289c32866a3ab0c`;
the second has SHA-256
`73d26b0029e38c1f73865d2f2b2c628e4b4e23c094f536f75d590e451fa1840d`.
English `data_e.cpk::field/script/comu80.bf` has the same
procedure/PC/command/argument witness, but a different complete-member hash;
do not equate localized program bytes.

`COMM 0x304B` also occurs in each following
`data.cpk::field/script/<member>.bf`, in procedure `eve_last_bossroom`.
Each English `data_e.cpk` override has the same listed procedure index and PC:

| Member | Procedure index | PC |
| --- | ---: | ---: |
| `dungeon` | 80 | 8201 |
| `f020` | 48 | 4134 |
| `f023` | 54 | 4376 |
| `f024` | 50 | 3606 |
| `f025` | 50 | 3603 |
| `f026` | 49 | 3588 |
| `f027` | 49 | 3499 |
| `f028` | 50 | 3621 |
| `f029` | 45 | 3165 |
| `f030` | 47 | 3172 |
| `f031` | 50 | 3410 |
| `f069` | 23 | 696 |
| `n020_001` | 32 | 2985 |

These are guarded script callsites, not an assertion that every room visit
sets the flag. Source hashes and instruction contexts for every listed
member/override are in
`<scratch>/GoldenRE-notes/p9-bf-command-hits.json`;
resolved native command IDs are in `p9-commands.json`. No guessed symbolic
command names are substituted for the observed numeric COMM IDs.

#### Saved array and initialization

**OBSERVED, Steam:** initialization `0x3D436E`–`0x3D4375`
stores the address `0x51BDF0C` into flag-base slot `0x51FF7A0`.
`0x3D444C` installs capacity `0x1A00` bits. Save serialization
`0x3D4878`–`0x3D490F` writes tag **4**, payload length
**`0x340`**, then copies all `0x340` bytes from **`0x51BDF0C`**.
Restore's tag dispatch (`0x3D53F4`–`0x3D5410`, table
`0x3D64A4`, element 3) selects `0x3D57EA` for tag 4.
`0x3D57EA`–`0x3D5881` accepts length `0x340` and copies its
payload back into that same array. Thus flag `0x815` is serialized in
tag-4 payload word **`+0x100`**, mask `0x200000`; its live Steam
word is at RVA `0x51BE00C`. It is **not** an unsaved UI-only latch.
This proves raw payload persistence, not a fixed absolute offset in the
variable-section save file or compatibility with PS2 save layouts.

**CORROBORATED, Switch:** initialization `0x710027346C`–
`0x71002734A8` clears the state allocation, then registers
`state(0x7104A1BA28)+0x11AC = 0x7104A1CBD4`, capacity
`0x1A00`, with `0x71002E31B0`. That registration stores the
pointer in `0x7104A89FF0` (`0x71002E31B0`–`0x71002E31BC`).
Restore `0x71002747C0`–`0x71002747D8` accepts the `0x340`
flag payload and copies it to `0x7104A1CBD4`.

**Observed initialization value:** Steam `0x3D4300`–`0x3D4324`
zeros a `0xA31C`-byte state allocation starting at `0x51BCD60`;
the flag array is inside it at `+0x11AC`, so the bit is initially clear.
Switch's default-state initializer `0x7100275A30` calls flag reset
`0x71002E3170` at `0x7100275A70`; the reset zeros
`4*(0x1A00>>5) = 0x340` bytes through the registered array pointer
(`0x71002E3170`–`0x71002E319C`). This clears `0x815` as well.
The PS2 source `src/unplaced/unplaced_inferred_00110850.c`,
`datInitDefaultGameState` (`0x001113B0`), calls `datClearFlags`;
this corroborates the initialization role, **not** Golden's layout.
Do not restore a previous save's bit into a newly initialized state unless
the actual native carry-over/restore path does so.

**Bounded carry-over observation:** Switch `0x7100276220`–
`0x7100276BB4` captures selected state, calls the default initializer at
`0x71002768F4`, then restores explicit flag values. The direct flag
restoration list (`0x7100276900` onward) contains `0x1200`–`0x1202`,
`0x2B4`/`0x2B6`/`0x2B5`, `0x832`, and `0x7A8`–`0x7BF`,
with additional direct operations for `0x1DD`, `0x1443`, `0x1210`
and `0x800`; **`0x815` is not in that direct list**.
The decompiled full routine is retained as
`switch/vm_710027623c.txt`; pivotal reset/restore instructions were also
read directly. This does not assert that every transitive callee, alternate
new-game path, or later script preserves that clear value.

#### Exhaustiveness boundary — still OPEN

`p9_bf_flags.py` scanned **7,847** FLW0 programs: top-level `.bf`
members of all installed CPKs, plus recognized nested programs in
`init.bin`/`init_free.bin`. It reported zero parse errors and **zero
literal `PUSHI`/`PUSHIS 0x815`** instructions. This is why searching
only `BIT_ON(0x815)`-style source would miss the proven producers above.
The focused base/English command census examined 1,571 programs and found
the 29 archive-qualified witnesses above: one `0x303D`, two localized
record-31 `0x3001` calls and 26 localized `0x304B` calls.

This is **not** an exhaustive writer proof. Generic BF commands `0x000B`
and `0x000C` take a runtime flag index and call set/clear
(`0x71002DF4A0`–`0x71002DF530`); absence of a literal does not
exclude computed indices, procedure arguments, or values read from tables.
Programs nested in non-init containers and indirect/native callback
reachability have not been closed. Bulk reset and save restore are writers
too. Steam's unreadable dispatch destinations remain unexamined under the
`.arch` prohibition. **OPEN:** every-code-and-script writer closure.
The bounded native new-game/NG+ flag policy is extended below; this is not
a claim about all later scripts or indirect callbacks. No monotonic or
session-only lifetime may be inferred.

Reproduction artifacts: `p9_bf_flags.py`, `p9_bf_commands.py`,
`p9_commands.py`, `p9_writer_commands.py`, `p9_save_proof.py`,
`p9-bf-flag-hits.json`, `p9-save-proof.json`, and
`p9-followup-instructions.txt`, all under
`<scratch>/GoldenRE-notes/`. These are static research artifacts;
no game execution, save modification, `.arch` decoding, build or runtime
test is claimed.

### P9 cycle-policy addendum: reset versus raw clear-data restore

This closes the inspected native flag-array carry-over policy, superseding
the earlier new-game/NG+ OPEN qualification **within these paths**. Source
images are the same hashed Steam/NSO images cited above. Primary citations
are native addresses; additional captures and measurements are
`<scratch>/GoldenRE-notes/p9-cycle-instructions.txt`,
`p9-whitelist-proof.json`, and `p9-bonus-flags.json`. Only ordinary
non-`.arch` PE sections and install archives were read.

#### Reset and raw restore are different operations

Steam default initialization `0x3D7AB0` clears the registered flag array
at `0x3D7B86`–`0x3D7B9F`: capacity `0x1A00 >> 5` words,
`0xD0 * 4 = 0x340` bytes. NSO default initialization `0x7100275A30`
calls the same-size reset at `0x7100275A70`, as established above.
Thus the exact cleared flag-index interval is **`[0,0x1A00)`**,
including `0x815`; there is no keep-mask for bit 21 of word `+0x100`.
The initial allocation clears it too. Default initialization explicitly
sets flag `0x801` afterward (Steam `0x3D7FA6`–`0x3D7FC8`;
NSO `0x71002760A0`–`0x71002760DC`); that is mask **2**, not
`0x200000`, despite sharing word offset `+0x100`.

Conversely, the raw restore parser does **not** apply an NG+ whitelist to
tag 4. Steam `0x3D5175`–`0x3D51AA` dispatches each tag/length/payload
to `0x3D53A0` until tag `-1` or `0x2000`; the previously cited
tag-4 target `0x3D57EA` copies all `0x340` bytes. The terminator
choice does not select a different flag-copy branch. NSO parser
`0x7100274300` likewise accepts those two terminators and its tag-4
branch at `0x71002747C0` copies the entire flag array. **An incoming
set `0x815` survives that raw payload copy**, whether the subsequent
caller continues ordinary play or performs cycle conversion. It must not
be silently dropped by a generic save decoder.

The separate carry-over conversion calls the default initializer before
restoring selected values: Steam `0x3D81A0`, reset at `0x3D8776`;
NSO **entry `0x7100276220`**, reset at `0x71002768F4`.
The earlier worker filename `vm_710027623c.txt` starts at an interior
stack-allocation instruction, not the true function entry. Their
state-machine callsites are Steam `0x3E629F` and NSO
`0x710027DD84`; do not conflate this conversion with the tag-4 copy.

#### Exact direct whitelist: 31 flags, not 200 literal entries

Both capture/restore loops are bounded by **200 slots but also stop at
zero**. The initialized Steam stack list has **31 nonzero IDs followed
by zero**, assembled from eight separate 16-byte loads
(`0x3D81F0`–`0x3D829D`); the following contiguous 800 bytes at
RVA `0x967580` are **not** a 200-entry whitelist. Steam capture is
`0x3D8525`–`0x3D856E`, restoration `0x3D8790`–`0x3D87AF`.
NSO captures/restores the explicit list in `0x7100276220`–
`0x7100276A70`. Exact Steam source chunks, all in **`.sdata`**:

| List indices | Source RVA | Raw file offset | Little-endian u32 entries |
| --- | --- | --- | --- |
| 0–3 | `0x967580` | `0x966180` | `0x1200,0x1201,0x1202,0x2B4` |
| 4–7 | `0x9675C0` | `0x9661C0` | `0x2B6,0x2B5,0x832,0x7A8` |
| 8–11 | `0x9675D0` | `0x9661D0` | `0x7A9,0x7AA,0x7AB,0x7AC` |
| 12–15 | `0x9675E0` | `0x9661E0` | `0x7AD,0x7AE,0x7AF,0x7B0` |
| 16–19 | `0x9675F0` | `0x9661F0` | `0x7B1,0x7B2,0x7B3,0x7B4` |
| 20–23 | `0x967600` | `0x966200` | `0x7B5,0x7B6,0x7B7,0x7B8` |
| 24–27 | `0x967610` | `0x966210` | `0x7B9,0x7BA,0x7BB,0x7BC` |
| 28–31 | `0x966B40` | `0x965740` | `0x7BD,0x7BE,0x7BF,0` |

Measured comparison with the NSO explicit list: same order and values,
**Steam-only IDs: none; NSO-only IDs: none**. This is a source-byte and
instruction comparison, not an assumption of platform equivalence.
**`0x815` is not retained by this whitelist.**

#### Other restored flag paths do not add `0x815`

The conversion has more flag operations than that direct list:

* Calendar-mask restore uses flags `0x39`–`0x3E`, `0x1003`,
  `0x1474`, `0x1477`, `0x1476`. Steam helper
  `0x3D7160`–`0x3D73FF` reads those ten u32 IDs from `.sdata`
  RVA `0x912768`, raw offset `0x911368`, and finally updates
  `0x1474` from its separate global. NSO `0x7100275890` has
  the same ten-ID mapping and final `0x1474` update. Neither accesses
  `0x815`.
* `0x1DD` receives `old(0x1DD) OR old(0x2F)`; `0x1443`
  receives `old(0x1442)`. Steam captures at `0x3D8495`–
  `0x3D84C7`, restores at `0x3D8816`–`0x3D8832`;
  NSO captures at `0x71002765AC` onward and restores at
  `0x7100276AA4`–`0x7100276AB0`. Both set `0x1210`
  and `0x800` (Steam `0x3D89ED`–`0x3D89F2`,
  `0x3D8A9F` onward; NSO `0x7100276ACC`,
  `0x7100276B84`). These are not aliases of `0x815`.
* Table-driven bonus restoration is not an unbounded unknown flag source.
  NSO `0x710016FCF0` obtains `fclBookBonus.ftd` through
  `0x7100173660`, then sets row field `+8` and restores item
  field `+4` (`0x710016FDC0`–`0x710016FDD4`).
  Steam `0x242BA0` searches its loaded resource list for that same
  filename: name RVA `0x92D9B0` (`.sdata`, raw `0x92C5B0`),
  search `0x242C50`–`0x242C75`, matching-member branch
  `0x242D46`–`0x242D4E`, flag write `0x242CAD`–
  `0x242CC6`. Measured archive
  `data.cpk::init_free.bin::init/fclTable.bin::fclBookBonus.ftd`
  has four rows whose flag IDs are exactly **`0x1309`–`0x130C`**,
  not `0x815`. The English override is byte-identical: 96 bytes,
  SHA-256 `a77e682e1678fcad93063d691854a12e7b118f8c32e1303b362055c0603f38cd`.
* Restored kind-4 items affect only flags `0x200`–`0x2FF`:
  NSO `0x7100111CB0`–`0x7100111D94` normalizes the item
  subindex before adding `0x200`; Steam normalization
  `0x19F1D0`–`0x19F270` feeds the same indexed write, e.g.
  `0x242CE8`–`0x242D11`.
  NSO snapshot destinations registered at `0x71002734DC`–
  `0x7100273520` are state-relative `+0x1B20`/size`0xA00`,
  `+0x2520`/size`0x3000`, `+0x5520`/size`0x20`,
  `+0x577C`/size`0x3FA4`; these copies do not overlap flag
  storage `[state+0x11AC,state+0x14EC)`.

The other inspected NSO restart path `0x71002760E0`–
`0x7100276220` also calls the default initializer at
`0x710027616C`; its explicit retained flags are `0x1442`,
`0x1DD` plus the calendar mask, and it sets `0x800`/`0x803`
(`0x7100276190`–`0x7100276214`). The fresh-start wrapper
`0x7100276F20` calls the default initializer at `0x7100276F34`.
Neither carries `0x815` through an explicit retained-flag path.

**Implementation policy:** retain `0x815` in an ordinary/raw save load.
Do **not** preserve it as an NG+ carry-over exception: native conversion
clears the full array and the measured retained/derived flag paths above
do not restore it. Subsequent gameplay/BF producers remain authoritative,
including the guarded record-31/32 transitions already cited. This closes
the bounded reset/carry-over distinction, **not** every future script,
indirect callback or unrelated native writer, whose exhaustive census
remains **OPEN**. No game execution or runtime behavior test is claimed.

## PS2 behaviour

The PS2 item flag accessor at `0x00106880` reads the `u32` at byte offset 4
of the item's 68-byte metadata row. The icon renderer at `0x00113280` tests
the following masks in order and selects the first matching row. A zero mask
result draws no flag icon. `item` and `badge` denote two distinct caller-owned
textures; mode is the sprite index within the selected texture.

| Priority | Flag mask | Texture | Mode |
| ---: | ---: | --- | ---: |
| 1 | `0x000081` | item | `0x14` |
| 2 | `0x000102` | item | `0x15` |
| 3 | `0x000204` | item | `0x16` |
| 4 | `0x000408` | item | `0x17` |
| 5 | `0x000810` | item | `0x18` |
| 6 | `0x001020` | item | `0x19` |
| 7 | `0x002040` | item | `0x1A` |
| 8 | `0x004000` | item | `0x1B` |
| 9 | `0x008000` | item | `0x1C` |
| 10 | `0x010000` | badge | `0x1B` |
| 11 | `0x020000` | badge | `0x1C` |
| 12 | `0x040000` | badge | `0x1A` |

This is one icon layer. The separate category-background layer has its own
mask tests (`0x00112610`); neither layer provides an owned standalone image
resource suitable for the M5 registry by itself.

## Steam data measurement

The Golden table has 2,560 rows of 68 bytes; retail has 1,536. Comparing the
little-endian word at offset 4 by the same row index, 1,429 of 1,536 pairs
are identical. Of the other 107, retail `0x20000` becomes Golden `0x2000000`
in 55 rows; retail `0x10000` becomes Golden `0x200000`, `0x400000`,
`0x4000000`, or `0x8000000` in 32, 12, 4, or 4 rows respectively. These
are data differences, not a proven translation of icon semantics.

Applying the PS2 mask sequence mechanically to all 1,024 additional row
indices finds no matching mask in 589 rows. The count includes all rows,
including unused/reserved rows; it is not a count of playable items. Thus
copying the PS2 selector over the Golden flag word cannot be assumed to
provide a flag icon for every expanded row. The Golden selector above handles
these extra flag bits; decoding and binding the atlas remain required.

## Synthetic vectors for the PS2 selector only

| Flags | Expected texture | Expected mode | Reason |
| ---: | --- | ---: | --- |
| `0` | none | none | no matching flag |
| `0x80` | item | `0x14` | first mask |
| `0x104` | item | `0x15` | second mask wins over third |
| `0x10000` | badge | `0x1B` | tenth mask |
| `0x40000` | badge | `0x1A` | twelfth mask |
| `0x200000` | none | none | not a recognized PS2 mask; no Golden conclusion |
