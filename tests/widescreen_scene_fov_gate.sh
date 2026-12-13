#!/bin/sh
# The event-scene camera in the wide picture (video.cutscene_fov, src/render/p4gl_camera.c p4gl_scene_fov): characters
# the game parks just outside the 4:3 frame of a cutscene stay out of view. A real save/walk run plays an event scene
# with P4PC_SCENE_FOV_LOG=1 and tests/scene_fov_check.py judges the field of view the event camera received against
# PCSX2's widescreen patch (the FOV divided by 1.2578125 at 16:9, the same width at other aspects), or, for `wide`,
# against the untouched FOV. No picture is compared, so it holds on any renderer.
# Usage: widescreen_scene_fov_gate.sh <p4pc> 16:9|21:9|32:9|wide
. "$(dirname "$0")/input_guard.sh"
prog=$1 aspect=$2
if [ -z "${P4PC_ISO:-}" ] || [ -z "${P4PC_ELF:-}" ]; then
    echo 'widescreen_scene_fov_gate: private retail inputs unset, skipped'
    exit 77
fi
mode=matched
case "$aspect" in
    16:9) amode=16:9; width=1280; ratio=1.7778 ;;
    21:9) amode=auto; width=1680; ratio=2.3333 ;;
    32:9) amode=auto; width=2560; ratio=3.5556 ;;
    wide) amode=16:9; width=1280; ratio=1.7778; mode=wide ;;
    *) echo "widescreen_scene_fov_gate: unknown aspect $aspect" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd) || exit 1
log=$(mktemp "${TMPDIR:-/tmp}/p4pc_scene_fov.XXXXXX") || exit 1
trap 'rm -f "$log"' EXIT
export P4PC_CONFIG=none P4PC_ASPECT="$amode" P4PC_WINDOW_W="$width" P4PC_WINDOW_H=720 P4PC_PRESENT=blit P4PC_RESOLUTION=scale:1
export P4PC_SCENE_FOV_LOG=1 P4PC_GATE_BOOT_LOG="$log"
export P4PC_CUTSCENE_FOV=$mode
unset P4PC_CAPTURE_STATE P4PC_CAPTURE_REF P4PC_CAPTURE_REF_MAX P4PC_REF_RGB P4PC_REF_MAX P4PC_CAPTURE_FRAMES
sh "$here/save_play_gate.sh" "$prog" "${P4PC_SCENE_FOV_GATE_FLIP:-3700}" -1:-1 story0415 save0415_to_river_scene.walk || exit "$?"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) py -3 "$(cygpath -w "$here/scene_fov_check.py")" "$(cygpath -w "$log")" --mode "$mode" --aspect "$ratio" ;;
    *) python3 "$here/scene_fov_check.py" "$log" --mode "$mode" --aspect "$ratio" ;;
esac
exit "$?"
