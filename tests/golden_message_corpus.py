#!/usr/bin/env python3
"""Owner-data walker for golden-message-ps2-map.json: the message banks of the Golden install as an English player sees them, and the stage-A adaptation totals.

English view = data.cpk (the Japanese base) with data_e.cpk overriding it.  Banks are BF section 3 (FLW0), standalone MSG1, and the members of CHNK and Atlus PAK
containers (field arcs, facility arcs, ...), found by extension (.bf .bmd .arc) and framing, never by searching payload bytes; entries whose extracted size is above 3,000,000 bytes
are skipped (sprite arcs).  Pure Python: the whole walk takes several minutes (CRILAYLA)."""
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'golden_mode'))
import formats  # noqa: E402
import golden_message_ps2 as M  # noqa: E402

EXTENSIONS = ('bf', 'bmd', 'arc')
SIZE_LIMIT = 3000000


def bf_message(view):
    if len(view) < 112 or view[8:12] != b'FLW0' or struct.unpack_from('<I', view, 16)[0] != 5:
        return None
    sections = {}
    for i in range(5):
        kind, width, count, offset = struct.unpack_from('<4I', view, 32 + i * 16)
        sections[kind] = (width, count, offset)
    width, count, offset = sections.get(3, (0, 0, 0))
    return bytes(view[offset:offset + width * count]) if count else None


def walk(data, path, out, depth=0):
    if depth > 6 or len(data) < 16:
        return
    if data[8:12] == b'MSG1':
        out[path] = bytes(data)
    elif data[8:12] == b'FLW0':
        m = bf_message(data)
        if m is not None and m[8:12] == b'MSG1':
            out[path + '::msg3'] = m
    elif data[:4] == b'CHNK':
        n = struct.unpack_from('<I', data, 4)[0]
        c = 8
        if n > (len(data) - 8) // 24:
            return
        for _ in range(n):
            name = data[c:c + 16].split(b'\0')[0].decode('latin1')
            length = struct.unpack_from('<I', data, c + 20)[0]
            c += 24
            walk(data[c:c + length], path + '::' + name, out, depth + 1)
            c += length
    else:
        _, entries = formats.pak_entries(data)
        for name, off, size in entries or ():
            walk(data[off:off + size], path + '::' + name, out, depth + 1)


class Cpk:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(self.f))}

    def get(self, p):
        o, s, x = self.entries[p]
        self.f.seek(o)
        d = self.f.read(s)
        return formats.crilayla(d) if x != s else d


def english_banks(steam):
    """{bank path: bytes} for the English-source banks (the files of data_e.cpk), in sorted path order."""
    en = Cpk(Path(steam) / 'data_e.cpk')
    out = {}
    for p in sorted(en.entries):
        if p.rsplit('.', 1)[-1] in EXTENSIONS and en.entries[p][2] <= SIZE_LIMIT:
            walk(en.get(p), p, out)
    return out


def english_view_totals(steam):
    tot = {'banks': 0, 'dialogs': 0, 'clean': 0, 'neutralised': 0, 'refused': 0}
    for path, data in english_banks(steam).items():
        _, rep = M.adapt_bank(data)
        tot['banks'] += 1
        tot['dialogs'] += rep['dialogs']
        tot['clean'] += rep['clean']
        tot['neutralised'] += rep['neutralised']
        tot['refused'] += len(rep['refused'])
    return tot
