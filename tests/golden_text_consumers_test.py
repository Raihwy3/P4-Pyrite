"""Synthetic C parser witnesses, never assertions on in-progress source text."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/golden_mode'))
import text_consumers


class Consumers(unittest.TestCase):
    def test_only_calls_in_definitions(self):
        text = r'''
extern int frFontExDrawText(int x);
const char *label = "frFontExDrawText(1)";
/* void absent() { frFontExDrawText(1); } */
void native(int value) {
    extern int frFontExDrawText(int x);
    frFontExDrawText(value);
    if (value) { itfMesWindowBindRecord(value, 0, 0); }
}
static int other(void) { return frFontBuildText(0) != 0; }
'''
        rows = list(text_consumers.consumers(text))
        self.assertEqual([row['function'] for row in rows], ['native', 'other'])
        self.assertEqual([c['entrypoint'] for c in rows[0]['calls']],
                         ['frFontExDrawText', 'itfMesWindowBindRecord'])
        self.assertEqual(rows[1]['calls'][0]['entrypoint'], 'frFontBuildText')

    def test_kr_and_multiline_pointer_returns(self):
        text = '''
void old_style(a)
int a;
{ fclMesWindowDraw(a,0,0,0,0,0,0,0,0); }
u8 *
new_style(int a,
          int b)
{ return frFontCreateTextList(a,b,0,0,0); }
'''
        rows = list(text_consumers.consumers(text))
        self.assertEqual([row['function'] for row in rows], ['old_style', 'new_style'])

    def test_escaped_quotes_and_braces(self):
        text = r'''
void plain(void) { const char *text="\" } frFontExDrawText(1)"; }
void use(void) { itfMesWindowQueueEntry(0,0,0,0,0,0,0,0,0,0); }
'''
        rows = list(text_consumers.consumers(text))
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]['function'], 'use')

    def test_unbound_bank_is_refusal_not_native_rendering(self):
        rows = list(text_consumers.consumers('''
void consumer(void) {
    p4_golden_message_native_unbound_require("synthetic-bank");
    itfMesWindowDrawEntry(0);
}
'''))
        self.assertEqual(len(rows), 1)
        self.assertEqual(
            rows[0]['route'],
            'refusal:pending:BMD-Q0-native-window (native item-bank/selector binding)')


class Usage(unittest.TestCase):
    def test_bf_and_chnk_framing(self):
        import struct
        import message_usage
        bmd = bytearray(106)
        bmd[0] = 7
        bmd[8:12] = b'MSG1'
        struct.pack_into('<I', bmd, 4, len(bmd))
        struct.pack_into('<I', bmd, 24, 1)
        struct.pack_into('<H', bmd, 30, 2)
        struct.pack_into('<I', bmd, 36, 32)
        struct.pack_into('<HHII', bmd, 88, 1, 65535, 68, 6)
        bmd[100:] = b'\xf2\x05\0\xf6A\0'
        bf = bytearray(112)
        bf[8:12] = b'FLW0'
        struct.pack_into('<I', bf, 16, 5)
        for index in range(5):
            struct.pack_into('<4I', bf, 32 + index * 16, index, 0, 0, 112)
        struct.pack_into('<4I', bf, 80, 3, 1, len(bmd), 112)
        bf += bmd
        chnk = b'CHNK' + struct.pack('<I', 1) + b'nested'.ljust(16, b'\0') + struct.pack('<II', 0, len(bf)) + bf
        banks = list(message_usage.embedded_messages(chnk, 'synthetic'))
        self.assertEqual(len(banks), 1)
        self.assertEqual(banks[0][0], 'synthetic::nested::message-section:3')
        self.assertEqual(bytes(banks[0][1]), bmd)
        self.assertEqual(list(message_usage.usage(bmd)), [('dialog', 0, {'f205': 1})])
        with self.assertRaises(ValueError):
            list(message_usage.embedded_messages(chnk[:-1], 'synthetic'))

    def test_duplicate_members_resolve_by_identity(self):
        import hashlib
        from unittest import mock
        import message_usage
        steam = message_usage.steam
        rows = [{'path': 'data.cpk::root.arc::dup::leaf.bmd', 'size': 1,
                 'sha256': hashlib.sha256(value).hexdigest()} for value in (b'a', b'b')]
        def children(data):
            entries = [('dup', 0, 1), ('dup', 1, 1)] if data == b'ab' else [('leaf.bmd', 0, 1)]
            return 'synthetic', entries
        with mock.patch.object(steam, 'ArchiveReader') as reader, mock.patch.object(steam.inventory, 'children', side_effect=children):
            reader.return_value.read.return_value = b'ab'
            self.assertEqual([data for _, data in steam.objects('', rows)], [b'a', b'b'])
            rows[0]['sha256'] = '0' * 64
            with self.assertRaises(ValueError):
                list(steam.objects('', rows))


if __name__ == '__main__':
    unittest.main()
