#!/usr/bin/env python3
"""make-dump-reentrant-bpun.py - the :BPUN probes of lane2-commands/DRB.cmds (DUMP-REENTRANT from a :BPUN).

    make-dump-reentrant-bpun.py OUT-DIR

Writes OUT-DIR/DRA.BPUN, DRF.BPUN and DRH.BPUN in the form S3CP's LOAD-BINARY reads (ndmonlib
src/support/mon_binary.c, measured in nd-lang docs/measurements/load-place-goto-2026-12-10.md): a text
preamble of six-digit octal numbers ending in 125001B and the start address, then '!', the block's first
address and word count (high byte first), the words, their 16-bit sum and an action word 0.

- DRA: block at 002100B, 10 words: a program that prints 'A' (MON 2B) and ends (MON 0B), then the marker
  words 111005B-111011B. Preamble start 002100B.
- DRF: block at 000000B, 4000B words of 055555B (pages 0 and 1). Preamble start 0. Placed before a dump to
  see whether the dump takes words from the terminal's memory.
- DRH: block at 012345B (page 5, not on a page), 3 words 122000B-122002B. Preamble start 012345B.
- DRC: block at 003770B, 20B words 133000B-133017B, across the end of page 1. Preamble start 003770B.
"""
import os
import sys


def bpun(path, start, address, words):
    pre = "\r\n001000/\r\n000000\r\n125001\r\n%06o\r\n001000" % start
    out = bytearray(pre.encode("ascii"))
    out += b"!"
    for w in (address, len(words) & 0xFFFF):
        out += bytes((w >> 8, w & 0xFF))
    total = 0
    for w in words:
        out += bytes((w >> 8, w & 0xFF))
        total = (total + w) & 0xFFFF
    for w in (total, 0):
        out += bytes((w >> 8, w & 0xFF))
    with open(path, "wb") as f:
        f.write(out)


def main():
    if len(sys.argv) != 2:
        print("usage: make-dump-reentrant-bpun.py OUT-DIR", file=sys.stderr)
        return 2
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)
    # LDA I 'A' (170400B | 101B), MON 2B with T = 1 (171001B is SAT 1), MON 2B, MON 0B, MON 0B: the
    # program of ndmonlib test_command_line bpun(), which printed its letter on lane 2.
    prog = [0o170400 | ord("A"), 0o171001, 0o153002, 0o153000, 0o153000]
    bpun(os.path.join(d, "DRA.BPUN"), 0o2100, 0o2100, prog + [0o111005 + i for i in range(5)])
    bpun(os.path.join(d, "DRF.BPUN"), 0, 0, [0o055555] * 0o4000)
    bpun(os.path.join(d, "DRH.BPUN"), 0o12345, 0o12345, [0o122000, 0o122001, 0o122002])
    bpun(os.path.join(d, "DRC.BPUN"), 0o3770, 0o3770, [0o133000 + i for i in range(0o20)])
    return 0


if __name__ == "__main__":
    sys.exit(main())
