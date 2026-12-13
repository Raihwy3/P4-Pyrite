#!/usr/bin/env python3
"""Independent BMD decode witness; only hashes/counts leave the private pipe.

Canonical v1: NUL-terminated schema, u32 dialog/speaker counts, speakers in
order, then dialogs (24-byte label, u32 kind/count/speaker/pattern) and pages.
Each token is seven LE u32s: kind/code/glyph/scalar/group/index/argc, followed
by the original argc LE u16 words. END is included at NUL or a page fence.
This proves decoding equality, not execution of dynamic presentation codes.
"""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys


def decoded_digest(data):
    def word(offset, fmt='<I'):
        return struct.unpack_from(fmt, data, offset)[0]

    if len(data) < 32 or data[0] != 7 or data[8:12] != b'MSG1' or data[28]:
        raise ValueError('not an unrelocated MSG1')
    size, count = word(4), word(24)
    if size > len(data) or size < 32:
        raise ValueError('declared size')
    data = memoryview(data)[:size]
    digest = hashlib.sha256(b'M9-BMD-DECODE-1\0')

    def numbers(*values):
        digest.update(struct.pack('<' + 'I' * len(values), *values))

    def text(start, end):
        cursor = start
        while cursor < end:
            code = data[cursor]
            cursor += 1
            if not code:
                break
            if code == 10:
                numbers(2, 0, 0, 0, 0, 0, 0)
            elif code >= 240:
                length = (code & 15) * 2
                if length < 2 or cursor - 1 + length > end:
                    raise ValueError('control span')
                selector = data[cursor]
                argc = length // 2 - 1
                numbers(3, code * 256 + selector, 0, 0, selector // 32, selector % 32, argc)
                digest.update(data[cursor + 1:cursor + 1 + argc * 2])
                cursor += length - 1
            elif code >= 128:
                if cursor >= end or data[cursor] < 0x40 or data[cursor] == 0x7f:
                    raise ValueError('glyph pair')
                trail = data[cursor]
                cursor += 1
                encoded = (code * 256 + trail - 0x8080) & 0xffff
                glyph = ((encoded >> 1) & 0x7f80) | (encoded & 0x7f)
                numbers(1, code * 256 + trail, glyph, 0, 0, 0, 0)
            elif code >= 32 and code != 127:
                numbers(1, code, code - 32, code, 0, 0, 0)
            else:
                raise ValueError('encoding')
        numbers(0, 0, 0, 0, 0, 0, 0)

    speaker_header = 32 + count * 8
    speakers = word(speaker_header + 4) if count or size > 32 else 0
    numbers(count, speakers)
    if speakers:
        table = 32 + word(speaker_header)
        for index in range(speakers):
            text(32 + word(table + index * 4), size)
    for index in range(count):
        kind = word(32 + index * 8)
        offset = 32 + word(36 + index * 8)
        if kind not in (0, 1):
            raise ValueError('kind')
        pages = word(offset + (26 if kind else 24), '<H')
        speaker = 65535 if kind else word(offset + 26, '<H')
        pattern = word(offset + 28) if kind else 0
        digest.update(data[offset:offset + 24])
        numbers(kind, pages, speaker, pattern)
        table = offset + (32 if kind else 28)
        if pages:
            pointers = [32 + word(table + page * 4) for page in range(pages)]
            end = table + pages * 4 + 4 + word(table + pages * 4)
            for start in pointers:
                text(start, min((value for value in pointers if value > start), default=end))
    return digest.hexdigest()


def fixtures():
    # Both record kinds, repeated directory aliases, non-monotonic page aliases,
    # speaker names, extended glyphs, all selectors and all 15 control lengths.
    controls = b''.join(bytes((240 | length, selector)) +
                        bytes((0, 246)) * (length - 1)
                        for length in range(1, 16) for selector in range(256))
    for kind in (0, 1):
        data = bytearray(160)
        data[0] = 7
        data[8:12] = b'MSG1'
        struct.pack_into('<I', data, 24, 2)
        struct.pack_into('<H', data, 30, 2)
        struct.pack_into('<IIII', data, 32, kind, 32, kind, 32)
        data[64:73] = b'synthetic'
        struct.pack_into('<H', data, 64 + (26 if kind else 24), 3)
        if not kind:
            struct.pack_into('<H', data, 90, 0)
        table = 96 if kind else 92
        start = table + 16
        payload = b'A\xf1\x21' + controls + b' \x80\xf6\x82\x4f\x82\x60B\0'
        data = data[:start] + payload
        struct.pack_into('<IIII', data, table, start + 3 - 32, start - 32, start + 3 - 32, len(payload))
        speakers = len(data)
        data += struct.pack('<I', speakers + 4 - 32) + b'Speaker\0'
        struct.pack_into('<II', data, 48, speakers - 32, 1)
        struct.pack_into('<I', data, 4, len(data))
        yield bytes(data)
    data = bytearray(92)
    data[0] = 7
    data[8:12] = b'MSG1'
    struct.pack_into('<I', data, 4, len(data))
    struct.pack_into('<I', data, 24, 1)
    struct.pack_into('<H', data, 30, 2)
    struct.pack_into('<I', data, 36, 32)  # zero-page record has no length word
    yield bytes(data)


def compare(process, data):
    process.stdin.write(struct.pack('<I', len(data)) + data)
    process.stdin.flush()
    result = json.loads(process.stdout.readline())
    if result.get('refusal') or result.get('decoded_sha256') != decoded_digest(data):
        raise ValueError('native/reference decode mismatch: ' + json.dumps(result, sort_keys=True))
    return result


def main():
    driver = sys.argv[1:sys.argv.index('--driver-end')]
    records = []
    with subprocess.Popen(driver + ['equality'], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
        for data in fixtures():
            compare(process, data)
        if '--steam' in sys.argv:
            import golden_message_steam_test as steam
            install = os.environ.get('P4PC_GOLDEN_STEAM')
            census = os.environ.get('P4PC_GOLDEN_INVENTORY')
            destination = os.environ.get('P4PC_GOLDEN_TEXT_OUT')
            if not install or not census or not destination:
                process.stdin.close()
                if process.wait():
                    raise ValueError('native equality driver failed')
                print('Steam install/census/output not configured; skipping')
                return 77
            install = steam.census_scripts.verify_steam(install)
            destination = steam.inventory.check_output(destination, install)
            if destination.resolve().is_relative_to(steam.ROOT.resolve()):
                raise ValueError('game-derived output cannot be in the repository')
            rows = [json.loads(line) for line in Path(census).read_text(encoding='utf-8').splitlines()]
            with steam.native_archives(driver):
                for row, data in steam.objects(install, rows):
                    if row['path'].lower().endswith('.fnt'):
                        continue
                    records.append({'path': row['path'], 'sha256': row['sha256'], **compare(process, data)})
            if not records:
                raise ValueError('empty BMD census')
            destination.mkdir(parents=True, exist_ok=True)
            (destination / 'decode-equality.json').write_text(json.dumps({
                'schema': 'M9-BMD-DECODE-1', 'matched': len(records), 'objects': records,
            }, indent=2) + '\n', encoding='utf-8')
        process.stdin.close()
        if process.wait():
            raise ValueError('native equality driver failed')
    print(f'BMD decode equality: 3 synthetic fixtures, {len(records)} real-install objects matched')
    return 0


if __name__ == '__main__':
    sys.exit(main())
