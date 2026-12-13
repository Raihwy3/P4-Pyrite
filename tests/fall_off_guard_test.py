#!/usr/bin/env python3
"""tools/fall_off_guard.py finds a function whose body clang deleted for reading an uninitialised local (public issue 20), on a real
object compiled the way the mirror is, and stays silent for the initialised twin, ordinary returns, tail jumps and padding."""
import argparse
import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import fall_off_guard

# The shape of shdPersonaEnterCloseState: matching-C filler that reads an uninitialised pointer ahead of the real work.
FILLER = """
extern void sink(int);
extern int g;
void filler(unsigned char *task)
{
    unsigned char *u%(init)s;
    unsigned char *w;
    int flags;
    if ((((!u) && (!u)) && (!u)) != 0) {
    }
    w = task;
    flags = *(int *)(w + 0x534);
    if ((flags & 1) != 0) {
        g = flags | 4;
        sink(1);
        u = w;
        *(unsigned short *)(w + 0x508) = 0;
        sink(u[3]);
    }
}
int plain(int x) { return x + 1; }
void tail(int x) { sink(x); }
"""

TEXT = """
0000000000001000 <good>:
    1000: pushq   %rbp
    1001: retq
    1002: nopw    %cs:(%rax,%rax)

0000000000001010 <bad>:
    1010: pushq   %rbp
    1011: movq    %rsp, %rbp
    1014: movb    %al, 0x10(%rip)
    101a: nopl    (%rax)
    101d: xchgw   %ax, %ax

0000000000001020 <tail>:
    1020: jmp     0x2000 <elsewhere>
    1025: int3

0000000000001030 <noreturn>:
    1030: callq   0x2010 <abort>

0000000000001040 <last>:
    1040: movl    $0x1, %eax
"""


# AArch64 (Android arm64, macOS arm64): the same rules with the A64 mnemonics. `b.ne` and `cbz` fall through; Mach-O jump-table words after
# the last instruction are data; `$d` mapping symbols are not functions.
ARM_TEXT = """
0000000000000000 <good_ret>:
       0: stp     x29, x30, [sp, #-16]!
       4: ldp     x29, x30, [sp], #16
       8: ret

000000000000000c <good_tail>:
       c: b       0x2000 <elsewhere>

0000000000000010 <good_call>:
      10: bl      0x2010 <abort>

0000000000000014 <good_table>:
      14: adrp    x9, 0x0
      18: br      x9
      1c: .long   0x00000010
      20: .long   0x00000020

0000000000000024 <bad_cond>:
      24: cmp     w0, #0x1
      28: b.ne    0x2000 <elsewhere>

000000000000002c <bad_cbz>:
      2c: mov     w0, #0x1
      30: cbz     w0, 0x3c <bad_cbz+0x10>

0000000000000034 <good_with_mapping>:
      34: ret
$d.0:
      38: .word   0x12345678

0000000000000040 <bad_trap>:
      40: brk     #0x1

0000000000000044 <good_nop_end>:
      44: ret
      48: nop
"""


class FallOffGuardTest(unittest.TestCase):
    clang = "clang"
    objdump = "llvm-objdump"

    def test_text_scan(self):
        found = fall_off_guard.scan(TEXT.splitlines())
        self.assertEqual([name for name, _ in found], ["bad", "last"])

    def test_arm_text_scan(self):
        found = fall_off_guard.scan(ARM_TEXT.splitlines())
        self.assertEqual([name for name, _ in found], ["bad_cond", "bad_cbz", "bad_trap"], found)

    def disassemble(self, init, target="x86_64-linux-gnu"):
        """Every defect fall_off_guard finds in the object of FILLER compiled for TARGET."""
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp, "filler.c")
            source.write_text(FILLER % {"init": init}, encoding="ascii")
            obj = Path(tmp, "filler.o")
            subprocess.run([self.clang, "--target=" + target, "-O2", "-fno-pic", "-fwrapv", "-fno-strict-aliasing",
                            "-fno-omit-frame-pointer", "-w", "-c", str(source), "-o", str(obj)], check=True)
            return fall_off_guard.scan_file(self.objdump, str(obj))

    def test_deleted_body_is_found(self):
        found = self.disassemble("")
        self.assertEqual([name for name, _ in found], ["filler"], found)

    def test_initialised_twin_is_clean(self):
        self.assertEqual(self.disassemble(" = 0"), [])

    def test_arm64_targets(self):
        """The shapes the Android NDK and Apple clang produce for the same source: ELF and Mach-O AArch64 objects."""
        for target in ("aarch64-linux-android21", "aarch64-linux-gnu", "arm64-apple-macos11"):
            with self.subTest(target=target):
                try:
                    bad = self.disassemble("", target)
                    good = self.disassemble(" = 0", target)
                except subprocess.CalledProcessError as error:
                    self.skipTest("%s cannot target %s: %s" % (self.clang, target, error))
                # (an ELF object has the empty symbol `filler`; Mach-O keeps a `brk #1` named by the section's `ltmp0` label)
                self.assertEqual([name.lstrip("_") for name, _ in bad][:1], ["ltmp0" if "apple" in target else "filler"], bad)
                self.assertEqual(len(bad), 1, bad)
                self.assertEqual(good, [])

    def test_arm64_jump_table_is_not_a_defect(self):
        """A dense switch: Mach-O arm64 keeps the jump table in __text after the function (data, not a missing ret)."""
        source = ("extern int g;" + chr(10) + "int sw(int x) { switch (x) { case 0: return g + 3; case 1: return g * 5; case 2: return g ^ 9; "
                  "case 3: return g - 7; case 4: return g << 2; case 5: return g | 8; case 6: return g & 6; default: return -1; } }" + chr(10))
        for target in ("aarch64-linux-gnu", "arm64-apple-macos11"):
            with self.subTest(target=target), tempfile.TemporaryDirectory() as tmp:
                Path(tmp, "sw.c").write_text(source, encoding="ascii")
                try:
                    subprocess.run([self.clang, "--target=" + target, "-O2", "-w", "-c", str(Path(tmp, "sw.c")), "-o", str(Path(tmp, "sw.o"))], check=True)
                except subprocess.CalledProcessError as error:
                    self.skipTest("%s cannot target %s: %s" % (self.clang, target, error))
                self.assertEqual(fall_off_guard.scan_file(self.objdump, str(Path(tmp, "sw.o"))), [])

    def test_linked_files_get_only_the_structural_rules(self):
        """The size-0 symbol rule judges compiled C (objects); a linked executable has libc stubs and assembler aliases of size 0."""
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp, "m.c")
            source.write_text(FILLER % {"init": ""}, encoding="ascii")
            obj = Path(tmp, "m.o")
            try:
                subprocess.run([self.clang, "--target=aarch64-linux-gnu", "-O2", "-fno-pic", "-w", "-c", str(source), "-o", str(obj)], check=True)
            except subprocess.CalledProcessError as error:
                self.skipTest("%s cannot target aarch64-linux-gnu: %s" % (self.clang, error))
            exe = Path(tmp, "m.bin")
            exe.write_bytes(obj.read_bytes())
            as_object = fall_off_guard.scan_file(self.objdump, str(obj))
            as_executable = fall_off_guard.scan_file(self.objdump, str(exe))
            forced = fall_off_guard.scan_file(self.objdump, str(exe), objects_rules=True)
        self.assertEqual([name for name, _ in as_object], ["filler"], as_object)
        self.assertEqual(as_executable, [])
        self.assertEqual(forced, as_object)
        self.assertTrue(fall_off_guard.is_object("a/b.o") and fall_off_guard.is_object("C:/x/y.obj") and not fall_off_guard.is_object("p4pc64"))

    def test_exit_code(self):
        with tempfile.TemporaryDirectory() as tmp:
            text = Path(tmp, "bad.txt")
            text.write_text(TEXT, encoding="ascii")
            with contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(fall_off_guard.main(["--scan-text", str(text)]), 1)
            self.assertIn("bad ends in", output.getvalue())
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(fall_off_guard.main(["--scan-text", str(text), "--warn-only"]), 0)
            text.write_text(TEXT.split("0000000000001010")[0], encoding="ascii")
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(fall_off_guard.main(["--scan-text", str(text)]), 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--objdump", default="llvm-objdump")
    parser.add_argument("--nm")  # the zig tool graph passes the CRT tools' triple of arguments
    options, rest = parser.parse_known_args()
    FallOffGuardTest.clang, FallOffGuardTest.objdump = options.clang, options.objdump
    unittest.main(argv=[sys.argv[0]] + rest)
