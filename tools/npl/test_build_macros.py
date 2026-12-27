#!/usr/bin/env python3
"""Unit tests for the rebuilt L07 build-file macros (docs/measurements/nd-source-build-macros-2026-12-27).

    python3 -I tools/npl/test_build_macros.py MAC [MACRO-FILE]

MAC is our MAC assembler (src/mac). MACRO-FILE defaults to the repository's L07-BUILD-MACROS.MAC. Every macro of
the file is called with each ARG value its uses in ND's units have, and the words our mac writes are checked
against the words the L07 image holds at those uses (read with
docs/measurements/nd-source-remaining-2026-12-27/macros.py; the table EXPECT below is that reading). A word that
refers to a literal cell ("cell", VALUE) is checked by the cell's value, not by its place: the place of the pool
differs at every use. The real MAC's BRF of the same file is tests/mac/macro/XM09; the test also checks that
XM09.mac holds the file as it is now. Exit 0 when every case passes.
"""
import importlib.util
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
DEFAULT = os.path.join(ROOT, "docs", "measurements", "nd-source-build-macros-2026-12-27", "L07-BUILD-MACROS.MAC")
XM09 = os.path.join(ROOT, "tests", "mac", "macro", "XM09.mac")
spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(HERE, "kernel-match.py"))
km = importlib.util.module_from_spec(spec)
spec.loader.exec_module(km)


def cell(v):
    return ("cell", v)


# {macro: ([ARG values seen in ND's uses], words of a use with value v)} - L07, macros.py over the 45 units
EXPECT = {
    "CNVBYADR": ([None], lambda v: [0o154605, cell(0o052047), 0o156772]),
    "CNVWADR": ([None], lambda v: [0o154606, cell(0o052047), 0o156773]),
    "LDASG": ([0, 2, 3, 4, 5, 6, 7], lambda v: [0o010007, cell(0o004320), 0o144037, 0o143300 + 8 * v, 0o144037,
                                                0o050002, 0o124002, 0]),
    "STASG": ([5, 6], lambda v: [0o010007, cell(0o004320), 0o144037, 0o143304 + 8 * v, 0o144037, 0o050002, 0o124002,
                                 0]),
    "LDXSG": ([0, 1, 7], lambda v: [0o010006, cell(0o004320), 0o146137, 0o143301 + 8 * v, 0o050002, 0o124002, 0]),
    "LDACM": ([0, 2, 3], lambda v: [0o010005, cell(0o004322), 0o143300 + 8 * v, 0o050002, 0o124002, 0]),
    "ILDAC": ([0, 2, 3], lambda v: [0o140702 + 8 * v]),
    "ILDAS": ([0, 2, 3, 5, 6, 7], lambda v: [0o140700 + 8 * v]),
    # The five below: every use has one ARG, so the words are checked only at that value (where any other ARG goes
    # rests on the family pattern, L07-BUILD-MACROS.MAC header). Words read in the carved L07 image at every use.
    "LDXCM": ([0], lambda v: [0o010005, cell(0o004322), 0o143301 + 8 * v, 0o050002, 0o124002, 0]),
    "STACM": ([2], lambda v: [0o010005, cell(0o004322), 0o143304 + 8 * v, 0o050002, 0o124002, 0]),
    "STZCM": ([2], lambda v: [0o010005, cell(0o004322), 0o143305 + 8 * v, 0o050002, 0o124002, 0]),
    "ILDXC": ([0], lambda v: [0o140705 + 8 * v]),
    "ILDXS": ([7], lambda v: [0o140704 + 8 * v]),
}

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


def assemble(mac, macros, calls, work):
    """{call index: (address, [words])} and {address: word} of every row, our mac on MACROS then the calls."""
    src = os.path.join(work, "calls.mac")
    # a )FILL after every call: one pool at the end is out of an LDT I's reach (+-127 words) from the first calls
    lines = ["100/"]
    for c in calls:
        lines += [c, ")FILL"]
    open(src, "w", encoding="latin-1", newline="\n").write("\n".join(lines) + "\n")
    lst = os.path.join(work, "calls.lst")
    subprocess.run([mac, "-u", "-L", lst, "-o", os.path.join(work, "calls.img"), macros, src],
                   stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    # the macro file writes no word, so every row with words is one of the calls file
    per_line, mem = {}, {}
    for ml, addr, words, _sym in km.parse_listing(lst, continued=True):
        for k, w in enumerate(words):
            mem[addr + k] = w
        if words:
            per_line.setdefault(ml, []).append((addr, words))
    return per_line, mem


def p_target(w, a):
    """The address a P-relative word W at A refers to (displacement in the low 8 bits, signed)."""
    d = w & 0o377
    return a + d - (0o400 if d & 0o200 else 0)


def main():
    mac = sys.argv[1]
    macros = sys.argv[2] if len(sys.argv) > 2 else DEFAULT
    text = open(macros, encoding="latin-1").read()
    check("XM09.mac holds the macro file as it is", open(XM09, encoding="latin-1").read().startswith("\n" + text))
    calls, want = [], []
    for nm, (vals, fn) in EXPECT.items():
        for v in vals:
            calls.append(nm if v is None else "%s %o" % (nm, v))
            want.append((nm, v, fn(0 if v is None else v)))
    with tempfile.TemporaryDirectory() as work:
        per_line, mem = assemble(mac, macros, calls, work)
    for i, (nm, v, ws) in enumerate(want):
        # the calls file's line 2 i + 2 (line 1 is "100/", each call has its )FILL after it); the macro file's own
        # rows carry no words
        got = []
        for addr, words in per_line.get(2 * i + 2, []):
            for k, w in enumerate(words):
                got.append((addr + k, w))
        ok = len(got) == len(ws)
        for (a, w), e in zip(got, ws):
            if isinstance(e, tuple):
                ok = ok and mem.get(p_target(w, a)) == e[1]
            else:
                ok = ok and w == e
        check("%s %s: %d words as L07 (ours %s)" % (nm, "-" if v is None else "%o" % v, len(ws),
                                                   " ".join("%06o" % w for _a, w in got)), ok)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
