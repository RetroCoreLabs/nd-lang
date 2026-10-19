# ndlink: the open points N1, N2, N5 to N8, N10 to N12 and the long names of A11, measured

Measured 2026-10-19 on the real ND Linker B01 under nd500x, with NRF files written byte by byte
(`tests/ndlink/order/make-f-cases.py`). The facts are in `docs/ndlink/measurements.md` section 14;
the entries are in `docs/BUGS.md` under the same numbers. The real domain files (128 new ones, each
packed whole by `tools/oracle/pack-order-case.sh NAME`) are `tests/ndlink/order/*.packed`; the line
for each is in `tests/ndlink/order/LIST` and `tests/bytes/DOMAINS` (all `notours`: there is no PLANC
source for a hand-made module).

## Method

For every point a small file was made, typed to the real linker (`OPEN-DOMAIN`, `LOAD`,
`SPECIAL-LOAD ... LIBRARY`, `CLOSE YES,NO`), and `ndlink` was run on the same files; the two
domain files were compared byte for byte (`cmp -l`). Where the first try did not agree, the
difference was read in the header, the link information or the segment and the next file was made
to ask exactly that. Built: only what the files showed. Where a file showed something that is not
understood, `ndlink` refuses it by name and the file is kept.

## Numbers

| | before | after |
|---|---|---|
| `ndlink_oracle`, links of `tests/ndlink/order` | 292 of 292 | 420 of 420 |
| `ndlink_unit` | 74 cases | 74 cases |
| `planc_unit_tests` | 204 | 204 |
| `ndlink_long_names` (new) | - | passes (8 names) |

## Built

- N8 without a vector (the end of the file ends the module, 1EH names stay, no checksum); a BEG
  inside a module; groups behind an END (program mode); a LIB with no DEF is no stop.
- N2 REP 0 (zero times, count unsigned). N5 bytes over a waiting place; the definition adds. N6/N7
  two symbol tables and the ignored redefinition with its warning. N10 MACHINE and OSID bytes.
  N11 library modules with no LIB group. N12 bytes above the load address, size 0 for a program
  segment never loaded upon, the trap area zeroing. N1 MIS ADD/SUB/MUL/DIV with the OPER field of the
  table entry. A11 names of 16 to 70 letters in the printed list.

## Refused by name, with the file kept

- groups behind the END of a module in data mode (`G1`), a machine byte 32 to 63 (`N10V44`),
  MIS before a reference with NL 1 to 3 (`N1N`), division by 0 (`N1J`).

## Odd things the real linker does (also in `docs/real-compiler-faults.md` section 5)

- BEG inside a module, a module with no END and groups behind an END are all accepted; the manual says no.
- LDN with a two-byte count loads nothing (`BUGS.md` N19b).
- Every LRF prints `Please report to ND. PUT_NRF: LRF NRF contol group used .` (the first run of N4
  missed it; `ndlink` prints it now).
- APPEND-DOMAIN takes the name without quotes; a second session gives the same domain as one session
  but for FLAGS F8H (`BUGS.md` A11).

## Not measured

APPEND-DOMAIN for more than the one case; a last group MIS at the end of a file; a module left out
of a library with a BEG machine byte; what "pppp" stands for.
