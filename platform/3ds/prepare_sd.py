#!/usr/bin/env python3
"""Prepare a FAT32-compatible SD folder from the user's Persona 4 USA ISO."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct

SECTOR = 2048
PART_BYTES = 1024 ** 3
ELF_SHA256 = "f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836"


def root_directory(stream, base):
    stream.seek(base + 16 * SECTOR)
    pvd = stream.read(SECTOR)
    if len(pvd) != SECTOR or pvd[:7] != b"\x01CD001\x01":
        raise ValueError("Not an ISO 9660 disc image")
    return struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]


def locate_entry(stream, base, directory, wanted):
    extent, size = directory
    if not 0 < size <= 16 * 1024 * 1024:
        raise ValueError("Invalid ISO directory")
    stream.seek(base + extent * SECTOR)
    records = stream.read(size)
    if len(records) != size:
        raise ValueError("Truncated ISO directory")
    pos = 0
    while pos < len(records):
        length = records[pos]
        if not length:
            pos = (pos // SECTOR + 1) * SECTOR
            continue
        if length < 33 or pos + length > len(records):
            raise ValueError("Truncated ISO directory record")
        record = records[pos:pos + length]
        name = record[33:33 + record[32]].split(b";", 1)[0].rstrip(b".")
        if name == wanted:
            return struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0]
        pos += length
    raise ValueError(f"{wanted.decode('ascii')} is missing from this ISO")


def locate_elf(stream):
    extent, size = locate_entry(stream, 0, root_directory(stream, 0), b"SLUS_217.82")
    if not 0 < size <= 32 * 1024 * 1024:
        raise ValueError("Invalid executable size")
    stream.seek(extent * SECTOR)
    elf = stream.read(size)
    if hashlib.sha256(elf).hexdigest() != ELF_SHA256:
        raise ValueError("Executable does not match the supported Persona 4 USA revision")
    return elf


def prepare_font(stream, payload):
    from p4pyrite_font import apply_font_changes

    extent, _ = locate_entry(stream, 0, root_directory(stream, 0), b"DATA.CVM")
    base = extent * SECTOR + 0x1800
    directory = locate_entry(stream, base, root_directory(stream, base), b"FONT")
    extent, size = locate_entry(stream, base, directory, b"FONT0.FNT")
    if not 0 < size <= 1024 * 1024:
        raise ValueError("Invalid FONT0.FNT size")
    stream.seek(base + extent * SECTOR)
    return apply_font_changes(stream.read(size), payload)


def prepare(iso, destination, binary, font_payload=None):
    destination = destination.resolve()
    if iso.resolve().is_relative_to(destination):
        raise ValueError("Choose an output folder separate from the source ISO")
    with iso.open("rb") as source:
        elf = locate_elf(source)  # Validate before creating output.
        targets = [destination / "SLUS_217.82", destination / "P4PyriteCTR.3dsx"]
        size = iso.stat().st_size
        if not 0 < size <= 8 * PART_BYTES:
            raise ValueError("ISO size is outside the runtime's supported range")
        count = (size + PART_BYTES - 1) // PART_BYTES
        targets += [destination / f"SLUS-21782.iso.{i}" for i in range(count)]
        if any(p.exists() for p in targets) or (destination / "SLUS-21782.iso").exists() or list(destination.glob("SLUS-21782.iso.*")):
            raise ValueError("Output game files already exist; use a new folder (saves are never replaced)")
        if not binary.is_file():
            raise ValueError(f"Build the 3DS executable first: {binary}")
        font_path = destination / "mods/DATA/FONT/FONT0.FNT"
        font = prepare_font(source, font_payload) if font_payload and not font_path.exists() else None
        destination.mkdir(parents=True, exist_ok=True)
        needed = size + len(elf) + binary.stat().st_size + (len(font) if font else 0)
        if shutil.disk_usage(destination).free < needed:
            raise ValueError("Not enough space for the prepared game")
        created = []
        try:
            source.seek(0)
            for i, path in enumerate(targets[2:]):
                remaining = min(PART_BYTES, size - i * PART_BYTES)
                with path.open("xb") as output:
                    created.append(path)
                    while remaining:
                        block = source.read(min(4 * 1024 * 1024, remaining))
                        if not block:
                            raise ValueError("ISO ended during copy")
                        output.write(block)
                        remaining -= len(block)
                    output.flush()
                    os.fsync(output.fileno())
                print(f"Part {i + 1}/{count}: {path.name}", flush=True)
            files = [(targets[0], elf), (targets[1], binary.read_bytes())]
            if font:
                font_path.parent.mkdir(parents=True, exist_ok=True)
                files.append((font_path, font))
            for path, data in files:
                with path.open("xb") as output:
                    created.append(path)
                    output.write(data)
                    output.flush()
                    os.fsync(output.fileno())
            (destination / "save").mkdir(exist_ok=True)
        except BaseException:
            for path in created:
                path.unlink(missing_ok=True)
            raise
    print(f"Prepared {destination}. Copy this folder to SD:/3ds/P4PyriteCTR/.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("destination", type=Path)
    script = Path(__file__).resolve()
    packaged = script.parent / "3ds/P4PyriteCTR/P4PyriteCTR.3dsx"
    default_binary = packaged if packaged.is_file() else script.parents[2] / "build/3ds/P4PyriteCTR.3dsx"
    parser.add_argument("--binary", type=Path, default=default_binary)
    parser.add_argument("--stock-font", action="store_true", help="skip the bundled font changes")
    args = parser.parse_args()
    try:
        payload = script.with_name("p4pyrite_font.json")
        prepare(args.iso, args.destination, args.binary,
                payload if payload.is_file() and not args.stock_font else None)
    except (OSError, ValueError) as error:
        parser.exit(1, f"prepare_sd: {error}\n")


if __name__ == "__main__":
    main()
