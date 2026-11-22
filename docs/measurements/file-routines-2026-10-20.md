# The file standard routines on the ND-500: what the real PLANC-500 G writes

Measured 2026-10-20 on the real PLANC-500 G, the real ND Linker B01 and the real `PLANC-LIB` under nd500x
(`tools/oracle/run-probes.sh`). Eleven probes in `tests/oracle/file` (`FI01` to `FI11`; each has `NAME.PLNC`,
`NAME.diag`, `NAME.out`; the real object and listing are `tests/bytes/golden/NAME.NRF` and `.LIST`; the real
domain is `tests/ndlink/whole/NAME.packed`). All compile with 0 diagnostics. Built from this: `lower_file_call`
in `src/fe/lower.c` and one copy-back case in `src/be-nd500/regs.inc`. Open parts: `BUGS.md` B10.

Every one of these is an ordinary call (frame from `R := B.10B:S`, parameters from `R.24B:S`, an array as its
12-byte descriptor, the in-value in W1, `CALL`, `IF K RET`, the out-value in W1). The routine is a `REF` to a
PLANC-LIB name. Nothing else is special.

| Source | Library routine | Parameters | Probe |
|---|---|---|---|
| `OPEN(f,'R','T19DATA','DATA')` | `#OPFI` | `f` is WRITE at R.24B (nothing stored before the call; `W MOVE R.24B:S,f` after `IF K RET`); three descriptors at R.30B, R.44B, R.60B (`BY BMOVE` of the 12-byte constant descriptors, or of the BYTES variables) | FI01, FI08 |
| `OPEN(h,...)` with an INTEGER2 `h` | `#OPFI` | the copy back is `W HCONV R.24B:S,h` | FI11 |
| `OPEN(fa(2),...)` | `#OPFI` | the copy back goes through the index register (`W MOVE R.24B:S,fa(W2)`) | FI08 |
| `CLOSE(f)` | `#CLFI` | `f` by value at R.24B; a constant is `W MOVE 5B,R.24B:S`; an INTEGER2 is widened (`H WCONV`) first; an array element is `W MOVE fa(W1),R.24B:S` | FI02, FI07 |
| `FILESIZE(f) =: n` | `#FILO` | `f` at R.24B; the size in W1 (four bytes); a bare `FILESIZE(f)` and `FILESIZE(f) + 1` are the same call | FI03, FI10 |
| `n BLOCKSIZE(f)` | `#BLACK` | `f` at R.24B stored first, then `W1 := n` (the in-value), then `CALL` | FI04, FI10 |
| `OUTPUT(f,rec,arr) =: n` | `#UTFI` | `f` at R.24B, the record number at R.30B (`W MOVE 2B,R.30B:S` or `W1 =: R.30B:S` for an expression), the descriptor at R.34B; the count in W1 | FI05, FI09 |
| `INPUT(f,rec,arr) =: n` | `#INFI` | the same | FI06, FI09 |

The statement forms `OUTPUT(f,k,rec)` and `INPUT(f,k,rec)` without `=:` are the same calls without the `W1 =:`
(FI09). The record number of FI09 `r2` is `k * 16`, worked out into W1 and stored with `W1 =: R.30B:S`.

## What is built, what is refused

Built: all of the table. Our objects equal the real ones in all eleven probes (`bytes_nd500`), the domains too
(`domains_nd500`, `domains_nd500_via_nrf`, `ndlink_oracle`), and `ch19/T1901` to `T1904` print on nd500x what the
real program prints (`tutorial_nd500`).

Refused by name, not measured: a file number of OPEN that is not a data-element of four bytes or an INTEGER2
data-element of the module; on the ND-100 FILESIZE, BLOCKSIZE and the random OUTPUT / INPUT (section ND-100); the host back end (`not compiled yet: the file standard routines on
the host back end (BUGS.md B10)`).

## nd500x against SINTRAN III

`T1905` (FILESIZE after random writes: 2048 on nd500x, 1040 on SINTRAN III) and `T1907` (CLOSE of a number never
opened: code 90 on nd500x, no error on SINTRAN III) print different text on the two lanes although the object is the
same. They stay in `tests/tutorial/OPEN` with that cause; `docs/real-compiler-faults.md` section 6, `BUGS.md` B10
part 2. nd500x was not changed.

## ND-100: OPEN and CLOSE on PLANC-100 F (measured 2026-11-22)

Two probes run through the real PLANC-100 F, the real BRF-LINKER and PLANC-1BANK under SINTRAN III on nd100x
(`tools/oracle/run-probes100.sh`): `tests/oracle100/FO1` (the program of `ch19/T1901F`, loaded with
`MON-CALL-1B-A00` for its `CreateFile`; it prints `T1901F.out`) and `FO2` (OPEN and CLOSE in routines of their
own). The real objects and program files are `tests/nd100-golden/FO1.*`, `FO2.*`. Both compile with 0
diagnostics. Read from the real code listing of FO2 (octal word addresses of the linker's listing):

| Source | Library routine | What the real code does | Words |
|---|---|---|---|
| `OPEN(f,'W','FO2DATA','DATA')` | `5OPFI` | an ordinary call: nothing stored for the WRITE `f`; the three texts as descriptors (`SAA 0 ; SWAP CLD SA DD ; LDT * ; STF ,X 7`, then `,X 12`, `,X 15`); `JPL I (5OPFI ; JPL I (5ERET`; then `LDX ,B -176 ; LDA ,X 6 ; STA I f` | 470-514 |
| `OPEN(fa(2),'R',nm,'DATA')` | `5OPFI` | the BYTES variable as its descriptor (`SAA 7 ; COPY SA DD ; SAA 1 ; LDT * ; STF ,X 12`); the copy back `SAX 2 ; STA ,X I fa` | 535-563 |
| `CLOSE(f)` | `5CLFI` | `LDA I f ; LDX ,B -176 ; STA ,X 6 ; JPL I (5CLFI ; JPL I (5ERET` | 601-607 |
| `CLOSE(fa(2))` | `5CLFI` | `SAX 2 ; LDA ,X I fa`, then the same | 617-626 |
| `CLOSE(77)` | `5CLFI` | `SAA 115` (77 decimal), then the same | 636-644 |

So on the ND-100 the library name is the PLANC-LIB name with `5` for `#`, and the call is laid out like any
other. Built in `lower_file_call` (`src/fe/lower.c`; the routine is marked `library`, `src/ir/ir.h`) and
`routine_word` (`src/be-nd100/emit100_routines.inc`). `e2e_nd100`: FO1 and FO2 are the real object and program
file, byte for byte, and print the same. FILESIZE, BLOCKSIZE and OUTPUT / INPUT with a record number were not
run on PLANC-100 F and stay refused there by name. Nothing odd was seen in the real compiler for these.
