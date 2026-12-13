#!/usr/bin/env python3
"""Generate the composed-image supplier ledger from M2 metadata, never an ELF.

M2 supplier labels are candidate provenance, not proof that bytes are available.
Only zero RAM, complete symbol words, or an explicitly reviewed source object
are admitted. Golden balance objects belong to M6b until their binder supplies
exactly the named extent. Missing source payload remains an error, not zero RAM.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

RANGES = ((0x0052DA00, 0x0070C850), (0x0070E140, 0x00764280))
SDK = (0x0070C850, 0x0070E140)
SUPPLIERS = {'zero', 'decomp-c', 'symbols', 'decomp-literal', 'golden-exe',
             'golden-archive', 'golden-convert'}


def number(value):
    return int(value, 0) if isinstance(value, str) else int(value)


def fnptr_words(path):
    words = {}
    for line in Path(path).read_text(encoding='ascii').splitlines():
        if not line or line.startswith('#') or line.startswith(('sha256 ', 'image ')):
            continue
        columns = line.split()
        if len(columns) not in (2, 3):
            raise ValueError('malformed symbol word')
        address, value = (int(v, 16) for v in columns[:2])
        if address in words or address & 3 or value & 3:
            raise ValueError('duplicate or unaligned symbol word')
        words[address] = value
    return words


def asm_words(text, symbols):
    """Explicit data directives only; never reinterpret instructions as bytes."""
    data = bytearray()
    for line in text.splitlines():
        line = re.sub(r'/\*.*?\*/', '', line).split('#', 1)[0].strip()
        if not line or line.endswith(':') or line.startswith(('.section ', '.globl ', '.global ', '.type ', '.size ')):
            continue
        match = re.fullmatch(r'\.(byte|half|short|word|long)\s+(.+)', line)
        if not match:
            raise ValueError('source requires explicit data directives: ' + line)
        width = {'byte': 1, 'half': 2, 'short': 2, 'word': 4, 'long': 4}[match[1]]
        for token in match[2].split(','):
            token = token.strip()
            value = symbols[token] if token in symbols else number(token)
            if value < -(1 << (8 * width - 1)) or value >= 1 << (8 * width):
                raise ValueError('data directive overflows')
            data.extend((value & ((1 << (8 * width)) - 1)).to_bytes(width, 'little'))
    return bytes(data)


def build_manifest(typed, words, sources=(), *, require_coverage=True):
    """Sources carry reviewed bytes from decomp source, not retail file offsets."""
    admitted = {}
    for source in sources:
        key = (number(source['address']), number(source['size']))
        if key in admitted or source['supplier'] not in SUPPLIERS:
            raise ValueError('duplicate or unknown reviewed supplier')
        payload = source['payload']
        if len(payload) != key[1] or not source.get('provenance'):
            raise ValueError('reviewed source extent/provenance mismatch')
        admitted[key] = source
    objects, previous = [], None
    for row in sorted(typed, key=lambda r: number(r['address'])):
        address, size = number(row['address']), number(row['size'])
        if size <= 0 or not any(lo <= address and address + size <= hi for lo, hi in RANGES):
            raise ValueError('object outside image data ranges')
        if previous is not None and address < previous:
            raise ValueError('overlapping image objects')
        previous = address + size
        supplier = row['supplier']
        if supplier not in SUPPLIERS:
            raise ValueError('unknown M2 supplier: ' + supplier)
        obj = {'address': address, 'size': size, 'name': (row.get('names') or [f'object:{address:08x}'])[0],
               'supplier': supplier, 'code_referenced': bool(row['code_referenced']),
               'status': 'unsupplied', 'owner': 'M10', 'payload': b''}
        source = admitted.pop((address, size), None)
        if source:
            if (row.get('golden_check') or supplier in ('golden-exe', 'golden-archive', 'golden-convert')) and source['supplier'] not in ('golden-exe', 'golden-archive', 'golden-convert'):
                raise ValueError('Golden balance object cannot use an unreviewed PS2 literal')
            obj.update(status='supplied', supplier=source['supplier'], payload=source['payload'],
                       provenance=source['provenance'])
        elif row.get('golden_check'):
            obj.update(status='pending:M6b', owner='M6b')
        elif supplier == 'zero':
            obj.update(status='supplied')
        elif supplier == 'symbols' and address % 4 == 0 and size % 4 == 0:
            slots = [words.get(address + offset) for offset in range(0, size, 4)]
            counts = row.get('words') or {}
            # M1 measured *only* code-address words and zeroes. The committed
            # word map covers every code address, including switch labels.
            # Exact M2 counts prove any remaining slots zero, not padding.
            zero_proven = (row.get('m1_class') == 'code-pointers'
                           and counts.get('zero', 0) == sum(v is None or v == 0 for v in slots)
                           and sum(counts.get(k, 0) for k in ('function', 'label'))
                           == sum(v is not None and v != 0 for v in slots))
            if all(v is not None for v in slots) or zero_proven:
                obj.update(status='supplied', payload=b''.join(struct.pack('<I', 0 if v is None else v)
                           for v in slots), provenance='config/retail_fnptr_words.txt (addresses only); '
                           'M1/M2 exact zero-word evidence where required')
        objects.append(obj)
    if require_coverage:
        for lo, hi in RANGES:
            cursor = lo
            for obj in objects:
                if lo <= obj['address'] < hi:
                    if obj['address'] != cursor:
                        raise ValueError(f'M2 coverage gap at {cursor:08x}')
                    cursor += obj['size']
            if cursor != hi:
                raise ValueError(f'M2 coverage ends at {cursor:08x}, expected {hi:08x}')
    if admitted:
        raise ValueError('reviewed source has no exact M2 object')
    return objects


def sdk_payload(text):
    """Read the committed legacy code2 assembly embedded in generated C."""
    cursor, payload = SDK[0], bytearray()
    blocks = re.findall(r'#if defined\(P4_UNIT_([0-9A-Fa-f]{8})\)(.*?)#endif', text, re.S)
    if not blocks:
        raise ValueError('no committed SDK assembly blocks')
    for address, body in blocks:
        if int(address, 16) != cursor:
            raise ValueError(f'SDK source gap/overlap at {cursor:08x}')
        assembly = re.search(r'\basm\s+void\s+func_[0-9a-fA-F]+\(void\)\s*\{(.*?)\}', body, re.S)
        if not assembly:
            raise ValueError('SDK source is not explicit assembly')
        lines = [line for line in assembly[1].splitlines()
                 if line.strip() not in ('.set noat', '.set noreorder')]
        words = asm_words('\n'.join(lines), {})
        if not words:
            raise ValueError('empty SDK assembly block')
        payload.extend(words)
        cursor = SDK[0] + len(payload)
    if cursor != SDK[1]:
        raise ValueError(f'SDK source ends at {cursor:08x}, expected {SDK[1]:08x}')
    return bytes(payload)


def classify(objects, typed, route_rows):
    """Source obligations are separate from runtime supplier availability."""
    original = {number(r['address']): r for r in typed}
    routes = {number(r['address']): r for r in route_rows if any(
        isinstance(s, str) and s.startswith('golden-resource-route:') for s in r.get('required_seams', ()))}
    summary = {}
    for obj in objects:
        row = original.get(obj['address'], {})
        route = routes.get(obj['address'])
        if route and route['size'] != obj['size']:
            raise ValueError('resource-route/M2 extent mismatch')
        if obj['address'] == SDK[0]:
            category = 'decomp-asm:committed-code2-SDK' if obj['status'] == 'supplied' else 'needs-source:code2-SDK-blob'
        elif route:
            category = 'Golden-resource-route'
            obj['required_seams'] = route['required_seams']
            if obj['status'] != 'supplied':
                obj.update(status='pending:M10-resource-route', owner='M10')
        elif row.get('golden_check') or row.get('supplier') == 'golden-convert':
            category = 'Golden-binder:M6/M6b'
            if obj['status'] != 'supplied':
                obj.update(status='pending:M6b', owner='M6b')
        elif obj['supplier'] == 'decomp-c' and obj['status'] == 'supplied':
            category = 'decomp-C:committed'
        elif row.get('supplier') == 'decomp-c':
            category = 'decomp-C:committed' if obj['status'] == 'supplied' else 'needs-source:historical-C-map'
        elif obj['status'] == 'supplied':
            category = 'zero-RAM' if row.get('supplier') == 'zero' else 'symbol-generated'
        elif row.get('supplier') in ('golden-exe', 'golden-archive'):
            category = 'needs-source:other-Golden-lead'
        else:
            category = 'needs-source:' + row.get('range', 'other') + '-binary'
        if category.startswith('needs-source:'):
            obj.update(status='pending:L0', owner='L0')
        if route:
            seam = route['required_seams'][0].removeprefix('golden-resource-route:')
            if seam.startswith('audio-'):
                obj.update(status='pending:M8d2', owner='M8d2')
            elif seam == 'battle-root':
                obj.update(status='pending:M8f-res:battle-common-14A8-1490', owner='M8f')
            elif seam == 'model-field':
                # This retires only the old directory representation. The native
                # path/auxiliary/cache seams own Golden model resources; no bytes
                # are invented for the old extent, which remains MISSING.
                obj.update(status='native-route:model-field', owner='M8c3')
            elif seam in ('field-grmd', 'battle-boss', 'facility', 'model-npc'):
                obj.update(status='pending:M8c3-ingame-amd', owner='M8c3')
            elif seam in ('minimap', 'staff'):
                obj.update(status='pending:M8g-spr', owner='M8g')
        obj['source_category'] = category
        totals = summary.setdefault(category, {'objects': 0, 'bytes': 0, 'code_referenced_objects': 0,
                                                'code_referenced_bytes': 0})
        totals['objects'] += 1
        totals['bytes'] += obj['size']
        if obj['code_referenced']:
            totals['code_referenced_objects'] += 1
            totals['code_referenced_bytes'] += obj['size']
    return summary


def closure(objects, basis=None):
    from debug_policy import project_image_objects
    objects = project_image_objects(objects, basis)
    return [{k: o[k] for k in ('address', 'size', 'name', 'status', 'owner')}
            for o in objects if o['status'] not in ('supplied', 'excluded-never-executed') and o['code_referenced']]


def emit(objects, basis=None):
    from debug_policy import project_image_objects, emit_policy
    original = objects
    objects = project_image_objects(objects, basis)
    lines = ['/* Generated committed-source and Steam-span metadata; no Steam payload. */']
    for i, obj in enumerate(objects):
        if obj['payload']:
            lines.append(f'static const unsigned char image_payload_{i}[] = {{')
            for offset in range(0, len(obj['payload']), 24):
                lines.append('    ' + ','.join(f'0x{b:02x}' for b in obj['payload'][offset:offset + 24]) + ',')
            lines.append('};')
    lines.append('static const P4GoldenComposedObject golden_image_manifest[] = {')
    for i, obj in enumerate(objects):
        status = ('P4_COMPOSED_MISSING' if 'steam_source' in obj else
                  'P4_COMPOSED_BYTES' if obj['payload'] else
                  'P4_COMPOSED_ZERO' if obj['status'] == 'supplied' else 'P4_COMPOSED_MISSING')
        data = f'image_payload_{i}' if obj['payload'] else 'NULL'
        lines.append('    {%s,0x%08xu,%uu,%s,%s,%d,%s},' % (json.dumps(obj['name']), obj['address'], obj['size'],
                     status, data, obj['code_referenced'], json.dumps(obj['status'] + ':' + obj['owner'])))
    lines.append('};\n')
    from l0_spans import build_spans, emit_spans
    return ('\n'.join(lines) + '\n' +
            emit_spans(build_spans(objects, guest_targets=True),
                       prefix='image', identity_prefix='m10-image') + '\n' +
            emit_policy(original, basis))


def check_closure(report, allowed_pending=()):
    from debug_basis import validate
    basis = report.get('debug_control_basis')
    if not basis:
        raise ValueError('golden-debug-exclusion-contract-invalid: mandatory global controls absent')
    validate(basis, report.get('l0', {}).get('commit'))
    missing = closure(report['objects'], basis)
    if missing != report['unsupplied']:
        raise ValueError('closure report does not describe its objects')
    allowed = {'pending:' + name for name in allowed_pending}
    failures = [o for o in missing if o['status'] not in allowed]
    for obj in missing:
        print('%s %08x %s %s' % (obj['status'], obj['address'], obj['size'], obj['name']))
    print(f'golden_image_manifest unsupplied={len(missing)} allowed_pending={len(missing)-len(failures)} needs_source_or_seam={len(failures)}')
    return 1 if failures else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--typed')
    parser.add_argument('--fnptr')
    parser.add_argument('--decomp', help='pinned decomp source tree; reads active committed C units only')
    parser.add_argument('--out')
    parser.add_argument('--closure')
    parser.add_argument('--check-closure', help='check every exact code-reference dependency')
    parser.add_argument('--allow-pending', action='append', default=[], choices=[
        'M6b', 'M7c', 'L0', 'M8d2', 'M8c3-ingame-amd', 'M8g-spr',
        'M8f-res:battle-common-14A8-1490'])
    parser.add_argument('--routes', help='committed L1 supplier JSONL (metadata only)')
    parser.add_argument('--sdk-git', help='decomp Git repository containing the committed SDK source')
    parser.add_argument('--sdk-commit', help='exact 40-hex commit of src/generated/code2_0070.c')
    parser.add_argument('--l0-git', help='repository containing the committed L0 metadata ledger')
    parser.add_argument('--l0-commit', help='exact 40-hex L0 specification commit')
    parser.add_argument('--debug-basis-commit', help='exact publication SHA of the global control certificate')
    args = parser.parse_args(argv)
    if args.check_closure:
        return check_closure(json.loads(Path(args.check_closure).read_text(encoding='utf-8')), args.allow_pending)
    if not all((args.typed, args.fnptr, args.out, args.closure, args.decomp,
                args.l0_git, args.l0_commit, args.debug_basis_commit)):
        parser.error('generation requires M2/fnptr/decomp inputs, outputs, exact L0 pin and --debug-basis-commit')
    raw = Path(args.typed).read_bytes()
    typed = [json.loads(line) for line in raw.decode().splitlines() if line.strip()]
    from source_literals import from_active_units
    sources = from_active_units(typed, Path(__file__).resolve().parents[2], args.decomp)
    objects = build_manifest(typed, fnptr_words(args.fnptr), sources)
    # Code2 is a distinct source obligation; no instruction bytes are synthesized.
    objects.append({'name': 'code2:SDK/kernel', 'address': SDK[0], 'size': SDK[1] - SDK[0],
                    'supplier': 'decomp-literal', 'status': 'unsupplied', 'owner': 'M10',
                    'code_referenced': True, 'payload': b''})
    if args.sdk_git or args.sdk_commit:
        import subprocess
        if not args.sdk_git or not args.sdk_commit or not re.fullmatch(r'[0-9a-f]{40}', args.sdk_commit):
            raise ValueError('SDK source requires a repository and exact commit')
        source = subprocess.check_output(['git', '-C', args.sdk_git, 'show',
            args.sdk_commit + ':src/generated/code2_0070.c'], text=True, encoding='utf-8')
        objects[-1].update(status='supplied', payload=sdk_payload(source),
            provenance=args.sdk_commit + ':src/generated/code2_0070.c')
    objects.sort(key=lambda o: o['address'])
    routes = [json.loads(line) for line in Path(args.routes).read_text(encoding='utf-8').splitlines()
              if line.strip()] if args.routes else []
    summary = classify(objects, typed, routes)
    l0 = None
    if args.l0_git or args.l0_commit:
        if not args.l0_git or not args.l0_commit:
            raise ValueError('L0 source requires repository and exact commit')
        from l0_spans import load_committed
        l0 = load_committed(objects, args.l0_git, args.l0_commit)
    from debug_basis import load_committed as load_debug_basis
    basis = load_debug_basis(args.l0_git, args.debug_basis_commit, args.l0_commit)
    Path(args.out).write_text(emit(objects, basis), encoding='utf-8', newline='\n')
    missing = closure(objects, basis)
    report = {'format': 1, 'm2_sha256': hashlib.sha256(raw).hexdigest(), 'object_count': len(objects),
              'categories': summary, 'unsupplied': missing,
              'l0': l0, 'debug_control_basis': basis,
              'objects': [{k: v for k, v in o.items() if k != 'payload'} for o in objects]}
    Path(args.closure).write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
    print(f'golden_image_manifest objects={len(objects)} code_referenced_unsupplied={len(missing)}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
