"""Emit executable witnesses of the actual spliced guest/native icon consumers."""
from pathlib import Path
import sys
from golden_model_rows_test import ROOT, function


def spliced(name):
    text = (ROOT / 'decomp' / name).read_text(encoding='utf-8')
    for line in (ROOT / 'config/mirror_fixes.txt').read_text(encoding='utf-8').splitlines():
        fields = line.split('\t')
        if len(fields) < 4 or fields[0] != name:
            continue
        old, new = (value.replace('\\n', '\n') for value in fields[1:3])
        count = int(fields[4]) if len(fields) == 5 else 1
        if text.count(old) != count:
            raise RuntimeError('splice drift: ' + fields[3])
        text = text.replace(old, new)
    return text


def main():
    text = spliced('src/unplaced/unplaced_inferred_00111bc0.c')
    persona = spliced('src/shdPersona.c')
    native = (ROOT / 'src/platform/mods/game_items_native.c').read_text(encoding='utf-8')
    source = (ROOT / 'tests/golden_icons_consumer_fixture.c').read_text(encoding='utf-8')
    source = source.replace('/*@@CONSUMERS@@*/', function(text, 'datEntryDrawFlagIcon') + '\n' +
                            function(native, 'p4_game_tables_items_native_draw_icon') + '\n' +
                            function(persona, 'shdPersonaDrawArcanaBadge'))
    Path(sys.argv[1]).write_text(source, encoding='utf-8')


if __name__ == '__main__':
    main()
