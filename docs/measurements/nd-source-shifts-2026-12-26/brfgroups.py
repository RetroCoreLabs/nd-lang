#!/usr/bin/env python3
"""brfgroups.py FILE.BRF - the groups of a BRF file the real MAC wrote (no END group, so brfdump prints none of them):
one line per group, control name and its words in octal. Only the controls the probes here hold are named
(src/ndtools/brf/brf.h): LF 001 and LR 002 one word, AFR 006 two words, SRL 012 one word, BEG 017 none; blank tape
(000) is skipped. Any other control stops with its byte, never guessed."""
import sys

WORDS = {0o01: ("LF", 1), 0o02: ("LR", 1), 0o06: ("AFR", 2), 0o12: ("SRL", 1), 0o17: ("BEG", 0)}


def groups(data):
    """[(name, [words])] of DATA, a BRF byte string: a control byte, then its words high byte first."""
    out = []
    i = 0
    while i < len(data):
        c = data[i]
        i += 1
        if c == 0:
            continue
        if c not in WORDS:
            raise ValueError("control %03o at byte %d not known here" % (c, i - 1))
        name, n = WORDS[c]
        ws = [(data[i + 2 * k] << 8) | data[i + 2 * k + 1] for k in range(n)]
        i += 2 * n
        out.append((name, ws))
    return out


if __name__ == "__main__":
    for nm, ws in groups(open(sys.argv[1], "rb").read()):
        print(nm, " ".join("%06o" % w for w in ws))
