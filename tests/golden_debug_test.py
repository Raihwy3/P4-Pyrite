#!/usr/bin/env python3
"""Execute real generated entry guards and observe refusal before side effects."""
import subprocess
import sys


def main(argv):
    if argv[-1:] != ['--driver-end']:
        raise ValueError('expected complete target runner argv')
    runner = argv[:-1]
    def run(args, status, token=None):
        result = subprocess.run([*runner, *args], capture_output=True, text=True)
        if result.returncode != status or (token and token not in result.stdout + result.stderr):
            raise AssertionError((args, result.returncode, result.stdout, result.stderr))
        if status and 'SIDE_EFFECT' in result.stdout:
            raise AssertionError(('excluded body executed', args, result.stdout))
        return result
    run(['--self'], 0, 'six scoped IDs')
    for entry in ('direct', 'callback', 'computed', 'inline', 'mod-alias', 'invoke-alias', 'bypass'):
        run([entry], 2, 'golden-debug-exclusion-dispatch')
        run(['--ps2', entry], 0, 'SIDE_EFFECT')
    for identity in (2, 4, 14, 17, 18, 21):
        run(['sequence', str(identity)], 2, 'golden-debug-exclusion-dispatch')
        run(['--ps2', 'sequence', str(identity)], 0, 'SIDE_EFFECT sequence')
        for alias in ('sequence-alias', 'sequence-invoke'):
            run([alias, str(identity)], 2, 'golden-debug-exclusion-dispatch')
            run(['--ps2', alias, str(identity)], 0, 'SIDE_EFFECT')
    run(['sequence', '3'], 0, 'SIDE_EFFECT sequence')
    run(['witness'], 0, 'SIDE_EFFECT witness')
    run(['witness-alias'], 0, 'SIDE_EFFECT native mod override')
    run(['other-namespace'], 0, 'OTHER_NAMESPACE_OK')
    run(['--stale'], 2, 'golden-debug-exclusion-contract-invalid')
    run(['--invalid-mode'], 2, 'golden-debug-exclusion-contract-invalid')
    print('debug runtime: direct/native/callback/computed/inline guards refuse before side effects; PS2 and eligible namespaces unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
