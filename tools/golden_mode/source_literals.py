#!/usr/bin/env python3
"""Conservative fixed-width integer initializers, using the port's C scanner.

Only unconditional file-scope definitions with an exact named M2 extent are
admitted. Externs, locals, macros, conditional definitions, pointer/aggregate
layout and unnamed strings remain needs-source rather than inferred bytes.
"""
import hashlib
from pathlib import Path
import re
import sys

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import gen_port

TYPES = {'u8': (1, False), 's8': (1, True), 'u16': (2, False), 's16': (2, True),
         'u32': (4, False), 's32': (4, True), 'u64': (8, False), 's64': (8, True),
         'int': (4, True), 'unsigned int': (4, False), 'RwInt32': (4, True), 'RwUInt32': (4, False)}
DECL = re.compile(r'^\s*(?:(?:static|const|volatile)\s+)*('
                  + '|'.join(re.escape(t) for t in sorted(TYPES, key=len, reverse=True))
                  + r')\s+([A-Za-z_]\w*)\s*=\s*([+-]?\s*(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*)\s*;\s*$')


def integer(token):
    token = re.sub(r'[uUlL]+$', '', token.replace(' ', '').replace('\t', ''))
    sign = -1 if token.startswith('-') else 1
    token = token.lstrip('+-')
    base = 16 if token.lower().startswith('0x') else 8 if len(token) > 1 and token.startswith('0') else 10
    return sign * int(token, base)


def declarations(text, origin):
    """{name: [(bytes, provenance)]}, with no source execution or ELF input."""
    # C phase-2 splicing precedes comments/directives, including continued // comments.
    masked = gen_port._strip_literals(re.sub(r'\\\r?\n', '', text))
    digest = hashlib.sha256(text.encode('utf-8', errors='surrogateescape')).hexdigest()
    found, depth, conditionals = {}, 0, 0
    for line in masked.splitlines():
        directive = re.match(r'^\s*#\s*(\w+)', line)
        if directive:
            if directive[1] in ('if', 'ifdef', 'ifndef'):
                conditionals += 1
            elif directive[1] == 'endif':
                conditionals -= 1
                if conditionals < 0:
                    return {}
            continue
        match = DECL.fullmatch(line) if depth == 0 and conditionals == 0 else None
        if match:
            width, signed = TYPES[match[1]]
            value = integer(match[3])
            if not signed or -(1 << (width * 8 - 1)) <= value < 1 << (width * 8 - 1):
                payload = (value & ((1 << (width * 8)) - 1)).to_bytes(width, 'little')
                found.setdefault(match[2], []).append((payload, f'{origin} symbol={match[2]} sha256={digest}'))
        depth += line.count('{') - line.count('}')
        if depth < 0:
            return {}
    return found if depth == 0 and conditionals == 0 else {}


def qualify(typed, definitions):
    sources = []
    for row in typed:
        if row.get('golden_check') or row['supplier'] not in ('decomp-c', 'decomp-literal'):
            continue
        names = set(row.get('names') or ())
        if row.get('declared'):
            names.add(row['declared']['name'])
        candidates = [entry for name in names for entry in definitions.get(name, ())]
        if not candidates or any(len(payload) != row['size'] for payload, _ in candidates):
            continue
        payloads = {payload for payload, _ in candidates}
        if len(payloads) != 1:
            continue
        sources.append({'address': row['address'], 'size': row['size'], 'supplier': 'decomp-c',
                        'payload': candidates[0][0], 'provenance': sorted(origin for _, origin in candidates)})
    return sources


def from_active_units(typed, port, decomp):
    definitions = {}
    units, _ = gen_port.read_units(Path(port))
    for relative in units:
        path = Path(decomp) / relative
        if not path.is_file():
            raise ValueError('missing active decomp source: ' + relative)
        text = path.read_text(encoding='utf-8', errors='surrogateescape')
        for name, entries in declarations(text, 'decomp/' + relative).items():
            definitions.setdefault(name, []).extend(entries)
    return qualify(typed, definitions)
