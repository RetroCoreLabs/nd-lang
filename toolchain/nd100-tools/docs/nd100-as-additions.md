# nd100-as: additions beyond the Portable Assembler Reference Manual

`as.pdf` (Anders Magnusson, version 1.0, 2024-11-22) describes the portable assembler that
nd100-as is built from. This page lists what was added to the ND-100 assembler after that, in the
RonnyA/norsk_data fork. The list is taken from the fork's commit log; the option letters, the directive table and the
`.include` lookup were read in the source (`as.c`, `aslex.l`, `directives.c`, `nd100.c`).

## Command line

| Option | What it does | Source |
|---|---|---|
| `-am` | Writes a `.map` file: one line per source line that makes code, with its address (added by Anders Magnusson 2025-04-20 on request). | `as.c` option `a`, letter `m` |
| `-ag` | Makes STABS debug lines on its own (file name and line numbers) so a debugger can show the source of hand-written assembly. Not done when the compiler already wrote its own debug lines. | `as.c` option `a`, letter `g` |
| program name | The binary is called `nd100-as` (was `as`). `make install` / `make uninstall` exist. | `Makefile` |

## Directives

| Directive | What it does |
|---|---|
| `.include "file"` | Reads another file in place, for shared `.set` constants. The name is tried as given first, then next to the including file. |
| `.local name` | Makes a symbol local; honoured also when a later `.comm` declares it. |
| `.comm name,size` / `.lcomm name,size` | Common and local common blocks; `.comm` gets the right symbol type. |
| `.file "name"` | Records the source file name in the object file. It does not restart the line count of the assembly file. |
| `.entry name` | The entry point, written as the ND tools write it. |
| `.stabs`, `.stabn`, `.stabd` | Debug lines (Anders Magnusson 2025-05-13). |

## Instructions and syntax

- `MON n` (the SINTRAN monitor call) and `*` as a name for the current address.
- `HALT`, `CM2`, `REXO`; `REXP` spelling fixed.
- `SKP` takes an optional `if` word for reading: `skp if a eql d`.
- `MOVEW` mode 010 (physical to physical copy).
- `TRR`, `TRA`, `MCL`, `MST` take their register operand.
- `SHR n`, `CM2` and quoted symbol names as the ND tools write them.
- `BANC` is 0177000 (it was given the word of `BAND`, 0177200). The opcode table `instr.h` is
  made from `nd100-instr.awk`.
- `MIN` is a skip instruction: no literal pool is put where the skip lands, and no pool is forced
  out straight after a skip.

## Object file

- Local labels (`L...`) are left out of the symbol table.
- `.word sym` in the data segment gets a relocation entry.
- A text, data or bss relocation no longer carries a symbol number.
- `.byte` written at the right file position; size checks for word-addressed targets.

## Tests

`tests/run_tests.sh` assembles each `tests/*.asm` and compares the output with `tests/expected/`.
