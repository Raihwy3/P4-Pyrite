# P4PyriteCTR

P4PyriteCTR is an unofficial native New Nintendo 3DS port of the USA PlayStation 2 release of **Persona 4** (`SLUS-21782`), based on [Izanagi](https://github.com/Raikaru/Izanagi) and the [Persona 4 decompilation](https://github.com/Raikaru/Persona4-Decompilation).

> [!IMPORTANT]
> Use a disc image from your own USA PS2 copy of Persona 4. The repository contains source code and setup tools. The game files come from your disc image.

>Check out the latest [Release](https://github.com/Raihwy3/P4-Pyrite/releases)
---

## Status and features

**Development preview.** Frame rate, stereo stability, and end-to-end playability on hardware are still being tested.

- **Display.** Native 400×240 resolution, 800×240 wide 2D where supported, and 800×480 supersampling. At native resolution on a 3D-capable model, the physical slider controls stereo depth.
- **Touch.** Tap a choice on the bottom screen to select it, or tap when the dialogue advance indicator is visible to continue.
- **Audio.** OpenDSP handles music, sound effects, voices, and cutscene audio.
- **Replacement files.** Compatible textures, fonts, and other replacements can go in `sd:/3ds/P4PyriteCTR/mods/`.

---

## Installation on New Nintendo 3DS

### Requirements

- A New Nintendo 3DS, New Nintendo 3DS XL, or New Nintendo 2DS XL that can run the Homebrew Launcher
- The USA PS2 Persona 4 ISO (`SLUS-21782`)
- Python 3 and a `P4PyriteCTR.3dsx` build
- A FAT32 SD card with about 4.5 GB of free space

### Prepare the SD files

If you have the release ZIP, extract it and run `python3 prepare_sd.py "/path/to/Persona 4 USA.iso" "./sd-out/P4PyriteCTR"` from the extracted folder. The script locates the packaged `.3dsx` automatically and installs the P4PyriteCTR font by default. Pass `--stock-font` on a fresh setup if you prefer the original font. See the [font credits](platform/3ds/FONT-CREDITS.md).

1. From this checkout, run the preparation script on your computer. Give it the **original, unsplit ISO** and a new output folder.

   ```sh
   python3 platform/3ds/prepare_sd.py "/path/to/Persona 4 USA.iso" "./sd-out/P4PyriteCTR" --binary "/path/to/P4PyriteCTR.3dsx"
   ```

   If the build is already at `build/3ds/P4PyriteCTR.3dsx`, you can omit `--binary`. See the [build guide](platform/3ds/README.md#build-and-prepare) for the source setup and its current status.

2. The script verifies and extracts `SLUS_217.82` and **splits the ISO automatically**. The full ISO is about 4.4 GB, above FAT32's per-file limit. The script creates numbered 1 GiB parts, with a smaller final part. Keep every part together and preserve its name.

3. Copy the prepared `P4PyriteCTR` folder into the SD card's `3ds` folder. Open **P4PyriteCTR** from the Homebrew Launcher. The game reads the split ISO directly from the SD card during play.

### SD card layout

```text
sd:/3ds/P4PyriteCTR/
├── P4PyriteCTR.3dsx
├── SLUS_217.82
├── SLUS-21782.iso.0
├── SLUS-21782.iso.1
├── SLUS-21782.iso.2
├── SLUS-21782.iso.3
├── SLUS-21782.iso.4
└── save/
```

An emulator can also use the unsplit image as `SLUS-21782.iso` in the same folder of its virtual SD card.

## Controls

Press **Select** during field movement to open Config. Use **Graphics** to change resolution and **Stereo 3D** to adjust depth. See the [full controls](platform/3ds/README.md#controls-and-first-check).

## Reporting problems

Include your console model or emulator, the build you ran, your resolution and 3D slider settings, and the steps to reproduce it. Attach `p4pyrite.log` and `p4pyrite_out.log` from the app folder if available. Keep disc images, saves, and extracted game files out of issue attachments.

## Licensing

See the [licence](LICENSE), [notice](NOTICE), and [third-party credits](THIRD_PARTY.md) for attribution and licence details. The [upstream README](README.upstream.md) covers Izanagi. Persona 4 belongs to Atlus and SEGA.

## Support my work

If you enjoy my ports and mods and would like to support my future projects, you can now do so through Ko-fi! Donations are 100% optional, and my projects will remain freely available til the end of the world.

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20me-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/raihwy3)
