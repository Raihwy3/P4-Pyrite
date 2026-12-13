# Install and set up

[Modding home](../README.md) · [First mod](first-mod.md)

## Game and editor

1. Install the port for your platform following the [release instructions](../../../README.md#install).
   On first launch, select an image made from your own USA Persona 4 PS2 disc.
   [Disc setup](../../bring_your_own_iso.md) explains what the port needs.
2. Run the game once normally and close it. This creates `p4pc.ini` in your
   [settings directory](../../platform/settings.md#file-and-precedence). On Windows,
   paste `%APPDATA%\p4pc\Persona4\` into File Explorer; on Linux it is
   `~/.local/share/p4pc/Persona4/`; on macOS it is
   `~/Library/Application Support/p4pc/Persona4/`.
3. Create a `mods` folder next to `p4pc.ini` if it does not exist. A plain-text
   editor is enough; save `mod.ini` and `main.luau` as text, not rich text.

These steps are for Windows, Linux and macOS. On a phone, see [Android](#android).

**If you cannot find the INI:** launch the game normally, not with a test runner
or `P4PC_CONFIG=none`. A custom `P4PC_CONFIG` or `[mods] directory` changes the
location; `P4PC_MOD_DIR` takes precedence over the mod directory.

## Android

The game ships with the same bundled mods as the desktop packages (Hard mode, Challenge, Randomizer, QoL,
Fusion Arts, Physical Split and Practice). They need no installing and nothing is on until
you turn it on.

The app's `mods` folder is private storage that file managers cannot open, so mods of your own go in through
the launcher, the first screen of the app:

1. Put the mod's `.zip` (or its folder) somewhere the system file picker can reach, for example Downloads. A
   mod made with `p4mod pack` is a zip with a single folder named for the mod; a zip with `mod.ini` at its top
   works too.
2. In the launcher tap **Import mod (.zip)**, or **Mods: import, update, remove** and then **Import mod
   folder**, and pick it. The game checks it with the same parser it uses at startup, before anything is
   installed. A mod it refuses is not installed; the message says why, naming the line of `mod.ini` or the file
   inside the mod.
3. Read the name and version in the dialog and tap **Install**. Installing a mod with the id of one you already
   have says **Update** and replaces it. Installing one with the id of a bundled mod makes your copy the one the
   game uses, as on a computer.
4. Start the game, open Config with the on-screen **CONFIG** button, open **MODS**, and enable the mod. Tap a
   row to select it and tap it again to change it; tap the right side of a value to step it. Changes take effect
   after you restart the game.

**Mods: import, update, remove** lists what is installed: the mods you added (with **Update (.zip)** and
**Remove**), the ones that ship with the game, and any folder the game cannot read, named with the reason. Removing
a mod deletes its files and takes it out of the enabled list; its saved settings stay, in case you install it again.
Some refusals can only come when the game starts, for example a script that does not compile: the game then
shows a message naming the mod and the reason, and starts without it.

Power users can still use `adb`: the player root is `files/mods/` and `p4pc.ini` is `files/p4pc.ini` inside the
app's storage, reachable only for the debug build (`adb shell run-as org.p4pc.game.debug`).

## Optional type checker

The Windows and Linux packaging scripts include the `p4mod` command; see
[the p4mod guide](../p4mod.md). To build the source checker separately, use
CMake, Ninja and Clang/Clang++ (C++17), without retail data. From the repository
root, in a shell with those tools on `PATH`:

```sh
cmake -S tools/luau -B build/luau-check -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build/luau-check --target p4_luau_check
build/luau-check/p4_luau_check include/p4pc/p4.d.luau examples/tutorials/00-first-mod/main.luau
```

On Windows run `build\luau-check\p4_luau_check.exe` instead. To check your own
mod, replace the last argument with its `main.luau` path (quote paths with
spaces). `{"diagnostics":[],"ok":true}` means static analysis found no errors;
it does **not** validate the manifest, run the mod, or prove gameplay. Diagnostics
include file, line and column. The checker is a source-build tool, not the test
driver `tests/mod_api_check_test.py` and not a substitute for trying the game.

If your mod uses capability-only operations (for example `p4.has`), check
against the composed definitions instead of the base file:
`python tools/p4_capabilities.py compose build/p4.d.luau`, then pass
`build/p4.d.luau` as the first argument.

**If CMake says Luau profiles require Clang:** install Clang and set both compiler
options above; a CMake build directory already configured for another compiler
needs a fresh directory. If a file cannot be opened, run from the repository root
and check both paths. The checker accepts a definitions file plus one or more
source files; its `--help` is not an interactive help command.

Next: [your first mod](first-mod.md).
