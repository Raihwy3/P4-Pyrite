# Izanagi

> **New 3DS development fork:** see [P4PyriteCTR build and test instructions](platform/3ds/README.md). The upstream desktop playability status below does not apply to the 3DS build.

Izanagi is an unofficial native port of **Shin Megami Tensei: Persona 4** (PlayStation 2,
USA, `SLUS-21782`) to Windows, Linux, macOS and Android. It runs the game's own code,
recompiled from the [Persona4-Decompilation](https://github.com/Raikaru/Persona4-Decompilation)
project, on a native platform layer and an OpenGL renderer. It is not an emulator.

**Status: playable, work in progress.** Expect crashes, rendering differences and
unfinished features. Bug reports with logs are welcome (see [Reporting bugs](#reporting-bugs)).

**No game data is included or downloaded.** You need your own copy of the game:
the port reads the game's executable, models, textures, music and text from a disc
image you made from your own disc. See [Bring your own ISO](docs/bring_your_own_iso.md).

This project is not affiliated with or endorsed by Atlus or SEGA. Persona and
Shin Megami Tensei are trademarks of their respective owners.

## Install

Release packages are attached to the [GitHub releases](https://github.com/Raikaru/Izanagi/releases):

- **Windows (x64):** unzip `p4pc-win64-*.zip`, keep its DLLs beside the exe, run `p4pc64w.exe`.
- **Linux (x86_64, glibc 2.41 or newer):** `chmod +x p4pc-linux64-*.AppImage`, then run it.
  Without FUSE add `--appimage-extract-and-run`. Mesa or a vendor OpenGL driver is required.
- **macOS 12 or newer (Apple silicon: `arm64`, Intel: `x86_64`):** unzip `p4pc-macos-<arch>-*.zip`
  and open `Persona 4 PC.app`. The app is not notarized, so the first time right-click it and
  choose **Open** (or run `xattr -dr com.apple.quarantine "Persona 4 PC.app"`); the package's
  README has the details. Built and tested only on GitHub's macOS machines so far
  ([docs/platform/macos.md](docs/platform/macos.md)).
- **Android (arm64) and Linux aarch64:** build from source ([BUILDING.md](BUILDING.md)).

On first launch the port asks for your `.iso`, checks it is the USA disc and remembers it.
Keep the ISO where it is; the port reads game files from it on every run.

## Playing

- **Settings:** the game's own **Config** screen is extended with display, audio, controls
  and mod options. Open it with **Esc**, **F1**, a **Select + Start** hold, or the
  **CONFIG** button of the Android touch pad. Choices are saved to `p4pc.ini`
  ([where it lives](docs/platform/settings.md#file-and-precedence)).
- **Widescreen:** `[video] aspect = 16:9` (or `auto` to follow the window, including
  ultrawide); `4:3` is the default. Movies use `movie_fit = bars`, `zoom` or `stretch`.
- **Saves:** stored in the per-user data folder next to `p4pc.ini`, not inside the package.
  Back them up before uninstalling on Android.

### Continue a PS2 save

Import a USA Persona 4 save, then use the game's **LOAD GAME** screen:

```sh
p4pc64w --import-save SAVE.PSV          # Windows; on Linux pass the same arguments to the AppImage
p4pc64w --import-save CARD.ps2
p4pc64w --import-save SAVE.max --slot 0 # --slot N replaces slot N (0..15)
```

PSV, PSU, MAX, CBS, SPS/XPS and PCSX2 memory card images or folders are accepted.
**System → Config → Import save** does the same from the game. Details:
[save import](docs/platform/saves_memcard.md#importing-ps2-saves).

## Reporting bugs

Open an issue with:

- the package name (for example `p4pc-win64-v0.1.0.zip`; `VERSION.txt` inside it),
- what you did and what happened,
- the logs: `p4pc.log` (and `p4pc.prev.log` or `p4pc.unclean.log` if the problem was in an earlier run, and `p4pc-crash.log` if it
  exists), all beside `p4pc.ini`; on Android, **Export logs** on the app's first screen. The issue form asks for the same.
  See [diagnostics](docs/platform/diagnostics.md).

Do not attach your ISO, the game executable, extracted game files or memory card images.

## Building

See [BUILDING.md](BUILDING.md). In short: clone with the `decomp` submodule, build the
`p4pc-ci` container from `ci/`, and configure CMake inside it. The build needs no game
files.

## Layout

| Path | What |
|---|---|
| `decomp/` | The decompilation (git submodule, never edited here) |
| `overrides/` | PC replacements for decomp functions, one file per retail address |
| `src/` | Port code: loader, platform layer, OpenGL renderer, audio, movies, mods |
| `include/p4pc/` | Port headers |
| `config/` | Build inputs: unit lists, symbol placements, the retail function-pointer table |
| `tools/` | Build-time generators, packaging scripts and developer tools |
| `tests/` | CTest suites |
| `third_party/` | Vendored libraries and licence notices ([index](third_party/README.md)) |

## Documentation

- **Players:** [disc setup](docs/bring_your_own_iso.md),
  [settings](docs/platform/settings.md) and [controls](docs/platform/input.md).
- **Builders:** [BUILDING.md](BUILDING.md) for dependencies, builds and tests.
- **Modders:** [the modding guide](docs/modding/README.md), starting with
  [installation](docs/modding/start/install.md) and
  [your first mod](docs/modding/start/first-mod.md).
- **Contributors:** [CONTRIBUTING.md](CONTRIBUTING.md),
  [port compilation](docs/porting.md), [platform contracts](docs/platform.md),
  [the renderer](docs/renderer_port.md), and [the 64-bit model](docs/port64.md).

## License

The original code in this repository (the platform layer, renderer, tools and tests)
is released under the [MIT licence](LICENSE). Third-party components keep their own
licences ([THIRD_PARTY.md](THIRD_PARTY.md)).

Code that reproduces or translates the retail game's machine code, including
`overrides/`, `drafts/` and the CRI middleware translations in `src/cri/`, is a
reconstruction of software owned by its original rights holders. No licence to that
material is granted (SPDX `LicenseRef-reconstructed`; see [NOTICE](NOTICE)), and no
game assets are distributed.
