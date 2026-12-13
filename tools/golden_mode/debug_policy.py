"""Compile committed reachability exclusions into deny controls, never bytes."""
import json
import subprocess
if __package__:
    from .re_spec_debug import (DEBUG_CLASS, UNREQUESTED_DEBUG_IDS, load_debug_proof,
                               validate_debug_exclusion, validate_debug_unreachable)
else:
    from re_spec_debug import (DEBUG_CLASS, UNREQUESTED_DEBUG_IDS, load_debug_proof,
                               validate_debug_exclusion, validate_debug_unreachable)

INVALID = 'golden-debug-exclusion-contract-invalid'
SEQUENCE_API = 0x001029a0
SEQUENCE_TABLE = 0x005dcc20
SEQUENCE_STRIDE = 80
SEQUENCE_COUNT = 31


def validate_exclusion(row, readers, load, cache):
    try:
        if row.get('class') != DEBUG_CLASS:
            raise ValueError('only canonical DEBUG-UNREACHABLE is an exclusion')
        validate_debug_exclusion(row)
        if 'open_tag' in row:
            raise ValueError('obsolete OPEN tag')
        if load is None:
            raise ValueError('debug exclusion requires a committed proof loader')
        proof = load_debug_proof(row.get('positive_proof'), load, cache)
        admission = validate_debug_unreachable(proof, row['address'], row['size'])
        if not readers <= {int(pc, 16) for pc in admission['readers']}:
            raise ValueError('proof omits a known object reader')
        functions, contexts = set(), {}
        def collect(closure):
            for node in closure['nodes']:
                address = int(node['address'], 16)
                if node['entry_kind'] != 'dispatch-id-guard':
                    functions.add(address)
                    continue
                guard = node['dispatch_guard']
                census = guard['request_census']
                domain = (int(census['api'], 16), int(guard['table_base'], 16),
                          guard['descriptor_stride'])
                if domain != (SEQUENCE_API, SEQUENCE_TABLE, SEQUENCE_STRIDE):
                    raise ValueError('unapproved sequence namespace')
                array = guard.get('descriptor_array')
                if array and array['descriptor_count'] != SEQUENCE_COUNT:
                    raise ValueError('sequence descriptor count mismatch')
                identity = guard['descriptor_id']
                if identity not in UNREQUESTED_DEBUG_IDS:
                    raise ValueError('unapproved sequence descriptor ID')
                contexts[identity] = {'api': SEQUENCE_API, 'table': SEQUENCE_TABLE,
                    'stride': SEQUENCE_STRIDE, 'count': SEQUENCE_COUNT, 'id': identity,
                    'address': address}
                registration = guard.get('registration')
                if registration:
                    collect(registration['caller_closure'])
        collect(proof['caller_closure'])
        if SEQUENCE_API in functions:
            raise ValueError('cannot exclude the shared retail sequence dispatcher')
        return {'functions': sorted(functions), 'sequences': [contexts[k] for k in sorted(contexts)]}
    except (ValueError, KeyError, TypeError, OSError, subprocess.SubprocessError) as error:
        raise ValueError(f'{INVALID}: {error}') from error


def _exclusion_plan(objects):
    ranges, functions, sequences = [], {}, {}
    for obj in objects:
        if obj.get('l0_class') != DEBUG_CLASS:
            if obj.get('status') == 'excluded-never-executed':
                raise ValueError('exclusion status without its canonical class')
            if obj.get('l0_class') == 'DEBUG':
                raise ValueError(f'{INVALID}: DEBUG is not a decision class')
            continue
        control = obj.get('debug_exclusion')
        if (not isinstance(control, dict) or obj.get('payload') or obj.get('steam_source') or
                obj.get('status') != 'excluded-never-executed'):
            raise ValueError(f'{INVALID}: exclusion has no validated deny controls or exposes bytes')
        name = obj.get('name', f"object:{obj['address']:08x}")
        ranges.append({'address': obj['address'], 'size': obj['size'], 'name': name})
        if not isinstance(control.get('functions'), list) or not control['functions']:
            raise ValueError('exclusion omits its ordinary function deny domain')
        for pc in control['functions']:
            if type(pc) is not int or pc <= 0 or pc > 0xffffffff or pc % 4 or pc == SEQUENCE_API:
                raise ValueError('invalid ordinary excluded function')
            functions.setdefault(pc, name)
        for entry in control['sequences']:
            expected = SEQUENCE_TABLE + entry['id'] * SEQUENCE_STRIDE
            if (entry['api'] != SEQUENCE_API or entry['table'] != SEQUENCE_TABLE or
                    entry['stride'] != SEQUENCE_STRIDE or entry['count'] != SEQUENCE_COUNT or
                    entry['id'] not in UNREQUESTED_DEBUG_IDS or entry['address'] != expected):
                raise ValueError(f'{INVALID}: inconsistent guarded descriptor geometry')
            sequences.setdefault(entry['id'], {**entry, 'name': name})
    # Shared proofs may exclude the same descriptor through more than one row.
    merged = []
    for value in sorted(ranges, key=lambda r: (r['address'], r['size'], r['name'])):
        end = value['address'] + value['size']
        if type(value['address']) is not int or value['address'] < 0 or value['size'] <= 0 or end > 0x100000000:
            raise ValueError(f'{INVALID}: excluded allocation extent')
        if merged and value['address'] < merged[-1]['address'] + merged[-1]['size']:
            last = merged[-1]
            last['size'] = max(last['address'] + last['size'], end) - last['address']
        else:
            merged.append(dict(value))
    return {'ranges': merged,
            'functions': [{'address': pc, 'name': functions[pc]} for pc in sorted(functions)],
            'sequences': [sequences[k] for k in sorted(sequences)]}


def exclusion_plan(objects, basis=None):
    try:
        if basis is not None:
            if __package__:
                from .debug_basis import validate
            else:
                from debug_basis import validate
            objects = [*objects, *validate(basis)]
        return _exclusion_plan(objects)
    except (ValueError, KeyError, TypeError) as error:
        raise ValueError(f'{INVALID}: {error}') from error


def project_image_objects(objects, basis=None):
    """Keep the census unchanged; omit only wholly proved admission extents."""
    from bisect import bisect_right
    ranges = exclusion_plan(objects, basis)['ranges']
    ends = [r['address'] + r['size'] for r in ranges]
    selected = []
    for obj in objects:
        address, end = obj['address'], obj['address'] + obj['size']
        index = bisect_right(ends, address)
        if index < len(ranges) and ranges[index]['address'] < end:
            region = ranges[index]
            if region['address'] <= address and ends[index] >= end:
                continue
            if obj.get('payload') or 'steam_source' in obj or obj['status'] == 'supplied':
                raise ValueError(f"golden-debug-exclusion-row-access: larger supplier {obj['name']}")
        selected.append(obj)
    return selected


def guard_entries(plan):
    return sorted({f['address'] for f in plan['functions']} |
                  {s['api'] for s in plan['sequences']})


def emit_policy(objects, basis=None):
    plan = exclusion_plan(objects, basis)
    lines = []
    for name, ctype, fields in (
            ('ranges', 'P4GoldenDebugRange', ('address', 'size')),
            ('functions', 'P4GoldenDebugFunction', ('address',)),
            ('sequences', 'P4GoldenDebugSequence', ('api', 'table', 'stride', 'count', 'id'))):
        if not plan[name]:
            continue
        lines.append(f'static const {ctype} golden_debug_{name}[] = {{')
        for row in plan[name]:
            values = ','.join(f"0x{row[key]:x}u" for key in fields)
            lines.append(' {' + values + ',' + json.dumps(row['name']) + '},')
        lines.append('};')
    lines.append('static const P4GoldenDebugPolicy golden_debug_policy = {')
    for name in ('ranges', 'functions', 'sequences'):
        lines.append(f' {"golden_debug_" + name if plan[name] else "NULL"},{len(plan[name])},')
    lines.append('};')
    return '\n'.join(lines) + '\n'
