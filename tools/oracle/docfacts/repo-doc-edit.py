#!/usr/bin/env python3
# repo-doc-edit.py - one-time editor used when docs/ndinsight-doc-fixes.md was made: adds the
# results of the real-tool runs to docs/be-nd100/brf-decoded.md, docs/be-nd100/byte-rules.md
# and docs/ndlink/measurements.md. Every replacement asserts that its old text is there exactly
# once. Not a check; kept so the edit can be read. Run from the top of the repository.
def edit(path, pairs):
    s = open(path, encoding="utf-8", newline="").read()
    for old, new in pairs:
        assert s.count(old) == 1, (path, old[:50])
        s = s.replace(old, new)
    open(path, "w", encoding="utf-8", newline="").write(s)


edit("docs/be-nd100/brf-decoded.md", [
("""177777. See `docs/ndinsight-format-review.md`, doc bug 1.
""",
"""177777. See `docs/ndinsight-format-review.md`, doc bug 1.

Run on the real tool 2026-10-12 (`docs/ndinsight-doc-fixes.md`, `tools/oracle/docfacts`): BRF-LINKER
C01 loads `HELLO.BRF` with the checksum `134775` and prints no message; with the one's
complement `134774` it prints `Brl message: Chechsum error  MAIN.......473` (the spelling is its
own), and so it does for `134777`. The two's complement is what the real loader checks.
"""),
("""Not known: whether the old NRL loader does the same, and whether a unit written by the MAC
assembler counts from 1 too (the units without LONGF are the only candidates for MAC units;
none of them is in a program we can compare). Nothing here depends on either.""",
"""Run on the real tool 2026-10-12 (`docs/ndinsight-doc-fixes.md`): BRF-LINKER C01 loaded
hand-made units (`tools/oracle/docfacts/brfmake.py`) and the program file shows the same rule
for a unit WITH and a unit WITHOUT the LONGF group, alone (L = 0: `LR 1` gives 0, `LR 0` gives
177777) and behind another unit (L = 8: `LR 1` gives 8, `LR 0` gives 7). Also from 1: `AFR W1,W2`
(patches the word at `L + W2 - 1`), `ARF W1,W2` (adds `W1 + L - 1`) and `SRL W1` (sets the load
address to `L + W1 - 1`). The loader does not look at who made the unit, so a unit written by the
MAC assembler is placed the same way; a MAC-made object itself was not looked at.

Not known: whether the old NRL loader does the same (NRL is not on the pack). Nothing here
depends on it."""),
])

edit("docs/be-nd100/byte-rules.md", [
("""say which word count it means; see `docs/ndinsight-format-review.md`, new fact 1];""",
"""say which word count it means; see `docs/ndinsight-format-review.md`, new fact 1. The header
    has eight words: BRF-LINKER C01 `PROGRAM-INFORMATION` prints words 2, 3 as `Program`, 4, 5 as
    `Data` and 6, 7 as `Debug` (`docs/ndinsight-doc-fixes.md`)];"""),
])

edit("docs/ndlink/measurements.md", [
("""only a numeric field. Report of the check: `docs/ndinsight-format-review.md`.
""",
"""only a numeric field. Report of the check: `docs/ndinsight-format-review.md`.

Run on the real linker 2026-10-12 (`docs/ndinsight-doc-fixes.md`, `tools/oracle/docfacts`): a
hand-made `BEG, LDI 11, AJS 4, LDI 22, END` links and puts 22 four bytes behind the 11; `AJS -2`
puts the next byte two back; an AJS written WITH a symbolic field is refused (`"4" in module AA is
illegal control byte`). LRF: `LRF BB` in one module and `DEF BB` in the next gives the same program
bytes as `REF BB`, so the zero the manual speaks of is only the state of a place that waits.
The END checksum is NOT checked by B01: the right sum, the two's complement, the sum plus one and
no checksum all link without a message, and a library module with one changed code byte and its old
checksum links too. What the stored bytes are stays a fact of the real files (section 4).
"""),
])
print("ok")
