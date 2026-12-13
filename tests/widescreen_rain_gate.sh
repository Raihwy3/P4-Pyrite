#!/bin/sh
# The field rain's columns against the wide view (widescreen audit): the rain task sizes its columns once from the camera view window it reads between
# camera updates (the retail 4:3 window), so at 16:9 and wider the rain ended at the 4:3 edges. Plays the 04/15 card to the rainy 04/16 evening street (flip
# 14800), dumps guest RAM there and tests/rain_columns.py checks the rain layers' column counts for the aspect (the retail count and a zero spare word at 4:3).
# No picture is judged, so any renderer may run it.
# Usage: widescreen_rain_gate.sh <p4pc> 4:3|16:9|21:9|32:9
. "$(dirname "$0")/input_guard.sh"
prog=$1 aspect=$2
if [ -z "${P4PC_ISO:-}" ] || [ -z "${P4PC_ELF:-}" ]; then
    echo 'widescreen_rain_gate: private retail inputs unset, skipped'
    exit 77
fi
frame=14800 seed=story0415 walk=save0415_to_street.walk
case "$aspect" in
    4:3) mode=4:3; width=960 ;;
    16:9) mode=16:9; width=1280 ;;
    21:9) mode=auto; width=1680 ;;
    32:9) mode=auto; width=2560 ;;
    *) echo "widescreen_rain_gate: unknown aspect $aspect" >&2; exit 2 ;;
esac
export P4PC_CONFIG=none P4PC_ASPECT="$mode" P4PC_WINDOW_W="$width" P4PC_WINDOW_H=720 P4PC_PRESENT=blit
export P4PC_RESOLUTION=scale:1
unset P4PC_CAPTURE_STATE P4PC_CAPTURE_REF P4PC_CAPTURE_REF_MAX P4PC_REF_RGB P4PC_REF_MAX P4PC_CAPTURE_FRAMES
export P4PC_VIRTUAL_CLOCK=1 P4PC_TURBO_WINDOW=1
. "$(dirname "$0")/artifacts.sh"
gate_artifacts_begin p4pc_rain || exit 1
export P4PC_DUMP_RAM="$work/state" P4PC_DUMP_RAM_AT="$frame"
sh "$(dirname "$0")/save_play_gate.sh" "$prog" "$((frame + 1))" -1:-1 "$seed" "$walk" || exit "$?"
here=$(cd "$(dirname "$0")" && pwd) || exit 1
set -- "$work"/state_*.bin
if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
    echo "widescreen_rain_gate: expected exactly one RAM image"
    exit 1
fi
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) py -3 "$(cygpath -w "$here/rain_columns.py")" "$aspect" "$(cygpath -w "$1")" ;;
    *) python3 "$here/rain_columns.py" "$aspect" "$1" ;;
esac
exit "$?"
