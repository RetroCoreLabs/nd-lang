#!/usr/bin/env python3
"""screen-diff.py REAL.con HOST.out - compare the console stream of the real chat client
(captured on real SINTRAN, docs/chat/status.md section 12) with the output of the host
client, token by token.

The two streams are cut into tokens: an escape sequence, a line drawing character
(SO letter SI), a line end, or a run of text. Then four things that are not the program's
doing are made equal on both sides, and each is said out loud when it was done:
  - everything before the terminal start-up sequence (the real stream holds the menu of
    terminal types and the answer typed to it; the host does not ask, MON16 gives 6),
  - a line end CR LF is the same as LF (the host's output goes through planc_outbt, which
    writes the host's line end, docs/host/design.md section 6),
  - the date and the clock ("16 12 09:34") and the time in a chat line ("09:35  ") are
    replaced by a mark,
  - a run of the same token repeated is kept as it is (nothing is collapsed).
The output is the number of tokens on each side and every place where they differ, with
three tokens of context. Exit status 0 when the streams are equal after this, else 1.
"""
import re
import sys

PAT = re.compile(rb"\x1b\[[0-9;?]*[A-Za-z]|\x1b[=<>()A-Z0-9][A-Z0-9]?|\x0e[a-z]\x0f|\r\n|\r|\n|[^\x1b\x0e\r\n]+|.", re.S)


def tokens(path):
    data = open(path, "rb").read()
    start = data.find(b"\x1b<")
    if start < 0:
        start = 0
    out = []
    for m in PAT.finditer(data[start:]):
        t = m.group(0)
        if t == b"\r\n":
            t = b"\n"
        out.append(t)
    return out


TIME = re.compile(rb"\d\d \d\d \d\d:\d\d")
HHMM = re.compile(rb"\d\d:\d\d  ")


def norm(t):
    t = TIME.sub(b"<date>", t)
    return HHMM.sub(b"<hh:mm>  ", t)


def show(t):
    s = t.decode("latin-1")
    s = s.replace("\x1b", "<ESC>").replace("\x0e", "<SO>").replace("\x0f", "<SI>").replace("\n", "<LF>")
    return s if len(s) < 60 else s[:57] + "..."


def main():
    real = [norm(t) for t in tokens(sys.argv[1])]
    host = [norm(t) for t in tokens(sys.argv[2])]
    print("tokens: real %d, host %d" % (len(real), len(host)))
    # align with a simple longest-common-subsequence walk, in blocks, so one extra token
    # does not make everything after it look different
    i = j = 0
    diffs = 0
    while i < len(real) or j < len(host):
        if i < len(real) and j < len(host) and real[i] == host[j]:
            i += 1
            j += 1
            continue
        diffs += 1
        # find the next point where five tokens in a row agree again
        found = False
        for span in range(1, 400):
            for di in range(0, span + 1):
                dj = span - di
                a, b = i + di, j + dj
                if a + 5 <= len(real) and b + 5 <= len(host) and real[a:a + 5] == host[b:b + 5]:
                    found = True
                    break
            if found:
                break
        if not found:
            a, b = len(real), len(host)
        print("--- difference %d: real tokens %d..%d, host tokens %d..%d" % (diffs, i, a, j, b))
        print("   context:  " + " ".join(show(t) for t in real[max(0, i - 3):i]))
        print("   real:     " + " ".join(show(t) for t in real[i:a][:12]) + (" ..." if a - i > 12 else ""))
        print("   host:     " + " ".join(show(t) for t in host[j:b][:12]) + (" ..." if b - j > 12 else ""))
        i, j = a, b
    print("%d difference(s)" % diffs)
    return 0 if diffs == 0 else 1


sys.exit(main())
