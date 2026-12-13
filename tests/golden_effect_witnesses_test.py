#!/usr/bin/env python3
"""All 18 committed cards remain explicitly refused; never create proxy PNGs."""
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def main():
    argv = sys.argv[1:sys.argv.index('--driver-end')]
    cards = {}
    for filename in ('m8f-battle-effects.md', 'm8f-amd-witnesses.md'):
        for line in (ROOT / 'docs/golden_mode/specs/re' / filename).read_text(encoding='utf8').splitlines():
            match = re.match(r'^\| (W\d\d) \| `([^`]+)` \|', line)
            if not match:
                continue
            hashes = re.findall(r'`([0-9a-f]{64})`', line)
            if len(hashes) != 1 or match[1] in cards:
                raise ValueError('invalid committed witness identity')
            cards[match[1]] = {'path': match[2], 'sha256': hashes[0], 'spec': filename}
    assert set(cards) == {'W%02d' % n for n in range(1, 19)}
    result = subprocess.run(argv + ['--witnesses'], capture_output=True, text=True, check=True)
    statuses = [json.loads(line) for line in result.stdout.splitlines()]
    assert len(statuses) == 18 and {s['witness'] for s in statuses} == set(cards)
    for item in statuses:
        assert item['rendered'] is False
        assert 'pending:M8f-O03' in item['refusals']
        assert 'pending:M8f-O06' in item['refusals']
        assert len(item['refusals']) == len(set(item['refusals']))
        assert set(item['refusals']) <= {'pending:M8f-O0%d' % n for n in range(3, 7)}
        item.update(cards[item['witness']])
        item['decode_status'] = 'not-exercised-by-this-structural-test'
    # Production protocol independently refuses truncated framing and unsupported PB.
    stream = b''.join(struct.pack('<II', 0, kind) for kind in range(9))
    negative = subprocess.run(argv, input=stream, capture_output=True, check=True)
    rows = [json.loads(line) for line in negative.stdout.splitlines()]
    assert len(rows) == 9 and all('error' in row for row in rows)
    assert 'pending:M8f-O06' in rows[8]['error']
    # A core EP containing AMD-attached EPL is fully traversed, but that new
    # subtree must not contaminate the original core-graph denominator.
    ep = bytearray(240)
    struct.pack_into('<IHH', ep, 0, 210, 31, 0)
    struct.pack_into('<H', ep, 28, 3)
    struct.pack_into('<II', ep, 32, 44, 196)
    ep[44:48] = b'CHNK'
    struct.pack_into('<I', ep, 48, 1)
    ep[52:63] = b'EFFECT_EPL\0'
    struct.pack_into('<II', ep, 68, 0x2E0, 164)
    struct.pack_into('<HHI', ep, 76, 1008, 0, 144)
    struct.pack_into('<I', ep, 232, 144)
    positive = subprocess.run(argv, input=struct.pack('<II', len(ep), 2) + ep,
                              capture_output=True, check=True)
    measured = json.loads(positive.stdout)
    assert measured['epls'] == 1 and measured['core_graph']['epls'] == 0
    assert measured['core_graph']['descriptors'] == 1
    assert measured['amd_members'] == [1, 0, 0, 0, 0, 0]
    output = os.environ.get('P4PC_GOLDEN_EFFECT_WITNESS_OUT')
    if output:
        Path(output).write_text(json.dumps({'witnesses': statuses, 'cast_route': 'pending:M8f-res:skill-cast'}, indent=2) + '\n', encoding='utf8')
    print('golden_effect_witnesses: 18 exact committed identities; all named refusals preserved; zero PNGs/render acceptance')
    return 0

if __name__ == '__main__':
    sys.exit(main())
