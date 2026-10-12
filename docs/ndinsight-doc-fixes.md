# NDInsight file-format documents: each bug run on the real SINTRAN tools

Written 2026-10-12. Follows `docs/ndinsight-format-review.md` (the bugs and their numbers are
those of its section 4).

**Next:** the owner reads the diff of the five NDInsight documents (list in section 4) and commits
them; bug 3 stays open in the documents until a real tool that WRITES an END checksum can be run.

The rule used: a doc bug is fixed in the NDInsight document only when a real SINTRAN tool, run for
the purpose, showed the true behaviour. Where the tool did not decide it, the document was not
changed and the table says so.

## 1. The table

"nd500x" = the ND Linker B01 run by the standalone `nd500x` shell in a private SINTRAN root.
"SINTRAN" = SINTRAN III VSX/500 L booted under `nd100x` from a COPY of `ND-PLANC.IMG`
(`tools/image`), with BRF-LINKER C01 and, for LINKLOCK, the ND Linker B01 on the ND-5000
monitor. Every command below is in `tools/oracle/docfacts` and is repeated by `run-all.sh`
(it ends with one PASS line per fact; the last run had 21 PASS and no FAIL).

| # | Document and section | What it said | What the real tool did (command, output) | Verdict | Documents |
|---|---|---|---|---|---|
| 1 | `BRF-FILE-FORMAT.md` sections 5 and 9 fact 2; `BRF-GHIDRA-LOADER-HANDOFF.md` rule 2, 4b | checksum is the one's complement: sum + checksum = 177777 | BRF-LINKER C01, `LOAD HELLOA` (the real `HELLO.BRF`, stored word 134775, sum 043003): no message, the program runs (`HELLO, WORLD`). `LOAD HELLOB` (stored 134774, the one's complement): `Brl message: Chechsum error  MAIN.......473`. `LOAD HELLOC` (stored 134777): the same message. | verified by SINTRAN tool | changed (both) |
| 2 | `BRF-FILE-FORMAT.md` section 3 (PB); `BRF-GHIDRA-LOADER-HANDOFF.md` BEG row and `self.pb = self.clc` | a relative address is added to the load address of the unit's first word | BRF-LINKER C01 on hand-made units (`brfmake.py`): alone at L = 0, `LR 1, 2, 3, 0` give `0000 0001 0002 FFFF`, with LONGF and without it. Behind another unit (L = 8): `LR 1, 2, 3, 0` give `0008 0009 000A 0007`. At L = 8 also: `AFR 100,2` changed the second word (`2100`), `ARF 3,8` made the first word `100A` (= 1000 + 3 + 7), `SRL 6` put the next word at address 13. So the base is L - 1 for LR, AFR, ARF and SRL. | verified by SINTRAN tool for LR, AFR, ARF, SRL, with and without LONGF. Not run: ARR, INL, LC, LRP, LRD, and a unit written by MAC itself (the loader does not see who wrote it) | changed (both), the untested groups named in the text |
| 3 | `NRF-FILE-FORMAT.md` section 3, END row | checksum = two's complement of the sum of all bytes BEG to END | ND Linker B01 (nd500x) linked, each with no message: END with the plain sum (`12 01 63`), with its two's complement (`12 FE 9D`), with sum + 1, with NL = 0; and the real `PLANC-LIB-F00` module that defines `#FATA` with its right checksum, with the checksum + 1, and with one code byte changed (program byte 10H `4D` to `4C`) and the old checksum. The linker does not check the checksum at all, so it cannot say which form is right. | **not verified by a tool** | not changed |
| 4 | `NRF-FILE-FORMAT.md` section 3, AJS row | AJS may carry a symbol value | B01 (nd500x): `BEG, LDI 11, AJS 4 (61 04), LDI 22, END`: program bytes 4 to 9 = `11 00 00 00 00 22`. `AJS -2` (`61 FE`) after `LDI 11 12 13`, then `LDI 77`: bytes `11 77 13`. The same AJS followed by a symbolic field (`61 04 02 41 41`): ` *** ERROR - "4" in module AA is illegal control byte.` | verified by SINTRAN tool (nd500x) | changed |
| 5 | `NRF-FILE-FORMAT.md` section 3, LRF row | like REF if defined; if undefined, stores zero instead | B01 (nd500x), message `Please report to ND. PUT_NRF: LRF NRF contol group used`. Module 1 = `LDI 11, LRF BB, LDI 22`, module 2 = `LDI 55, DEF BB, LDI 66`: the LRF place holds `08 00 00 0B` after the second module, the same bytes as when module 1 uses `REF BB`. A name never defined (`tests/ndlink/order/N4A.NRF`): zeros in the place and `1 undefined entries`. | verified by SINTRAN tool (nd500x) | changed |
| 6 | `prog-fileformat.md` sections 1, 2, 2.1, 3.3, 4, 5 | the header is 7 words; word 6 (byte 0CH) is the data-bank-copy last address | BRF-LINKER C01 `PROGRAM-INFORMATION` prints words 2, 3 as `Program`, 4, 5 as `Data`, and **6, 7 as `Debug` first - last**. `XMSG-FIDO-L03.PROG` (words `0000 346C`): `Debug : 000000B - 032154B`. The same file with `346C` moved to byte 0CH and byte 0EH set to 0: `Debug : 032154B - 000000B`. A program the linker made with `DEBUG-MODE EXTENDED`: words 6, 7 = `0000 0002`. | verified by SINTRAN tool (position: word 7, byte 0EH, eight words). The NAME: the tool calls the part debug; that it is NRL's `*DATA-BANK-COPY` is not confirmed (NRL is not on the pack) | changed |
| 7 | `prog-fileformat.md` section 4.4 (and 3.3) | the rest of the 7000H-byte tail is zero padding | `COPY-PROGFILE XFIDO,XFIDOL,YES,NO` gives the same file byte for byte (290816 bytes: the bytes behind the stated length are copied with the page); with debug `NO` the copy is 79872 bytes and words 6, 7 are 0. In the file the linker made itself (`DEBUG-MODE EXTENDED`, 264192 bytes) the bytes at 40006H on are `0441 FFFF` and more: non-zero behind the 3 stated words. SINTRAN started four damaged copies of that program (words 6, 7 = 0; the part zeroed; the file cut at 40000H; word 7 = 077777): all printed `HELLO, WORLD`. | verified by SINTRAN tool: the bytes are not padding, the tools keep them, and the monitor does not need the part or the words to start a one-bank program. What the bytes are: not known | changed |
| a | `DOM-FILE-FORMAT.md` section 2, LINKLOCK | random lock value | ND Linker B01 on SINTRAN, `ND LINKER`, `OPEN-DOMAIN`, `LOAD AJSOK`, `CLOSE YES,NO`, three times from the same NRF (two runs): `09BA0000H`, `0A230000H`, `0ACF0000H`, and later `09C60000H`, `0A2D0000H`, `0ADC0000H`. In each run the three files differ in the LINKLOCK bytes only. Lower 16 bits 0 every time. (nd500x writes 0.) | verified by SINTRAN tool: changes at every link; lower 16 bits 0 | changed |
| b | `DOM-FILE-FORMAT.md` section 10, FLAGS | `F8H` "exactly matching" | B01 (nd500x), same NRF: no SET-TRAP-CONDITION gives FLAGS `F0H`; `SET-TRAP-CONDITION OWN,DISABLE,ALL` gives `F8H` (and 2000B bytes of trap area in the data segment). | verified by SINTRAN tool (nd500x) | changed (text added) |

## 2. How each check is made, and what was learned on the way

- **Bug 1.** `brfmake.py` writes HELLOB and HELLOC from the real `tests/nd100-golden/HELLO.BRF`
  (only the checksum word differs). The real linker is the judge: it accepts the two's
  complement and refuses both others. It still loads a unit with a wrong checksum after the
  message (the program ran), so the message is a warning.
- **Bug 2.** The units T2L, T2N, T3N, T4N are written group by group (`brfmake.py`, head comment).
  Nothing in them comes from PLANC. A first run showed both forms (with and without LONGF)
  give the same base, so the review's worry (units without LONGF could be different) is
  answered for the loader. MAC itself is not on the pack; no MAC-made object was run.
- **Bug 3.** Tried four ways (plain sum, two's complement, wrong, none) and a real library
  module with a damaged byte. B01 has no check, so a tool run cannot decide. The files of the
  review (22 of 22 END groups with a checksum are the plain sum) stay the only evidence, and the
  NDInsight row is left as it was.
- **Bugs 6 and 7.** The BRF-LINKER has no `DATA-BANK-COPY` command (`HELP` lists its commands; the
  command is NRL's, `ND-60.066.04`). What it has is `PROGRAM-INFORMATION` and `COPY-PROGFILE`,
  and both treat words 6 and 7 as the debug part. This is what the NDInsight text now says; the
  older name stays in brackets.
- **LINKLOCK.** Real SINTRAN needs the ND-500 swapper: user SYSTEM types `ND`, `START-SWAPPER`,
  then the work user runs `ND LINKER` (terminal type 2).
- **FLAGS.** The first try of `SET-TRAP-CONDITION` with a wrong parameter list made the linker
  read the following lines as answers; FLAGS then showed other values. The parameter list that
  works is the one of `LINKER-B01:HELP` (`OWN,DISABLE,ALL`).

## 3. Not checked with a tool, and why

- **Bug 3** (END checksum): B01 never checks it; PLANC-500 G writes NL = 0. No tool on the pack
  writes or reads a two-byte checksum.
- A **MAC-made unit**: no MAC assembler output and no NRL on the pack. The loader's rule is the
  same for units without LONGF.
- **ARR, INL, LC, LRP, LRD**: not built into a test unit. The NDInsight text says so.
- Whether the part at 40000H is what NRL's `*DATA-BANK-COPY` writes, and what a **two-bank**
  program with such a part needs: not run (NRL is not on the pack; `PLANC-2BANK-F00` with a
  one-bank object gives `Mixed one/two bank routines` and a one-bank file).
- What the **bytes behind the stated length** are, and where B01 takes the LINKLOCK from.

## 4. Changes made

NDInsight repository (nothing committed there; `SINTRAN/ND5000/ND5000-FAMILY-MODELS-REFERENCE.md`
was already modified before this work and was not touched):

- `SINTRAN/File-Formats/BRF-FILE-FORMAT.md` (bug 1, bug 2)
- `SINTRAN/File-Formats/BRF-GHIDRA-LOADER-HANDOFF.md` (bug 1, bug 2)
- `SINTRAN/File-Formats/NRF-FILE-FORMAT.md` (bug 4, bug 5)
- `SINTRAN/File-Formats/prog-fileformat.md` (bugs 6, 7)
- `SINTRAN/File-Formats/DOM-FILE-FORMAT.md` (unclear a, unclear b)

This repository:

- `docs/ndinsight-doc-fixes.md` (this file)
- `docs/be-nd100/brf-decoded.md` sections 3 and 5, `docs/be-nd100/byte-rules.md` section 4,
  `docs/ndlink/measurements.md` section 11: the results of these runs added
- `tools/oracle/docfacts/`: `run-all.sh` (the whole check), `nrfmake.py`, `nrfscan.py`,
  `nd500-fact.sh`, `brfmake.py`, `progvariants.py`, `nd100-fact.sh`, `steps-nd100-a.txt`,
  `steps-nd100-b.txt`, `steps-nd100-c.txt`, `verdicts.py`; and two one-time editors that made the
  document edits (`prog-doc-edit.py`, `repo-doc-edit.py`)

Work files and pack copies of the runs were deleted at the end.
