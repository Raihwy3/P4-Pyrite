#!/usr/bin/env python3
"""Observe each real startup once: refusal, success and forbidden ELF fallback."""
import subprocess
import sys


def main(argv):
    if argv[-1:] != ['--driver-end'] or len(argv) < 2:
        raise ValueError('expected complete target runner argv')
    command = argv[:-1]
    outputs = []
    for args, outcome in [(['--unsupplied-image'], 'refused'), ([], 'successful')]:
        result = subprocess.run([*command, *args], capture_output=True, text=True)
        if (result.returncode or 'ELF/ISO opens=0' not in result.stdout
                or f'({outcome} composed image,' not in result.stdout or 'RETAIL_OPEN ' in result.stderr):
            sys.stdout.write(result.stdout)
            sys.stderr.write(result.stderr)
            return 1
        outputs.append(result.stdout.strip())
    fallback = subprocess.run([*command, '--forbidden-elf'], capture_output=True, text=True)
    if fallback.returncode != 2 or 'forbidden after golden_composed selection' not in fallback.stderr or 'RETAIL_OPEN ' in fallback.stderr:
        sys.stdout.write(fallback.stdout)
        sys.stderr.write(fallback.stderr)
        return 1
    trap = subprocess.run([*command, '--excluded-trap'], capture_output=True, text=True)
    if (trap.returncode != 2 or 'golden-debug-exclusion-contract-invalid' not in trap.stderr
            or 'SIDE_EFFECT' in trap.stdout or 'RETAIL_OPEN ' in trap.stderr):
        raise AssertionError(('unguarded loader-only cohort reached trap hook/fallback', trap.returncode,
                              trap.stdout, trap.stderr))
    print('\n'.join(outputs))
    print('request-log: direct ELF fallback refused before opener')
    print('request-log: unqualified excluded trap refused before hook/continue fallback')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
