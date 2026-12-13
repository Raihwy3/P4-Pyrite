import hashlib
import importlib.util
from pathlib import Path
import struct
import tempfile

spec = importlib.util.spec_from_file_location("prepare_sd", Path(__file__).parents[1] / "prepare_sd.py")
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
elf = b"test executable"
p.ELF_SHA256 = hashlib.sha256(elf).hexdigest()
p.PART_BYTES = 16 * 1024
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    iso = bytearray(20 * 2048)
    iso[16*2048:16*2048+7] = b"\x01CD001\x01"
    struct.pack_into("<I", iso, 16*2048+158, 17)
    struct.pack_into("<I", iso, 16*2048+166, 2048)
    name = b"SLUS_217.82;1"
    offset = 17 * 2048
    iso[offset] = 33 + len(name)
    struct.pack_into("<I", iso, offset+2, 18)
    struct.pack_into("<I", iso, offset+10, len(elf))
    iso[offset+32] = len(name)
    iso[offset+33:offset+33+len(name)] = name
    iso[18*2048:18*2048+len(elf)] = elf
    source = root / "disc.iso"
    source.write_bytes(iso)
    binary = root / "app.3dsx"
    binary.write_bytes(b"3DSX")
    output = root / "prepared"
    p.prepare(source, output, binary)
    assert (output / "SLUS_217.82").read_bytes() == elf
    assert b"".join(x.read_bytes() for x in sorted(output.glob("*.iso.*"))) == iso
    (output / "save" / "existing").write_bytes(b"keep")
    try:
        p.prepare(source, output, binary)
        raise AssertionError("overwrote output")
    except ValueError:
        pass
    assert (output / "save" / "existing").read_bytes() == b"keep"
    iso[18*2048] ^= 1
    source.write_bytes(iso)
    try:
        p.prepare(source, root / "bad", binary)
        raise AssertionError("accepted wrong game")
    except ValueError:
        pass
    assert not (root / "bad").exists()
print("SD preparation checks passed")
