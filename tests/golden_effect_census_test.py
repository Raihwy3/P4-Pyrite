#!/usr/bin/env python3
"""Owner-local native parser census; hash metadata only, no rendering claim."""
import collections
import contextlib
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/golden_mode'))
from texture_census import ArchiveReader
import inventory

INVENTORY_SHA = '150454e1b60d50ccdd58346b6da4e18e363860bf49bb22a679db379dee3771f8'
CORE = {'.bed': 0, '.epl': 1, '.ep': 2, '.pb': 8}
EXPECTED = {'bed400': 2397, 'dummy': 747, 'epl': 1107, 'ep': 148, 'pb': 1}

def main():
    install = os.environ.get('P4PC_GOLDEN_STEAM')
    manifest = os.environ.get('P4PC_GOLDEN_INVENTORY')
    if not install or not manifest:
        print('SKIP: owner Steam install and frozen census inventory required')
        return 77
    install = Path(install)
    app = (install.parent.parent / 'appmanifest_1113000.acf').read_text(encoding='utf8')
    for key, value in [('appid', '1113000'), ('buildid', '10836033'), ('installdir', install.name)]:
        if not re.search(r'"%s"\s*"%s"' % (key, re.escape(value)), app):
            raise ValueError('not the pinned Steam install')
    source = Path(manifest).read_bytes()
    if hashlib.sha256(source).hexdigest() != INVENTORY_SHA:
        raise ValueError('not the committed frozen inventory')
    native = os.environ.get('P4PC_GOLDEN_NATIVE')
    if native:
        dll = ctypes.CDLL(str(Path(native).resolve()))
        decode = dll.p4_golden_crilayla
        decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
        decode.restype = ctypes.c_int
        def unpack(data):
            length = inventory.formats.crilayla_size(data)
            dest = ctypes.create_string_buffer(length)
            if decode(data, len(data), dest, length):
                raise ValueError('native bounded CRILAYLA refusal')
            return dest.raw
        inventory.formats.crilayla = unpack
    rows = [json.loads(line) for line in source.splitlines()]
    selected = []
    for row in rows:
        extension = Path(row['path'].split('::')[-1]).suffix.lower()
        if extension in CORE:
            selected.append((row, CORE[extension], 'core'))
        elif extension == '.amd':
            selected.append((row, 3, 'amd'))
        elif row['path'].lower().endswith('filelist_hash.hflc'):
            selected.append((row, 7, 'hflc'))
        elif extension in ('.track', '.trck'):
            selected.append((row, 4, 'track'))
    selected.sort(key=lambda item: item[0]['path'])
    argv = sys.argv[1:sys.argv.index('--driver-end')]
    cache, core, amd, counts, errors, records = {}, set(), collections.Counter(), collections.Counter(), [], []
    core_graph = collections.Counter()
    extra_members = [0] * 6
    last_outer, outer = None, None
    with contextlib.ExitStack() as stack:
        reader = ArchiveReader(install, stack)
        driver = stack.enter_context(subprocess.Popen(argv, stdin=subprocess.PIPE, stdout=subprocess.PIPE))
        for row, kind, family in selected:
            pieces = row['path'].split('::')
            key = '::'.join(pieces[:2])
            if key != last_outer:
                outer = reader.read(key)
                last_outer = key
            data = outer
            for name in pieces[2:]:
                _, entries = inventory.children(data)
                _, start, size = next(entry for entry in entries if entry[0] == name)
                data = data[start:start + size]
                if data[:8] == b'CRILAYLA':
                    data = inventory.formats.crilayla(data)
            if len(data) != row['size'] or hashlib.sha256(data).hexdigest() != row['sha256']:
                raise ValueError('inventory identity: ' + row['path'])
            identity = (kind, row['sha256'])
            fresh = identity not in cache
            if fresh:
                driver.stdin.write(struct.pack('<II', len(data), kind))
                driver.stdin.write(data)
                driver.stdin.flush()
                line = driver.stdout.readline()
                if not line:
                    raise ValueError('native driver terminated')
                cache[identity] = json.loads(line)
            result = cache[identity]
            error = result.get('error', '')
            if family == 'core':
                core.add(row['sha256'])
                label = 'dummy' if kind == 0 and len(data) == 8 else {0: 'bed400', 1: 'epl', 2: 'ep', 8: 'pb'}[kind]
                counts[label] += 1
                expected_refusal = 'pending:M8f-O07' if label == 'dummy' else 'pending:M8f-O06' if label == 'pb' else None
                if expected_refusal:
                    if expected_refusal not in error:
                        errors.append({'path': row['path'], 'expected': expected_refusal, 'actual': result})
                elif error:
                    errors.append({'path': row['path'], 'actual': result})
                else:
                    # The original core graph is identity-deduplicated and stops
                    # before AMD-attached EPLs. Adjunct/member tables instead retain
                    # logical locale/archive occurrences; never mix denominators.
                    if fresh:
                        core_graph.update(result['core_graph'])
                    counts['p2a_spans'] += result['p2as']
                    counts['tlp_spans'] += result['tlps']
                    for i, n in enumerate(result['amd_members']):
                        extra_members[i] += n
            elif error:
                errors.append({'path': row['path'], 'actual': result})
            elif family == 'amd':
                counts['amd_roots'] += 1
                for i, n in enumerate(result['amd_members']):
                    amd[i] += n
            else:
                counts[family] += 1
            records.append({'path': row['path'], 'sha256': row['sha256'], 'format': kind, 'family': family, 'result': result})
        driver.stdin.close()
        if driver.wait(timeout=30):
            raise ValueError('native driver failed')
    if {k: counts[k] for k in EXPECTED} != EXPECTED or len(core) != 881:
        errors.append({'core_counts': dict(counts), 'core_identities': len(core)})
    expected_graph = dict(epls=1231, parts=10968, descriptors=10199, clones=932, shared_adjuncts=2050)
    if core_graph != expected_graph:
        errors.append({'core_graph': dict(core_graph), 'expected': expected_graph})
    if counts['p2a_spans'] != 702 or counts['tlp_spans'] != 188:
        errors.append({'p2a_spans': counts['p2a_spans'], 'tlp_spans': counts['tlp_spans']})
    combined = [amd[i] + extra_members[i] for i in range(6)]
    if counts['amd_roots'] != 4679 or combined != [237, 0, 197, 535, 109, 43]:
        errors.append({'amd_roots': counts['amd_roots'], 'combined_members': combined})
    receipt = {'inventory_sha256': INVENTORY_SHA, 'counts': dict(counts), 'core_identities': len(core),
               'core_graph': dict(core_graph), 'combined_members': combined, 'errors': errors, 'records': records,
               'rendered': False, 'cast_route': 'pending:M8f-res:skill-cast'}
    out = os.environ.get('P4PC_GOLDEN_EFFECT_OUT')
    if out:
        path = Path(out).resolve()
        if path.is_relative_to(install.resolve()):
            raise ValueError('output inside install')
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf8')
    print(json.dumps({k: v for k, v in receipt.items() if k != 'records'}, sort_keys=True))
    return bool(errors)

if __name__ == '__main__':
    sys.exit(main())
