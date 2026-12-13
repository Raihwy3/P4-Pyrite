"""A reference gate must skip an explicitly different loaded GL renderer."""
import os
import re
import subprocess
import sys


# The gates the Colab L4 is not qualified for (the L4 frame is not byte-identical to the RTX 4080's; docs/private/renderer_gates.md).
FRAMES_ONLY_4080 = [
    "scene_port_fog_battle_nvidia64", "scene_port_near_fog_nvidia64", "widescreen_battle_16_9_nvidia64",
    "widescreen_field_16_9_nvidia64", "widescreen_dialogue_16_9_nvidia64", "scene_port_tv_entrance_nvidia64", "scene_port_riverbank_vignette_nvidia64",
    "scene_port_rain_nvidia64", "scene_port_arcana_rankup_sparkles_nvidia64", "scene_port_shadow_haze_nvidia64", "scene_port_field_nvidia64",
    "scene_port_field_ctxloss_nvidia64", "scene_port_sky_black_tint_nvidia64", "scene_port_save_butterfly_glow_nvidia64",
]


def registration_is_listed():
    """No gate names the pinned renderer by a literal: every P4PC_GATE_RENDERER of the NVIDIA gates is the one reviewed p4QualifiedRenderers list."""
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cmake")
    host = os.path.join(folder, "220-port64-host.cmake")
    if not os.path.isfile(host):
        return True
    for root, _, names in os.walk(folder):
        for name in names:
            if not name.endswith(".cmake"):
                continue
            text = open(os.path.join(root, name), encoding="utf-8").read()
            if name != "220-port64-host.cmake" and re.search(r"P4PC_GATE_RENDERER=NVIDIA", text):
                print(f"renderer_scope: {name} pins a literal NVIDIA renderer; use ${{p4QualifiedRenderers}}")
                return False
    text = open(host, encoding="utf-8").read()
    wanted = {
        "p4Renderer4080": "NVIDIA GeForce RTX 4080 Laptop GPU/PCIe/SSE2",
        "p4QualifiedRenderers": "${p4Renderer4080}|NVIDIA L4/PCIe/SSE2",
    }
    for name, value in wanted.items():
        definition = re.search(r'^set\(' + name + r' "([^"]*)"\)', text, re.M)
        if definition is None or definition.group(1) != value:
            print(f"renderer_scope: 220-port64-host.cmake must define {name} as {value!r} (a change of the qualified renderers needs this test and the evidence in the private renderer-gates notes)")
            return False
    only = re.search(r"^set\(p4FramesOnly4080([^)]*)\)", text, re.M)
    if only is None or only.group(1).split() != FRAMES_ONLY_4080:
        print("renderer_scope: the gates pinned to the RTX 4080 alone (p4FramesOnly4080) changed without this test and the evidence in the private renderer-gates notes")
        return False
    chooser = ("function(p4_gate_renderer name out)\n  if(name IN_LIST p4FramesOnly4080)\n    set(${out} \"${p4Renderer4080}\" PARENT_SCOPE)\n"
               "  else()\n    set(${out} \"${p4QualifiedRenderers}\" PARENT_SCOPE)\n")
    if chooser not in text:
        print("renderer_scope: p4_gate_renderer must give the 4080 alone to p4FramesOnly4080 and the reviewed list to every other gate")
        return False
    for line in text.splitlines():
        if "P4PC_GATE_RENDERER=" in line and not any(v in line for v in ("${p4QualifiedRenderers}", "${p4Renderer4080}", "${portFrameRenderer}", "${frameRenderer}", "${gateRenderer}")):
            print("renderer_scope: a gate pins its renderer outside the list: " + line.strip())
            return False
    return True


def main():
    if not registration_is_listed():
        return 1
    if not os.environ.get("P4PC_ISO") or not os.environ.get("P4PC_ELF"):
        print("renderer_scope: P4PC_ISO or P4PC_ELF unset, skipped")
        return 77
    environment = os.environ.copy()
    environment.update({
        "P4PC_CONFIG": "none",
        "P4PC_INPUT": "script",
        "P4PC_HIDDEN_WINDOW": "1",
        "P4PC_OFFSCREEN": "1",
        "SDL_AUDIODRIVER": "dummy",
        "P4PC_GATE_RENDERER": "__p4pc_intentionally_unmatched_reference_renderer__",
    })
    for name in ("P4PC_CI_GL_MODE", "P4PC_CI_HARDWARE_GL", "P4PC_CI_GL_RENDERER"):
        environment.pop(name, None)
    result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, timeout=60)
    print(result.stdout, end="")
    if result.returncode != 77 or "reference renderer mismatch:" not in result.stdout:
        print(f"renderer_scope: expected the explicit mismatch skip, got {result.returncode}")
        return 1
    identity = re.search(r"got '(.*)'; skipped", result.stdout)
    if identity is None or len(identity.group(1)) < 2:
        print("renderer_scope: missing loaded renderer identity")
        return 1
    # A family substring must not accidentally accept ANGLE or another backend
    # whose description merely contains the qualified hardware's name.
    environment["P4PC_GATE_RENDERER"] = identity.group(1)[:-1]
    result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, timeout=60)
    print(result.stdout, end="")
    if result.returncode != 77 or "reference renderer mismatch:" not in result.stdout:
        print(f"renderer_scope: partial identities must also skip, got {result.returncode}")
        return 1
    # P4PC_GATE_RENDERER may be a '|'-separated list of qualified renderers (tests/cmake/220-port64-host.cmake p4QualifiedRenderers):
    # the loaded one equal to any whole entry (any letter case) runs the gate, a list without it still skips, and an entry
    # that is only part of the identity (or an empty entry) never matches.
    loaded = identity.group(1)
    for value, qualified in (
        ("__p4pc_other_a__|" + loaded + "|__p4pc_other_b__", True),
        (loaded + "|__p4pc_other_a__", True),
        ("__p4pc_other_a__|" + loaded.upper(), True),
        ("__p4pc_other_a__|" + loaded[:-1] + "|" + loaded[1:], False),
        ("||__p4pc_other_a__|", False),
        ("|", False),
    ):
        environment["P4PC_GATE_RENDERER"] = value
        result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, timeout=60)
        print(result.stdout, end="")
        mismatch = "reference renderer mismatch:" in result.stdout
        if qualified and (mismatch or result.returncode != 0):
            print(f"renderer_scope: the renderer list {value!r} must qualify {loaded!r}, got {result.returncode}")
            return 1
        if not qualified and (result.returncode != 77 or not mismatch):
            print(f"renderer_scope: the renderer list {value!r} must not qualify {loaded!r}, got {result.returncode}")
            return 1
    environment["P4PC_GATE_RENDERER"] = "__p4pc_intentionally_unmatched_reference_renderer__"
    software = identity.group(1) == "llvmpipe" or identity.group(1).startswith("llvmpipe (")
    software_hardware = any(name in identity.group(1).lower() for name in
                            ("llvmpipe", "softpipe", "swiftshader", "warp", "software", "basic render", "gdi generic"))
    for case in (
        ("software-reference", None, 77 if software else 1),
        ("hardware", "1", 1 if software_hardware else 77),
        ("unknown", "1", 1),
        ("software", "1", 1),
        ("software-reference", "1", 1),
        ("hardware", None, 1),
        ("hardware", "0", 1),
        # The legacy hardware context (flag alone, mode unset or empty) is the hardware mode: a hardware
        # renderer passes, a software renderer never does, and unset never means the software reference.
        (None, "1", 1 if software_hardware else 77),
        ("", "1", 1 if software_hardware else 77),
        (None, "0", 1),
        (None, None, 1, "__p4pc_ci_renderer_only__"),
    ):
        mode, hardware, expected, *extra = case
        environment.pop("P4PC_CI_GL_MODE", None)
        environment.pop("P4PC_CI_HARDWARE_GL", None)
        environment.pop("P4PC_CI_GL_RENDERER", None)
        if extra:
            environment["P4PC_CI_GL_RENDERER"] = extra[0]
        if mode is not None:
            environment["P4PC_CI_GL_MODE"] = mode
        if hardware is not None:
            environment["P4PC_CI_HARDWARE_GL"] = hardware
        result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, timeout=60)
        print(result.stdout, end="")
        if result.returncode != expected:
            print(f"renderer_scope: mode {mode!r} expected {expected}, got {result.returncode}")
            return 1
    if sys.platform.startswith("linux"):
        environment.pop("P4PC_CI_HARDWARE_GL", None)
        environment.pop("P4PC_CI_GL_RENDERER", None)
        environment.update(P4PC_CI_GL_MODE="software-reference", LIBGL_ALWAYS_SOFTWARE="1",
                           SDL_VIDEODRIVER="offscreen", EGL_PLATFORM="surfaceless")
        result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, timeout=60)
        print(result.stdout, end="")
        if result.returncode != 77 or "llvmpipe" not in result.stdout.lower():
            print(f"renderer_scope: llvmpipe reference must reach renderer skip, got {result.returncode}")
            return 1
        for mode in ("hardware", None):
            environment.pop("P4PC_CI_GL_MODE", None)
            environment["P4PC_CI_HARDWARE_GL"] = "1"
            if mode is not None:
                environment["P4PC_CI_GL_MODE"] = mode
            result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, timeout=60)
            print(result.stdout, end="")
            if result.returncode != 1 or "CI requires hardware renderer" not in result.stdout:
                print(f"renderer_scope: hardware mode {mode!r} must reject llvmpipe, got {result.returncode}")
                return 1
        for name in ("LIBGL_ALWAYS_SOFTWARE", "SDL_VIDEODRIVER", "EGL_PLATFORM"):
            if name in os.environ:
                environment[name] = os.environ[name]
            else:
                environment.pop(name, None)
    environment.update(P4PC_CI_GL_MODE="hardware", P4PC_CI_HARDWARE_GL="1",
                       P4PC_CI_GL_RENDERER="__p4pc_intentionally_unmatched_ci_renderer__")
    result = subprocess.run(sys.argv[1:], env=environment, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, timeout=60)
    print(result.stdout, end="")
    if result.returncode != 1 or "CI requires hardware renderer" not in result.stdout:
        print(f"renderer_scope: CI renderer mismatch must fail, got {result.returncode}")
        return 1
    print("renderer_scope: another renderer cannot silently judge this port-frame reference")
    return 0


if __name__ == "__main__":
    sys.exit(main())
