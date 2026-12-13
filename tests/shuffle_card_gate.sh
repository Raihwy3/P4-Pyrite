#!/bin/sh
# Shuffle Time card glow gate (public issue 18): the Persona cards drew every glow layer at full strength, a stuck highlight, because the Im3D
# path forced the alpha of ALLOPAQUE vertices to 1 (src/render/p4gl_im3d.c) and the game draws these layers with ALLOPAQUE vertices at partial,
# animated alpha. The card panel (pscModelDraw 003694d0, mode 0) draws four ALPHA 0x48 (Cs * As + Cd) layers whose vertex alpha is 30% of the
# panel alpha for the two background blobs and 255 * the panel's two animation levels for the card's own glow, and the retail frame of the
# card phase (a recorded PCSX2 frame; the Slime card art: mean luma 88 where the port with forced alpha read 152 and the port now reads 91) is
# the dim card those alphas make. This gate runs the Shuffle Time gate scene (pattern 0, first: six cards face down, then a Persona card drawn
# and shown, tests/shuffle_gate.sh) with the draw log (P4PC_GS_LOG) over the card phase and judges the additive Im3D layers (TEST 0x17f3
# draws of the panel) by the first vertex's alpha, the value the PCSX2 GS dump's draw list shows:
#   - the layers are drawn (at least 100 draws over the phase);
#   - none reaches full alpha (the game's highest is 152 of 255 at the level's peak; the stuck highlight was 255 on every one);
#   - the alpha is animated, not constant (at least 8 distinct values).
#   usage: shuffle_card_gate.sh <p4pc> [pattern:variant [encounter [hero level]]]
# Skipped (exit 77) without P4PC_ISO or P4PC_ELF.
. "$(dirname "$0")/input_guard.sh"

if [ -z "$P4PC_ISO" ] || [ -z "$P4PC_ELF" ]; then
  echo "shuffle_card_gate: P4PC_ISO or P4PC_ELF unset, skipped"
  exit 77
fi
prog=$1 shuffle=${2:-0:first} enc=${3:-16} level=${4:-9}
walk=$(cd "$(dirname "$0")" && pwd)/walks/shuffle_time.walk
. "$(dirname "$0")/artifacts.sh"
gate_artifacts_begin p4pc_shuffle_card_gate || exit 1
cd "$work" || exit 1
# The log of the whole run is large (every draw of every flip): keep only the lines the gate judges and the gate's own.
( env SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}" SDL_AUDIODRIVER=dummy P4PC_MODS=0 P4PC_PACKS=0 P4PC_VIRTUAL_CLOCK=1 \
    P4PC_START_BATTLE="$enc" P4PC_BATTLE_HERO_LEVEL="$level" P4PC_SHUFFLE="$shuffle" P4PC_WALK_SCRIPT="$walk" \
    P4PC_TURBO=2 P4PC_TURBO_WINDOW="${P4PC_TURBO_WINDOW:-4}" P4PC_GS_LOG="${P4PC_SHUFFLE_CARD_LOG:-1000,4000}" \
    timeout -s KILL 1400 "$prog" "$P4PC_ELF" 2>&1
  echo "p4pc exit $?" ) | grep -a -e 'shuffle gate' -e 'guest fault' -e 'kAssert' -e CRASH -e '^p4pc exit' -e 'GSLOG [0-9]* im3d .*test 17f3' > "$work/boot.log"
rc=$(sed -n 's/^p4pc exit //p' "$work/boot.log" | tail -n 1)
grep -a "shuffle gate\|guest fault\|kAssert\|CRASH" "$work/boot.log" | tail -n 20
if [ "$rc" != 0 ]; then
  echo "shuffle_card_gate: p4pc exited ${rc:-?}"
  exit 1
fi
if ! grep -aq "shuffle gate: pattern .*: PASS" "$work/boot.log"; then
  echo "shuffle_card_gate: p4pc exited 0 without the shuffle gate's PASS"
  exit 1
fi
# ALPHA 0x48 (additive) Im3D draws, alpha 0..255 of "rgba r,g,b,a".
grep -a 'GSLOG [0-9]* im3d .* alpha 48 test 17f3' "$work/boot.log" | sed -n 's/.* rgba [0-9]*,[0-9]*,[0-9]*,\([0-9]*\) tex .*/\1/p' > "$work/alphas.txt"
awk -v n="$(wc -l < "$work/alphas.txt")" '
  { if ($1 > max) max = $1; if (!($1 in seen)) { seen[$1] = 1; distinct++ } }
  END {
    printf "shuffle_card_gate: %d additive card-layer draws, alpha max %d, %d distinct values\n", n, max, distinct
    if (n < 100) { print "shuffle_card_gate: FAIL: fewer than 100 additive layer draws (the card phase was not drawn)"; exit 1 }
    if (max > 160) { print "shuffle_card_gate: FAIL: a glow layer reaches alpha " max " (the game peaks at 152): the highlight is stuck at full strength"; exit 1 }
    if (distinct < 8) { print "shuffle_card_gate: FAIL: the glow alpha is constant (" distinct " values): the animation does not run"; exit 1 }
    print "shuffle_card_gate: PASS"
  }' "$work/alphas.txt"
