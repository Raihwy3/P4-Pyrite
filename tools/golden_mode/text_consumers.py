#!/usr/bin/env python3
"""Inventory direct text entrypoint consumers in the actual generated mirror.

No retail inputs. Uses the build generator's comment/literal masking and C
body scanner, including K&R functions. Reports source locations and routing,
never game text. An unported consumer is covered by the required R8 boot
refusal, not silently classified as native merely because MSG1 parses.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import gen_port

ENTRYPOINT = re.compile(r'\b(?:frFont(?:AcquireGlyph|CreateGlyphNode|CreateTextList|BuildText(?:Simple|Full)?|RunCommand|RunScript)|'
                        r'frFontEx(?:CreateText|DrawText\w*)|itfMesBuildGlyphRun|'
                        r'itfMesWindow(?:Install|BindRecord|BuildEntry|BuildRow|MeasureText|RunEntry|Layout|SetLabel|SetSelectionText|Draw\w*|QueueEntry)|'
                        r'fclMesWindowDraw\w*|p4_game_skill_draw_description|'
                        r'p4_golden_(?:message_(?:native_(?:(?:row|unbound)_)?require|runtime_preflight)|font_native_require|skill_help_index)|'
                        r'p4_game_tables_(?:text_\w+|items_(?:draw|queue)_description))\s*\(')
DEFINITION = re.compile(r'(?m)^[ \t]*(?:[A-Za-z_][\w \t*]*?[ \t*])?([A-Za-z_]\w*)\s*\(')


def consumers(text):
    """Direct calls, not strings/comments/prototypes or nested block declarations."""
    plain = gen_port.opaque_blanked(text)
    covered = 0
    for match in DEFINITION.finditer(plain):
        if match.start() < covered:
            continue
        end = gen_port.definition_end(plain, match.start())
        if end is None:
            continue
        opening = plain.find('{', match.end(), end)
        if opening < 0:
            raise ValueError('function without body')
        covered = end
        calls = []
        for call in ENTRYPOINT.finditer(plain, opening + 1, end):
            prefix = plain[max(plain.rfind(';', opening, call.start()),
                               plain.rfind('{', opening, call.start()),
                               plain.rfind('}', opening, call.start())) + 1:call.start()].strip()
            if (re.fullmatch(r'[\w\s*]+', prefix) and
                    'return' not in prefix.split()):
                continue  # e.g. block-scope `extern void frFontExDrawText(...);`
            calls.append({'entrypoint': call.group().split('(')[0].strip(),
                          'line': plain.count('\n', 0, call.start()) + 1})
        if calls:
            names={call['entrypoint'] for call in calls}
            if 'p4_golden_message_native_unbound_require' in names:
                route='refusal:pending:BMD-Q0-native-window (native item-bank/selector binding)'
            elif (match[1]=='p4_game_skill_draw_description' or
                any(name.startswith(('itfMesWindow','fclMesWindow','p4_golden_message','p4_golden_skill_help'))
                    for name in names) or 'p4_game_skill_draw_description' in names or
                'p4_game_tables_items_queue_description' in names):
                route='native:BMD-preflight; pending:BMD-<group>-<code>, pending:BMD-Q0-native-window / pending:BMD-T0-native-font-binding; D6 out-of-bank help skips'
            else:
                route='refusal:pending:BMD-T0-native-font-binding (raw string/glyph/command)'
            yield {'function': match[1], 'line': plain.count('\n', 0, match.start()) + 1,
                   'calls': calls, 'route': route}


def census(mirror):
    rows, sources = [], []
    units, _ = gen_port.read_units(ROOT)
    for name in sorted(units):
        path = mirror / name
        if not path.is_file():
            raise ValueError('missing active mirror unit: ' + str(path))
        text = path.read_text(encoding='utf-8', errors='surrogateescape')
        found = list(consumers(text))
        if found:
            sources.append({'file': name, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
            rows.extend({'file': name, **row} for row in found)
    for path in sorted((ROOT / 'src/platform').rglob('*.c')):
        text=path.read_text(encoding='utf-8',errors='surrogateescape')
        found=list(consumers(text))
        if found:
            name=path.relative_to(ROOT).as_posix()
            sources.append({'file': name, 'scope': 'native-platform',
                            'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
            rows.extend({'file': name, 'scope': 'native-platform', **row} for row in found)
    if not rows:
        raise ValueError('empty text consumer census')
    return {'schema': 1, 'scope': 'active generated guest units and native platform source, direct text entrypoint calls',
            'refusal': 'native BMD preflight; remaining exact control, Q0 window and T0 font bindings',
            'consumer_count': len(rows), 'sources': sources, 'consumers': rows}


def markdown(result):
    lines = ['# Golden text consumer coverage', '',
             'Generated from the active production mirror. Native BMD manager entrypoints',
             'preflight the selected complete message before any PS2 interpreter or glyph cache.',
             'Raw strings have no native style/font binding and refuse T0. Parsing is not rendering.', '',
             '| Unit | Consumer | Entrypoints | Native path / named refusal |',
             '| --- | --- | --- | --- |']
    for row in result['consumers']:
        calls = ', '.join(sorted({call['entrypoint'] for call in row['calls']}))
        lines.append(f"| `{row['file']}` | `{row['function']}` | `{calls}` | `{row['route']}` |")
    return '\n'.join(lines) + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mirror', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--table', required=True, type=Path)
    args = parser.parse_args()
    result = census(args.mirror)
    args.output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    args.table.write_text(markdown(result), encoding='utf-8')
    print(f"Text coverage census: {result['consumer_count']} direct consumers in {len(result['sources'])} source units")


if __name__ == '__main__':
    main()
