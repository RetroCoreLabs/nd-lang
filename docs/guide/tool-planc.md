# planc - the PLANC compiler

`planc` reads one PLANC source and writes assembly text for the ND-500 (`nd500-as`), the ND-100 (`nd100-as`), or C for
the PC. It never writes an object file: the assembler does that. Source of the options: the head comment of
`src/planc/driver/planc.c`.

```text
planc [-I DIR]... [--target 100|500] [--emit c|nd500 [--no-main]] [--max-illegal-characters N]
      [-g] [--counts] SOURCE.PLNC -o OUT
planc --lint ...     the linter          (tool-lint-lsp.md)
planc --lsp          the language server (tool-lint-lsp.md)
planc --grammar      the words of the language as JSON, for editor colouring
```

`--lsp`, `--lint` and `--grammar` must be the first argument.

## Examples (run 2026-12-12)

```bash
planc hello.PLNC -o hello.s                     # ND-500 assembly (the default target)
planc --target 100 hello.PLNC -o hello.100.s    # ND-100 assembly
planc --emit c hello.PLNC -o hello.c            # C for the PC
planc --counts hello.PLNC -o hello.s            # prints: planc-counts errors=0 warnings=0
```

`hello.PLNC` is `tests/tutorial/ch01/T0101.PLNC`. The next steps (assemble, link, run) are in
[ND-500 assembly](lang-nd500-asm.md), [ND-100 assembly](lang-nd100-asm.md), or done for you by
[planc-run](tool-planc-run.md).

## Options

| Option | What it does |
|---|---|
| `-o OUT` | the file to write. Required. Not left behind when the compile fails |
| `--target 100\|500` | the machine; default 500. Also what `$TARGET-MACHINE` gives in the source. 100 uses the ND-100's sizes (INTEGER is 16 bits) |
| `--emit c` | C text for the PC (`src/planc/be-c`). Refused with `--target 100`: the PC back end has the ND-500 sizes. `--emit nd500` is the default and may be written out |
| `--no-main` | with `--emit c`: the PROGRAM of this unit gets no `main()`; for a unit linked after the program's first one |
| `-g` | line information: `.stabd` lines for nd500-as, `.stabn`/`.stabs` for nd100-as, `#line` for C. Needed by the debuggers |
| `-I DIR` | a folder for `$INCLUDE`; may be repeated, tried in order. `DIR` may be a plain folder or a SINTRAN root with one folder per user. `(TCP-IP)SLIB:IMPT` is looked for as `DIR/TCP-IP/SLIB.IMPT`, then `DIR/SLIB.IMPT`; a name with no type gets `.SYMB`. A `MONITOR_CALL` by name reads `DIR/SYSTEM/MON-CALL-NAMES.DATA` or `DIR/MON-CALL-NAMES.DATA` |
| `--max-illegal-characters N` | 0: print every message. Anything else (and the default): go quiet in a routine body after the fourth ILLEGAL CHARACTER in a row, as PLANC-500 G does (`docs/measurements/recovery-2026-10-15.md`). N is not a count |
| `--counts` | after the compile, one line on standard output: `planc-counts errors=E warnings=W`. E is 0 exactly when the exit status is 0. For build scripts: decide on these numbers, not on message text |
| `--order-shadow` | internal: runs a second check of the declaration order beside the parser (`src/planc/driver/planc.c`). Not for users |

## Messages and exit status

Each message goes to standard error as `FILE:LINE: TEXT`, with the text of the real compiler where it has one:

```text
$ planc --counts bad.PLNC -o bad.s
bad.PLNC:5: NOT PREVIOUSLY DECLARED "X"
bad.PLNC:5: EXPECTS ":" ILLEGAL SYNTAX "=:"
...
planc-counts errors=4 warnings=2
```

Exit status 0: the text was written. 1: an error in the source, a construct the back end does not compile yet (the
message names it, for example `planc: the ND-100 back end does not compile this yet: REASON`), or a file that could
not be read or written. `planc --lint` gives the same messages with a column and an id; see
[lint and language servers](tool-lint-lsp.md).

## Things to know

- **A construct that is not built is refused by name**, never compiled to something else. The list of what is open is
  [PLAN.md](../PLAN.md) and [BUGS.md](../BUGS.md).
- **`--emit c` runs the ND-500 back end first** and refuses the program when that back end refuses it: the PC program
  prints what the real ND-500 program prints, faults included (`src/planc/driver/planc.c`, `docs/host/register-memory-on-host.md`).
- **One file per run.** The real compilers keep `$CONSTANT` and `$MACRO` from one COMPILE to the next; ours does not
  (BUGS.md B24).
