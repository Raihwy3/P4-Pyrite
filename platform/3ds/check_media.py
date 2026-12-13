#!/usr/bin/env python3
"""Check production movie decode and audio mixing on the host (requires FFmpeg headers)."""
from pathlib import Path
import argparse
import os
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[2]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--iso', type=Path, default=os.environ.get('P4PC_ISO'))
p.add_argument('--half-resolution', action='store_true', help='exercise the native 3DS half-resolution decoder settings')
p.add_argument('--frame', type=Path, help='save the decoded middle frame as PPM')
a = p.parse_args()
with tempfile.TemporaryDirectory(prefix='p4-media-') as name:
    temp = Path(name)
    env = {**os.environ, 'ASAN_OPTIONS': 'detect_leaks=0'}
    flags = [os.environ.get('CC', 'cc'), '-std=c11', '-D_POSIX_C_SOURCE=200809L', '-O1', '-g',
             '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-Iinclude',
             '-Isrc/movie', '-Isrc/platform/sound', '-Isrc/platform/files', '-Iplatform/3ds']
    # This fixture selects retail mode; movie lane/mixer code remain production sources.
    mode = temp / 'retail_mode.c'
    mode.write_text('#include "p4pc/game_mode.h"\nP4GameMode p4_game_mode(void) { return P4_GAME_MODE_PS2; }\n')
    audio = temp / 'audio'
    subprocess.run([*flags, '-DP4SND_HEADLESS=1', 'tests/movie_audio_test.c',
                    'src/platform/sound/movie_audio.c', 'src/platform/sound/p4snd_mixer.c',
                    'src/platform/sound/p4snd_reverb.c', str(mode), '-lm', '-pthread', '-o', str(audio)], cwd=ROOT, check=True)
    subprocess.run([str(audio)], cwd=ROOT, env=env, check=True)
    if a.iso:
        media = temp / 'media'
        decoder = 'src/movie/mpeg2_dec.c'
        if a.half_resolution:
            wrapper = temp / 'native_decoder.c'
            wrapper.write_text('#define __3DS__ 1\n#include "' + str(ROOT / decoder) + '"\n')
            decoder = str(wrapper)
            flags.append('-DP4_TEST_LOWRES=1')
        subprocess.run([*flags, 'platform/3ds/tests/media_test.c', decoder,
                        'src/movie/adx_dec.c', 'src/movie/sfd_demux.c', 'src/platform/files/iso9660.c',
                        'platform/3ds/disc_3ds.c',
                        '-lavcodec', '-lavutil', '-lswscale', '-lm', '-pthread', '-o', str(media)], cwd=ROOT, check=True)
        frame = a.frame.resolve() if a.frame else temp / 'middle.ppm'
        subprocess.run([str(media), str(a.iso.resolve()), str(frame)], cwd=ROOT, env=env, check=True)
    else:
        print('Retail SFD test skipped: pass --iso or set P4PC_ISO.')
