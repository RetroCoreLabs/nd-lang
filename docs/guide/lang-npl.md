# NPL (NORD PL) - user guide

NPL is the language SINTRAN III is written in: close to the ND-100, with the registers A, D, T, X, B as names and MAC
lines mixed in. The real compiler, NPL-1896D, writes MAC assembly text; `npl` writes the same bytes (1475 of 1475 test
programs on 2026-12-12) and the 45 SINTRAN units of s3vs-4 (README "Status").

- To learn the language: [the NPL tutorial](../tutorial-npl/index.md), 17 chapters, every example checked against the
  real compiler by the test `npl_tutorial`.
- The language construct by construct, with sources: [npl/language.md](../npl/language.md). The manual is the NORD PL
  User's Guide ND-60.047.03.
- The tools: [npl](tool-npl.md), [mac](tool-mac.md), [the debuggers](tool-debugger.md).

## From source to running code

```mermaid
flowchart LR
  A[NAME.npl] -->|npl| B[NAME.mac]
  A -->|npl --map| M[NAME.map]
  B -->|mac -B| C[NAME.BRF object]
  B -->|mac -b -e ENTRY| D[NAME.bpun boot tape]
  M -->|mac -S -n| S[NAME.srcmap]
  D -->|nd100x --boot=bpun| E[runs on bare nd100x]
```

Run 2026-12-12:

```bash
npl --map=s.map s.npl s.mac
mac -B S.BRF -L s.lst -u s.mac
mac -b s.bpun -e S -S s.srcmap -n s.npl s.map s.mac
nd100x --boot=bpun --image=s.bpun
```

A program on the boot tape runs on a bare machine, with no SINTRAN under it: it has no monitor calls, and `MON 0`
does not end it (measured: still running after 10 s). To see what it does, use the debugger: F5 in VS Code
([debugger](tool-debugger.md)).

## A routine

```text
SUBR S
INTEGER V
S: A:=5
RBUS
```

`SUBR S` writes nothing; the label `S:` makes the entry (`S=*` in MAC). `RBUS` ends the routine in the source but
writes no return: a routine returns only through `EXIT` (tutorial chapter 1). Variables and code share one stream,
so a program must be started at its entry label (`mac -e S`), not at its first word.

## Things that surprise people

The tutorial gathers them in [chapter 16, the traps in one place](../tutorial-npl/16-traps.md); each one there has its
example and the real compiler's output.

| What | Evidence |
|---|---|
| A statement that starts with a variable loads it first: `V:=A` gives `LDA V` and stores nothing, with 0 errors (run again 2026-12-12) | tutorial 16 section 1; [real-compiler-faults.md](../real-compiler-faults.md) 1.26 |
| `EXIT` leaves the routine, not the loop | tutorial 16 section 2 |
| Names are cut at five characters | tutorial 16 section 3 |
| Numbers are octal unless you say otherwise; `FOR X:=0 STEP 2 TO 10` stops at 10 octal, which is 8 | tutorial 16 section 4; [tutorial chapter 7](../tutorial-npl/07-loops.md) |
| A bare `0` is a register | tutorial 16 section 5 |
| Operators have no priority: left to right | tutorial 16 section 6 |
| No bounds checks; an array size is a number like any other | tutorial 16 section 7 |
| There is no "undefined" message: `A:=UNDEF` gives `ERROR, ILL. OPERATION  -UNDEF-` | tutorial 16 section 8 |
| A quoted name is an address | tutorial 16 section 9 |
| The classic message line number is one more than the source line | [tutorial index](../tutorial-npl/index.md) |
| Lines starting with `*`, and blocks between `@MAC` and `@`, are copied to the MAC text unchecked | [tutorial chapter 12](../tutorial-npl/12-mac-inside-npl.md) |
| After an error, `npl` does not copy what the real compiler goes on to print (owner decision 2026-10-14) | [npl/plan.md](../npl/plan.md) |

## More

- Messages and their codes: [npl/diagnostics.md](../npl/diagnostics.md); `npl --list-errors` prints the table.
- How the real compiler was read: [npl/compiler-internals.md](../npl/compiler-internals.md),
  [npl/reverse-npl.md](../npl/reverse-npl.md).
- The format of the MAC text: [npl/text-format.md](../npl/text-format.md).
- The real compiler on the oracle: `tools/oracle/npl-oracle.sh` ([oracle](tool-oracle.md)).
