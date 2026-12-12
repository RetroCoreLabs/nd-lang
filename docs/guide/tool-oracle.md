# The oracle scripts: the real compilers in the emulators

The real Norsk Data compilers, assemblers and linkers run inside `nd500x` and `nd100x`, and our output is compared
with theirs. The scripts are in `tools/oracle/`; their own guides are [tools/oracle/README.md](../../tools/oracle/README.md)
(ND-500) and [tools/oracle/README-ND100.md](../../tools/oracle/README-ND100.md) (ND-100). They run on Linux or WSL.
They need files that are not in this repository; the list is in [setup-new-machine.md](../setup-new-machine.md)
section 3.

| Script | Runs | Writes |
|---|---|---|
| `planc500-oracle.sh SRC [OUT]` | PLANC-500 G, ND Linker B01, the program, in nd500x | `diagnostics.txt`, `NAME.LIST`, `NAME.NRF`, `NAME.DOM`, `output.txt`, `summary.txt` |
| `run-probes.sh FILES...` | the above for each file | `NAME.diag`, `NAME.out` beside each source (the golden files) |
| `planc100-oracle.sh SRC [OUT]`, `--batch OUTROOT SRC...` | PLANC-100 F, BRF-LINKER, PLANC-1BANK, the program, in nd100x | `NAME.LIST`, `NAME.BRF`, `NAME.PROG`, `NAME.CODE`, `output.txt`, `summary.txt` |
| `run-probes100.sh FILES...` | the above in one run | `NAME.diag`, `NAME.out` |
| `npl-oracle.sh SRC [OUT]`, `--batch` | NPL-1896D under SINTRAN on nd100x | `NAME.MAC`, `NAME.LIST`, `compile.log`, `status` |
| `run-probes-npl.sh` | the above for many files | golden files of the NPL probes |
| `asm500-oracle.sh SRC.SYMB OUTDIR` | the real ND-500 Assembler 2.15 in nd100x shell mode | `NAME.LIST`, `NAME.NRF`, `console.txt` |

## Run on 2026-12-12

```bash
SINTRAN_ROOT=~/npc-oracle-root tools/oracle/planc500-oracle.sh HELLO.PLNC /tmp/o5
# compiler: ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
# compile: ok
# link: ok
# run: ok (431 instructions)

tools/oracle/planc100-oracle.sh HELLO.PLNC /tmp/o1
# summary.txt: compile: ok / load: ok / run: ok / time: 4 s for this source; shell lane, no boot / lane: shell
```

Both `output.txt` files held `Hello, world!`. The ND-500 script needs `ndparity` from ndmonlib
(`~/repos/ndmonlib/build/bin/ndparity`, or `NDPARITY`), which was there. `npl-oracle.sh` and `asm500-oracle.sh` were
**not run here** (`asm500-oracle.sh` needs `ASSEMBLER500_PROG`, the 2.15 program file, which is not in this repository).

## Traps (from the two READMEs)

- PLANC-500 G: `COMPILE X,X,X` writes the listing over the source; the script always names `X:LIST` and `X:NRF`.
  `OBLIST ON` is INVALID COMMAND; use `OPTION OBLIST ON` or `$OPTION OBLIST ON`. The summary line is printed twice.
- Sources need CR LF line ends on the ND side; the scripts convert them.
- The listing prints code for a line after later source lines; sort on the line number column.
- Every run works in a private SINTRAN root made fresh and removed after, so a file one probe writes is gone for the
  next (`ORACLE_WORK` says where; `ORACLE_PERSISTENT_ROOT=1` for the old behaviour).
- ND-100: shell mode (no SINTRAN boot) is the default since 2026-12-11; an item on `tools/oracle/shell-not-trusted.txt`
  or one that fails in the shell runs again on a booted SINTRAN. `ORACLE_SHELL=0` runs on SINTRAN only.
- Many runs at once: each needs its own output folder ([tools/oracle/README.md](../../tools/oracle/README.md), "Lane 2
  scripted").

## All the checks at once

`tools/run-gates.sh [--nd100] [BUILD_DIR]` builds and runs every gate. Exit 0 all passed, 1 a failure, 2 something
NOT RUN, 3 the build failed. A gate whose files are missing says NOT RUN, never passed. Run `ctest` with `</dev/null`
(an old `nd500-as` waits on its input). Not run for this guide.
