"""Compare executable admission rules with committed evidence, not C source text."""
import json
from pathlib import Path
import subprocess
import sys


def main():
    root = Path(__file__).resolve().parents[1]
    spec = json.loads((root / 'docs/golden_mode/specs/re/bmd-control-codes.json').read_text(encoding='utf-8'))
    driver = sys.argv[1:sys.argv.index('--driver-end')]
    observed = json.loads(subprocess.check_output(driver + ['rules'], text=True))
    expected = [{'id': row['id'], 'open': ','.join(row['open'])} for row in spec['variants']]
    if observed != expected:
        raise AssertionError('runtime admission rules differ from committed control evidence')
    print(f'BMD runtime policy: {len(expected)} exact evidence/refusal rows')


if __name__ == '__main__':
    main()
