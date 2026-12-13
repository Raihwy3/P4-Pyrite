#!/usr/bin/env python3
"""Install optional Golden dialogue and battle voice banks from a local Steam copy."""
import argparse
import filecmp
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]


def install(source, destination, language):
    source = source.resolve(strict=True)
    destination = destination.resolve(strict=True)
    if not destination.is_dir() or destination.is_relative_to(source):
        raise ValueError("Choose your SD staging folder, separate from the Steam install")

    with (
        tempfile.TemporaryDirectory(prefix=".golden-voice-", dir=destination) as tmp,
        tempfile.TemporaryDirectory(prefix="p4-golden-import-") as tools,
    ):
        stage = Path(tmp)
        sound = stage / "DATA/SOUND"
        sound.mkdir(parents=True)
        helper = Path(tools) / "import"
        golden = "src/platform/golden"
        subprocess.run(
            [
                *shlex.split(os.environ.get("CC", "cc")),
                "-O2", "-D_FILE_OFFSET_BITS=64", "-ffunction-sections", "-fdata-sections",
                "-Wl,--gc-sections", "-Iinclude", f"-I{golden}",
                "platform/3ds/import_golden_voice.c",
                *(f"{golden}/{name}.c" for name in ("golden_cpk_vfs", "golden_source", "golden_formats", "golden_awb")),
                "src/platform/os/os_posix.c", "-o", str(helper),
            ],
            cwd=ROOT, check=True,
        )
        subprocess.run([helper, source, language, stage], check=True)
        banks = sorted(sound.glob("*.AFS"))
        if not banks:
            raise ValueError("The chosen language has no compatible Golden voice banks")

        output = destination / "mods/DATA/SOUND"
        if not output.resolve().is_relative_to(destination):
            raise ValueError("The mods folder resolves outside the SD folder")
        output.mkdir(parents=True, exist_ok=True)
        for bank in banks:
            target = output / bank.name
            if target.is_symlink() or (target.exists() and not filecmp.cmp(bank, target, shallow=False)):
                raise ValueError(f"Existing sound replacement differs: {target}")
        installed = []
        try:
            for bank in banks:
                target = output / bank.name
                if target.exists():
                    continue
                with target.open("xb"):
                    pass
                installed.append(target)
                os.replace(bank, target)
        except BaseException:
            for target in installed:
                target.unlink(missing_ok=True)
            raise
        print(f"Installed {len(banks)} {language} Golden voice banks in {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("steam_install", type=Path)
    parser.add_argument("sd_folder", type=Path)
    parser.add_argument("--language", choices=("en", "ja"), default="en")
    args = parser.parse_args()
    try:
        install(args.steam_install, args.sd_folder, args.language)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"import_golden_voice: {error}\n")


if __name__ == "__main__":
    main()
