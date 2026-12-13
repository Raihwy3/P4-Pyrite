#!/usr/bin/env python3
"""Exercise production Golden CPK routes on authored synthetic member bytes."""
from pathlib import Path
import subprocess
import sys
import tempfile
import golden_mode_fixtures as fx


def main(argv):
    if argv[-1:] != ['--driver-end'] or len(argv) < 2:
        raise ValueError('expected target runner followed by --driver-end')
    with tempfile.TemporaryDirectory(prefix='golden-route-') as directory:
        root = Path(directory)
        english = [
            ('model/field/fc_01_00.AMD', b'english-model', 13),
            ('init_free.bin', fx.pak_v1([('battle/effect/z0.tmx', b'CRILAYLA-invalid')]), None),
            ('facility/cmbroot.arc', fx.pak_counted([('same.spr', b'root-sprite')], 32), None),
            ('facility/cmbpslist.arc', fx.pak_counted([('same.spr', b'child-sprite')], 32), None),
        ]
        base = [
            ('model/field/fc_01_00.AMD', b'wrong-base-model', 16),
            ('model/field/fc_01_01.AMD', b'base-model', 10),
            ('init_free.bin', fx.pak_v1([('smap/i_mini_map01x2.spr', b'base-startup-sprite'),
                                       ('battle/effect/z0.tmx', b'forbidden-base-fallback')]), None),
            ('event/e860/E862_021.PM1', b'not-an-E826-alias', 16),
        ]
        for name, members in [('data_e.cpk', english), ('data.cpk', base)]:
            normalized = [(path, blob, len(blob) if size is None else size) for path, blob, size in members]
            (root / name).write_bytes(fx.cpk(normalized))
        result = subprocess.run([*argv[:-1], directory], check=False)
        return result.returncode


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
