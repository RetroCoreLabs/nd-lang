#!/usr/bin/env python3
"""Unit tests of the parts of tools/oracle/shell100.py that need no emulator: when a shell run
falls back to SINTRAN, the line of shell-fallback.tsv, and how the console text is cut.

The stop texts are those nd100x prints (src/ndmon/nd100x_ndmon.c ndmon_stop: "[STOP] <reason>",
then "[STOP] at P=...", the registers at the MON). Run: python3 tools/oracle/test_shell100.py
(ctest: oracle_shell100_unit)."""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shell100  # noqa: E402

EXIT = ("\n[STOP] Program exit (MON 0B LEAVE)\n"
        "[STOP] at P=166136: A=000000 D=000000 T=000001 X=000166 B=000360 L=000732\n")
MISSING = ("\n[STOP] MON 410B from an ND-100 program is not built\n"
           "[STOP] at P=004012: A=000001 D=000000 T=000000 X=000000 B=000000 L=004013\n")
INPUT_END = ("\n[STOP] MON 1B: the program waits for input on device 1B and the input has ended\n"
             "[STOP] at P=000500: A=000001 D=000000 T=000000 X=000000 B=000000 L=000501\n")
CATALOGUE = [{"octal": "410B", "name": "SomeCall", "short_names": ["SOMEC"]},
             {"octal": "1B", "name": "InByte", "short_names": ["INBT"]},
             {"octal": "2B", "name": "NoShort", "short_names": []}]


class Decide(unittest.TestCase):
    def test_all_programs_ended_with_0B(self):
        self.assertIsNone(shell100.decide(EXIT + EXIT, "", ["compile A", "compile B"], False, 0, 120))

    def test_missing_call_in_second_step(self):
        fb = shell100.decide(EXIT + MISSING, "", ["compile A", "compile B"], False, 0, 120)
        self.assertEqual(fb["step"], "compile B")
        self.assertEqual(fb["call"], "410")
        self.assertIn("MON 410B from an ND-100 program is not built", fb["stop"])
        self.assertIn("at P=004012", fb["stop"])

    def test_input_ended_in_run(self):
        fb = shell100.decide(INPUT_END, "", ["run"], False, 0, 120)
        self.assertEqual((fb["step"], fb["call"]), ("run", "1"))

    def test_timeout(self):
        fb = shell100.decide("", "", ["run"], True, 124, 120)
        self.assertEqual(fb["reason"], "no return within 120 s")
        self.assertEqual(fb["step"], "run")

    def test_fewer_exits_than_programs(self):
        fb = shell100.decide(EXIT, "No such program: 'X' in /r\n", ["load", "run"], False, 0, 120)
        self.assertEqual(fb["step"], "run")
        self.assertEqual(fb["reason"], "no such program X")

    def test_linker_paged(self):
        fb = shell100.decide(EXIT, "type any character to continue", ["load"], False, 0, 120)
        self.assertEqual(fb["reason"], "the linker paged a list")

    def test_nd100x_status(self):
        fb = shell100.decide(EXIT, "", ["run"], False, 139, 120)
        self.assertIn("139", fb["reason"])

    def test_fault_line_without_mon(self):
        fb = shell100.decide("\n[STOP] page fault at P=001000B, address 177000B\n", "", ["run"], False, 0, 120)
        self.assertEqual(fb["call"], "-")
        self.assertEqual(fb["step"], "run")


class TsvLine(unittest.TestCase):
    def test_line_from_stop_text(self):
        fb = shell100.decide(MISSING, "", ["run"], False, 0, 120)
        line = shell100.tsv_line("CHAT", fb, CATALOGUE, "output.txt line 2: shell 'A', SINTRAN 'B'")
        f = line.split("\t")
        self.assertEqual(len(f), 6)
        self.assertEqual(f[:4], ["CHAT", "run", "410", "SOMEC"])
        self.assertTrue(f[4].startswith("[STOP] MON 410B"))
        self.assertEqual(f[5], "output.txt line 2: shell 'A', SINTRAN 'B'")

    def test_no_tabs_or_line_ends_inside_fields(self):
        line = shell100.tsv_line("A\tB", {"step": "run", "call": "2", "stop": "x\ny"}, CATALOGUE, "p\tq")
        self.assertEqual(line.count("\t"), 5)
        self.assertNotIn("\n", line)
        self.assertEqual(line.split("\t")[3], "NoShort")

    def test_unknown_call_name(self):
        self.assertEqual(shell100.call_name("777", CATALOGUE), "-")
        self.assertEqual(shell100.call_name("-", CATALOGUE), "-")


class ConsoleText(unittest.TestCase):
    # Bytes of nd100x 1.0.22 (867947e) --shell, RUN-PROGRAM RP08 (last OUTPUT without $): after
    # the program the shell writes CR LF and "@", no blank (docs/measurements/
    # shell-mode-oracle-2026-12-11.md section 7). The SINTRAN lane's output.txt: "   3.750   3.750\n".
    STDOUT = ("\n@Loading /r/RP08.PROG...\nStarting at 000474B - handing control to the ND-100...\n\n"
              "   3.750   3.750\r\n@\nShell exited.\n")
    # FO2, last OUTPUT with $: the program's own CR LF, then the shell's CR LF and "@".
    # The SINTRAN lane's output.txt ends "done\n\n".
    FO2 = ("\n@Loading /r/FO2.PROG...\nStarting at 000660B - handing control to the ND-100...\n\n"
           "opened again\r\ndone\r\n\r\n@\nShell exited.\n")

    def test_run_segment(self):
        segs = shell100.segments(self.STDOUT)
        self.assertEqual(len(segs), 1)
        self.assertEqual(shell100.program_output(segs[0]), "   3.750   3.750\n")

    def test_line_ended_by_program_keeps_empty_line(self):
        segs = shell100.segments(self.FO2)
        self.assertEqual(shell100.program_output(segs[0]), "opened again\ndone\n\n")

    def test_two_programs(self):
        # nd100x reads stdin without echo: the next command is not shown behind the "@"
        t = ("\n@Loading a...\nStarting at 1B - handing control to the ND-100...\n\nA\r\n"
             "@Loading b...\nStarting at 1B - handing control to the ND-100...\n\nB\r\n\r\n@\n"
             "Shell exited.\n")
        self.assertEqual(shell100.segments(t), ["A\r\n", "B\r\n\r\n"])

    def test_at_inside_a_line_is_program_text(self):
        t = ("Starting at 1B - handing control to the ND-100...\n\nA@B\r\n@\nShell exited.\n")
        self.assertEqual(shell100.program_output(shell100.segments(t)[0]), "A@B\n")

    def test_progress_line_is_overwritten(self):
        self.assertEqual(shell100.over("LINE:    100\r    12 *** ERROR\r"), "    12 *** ERROR")

    def test_clean_drops_parity_and_escapes(self):
        self.assertEqual(shell100.clean("\xc1\x00B\x1b[2JC\a"), "ABC")

    def test_diagnostics(self):
        log = ("- ND-100 PLANC COMPILER\n*COMPILE X:PLNC\n     3 *** ERROR 7\n\n"
               "     5 LINES COMPILED.  1 DIAGNOSTICS.\n\n*EXIT\n     5 LINES COMPILED.\n@\n")
        self.assertEqual(shell100.diagnostics(log),
                         "     3 *** ERROR 7\n     5 LINES COMPILED.  1 DIAGNOSTICS.\n")


class Files(unittest.TestCase):
    def test_sintran_text_and_parity(self):
        self.assertEqual(shell100.sintran_text(b"A\nB\r\n"), b"A\r\nB\r\n")
        self.assertEqual(shell100.even(b"A"), bytes([0x41]))      # 0x41 has two bits: even already
        self.assertEqual(shell100.even(b"C"), bytes([0xC3]))      # 0x43 has three: bit 7 set
        self.assertEqual(shell100.host_text(bytes([0xC3, 0x8D, 0x0A, 0])), b"C\n")

    def test_not_trusted_patterns(self):
        with tempfile.NamedTemporaryFile("w", delete=False, suffix=".txt") as fh:
            fh.write("# comment\n?FO1\t410\t2026-12-11\ttests/oracle100/FO1.PLNC\nCHAT\t-\t2026-12-11\t\n")
            path = fh.name
        try:
            self.assertTrue(shell100.not_trusted("OFO1", path))
            self.assertTrue(shell100.not_trusted("CHAT", path))
            self.assertFalse(shell100.not_trusted("FO2", path))
            self.assertEqual(shell100.read_list(path)[0], ("?FO1", "tests/oracle100/FO1.PLNC"))
        finally:
            os.remove(path)
        self.assertFalse(shell100.not_trusted("X", path))          # no list: nothing listed

    def test_same_prog_words(self):
        head = bytearray(512)
        head[6], head[7] = 0, 1                                   # upper address 1: words 0 and 1
        a = bytes(head) + b"\x00\x01\x00\x02" + b"XX"
        b = bytes(head) + b"\x00\x01\x00\x02" + b"YY"
        c = bytes(head) + b"\x00\x01\x00\x03" + b"XX"
        self.assertTrue(shell100.same_prog_words(a, b))
        self.assertFalse(shell100.same_prog_words(a, c))

    def test_first_difference(self):
        self.assertEqual(shell100.first_difference(b"A\nB\n", b"A\nB\n", "f"), "")
        self.assertEqual(shell100.first_difference(b"A\nB\n", b"A\nC\n", "f"),
                         "f line 2: shell 'B', SINTRAN 'C'")
        self.assertEqual(shell100.first_difference(None, b"x", "f"), "f: only SINTRAN has it")


# The user file every nd-lang SINTRAN root gets (shell100.py SHELL_USERS, planc500-oracle.sh and
# planc100-oracle.sh when the root has none). ndmonlib (src/support/mon_config.c, docs/users-json.md)
# stops a create with a page count (221B CreateFile, CREATE-FILE) by name for a user without
# "ndfs.pages_reserved" and "ndfs.pages_used" as whole numbers 0 to 2147483647.
USERS_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "sintran-users.json")


def page_problems(path):
    """The users of the user file at path whose page keys ndmonlib would refuse, as texts."""
    import json
    with open(path, encoding="utf-8") as f:
        users = json.load(f)["users"]
    problems = []
    for u in users:
        for key in ("ndfs.pages_reserved", "ndfs.pages_used"):
            v = u.get(key)
            if not isinstance(v, int) or isinstance(v, bool) or v < 0 or v > 2147483647:
                problems.append("%s: %s is %r" % (u.get("name"), key, v))
    return problems


class UsersFile(unittest.TestCase):
    def test_every_user_has_page_counts(self):
        self.assertEqual(page_problems(USERS_FILE), [])

    def test_user_without_page_counts_is_found(self):
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            f.write('{"users": [{"name": "GUEST", "directory_index": 0, "user_index": 9}]}')
        try:
            self.assertEqual(len(page_problems(f.name)), 2)
        finally:
            os.unlink(f.name)


if __name__ == "__main__":
    unittest.main()
