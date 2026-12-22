#!/usr/bin/env python3
"""Stage 10: Offline native field geometry cache generator for P4PyriteCTR.

Processes the user's own Persona 4 (SLUS-21782) field archives using the
project's disc/model readers (p4disc.py, rwmodel.py) and writes optional,
versioned, CRC32-checksummed P4C3D v1 cache files containing conservative
material bounds, vertex spans, and dense-range/static eligibility flags.

The 3DS port remains 100% functional without these cache files; any missing,
stale, or corrupted cache falls back cleanly to runtime disc assets.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import zlib
from pathlib import Path

MAGIC = 0x44334334  # "4C3D"
VERSION = 1
FLAG_DENSE = 1 << 0
FLAG_OPAQUE = 1 << 1
FLAG_STATIC_OK = 1 << 2

HEADER_FMT = "<8I"
RECORD_FMT = "<5I6f"


def fnv1a_32(data: bytes) -> int:
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


def pack_cache(field_id: int, room_id: int, source_crc32: int,
               records: list[tuple[int, int, int, int, int, tuple[float, float, float], tuple[float, float, float]]]) -> bytes:
    payload = bytearray()
    for mat_hash, first_v, span, idx_count, flags, lo, hi in records:
        payload += struct.pack(
            RECORD_FMT,
            mat_hash & 0xFFFFFFFF,
            first_v & 0xFFFFFFFF,
            span & 0xFFFFFFFF,
            idx_count & 0xFFFFFFFF,
            flags & 0xFFFFFFFF,
            lo[0], lo[1], lo[2],
            hi[0], hi[1], hi[2],
        )
    payload_crc = zlib.crc32(payload) & 0xFFFFFFFF
    header = struct.pack(
        HEADER_FMT,
        MAGIC,
        VERSION,
        field_id & 0xFFFFFFFF,
        room_id & 0xFFFFFFFF,
        source_crc32 & 0xFFFFFFFF,
        len(records) & 0xFFFFFFFF,
        payload_crc,
        0,
    )
    return header + bytes(payload)


def verify_cache(blob: bytes) -> tuple[int, int, int]:
    hdr_size = struct.calcsize(HEADER_FMT)
    rec_size = struct.calcsize(RECORD_FMT)
    if len(blob) < hdr_size:
        raise ValueError("cache too small for header")
    magic, version, field_id, room_id, _src_crc, count, payload_crc, _res = struct.unpack(
        HEADER_FMT, blob[:hdr_size]
    )
    if magic != MAGIC:
        raise ValueError(f"bad magic: 0x{magic:08x}")
    if version != VERSION:
        raise ValueError(f"unsupported version: {version}")
    if len(blob) != hdr_size + count * rec_size:
        raise ValueError("payload size mismatch")
    actual_crc = zlib.crc32(blob[hdr_size:]) & 0xFFFFFFFF
    if actual_crc != payload_crc:
        raise ValueError(f"CRC mismatch: expected 0x{payload_crc:08x}, got 0x{actual_crc:08x}")
    return field_id, room_id, count


def extract_records_from_rw_bytes(blob: bytes) -> list:
    """Scan a RenderWare binary chunk (RMD / P01 payload) for geometry splits."""
    script_dir = Path(__file__).resolve().parent
    if str(script_dir) not in sys.path:
        sys.path.insert(0, str(script_dir))
    import rwmodel  # type: ignore

    records = []
    # Find all RW clump/geometry sections inside the blob
    offset = 0
    end = len(blob)
    while offset + 12 <= end:
        sec_type, sec_size, sec_ver = struct.unpack_from("<III", blob, offset)
        if sec_type == 0x00000010 and sec_size > 0 and offset + 12 + sec_size <= end:
            try:
                clumps = rwmodel.parse_rmd(blob[offset:offset + 12 + sec_size])
            except Exception:
                clumps = []
            for clump in clumps:
                for geom in getattr(clump, "geometries", []):
                    verts = getattr(geom, "vertices", [])
                    if not verts:
                        continue
                    for split_idx, split in enumerate(getattr(geom, "splits", [])):
                        indices = getattr(split, "indices", [])
                        if not indices:
                            continue
                        lo_idx = min(indices)
                        hi_idx = max(indices)
                        span = hi_idx - lo_idx + 1
                        used = len(set(indices))
                        flags = FLAG_STATIC_OK
                        if used == span:
                            flags |= FLAG_DENSE
                        xs = [verts[i][0] for i in range(lo_idx, hi_idx + 1) if i < len(verts)]
                        ys = [verts[i][1] for i in range(lo_idx, hi_idx + 1) if i < len(verts)]
                        zs = [verts[i][2] for i in range(lo_idx, hi_idx + 1) if i < len(verts)]
                        if not xs:
                            continue
                        mat_hash = fnv1a_32(f"{offset}:{split_idx}:{len(indices)}".encode())
                        records.append((
                            mat_hash, lo_idx, span, len(indices), flags,
                            (min(xs), min(ys), min(zs)),
                            (max(xs), max(ys), max(zs)),
                        ))
            offset += 12 + sec_size
        else:
            offset += 4
    return records


def main() -> int:
    ap = argparse.ArgumentParser(description="Prepare optional P4C3D v1 field caches for P4PyriteCTR.")
    ap.add_argument("--input", type=Path, help="Input .P01 or .RMD file")
    ap.add_argument("--field", type=int, default=0, help="Field ID (e.g. 6)")
    ap.add_argument("--room", type=int, default=0, help="Room ID (e.g. 15)")
    ap.add_argument("--output", type=Path, help="Output .p4c3d path")
    ap.add_argument("--verify", type=Path, help="Verify an existing .p4c3d file")
    ap.add_argument("--self-test", action="store_true", help="Run built-in format self-test")
    args = ap.parse_args()

    if args.self_test:
        sample = [
            (0x12345678, 0, 128, 300, FLAG_DENSE | FLAG_OPAQUE | FLAG_STATIC_OK, (-10.0, -5.0, -2.0), (10.0, 15.0, 8.0)),
            (0x87654321, 128, 64, 150, FLAG_DENSE | FLAG_STATIC_OK, (0.0, 0.0, 0.0), (4.0, 4.0, 4.0)),
        ]
        blob = pack_cache(6, 15, 0xCAFEBABE, sample)
        fid, rid, cnt = verify_cache(blob)
        assert (fid, rid, cnt) == (6, 15, 2), (fid, rid, cnt)
        print("prepare_field_3ds self-test passed")
        return 0

    if args.verify:
        fid, rid, cnt = verify_cache(args.verify.read_bytes())
        print(f"OK: {args.verify} (field={fid} room={rid} records={cnt})")
        return 0

    if not args.input or not args.output:
        ap.error("--input and --output are required unless --verify or --self-test is given")

    raw = args.input.read_bytes()
    src_crc = zlib.crc32(raw) & 0xFFFFFFFF
    records = extract_records_from_rw_bytes(raw)
    blob = pack_cache(args.field, args.room, src_crc, records)
    verify_cache(blob)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(blob)
    print(f"Wrote {args.output} ({len(blob)} bytes, {len(records)} material records)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
