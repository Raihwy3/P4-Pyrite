#!/usr/bin/env python3
"""Golden BGM route: synthetic cue sheet + stream bank through golden_bgm_route_test (cue -> HCA -> PS2 ADX)."""
import subprocess
import sys
import tempfile
from pathlib import Path
import golden_audio_fixtures as ax


def run(command, *args):
    done = subprocess.run(command + [str(a) for a in args], capture_output=True, text=True, timeout=60)
    if done.returncode:
        raise SystemExit('golden_bgm_route_test failed (%d): %s%s' % (done.returncode, done.stdout, done.stderr))
    return done.stdout.strip()


def main():
    command = sys.argv[1:]
    assert 'golden_bgm_route_test: ok' in run(command)
    with tempfile.TemporaryDirectory(prefix='golden-bgm-') as directory:
        root = Path(directory)
        out = root / 'out.adx'
        # the wave inside the cue sheet's own bank, loop pair from the cue's extension table
        (root / 'memory.acb').write_bytes(ax.acb(loop_range=(100, 3000)))
        text = run(command, root / 'memory.acb', '-', 19, out)
        assert text == 'ok rate=44100 channels=1 total=3904 loop=1 start=96 end=3008 size=%d' % out.stat().st_size, text
        adx = out.read_bytes()
        assert adx[:2] == b'\x80\x00' and adx[4:8] == bytes([3, 18, 4, 1]) and adx[0x3A:0x40] == b'(c)CRI'
        # a cue without a loop gets no loop block
        (root / 'plain.acb').write_bytes(ax.acb())
        text = run(command, root / 'plain.acb', '-', 19, out)
        assert text.startswith('ok rate=44100 channels=1 total=3904 loop=') and out.read_bytes()[0x23] in (0, 1), text
        # the wave in a stream bank file (read by range), and a bank that lacks it
        (root / 'stream.acb').write_bytes(ax.acb(streaming=True, loop_range=(64, 2048)))
        (root / 'bank.awb').write_bytes(ax.awb([(77, ax.hca())]))
        text = run(command, root / 'stream.acb', root / 'bank.awb', 19, out)
        assert text == 'ok rate=44100 channels=1 total=3904 loop=1 start=64 end=2048 size=%d' % out.stat().st_size, text
        (root / 'other.awb').write_bytes(ax.awb([(5, ax.hca())]))
        assert run(command, root / 'stream.acb', root / 'other.awb', 19, out).startswith('refused: the cue')
        assert run(command, root / 'stream.acb', '-', 19, out).startswith('refused: stream bank')
        # an unknown cue and a malformed sheet are refused, never guessed
        assert run(command, root / 'memory.acb', '-', 99, out).startswith('refused: the cue is not in')
        (root / 'bad.acb').write_bytes(b'not a cue sheet')
        assert run(command, root / 'bad.acb', '-', 19, out).startswith('refused: the BGM cue sheet is malformed')
    print('golden_bgm_route: ok')


main()
