#!/usr/bin/env python3
"""check-code-lines.py - are the listing lines a document quotes really in the listings?

    tools/oracle/check-code-lines.py docs/be-nd100/data-patterns.md oracle-out/nd100

A document of docs/be-nd100 quotes lines of NAME.CODE files, the real BRF-LINKER's
LIST-BRF-CODE of an object the real PLANC-100 wrote: "address word MNEMONIC", octal. This
reads every such line of the document (a line that starts with two octal numbers and an
instruction) and looks for the same address, word and instruction in any NAME.CODE file
under the directory given (the output directory of tools/oracle/run-probes100.sh). A line
that is in no listing is printed with what the listings have at that address.

It does not know which probe a line is said to come from, so it finds a wrong word or a
stale address, not a wrong probe name. Lines written as a range ("615..623 ...") or as
running text are not checked.

Exit status: 0 every line was found, 1 some were not, 2 wrong use.
"""
import glob
import os
import re
import sys


def main():
    if len(sys.argv) != 3:
        sys.stderr.write("usage: check-code-lines.py DOCUMENT.md LISTING-DIRECTORY\n")
        return 2
    doc, root = sys.argv[1], os.path.expanduser(sys.argv[2])
    have = {}
    for path in glob.glob(os.path.join(root, "*", "*.CODE")):
        name = os.path.basename(path)[:-5]
        with open(path, errors="replace") as f:
            for line in f:
                m = re.match(r"\s*(\d+)\s+(\d+)\s+([A-Z].*?)\s*$", line)
                if m:
                    have.setdefault((m.group(1), m.group(2)), []).append((name, m.group(3)))
    if not have:
        sys.stderr.write("no NAME.CODE file under %s\n" % root)
        return 2
    bad = 0
    with open(doc) as f:
        for number, line in enumerate(f, 1):
            m = re.match(r"(\d+)\s+(\d+)\s+([A-Z][A-Z0-9 ,*\-]*?)(\s{2,}.*)?$", line.rstrip())
            if not m:
                continue
            key = (m.group(1), m.group(2))
            text = " ".join(m.group(3).split())
            if any(" ".join(h[1].split()) == text for h in have.get(key, [])):
                continue
            bad += 1
            there = ["%s: %s %s" % (v[0][0], k[1], " ".join(v[0][1].split()))
                     for k, v in have.items() if k[0] == key[0]]
            print("%s:%d: %s %s %s is in no listing; at that address: %s"
                  % (doc, number, key[0], key[1], text, "; ".join(there[:6]) or "nothing"))
    print("%d line(s) not found" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
