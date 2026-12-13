#!/usr/bin/env python3
"""Run P4PyriteCTR.3dsx in an isolated New 3DS Azahar instance and print p4pyrite.log."""
from pathlib import Path
import argparse
import os
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build/3ds/probe"
SD_APP = OUT / "data/azaharplus-emu/sdmc/3ds/P4PyriteCTR"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--wait", type=float, default=12.0)
    ap.add_argument("--display", default=":96")
    ap.add_argument("--screenshot", action="store_true")
    ap.add_argument("--press", default="", help="comma-separated t:key events, e.g. 14:a,20:a")
    ap.add_argument("--existing-display", action="store_true", help="use an existing X server instead of starting Xvfb")
    args = ap.parse_args()
    if args.wait <= 0:
        ap.error("--wait must be positive")
    binary = ROOT / "build/3ds/P4PyriteCTR.3dsx"
    if not binary.is_file():
        ap.error(f"build is missing: {binary}")

    cfg_dir = OUT / "config/azaharplus-emu"
    cfg_dir.mkdir(parents=True, exist_ok=True)
    (cfg_dir / "qt-config.ini").write_text(
        "[System]\n"
        "is_new_3ds=true\n"
        "is_new_3ds\\default=false\n"
        "[Renderer]\n"
        "graphics_api=1\n"
        "graphics_api\\default=false\n"
    )
    SD_APP.mkdir(parents=True, exist_ok=True)
    log_path = SD_APP / "p4pyrite.log"
    log_path.unlink(missing_ok=True)
    (OUT / "boot.png").unlink(missing_ok=True)

    env = {
        **os.environ,
        "DISPLAY": args.display,
        "XDG_CONFIG_HOME": str(OUT / "config"),
        "XDG_DATA_HOME": str(OUT / "data"),
        "QT_X11_NO_MITSHM": "1",
        "LIBGL_ALWAYS_SOFTWARE": "1",
    }
    with (OUT / "xvfb.log").open("w") as xlog, (OUT / "azahar.log").open("w") as alog:
        x = None
        emu = None
        try:
            if not args.existing_display:
                x = subprocess.Popen(["Xvfb", args.display, "-screen", "0", "800x600x24"], stdout=xlog, stderr=xlog)
                time.sleep(1.5)
                if x.poll() is not None:
                    raise RuntimeError(f"Xvfb failed (exit {x.returncode}); see {OUT / 'xvfb.log'}")
            emu = subprocess.Popen(["azahar", "-w", str(ROOT / "build/3ds/P4PyriteCTR.3dsx")], env=env, stdout=alog, stderr=alog)
            t_start = time.monotonic()
            deadline = t_start + args.wait
            press_events = []
            if args.press:
                for item in args.press.split(","):
                    item = item.strip()
                    if not item:
                        continue
                    t_str, key = item.split(":", 1)
                    press_events.append((float(t_str), key))
                press_events.sort(key=lambda e: e[0])
            next_ev = 0
            while time.monotonic() < deadline:
                if emu.poll() is not None:
                    raise RuntimeError(f"Azahar exited early ({emu.returncode}); see {OUT / 'azahar.log'}")
                elapsed = time.monotonic() - t_start
                while next_ev < len(press_events) and elapsed >= press_events[next_ev][0]:
                    _, key = press_events[next_ev]
                    next_ev += 1
                    subprocess.run(["xdotool", "keydown", key], env=env, check=False)
                    time.sleep(0.25)
                    subprocess.run(["xdotool", "keyup", key], env=env, check=False)
                time.sleep(min(0.25, max(0, deadline - time.monotonic())))
            if args.screenshot and emu.poll() is None:
                shot = OUT / "boot.png"
                subprocess.run(["import", "-window", "root", str(shot)], env=env, check=True)
                print(f"Saved screenshot: {shot}", flush=True)
        finally:
            if emu and emu.poll() is None:
                emu.terminate()
                try:
                    emu.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    emu.kill()
                    emu.wait()
            if x:
                x.terminate()
                try:
                    x.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    x.kill()
                    x.wait()

    print("=== p4pyrite.log ===")
    if log_path.exists():
        print(log_path.read_text(errors="replace")[:8000])
    else:
        raise RuntimeError("Azahar produced no new game log; boot was not verified")


if __name__ == "__main__":
    main()
