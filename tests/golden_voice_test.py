#!/usr/bin/env python3
"""Persist Golden Voice using the production INI/SDL writer, no game/device."""
from pathlib import Path
import subprocess
import sys
import tempfile


def main(argv):
    if argv[-1:] != ['--driver-end'] or len(argv) < 2:
        raise ValueError('expected complete target runner argv')
    with tempfile.TemporaryDirectory(prefix='golden-voice-') as directory:
        config = Path(directory) / 'p4pc.ini'
        config.write_text('[system]\nVoice=4294967295\nTextLocale=en\n', encoding='ascii')
        result = subprocess.run([*argv[:-1], str(config)], check=False)
        if result.returncode:
            return result.returncode
        text = config.read_text(encoding='utf-8')
        if 'Voice=17' not in text or 'TextLocale=en' not in text:
            raise AssertionError('raw Voice was not persisted while retaining other settings')
        return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
