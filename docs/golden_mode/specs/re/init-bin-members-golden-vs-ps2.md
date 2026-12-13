# Golden `init.bin` members against the PS2 loose files: `help/datMsg.pak`, `field/F_ICON01..03.EPL`, and the members the PS2 never asks for

Status: **specified and measured; executable model and data table**: `tests/golden_init_members_test.py` and `golden-init-members-ps2-map.json` (sizes, hashes, counts and structural fields only; no retail bytes). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the help-bank init `0x2BDF20`, the bank registration `0x2BC010`, the field resource setup at `0x15D9C4`..`0x15DA38`), the owner's PS2 image (DATA volume, `HELP` and `FIELD`) and the Golden install (`data_e.cpk` `init.bin`, the PAK v2 pack of loose PS2 files: `init/datMsg.pak`, `insect/insect.bin`, `field/*.EPL`, `field/effect/*.EPL`). The EPL builder rules are those of `event-icon-bin-golden-vs-ps2.md` section 5 (the same checks as `epl_reasons`).

## 1. `HELP/DATMSG.PAK` <- `init.bin::init/datMsg.pak`

**PS2**: the init `0x2BDF20` (in the init chain, after the font) copies nine name pointers from `0x63F520`, `H_Cdvd_AcquireDirectory("help/datMsg.pak", 1)` (kind **1** = archive; string `0x63F550`, assert line `0x179`), `0x456150`, then for `i = 0..8` `0x455F70(name[i])` (**by name**) and `0x2BC010(i, pointer)` registers help bank `i` (`0x2774D0` on the payload; the pointer stays in the table at `0x63F2B0`). The nine names are `datWeaponHelp.bmd`, `datArmorHelp.bmd`, `datAccessoryHelp.bmd`, `datAddEffectHelp.bmd`, `datItemHelp.bmd`, `datEventItemHelp.bmd`, `datSkillHelp.bmd`, `datMaterialHelp.bmd`, `datQuestHelp.bmd` (the archive order differs from the table order; only names matter). The PS2 file is 213,248 bytes (SHA-256 `c3d9920176e855e36dc7254a01e1ad59cdbfea32bb1d48f21fa5f5b58afb3779`), 9 archive members (terminator at 212,992).

**Golden**: `init/datMsg.pak` is a **PAK v2** of **13** members, 306,488 bytes (SHA-256 `adb0a4a55c74993a3b22733ce6d2ac152ee2957a0047c1e7600b94ade311882b`): the PS2's nine names (same relative order as the archive) plus `datSkillCardHelp.bmd`, `datDressHelp.bmd`, `datItem2Help.bmd`, `datWeapon2Help.bmd`. Every member is an `MSG1` BMD with the same 32-byte framing as the PS2's (type 7, size, magic, version fields); the contents are re-authored (sizes differ: e.g. `datItemHelp` 22,161 -> 25,216, `datQuestHelp` 8,127 -> 11,008; dialog count of `datSkillHelp` 576 -> 608).

**Verdict: rewrap, names kept.** `golden_to_ps2_datmsg(golden_pak)` (test) requires the nine PS2 names to be present, writes the PS2 archive (0x100 headers, 0x40 payload alignment, terminator) with the nine members in the Golden order **and drops the four extra ones** (they have no PS2 consumer; keeping them would only occupy cdvd cache slots). Content fidelity is the BMD domain (M3b/M9): the framing is the PS2's, but text encoding and the control codes are Golden's (`bmd-control-codes.md`); that is not decided here.

## 2. `FIELD/F_ICON01.EPL`..`F_ICON03.EPL` <- `init.bin::field/F_ICON0N.EPL`

**PS2**: the field resource setup (`0x15D9C4`..`0x15DA38`) opens the three effect files `field/F_ICON01.EPL`, `02`, `03` as plain files (kind 0), stores the handles at `0x7E3710`.. and builds them later with `0x484BB0` (see the icon spec). **Golden**: the same three names with the **same sizes** (11,856, 11,312, 11,952): root `0x90` bytes equal, every part's descriptor, primary parameters (152-byte textured-board primaries, kind 7 version 210) and part words equal; the only difference is the part-0 embedded **kind-1 texture** (5,184 bytes, same size, re-authored pixels). Every Golden file passes the builder rules (no refusal). **Verdict: route as is** (`DATA/FIELD/F_ICON01.EPL` -> `init.bin::field/F_ICON01.EPL`, likewise 02, 03): no conversion.

## 3. Golden-only members: the PS2 never asks for them

`field/F_ICON04.EPL`, `field/F_ICON05.EPL`, `field/SNOW_01.EPL`, `field/SNOW_02.EPL`, `field/RAIN_01.EPL`, `field/F_BLUR.EPL`, `field/effect/FOOT_L.EPL`, `field/effect/FOOT_R.EPL`, `field/effect/BREATH_01.EPL` and `insect/insect.bin` have **no PS2 counterpart**: the PS2 volume has no such files (`FIELD` holds only `F_ICON01`-`03` of them; there is no `INSECT` directory) and the executable has no string for them (its other field effects are `field/effect/%03d.EPL` and `field/pack/`, read from archives). They are not PS2 requests; they belong to Golden-native code (the insect minigame, weather and footstep effects). All nine EPLs pass the builder rules; nothing needs to be routed for the PS2 guest.

## 4. Not verified here

* The BMD text/control encoding of the Golden help banks against the PS2 BMD parser (`0x2774D0`).
* A witness of the converted `DATMSG.PAK` and of the three field icons in a field scene.
