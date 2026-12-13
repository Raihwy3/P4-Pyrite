"""Mandatory Golden deny guards, independent of optional mod-hook enablement."""
import json
import re
from pathlib import Path
if __package__:
    from .debug_policy import INVALID, exclusion_plan, guard_entries
else:
    from debug_policy import INVALID, exclusion_plan, guard_entries


def load_plan(path):
    report = json.loads(Path(path).read_text(encoding='utf-8'))
    basis = report.get('debug_control_basis')
    if not basis or basis.get('proof_source_tree') != report.get('l0', {}).get('commit'):
        raise ValueError(f'{INVALID}: mandatory global controls absent or selected data pin changed')
    return exclusion_plan(report['objects'], basis)


def bridge_entries(plan):
    entries = {f['address']: 0 for f in plan['functions']}
    entries.update({s['api']: s['table'] for s in plan['sequences']})
    return entries


def registry_source(plan):
    entries = guard_entries(plan)
    return ['#include "p4pc/golden_debug.h"',
            'const uint32_t p4_golden_debug_guarded_entries[] = {' +
            ','.join(f'0x{pc:08x}u' for pc in entries or [0]) + '};',
            f'const size_t p4_golden_debug_guarded_entry_count = {len(entries)};']


def instrument(mirror, units, gp, plan):
    expected = set(guard_entries(plan))
    if not expected:
        return 0
    sequence = {s['api']: s['table'] for s in plan['sequences']}
    found = set()
    typedefs = None
    for unit in units:
        path = mirror / unit
        text = path.read_text(encoding='utf-8', errors='surrogateescape')
        markers = list(gp.MARKER_RE.finditer(text))
        edits = []
        plain = None
        for index, marker in enumerate(markers):
            pc = int(marker[1], 16)
            if pc not in expected:
                continue
            if pc in found:
                raise ValueError(f'{INVALID}: duplicate excluded entry {pc:08x}')
            if plain is None:
                plain = gp.opaque_blanked(text)
            start = gp.line_end(text, marker.end())
            limit = markers[index + 1].start() if index + 1 < len(markers) else len(text)
            own = gp.marker_definition_name(text, marker.end())
            opening = plain.find('{', start, limit)
            signature = plain[start:opening].strip() if opening >= 0 else ''
            parsed = gp.SIGNATURE_RE.fullmatch(signature) if opening >= 0 else None
            if parsed and '#' not in signature and (not own or parsed['name'] == own):
                definition = (start, opening, parsed['name'])
            else:
                definition = gp.marked_definition(plain, start, limit,
                    {f'func_{pc:08x}', *([own] if own else [])})
            if definition is None or definition == 'conditional':
                raise ValueError(f'{INVALID}: excluded entry has no unconditional body {pc:08x}')
            start, opening, _ = definition
            table, selector = 0, '0u'
            if pc in sequence:
                import mod_codegen
                parsed = gp.SIGNATURE_RE.fullmatch(plain[start:opening].strip())
                args = gp._split_params(parsed['args']) if parsed else []
                first = re.fullmatch(r'([\w\s]+?)\s+([A-Za-z_]\w*)', args[0].strip()) if args else None
                if typedefs is None:
                    headers = [p.read_text(encoding='utf-8', errors='surrogateescape')
                               for p in (mirror / 'include').rglob('*.h')]
                    typedefs = gp._typedef_classes(headers)
                local_types = dict(typedefs)
                local_types.update(gp._typedef_classes([text]))
                if not first or mod_codegen.scalar(first[1], local_types) not in ('i', 'I'):
                    raise ValueError(f'{INVALID}: sequence selector must have its actual 32-bit argument')
                table = sequence[pc]
                selector = f'(uint32_t)({first[2]})'
            call = f'\n    p4_golden_debug_require_entry(0x{pc:08x}u,0x{table:08x}u,{selector});\n'
            edits.append((opening + 1, call))
            found.add(pc)
        if edits:
            for position, replacement in sorted(edits, reverse=True):
                text = text[:position] + replacement + text[position:]
            gp.write_if_changed(path, '#include "p4pc/golden_debug_entry.h"\n' + text)
    if found != expected:
        missing = ','.join(f'{pc:08x}' for pc in sorted(expected - found))
        raise ValueError(f'{INVALID}: excluded native entry guard missing: {missing}')
    return len(found)
