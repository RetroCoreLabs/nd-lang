# PLANC - user guide

PLANC is Norsk Data's high-level systems language, with real compilers for the ND-500 (PLANC-500 G, 1986) and the
ND-100 (PLANC-100 F). This repository has a new PLANC compiler, `planc`, with three back ends: ND-500, ND-100 and C for
the PC. It copies what the real compilers do, faults included, and writes down where that differs from the manual
(the reference manual is ND-60.117.5, "RM" below).

- To learn the language: [the PLANC tutorial](../tutorial/index.md), 21 chapters; every example was run through the
  real PLANC-500 G.
- The rules, row by row, from the manual, with what was measured: [spec/declarations.md](../spec/declarations.md),
  [spec/expressions-statements.md](../spec/expressions-statements.md),
  [spec/routines-modules-commands.md](../spec/routines-modules-commands.md).
- The tools: [planc](tool-planc.md), [planc-run](tool-planc-run.md), [ndlink](tool-ndlink.md),
  [lint and language server](tool-lint-lsp.md).

## A program

`tests/tutorial/ch01/T0101.PLNC`:

```text
MODULE hello
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','Hello, world!')
ENDROUTINE
ENDMODULE
```

A main program must set up its stack with `INISTACK` before anything else (tutorial chapter 1).

## Compile, link and run

| Machine | One command | The steps it does |
|---|---|---|
| PC | `planc-run --on host F.PLNC` | `planc --emit c` -> C compiler + `libplanc` -> run |
| ND-500 | `planc-run --on 500 F.PLNC` | `planc` -> `nd500-as -L` -> `ndlink -l PLANC-LIB.NRF` -> `nd500x` ([ND-500 assembly](lang-nd500-asm.md)) |
| ND-100 | `planc-run --on 100 F.PLNC` | `planc --target 100` -> `nd100-as -u` -> `aout2brf` -> real BRF-LINKER + PLANC-1BANK -> `nd100x` ([ND-100 assembly](lang-nd100-asm.md)) |

All three were run on 2026-12-12 with the program above and printed `Hello, world!`. What each machine needs:
[start here](index.md) section 2. Pictures of every path: [how-it-builds.md](../how-it-builds.md).

The PC program prints what the real ND-500 program prints, also where that is a fault of the real compiler: `planc
--emit c` runs the ND-500 back end first and carries its results over (`docs/host/register-memory-on-host.md`).

## The two machines differ

The same source can give other messages and other output on the ND-100 than on the ND-500. INTEGER is 16 bits on
the ND-100 and 32 bits on the ND-500; one-byte types take a whole word on the ND-100; errors and traps behave
differently. Measured side by side: [be-nd100/nd100-vs-nd500.md](../be-nd100/nd100-vs-nd500.md). Choose the machine
with `planc --target 100|500` (default 500); `$TARGET-MACHINE` in the source gives the same value.

## Things that surprise people

Each line is measured on the real compilers; the link is the evidence.

| What | Evidence |
|---|---|
| Without `INISTACK` the real compiler gives `INISTACK INVOCATION MISSING` twice and no summary line | [tutorial/new-findings.md](../tutorial/new-findings.md) B3 |
| `LINES COMPILED` is the number of lines in the file plus one | [tutorial/new-findings.md](../tutorial/new-findings.md) B12 |
| `AND` and `OR` in an `IF` skip their right operand when the left one decides | [tutorial/new-findings.md](../tutorial/new-findings.md) B4 |
| `2 + 3 twice show` is read as `2 + ((3 twice) show)`: an in-value call binds before `+` | [tutorial/new-findings.md](../tutorial/new-findings.md) B11 |
| The limit of a `FOR` that is a plain variable is read again every round (the manual says once). Ours copies this | [real-compiler-faults.md](../real-compiler-faults.md) 1.11 |
| After the fourth ILLEGAL CHARACTER in a row in a routine body PLANC-500 G prints nothing more. `planc` does the same by default; `planc --lint` and the editor do not | [measurements/recovery-2026-10-15.md](../measurements/recovery-2026-10-15.md) |
| On the ND-100 two exported names equal in their first 7 characters are bound to the first one by the loader. Ours refuses such a module | [real-compiler-faults.md](../real-compiler-faults.md) 2.25 |
| PLANC-100 F cuts a line of 151 characters or more and reads the rest as a new line; later line numbers are then one off | [real-compiler-faults.md](../real-compiler-faults.md) 3.21 |
| Several REAL literals and conversions come out wrong on the ND-500 (cut to 32 bits, 17 digits, wrong at the ends of the range) | [real-compiler-faults.md](../real-compiler-faults.md) 1.30 to 1.45 |
| No traps are enabled in a default-linked ND-500 program: divide by zero and overflow do nothing | [measurements/nd500-traps-2026-10-11.md](../measurements/nd500-traps-2026-10-11.md) |
| `$CONSTANT` and `$MACRO` live on into the next COMPILE in the real compilers; `planc` compiles one file per run | [BUGS.md](../BUGS.md) B24 |
| `x =: y` with two undeclared names gives six messages, two of them declaration messages (`IDENTIFIER ALREADY SPECIFIED/DECLARED "=:"`): ours, run 2026-12-12 | [tool-lint-lsp.md](tool-lint-lsp.md) |
| Some sources make the real compiler stop, trap or never finish | [real-compiler-faults.md](../real-compiler-faults.md) section 4 |

The full list of the real compilers' odd behaviour is [real-compiler-faults.md](../real-compiler-faults.md); open
defects of ours are [BUGS.md](../BUGS.md); what is not built yet is [PLAN.md](../PLAN.md). A construct `planc` cannot
compile is refused with a message that names it, never compiled to something else.

## Inline assembly, monitor calls, files

- `$*` lines of ND-500 or ND-100 assembly inside PLANC: tutorial chapter 20, and the measured forms in BUGS.md A1.
- `MONITOR_CALL`: tutorial chapter 18. On the ND-500 the program needs `MON-CALL-LIB-A00.NRF` linked before PLANC-LIB
  (`planc-run -l`); `planc -I DIR` must find `MON-CALL-NAMES.DATA` for a call by name.
- Files: tutorial chapter 19; nd500x against SINTRAN III: [real-compiler-faults.md](../real-compiler-faults.md) section 6.
