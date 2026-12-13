"""Emit witnesses from the actual spliced help consumer and native detours."""
from pathlib import Path
import sys
from golden_model_rows_test import ROOT, function
from golden_icons_consumer_test import spliced


def main():
    window=spliced('src/Event/Fcl/fclMisc_inferred_002bc0b0.c')
    sources = [
        (window, 'itfMesWindowDrawDefaultEntry'),
        ((ROOT / 'overrides/002bc0e0.c').read_text(encoding='utf-8'), 'fclMesWindowDrawItemEntry'),
        ((ROOT / 'overrides/002bc4b0.c').read_text(encoding='utf-8'), 'fclMesWindowDrawItemCategory'),
        ((ROOT / 'src/platform/mods/game_skills_native.c').read_text(encoding='utf-8'), 'p4_game_skill_draw_description'),
        ((ROOT / 'src/platform/mods/game_items_text.c').read_text(encoding='utf-8'), 'p4_game_tables_items_queue_description'),
    ]
    fixture = (ROOT / 'tests/golden_message_consumers_fixture.c').read_text(encoding='utf-8')
    fixture = fixture.replace('/*@@CONSUMERS@@*/', '\n'.join(function(text, name) for text, name in sources))
    Path(sys.argv[1]).write_text(fixture, encoding='utf-8')


if __name__ == '__main__':
    main()
