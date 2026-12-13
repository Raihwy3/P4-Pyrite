#!/usr/bin/env python3
"""Exercise real cache/source readers using only authored synthetic files."""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import golden_mode_fixtures as fx


def main(argv):
    if argv[-1:] != ['--driver-end'] or len(argv) < 2:
        raise ValueError('expected target runner followed by --driver-end')
    runner = argv[:-1]
    exe = bytes((i * 17 + 3) & 255 for i in range(131089))
    member = b'prefix\0golden-span\0suffix'
    def cpk(data):
        name = b'folder/names.dat'
        pack = name.ljust(252, b'\0') + struct.pack('<I', len(data)) + data
        pack += b'\0' * (-len(pack) % 64)
        return fx.cpk([('root.bin', pack, len(pack))], masked_toc=True)
    hashes = [hashlib.sha256(data).hexdigest() for data in
              (exe, member, exe[3:7], exe[65530:65550], member[7:19])]
    with tempfile.TemporaryDirectory(prefix='golden-image-spans-') as temporary:
        root = Path(temporary)
        install, program = root / 'install', root / 'program'
        install.mkdir()
        program.mkdir()
        def restore():
            (install / 'P4G.exe').write_bytes(exe)
            (install / 'data_e.cpk').write_bytes(cpk(member))
        def invoke(mode, name=None):
            preference = root / ('pref-' + (name or mode))
            preference.mkdir(exist_ok=True)
            subprocess.run([*runner, mode, str(install), str(preference), str(program), *hashes], check=True)
            return preference
        restore()
        for mode in ('read-only', 'native-read-only'):
            preference = invoke(mode)
            assert not list(preference.iterdir())
        for prefix in ('read-only-', 'native-read-only-'):
            for fault in ('bad-domain', 'bad-archive', 'bad-span', 'bad-range', 'missing'):
                restore()
                if fault == 'bad-domain':
                    (install / 'P4G.exe').write_bytes(bytes([exe[0] ^ 1]) + exe[1:])
                elif fault == 'bad-archive':
                    (install / 'data_e.cpk').write_bytes(cpk(bytes([member[0] ^ 1]) + member[1:]))
                elif fault == 'missing':
                    (install / 'P4G.exe').unlink()
                preference = invoke(prefix + fault)
                assert not list(preference.iterdir())
        restore()
        invoke('success')
        (install / 'P4G.exe').unlink()
        (install / 'data_e.cpk').unlink()
        invoke('warm', 'success')
        restore()
        invoke('native')
        (install / 'P4G.exe').unlink()
        (install / 'data_e.cpk').unlink()
        invoke('native-warm', 'native')
        native_missing = invoke('native-missing')
        assert not list((native_missing / 'golden-cache').glob('[0-9a-f]' * 64))
        missing = invoke('missing')
        assert not list((missing / 'golden-cache').glob('[0-9a-f]' * 64))
        for mode in ('bad-domain', 'bad-archive', 'bad-span', 'bad-range', 'bad-partial',
                     'bad-cache', 'bad-cache-size', 'native-bad-domain', 'native-bad-archive',
                     'native-bad-span', 'native-bad-range', 'native-bad-cache', 'native-bad-cache-size'):
            restore()
            if mode.endswith('bad-domain'):
                (install / 'P4G.exe').write_bytes(bytes([exe[0] ^ 1]) + exe[1:])
            elif mode.endswith('bad-archive'):
                (install / 'data_e.cpk').write_bytes(cpk(bytes([member[0] ^ 1]) + member[1:]))
            preference = invoke(mode)
            if 'bad-cache' not in mode:
                assert not list((preference / 'golden-cache').glob('[0-9a-f]' * 64))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
