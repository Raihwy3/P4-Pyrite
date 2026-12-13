#!/usr/bin/env python3
"""Exercise console initialization and the real shared INI reader."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

COMMAND = sys.argv[1:]
sys.argv[1:] = []


class ConsoleConfigTest(unittest.TestCase):
    def run_cli(self, config):
        env = dict(os.environ, P4PC_INPUT='script')
        env.pop('P4PC_MODE', None)
        env.pop('P4PC_CONFIG', None)
        if config is not None:
            env['P4PC_CONFIG'] = config
        return subprocess.run(COMMAND + ['--ps2'], env=env, capture_output=True, timeout=30)

    def test_explicit_selection_is_owned_by_console_init(self):
        for config in (None, ''):
            result = self.run_cli(config)
            self.assertEqual(result.returncode, 2)
            self.assertIn(b'P4PC_CONFIG', result.stderr)
        self.assertEqual(self.run_cli('none').returncode, 0)

    def test_real_ini_mode_reader_is_not_replaced(self):
        with tempfile.TemporaryDirectory(prefix='golden-console-config-') as directory:
            path = Path(directory) / 'private.ini'
            path.write_text('[game]\nmode=golden\n')
            self.assertEqual(self.run_cli(str(path)).returncode, 1)
            path.write_text('[game]\nmode=ps2\n')
            self.assertEqual(self.run_cli(str(path)).returncode, 0)


if __name__ == '__main__':
    unittest.main()
