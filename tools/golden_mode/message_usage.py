#!/usr/bin/env python3
"""Owner-local, hash-checked BMD/BF control usage. Writes only counts and IDs.

Includes inventory-visible messages, BF section 3, packed AICALC BF blocks,
plus bounded CHNK descendants (the existing M7c framing). Every BMD is also
compared against the native decoder's independent canonical digest. Locale
and nested duplicates are preserved; corpus presence is not runtime reachability.
"""
import collections
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
import golden_message_equality_test as equality
import golden_message_steam_test as steam


def embedded_messages(data, path, depth=0):
    """Yield framed BMDs, not strings found by searching arbitrary payload bytes."""
    if depth > 8:
        raise ValueError('message nesting budget')
    view = memoryview(data)
    if bytes(view[8:12]) == b'MSG1':
        yield path, view
    elif bytes(view[8:12]) == b'FLW0':
        if len(view) < 112 or struct.unpack_from('<I', view, 16)[0] != 5:
            raise ValueError('BF section directory')
        sections = {}
        for index in range(5):
            kind, width, count, offset = struct.unpack_from('<4I', view, 32 + index * 16)
            if kind in sections or offset > len(view) or width * count > len(view) - offset:
                raise ValueError('BF section span')
            sections[kind] = (width, count, offset)
        if set(sections) != set(range(5)):
            raise ValueError('BF section types')
        width, count, offset = sections[3]
        if count:
            payload = view[offset:offset + width * count]
            if bytes(payload[8:12]) != b'MSG1':
                raise ValueError('BF nonempty message section is not MSG1')
            yield path + '::message-section:3', payload
    elif bytes(view[:4]) == b'CHNK':
        if len(view) < 8:
            raise ValueError('CHNK header')
        count = struct.unpack_from('<I', view, 4)[0]
        if count > (len(view) - 8) // 24:
            raise ValueError('CHNK count')
        cursor = 8
        for _ in range(count):
            if cursor + 24 > len(view):
                raise ValueError('CHNK member header')
            name = bytes(view[cursor:cursor + 16]).split(b'\0', 1)[0].decode('ascii')
            length = struct.unpack_from('<I', view, cursor + 20)[0]
            cursor += 24
            if not name or length > len(view) - cursor:
                raise ValueError('CHNK member span')
            yield from embedded_messages(view[cursor:cursor + length], path + '::' + name, depth + 1)
            cursor += length
    elif path.lower().endswith('/aicalc.tbl'):
        spans = steam.census_scripts.layouts.tbl_spans(view)
        if spans is None:
            raise ValueError('AICALC packed framing')
        for index, (_, payload) in enumerate(spans):
            if bytes(payload[8:12]) == b'FLW0':
                yield from embedded_messages(payload, path + f'::block:{index}', depth + 1)


def usage(data):
    """Enumerate exact record IDs and raw control arity, including speakers."""
    def u32(at): return struct.unpack_from('<I', data, at)[0]
    def u16(at): return struct.unpack_from('<H', data, at)[0]
    count, size = u32(24), u32(4)

    def controls(start, end):
        result = collections.Counter()
        cursor = start
        while cursor < end and data[cursor]:
            first = data[cursor]
            if first >= 240:
                length = (first & 15) * 2
                if length < 2 or cursor + length > end:
                    raise ValueError('control span')
                result[f'{first:02x}{data[cursor + 1]:02x}'] += 1
                cursor += length
            else:
                cursor += 2 if first >= 128 else 1
        return result

    speaker_header = 32 + count * 8
    speakers = u32(speaker_header + 4) if count or size > 32 else 0
    if speakers:
        table = 32 + u32(speaker_header)
        for index in range(speakers):
            values = controls(32 + u32(table + index * 4), size)
            if values:
                yield 'speaker', index, values
    for index in range(count):
        kind = u32(32 + index * 8)
        offset = 32 + u32(36 + index * 8)
        pages = u16(offset + (26 if kind else 24))
        table = offset + (32 if kind else 28)
        values = collections.Counter()
        if pages:
            pointers = [32 + u32(table + page * 4) for page in range(pages)]
            end = table + pages * 4 + 4 + u32(table + pages * 4)
            for start in pointers:
                values.update(controls(start, min((p for p in pointers if p > start), default=end)))
        if values:
            yield 'selection' if kind else 'dialog', index, values


def main():
    install = os.environ.get('P4PC_GOLDEN_STEAM')
    census = os.environ.get('P4PC_GOLDEN_INVENTORY')
    destination = os.environ.get('P4PC_GOLDEN_TEXT_OUT')
    if not install or not census or not destination:
        print('Steam install/census/output not configured; skipping')
        return 77
    install = steam.census_scripts.verify_steam(install)
    destination = steam.inventory.check_output(destination, install)
    if destination.resolve().is_relative_to(ROOT.resolve()):
        raise ValueError('owner-local output must be outside repository')
    spec_bytes=(ROOT / 'docs/golden_mode/specs/re/bmd-control-codes.json').read_bytes()
    spec=json.loads(spec_bytes)
    codes = {}
    for row in spec['variants']:
        code, encoding = row['id'], row['encoding']
        codes[code] = {'group': encoding['group'], 'index': encoding['index'],
                       'argument_words': encoding['argument_words'], 'open': row['open'],
                       'refusal': f"pending:BMD-{encoding['group']}-{code.upper()}" if row['open'] else None,
                       'occurrences': 0, 'by_locale': {}, 'uses': []}
    rows = [json.loads(line) for line in Path(census).read_text(encoding='utf-8').splitlines()]
    driver = sys.argv[1:sys.argv.index('--driver-end')]
    sources, banks = [], []
    families = collections.Counter()
    select = lambda row: (row.get('signature') in ('message-bmd', 'flow-bf', 'amd-chunk') or
                          row['path'].lower().endswith(('.bmd', '.msg', '/aicalc.tbl')))
    with steam.native_archives(driver), subprocess.Popen(driver + ['equality'], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
        for row, data in steam.objects(install, rows, select):
            sources.append({'path': row['path'], 'sha256': row['sha256']})
            for path, payload in embedded_messages(data, row['path']):
                payload = bytes(payload)
                decoded = equality.compare(process, payload)
                families['bf' if '::message-section:3' in path else 'bmd'] += 1
                banks.append({'path': path, 'sha256': hashlib.sha256(payload).hexdigest(), **decoded})
                for kind, index, values in usage(payload):
                    for code, count in sorted(values.items()):
                        if code not in codes:
                            number = int(code, 16)
                            codes[code] = {'group': (number & 255) >> 5, 'index': number & 31,
                                'argument_words': ((number >> 8) & 15) - 1,
                                'open': ['unspecified-control'],
                                'refusal': f'pending:BMD-{(number & 255) >> 5}-{code.upper()}',
                                'occurrences': 0, 'by_locale': {}, 'uses': []}
                        target = codes[code]
                        target['occurrences'] += count
                        locale = row.get('locale', '')
                        target['by_locale'][locale] = target['by_locale'].get(locale, 0) + count
                        target['uses'].append({'path': path, 'kind': kind, 'message_id': index,
                                               'occurrences': count, 'locale': locale})
        process.stdin.close()
        if process.wait():
            raise ValueError('native decoder failed')
    if not banks:
        raise ValueError('empty message corpus')
    result = {'schema': 1, 'note': 'Corpus occurrences, not proven runtime reachability. Zero-use OPEN controls remain refused.',
              'spec_sha256': hashlib.sha256(spec_bytes).hexdigest(),
              'families': dict(families), 'source_count': len(sources), 'sources': sources,
              'banks': banks, 'controls': dict(sorted(codes.items()))}
    destination.mkdir(parents=True, exist_ok=True)
    (destination / 'control-usage.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    summary = {code: {key: value for key, value in item.items() if key != 'uses'} for code, item in sorted(codes.items())}
    (destination / 'control-usage-summary.json').write_text(json.dumps({'families': dict(families), 'controls': summary}, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({'families': dict(families), 'variants': len(codes),
                      'occurrences': sum(row['occurrences'] for row in codes.values()),
                      'unspecified': [code for code, row in sorted(codes.items()) if 'unspecified-control' in row['open']]}, sort_keys=True))
    return 0


if __name__ == '__main__':
    sys.exit(main())
