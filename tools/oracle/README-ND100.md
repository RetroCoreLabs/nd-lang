# The ND-100 oracle: the real PLANC-100 tool chain, scripted

`planc100-oracle.sh` runs PLANC sources through the **real** PLANC-100 compiler (version F), the
**real** BRF-LINKER C01 and the **real** `PLANC-1BANK` library, inside SINTRAN III booted in the
nd100x emulator, and collects what came out. It is the twin of `planc500-oracle.sh`
(`README.md`); the new compiler's ND-100 back end is checked against it.

| what | file in the output directory | compared with |
|---|---|---|
| diagnostics | `diagnostics.txt` | our front end's messages for the ND-100 target |
| listing | `NAME.LIST` (source with line numbers, messages under their lines) | - |
| generated code | `NAME.CODE` (the linker's `LIST-BRF-CODE` of the object: every BRF group, every word as an instruction) | our ND-100 back end's assembly |
| object | `NAME.BRF` | what our tool chain writes |
| program | `NAME.PROG` | what our tool chain writes |
| program output | `output.txt` | the same program built by us |

Also written: `compile.log`, `load.log`, `run.log` (console text of each stage), `summary.txt`
(one line per stage and the times), `status` (0 or 1), `NAME.PLNC` (the source as compiled).

The real tools are the oracle for *agreement*, not the specification. Where PLANC-100 and
PLANC-500 answer the same source differently, `docs/be-nd100/nd100-vs-nd500.md` lists it.

## Running it

On the WSL side, from the repository root:

```
tools/oracle/planc100-oracle.sh tests/oracle100/HELLO.PLNC            # one source, 14 s
tools/oracle/planc100-oracle.sh --batch OUTROOT A.PLNC B.PLNC ...     # one boot for all
tools/oracle/run-probes100.sh tests/oracle100/*.PLNC                  # golden files
```

A program of several modules is ONE argument, its files joined with `+`, the module with
the main program first: `MA1.PLNC+MA2.PLNC` (or `OMA1.BRF+OMA2.BRF`). Each file is
compiled on its own, the linker loads them in that order and then the library; the
program, the golden files and the output directory have the name of the first, and
every module's `NAME.LIST`, `NAME.BRF` and `NAME.CODE` lie in that directory.
`ORACLE_NO_LISTS=1` leaves out the map of defined entries and `NAME.CODE`: a load then
takes about 2 s in place of 4 (the gate `e2e_nd100` runs that way).

`run-probes100.sh` runs all its files in one boot and writes `NAME.diag` (the compiler's
message lines up to the summary line) and `NAME.out` (program output, only if it compiled,
loaded and ran) beside each probe. Ten probes take about a minute.

Defaults: nd100x at `~/repos/nd100x/build/bin/nd100x`, `ndtool` on the PATH, pack image
`~/repos/nd100x/BIGDISK0-K-100.IMG`, work directory `~/npc-nd100-oracle`, output under
`./oracle-out/nd100/<NAME>/`. Every one has a variable; the list is at the top of
`planc100-oracle.sh` (`ND100X`, `NDTOOL`, `ND100_IMAGE`, `ND100_WORK`, `ND100_USER`,
`ND100_PASSWORD`, `ND100_PLANC`, `ND100_LINKER`, `ND100_PLANC_LIB`, `ND100_BOOT_TIMEOUT`,
`ND100_BOOT_MARK`, `ORACLE_TIMEOUT`, `ORACLE_INPUT`, `ND100_KEEP`).

## The shell lane: no SINTRAN boot (the default; `ORACLE_SHELL=0` turns it off)

`tools/oracle/planc100-oracle.sh ...` (and `run-probes100.sh`, which calls it) by default
runs the same compiler, linker and programs in `nd100x --shell`: no boot, ndmonlib answers the
monitor calls (`tools/oracle/shell100.py`). Same result files, plus `lane: shell` in `summary.txt`.
An item falls back to the SINTRAN lane, all of them in one boot at the end, when nd100x stopped on
anything but MON 0B, did not come back in `ORACLE_TIMEOUT`, or the item is on
`tools/oracle/shell-not-trusted.txt`; each fallback is a line of `shell-fallback.tsv` (probe, step,
call, call name, nd100x's stop text, shell result against SINTRAN result) for the sintranx session.
`--recheck-shell OUTROOT [files]` runs items on both lanes and prints `equal` / `differs`; a line
leaves the not-trusted list only when it is equal. `e2e_nd100` uses it too and runs a probe that
fails in the shell again on SINTRAN before it reports it.

**On by default** (the owner's decision, 2026-12-11). An item on `shell-not-trusted.txt` always
runs on SINTRAN as well, and the SINTRAN result is the one written, so `run-probes100.sh` writes
SINTRAN's `.diag` / `.out` for it (DT01-DT03: the date differs by design). To run on SINTRAN only:
`ORACLE_SHELL=0` for `planc100-oracle.sh` and `run-probes100.sh`, `E2E100_SHELL=0` for
`e2e_nd100`. Measurements and times: `docs/measurements/shell-mode-oracle-2026-12-11.md`
sections 6, 7 and 9.

## A source with `$INCLUDE` files, and a program that needs more libraries

- **`ORACLE_INCLUDE`** - directories, separated by `:`, where the `$INCLUDE` files of the
  sources are looked for when the pack does not hold them. The script reads every
  source for `$INCLUDE` lines (and the files those name) and, for each name: if the file
  is on the pack copy under the user the source writes, under the user who compiles or
  under SYSTEM, it is left alone (measured: a name without a user is found under
  SYSTEM - `XMP-B02:DEFS`, `XMP-B02:IMPT` and `SCREEN:SYMB` lie there on the default pack);
  else it is looked for the way our compiler's `-I` does (`DIR/NAME.TYPE`, then
  `DIR/SYSTEM/NAME.TYPE`; the type is SYMB when none is written) and put on the copy
  with CR LF and even parity. What was done is in `includes.txt` of the output
  directory. A name found nowhere is only noted there: the compiler gives its message.
- **`ORACLE_PUT`** - files put on the pack copy exactly where they are named, before any `$INCLUDE`
  is looked for: `USER/NAME:TYPE=HOSTFILE`, separated by blanks. Each user named gets one more object
  block and the compiling user as a friend (SYSTEM of the default pack holds 253 of the 256 files a block
  allows; another user's file can be read only by a friend). Made for `tests/oracle-include/gen.sh`.
- **`ORACLE_LIBS`** - libraries loaded in library mode in front of the runtime, separated
  by blanks, in the order the program's build file loads them. They must be on the
  pack. The chat server: `ORACLE_LIBS="XMP-100-1-B02 MON-CALL-1B-A00"`.
- **`ORACLE_NO_RUN=1`** - the program is built and not started (one that waits for a
  terminal or for another program).
- `Brl message: Redefinition. First applies NAME` is no failed load (the chat client's
  own build has it for `VTI4DDB`); the names are kept in `redefined.txt`.

The real objects of the twelve chat sources in `tests/nd100-golden` were made this way,
each program as its `MODE` file in the NDInsight repository loads it.

**The pack image is only read.** Each run copies it into `~/npc-nd100-oracle/run.<pid>/`,
adds a user `NPC` to the copy, works there and deletes the directory at the end
(`ND100_KEEP=1` keeps it, with the raw `session.log`). The emulator is started once per run,
its PID is recorded, and it is stopped by that PID.

Exit status of the single form: 0 = 0 diagnostics, a `:PROG` was produced, and SINTRAN's prompt
came back after the program was started; 1 = anything else, `summary.txt` says which stage;
2 = the harness itself failed (no binary, no image, no boot, no log in). The batch form exits 0
only if every source got 0.

## Things that look like faults and are not

All measured 2026-10-12; `docs/be-nd100/oracle-findings.md` has the evidence.

- **PLANC-100 has no code listing.** There is no `OBLIST`; `OPTION` knows `SQUEEZE`,
  `ARRAY-INDEX-CHECK` and `BOOLEAN2-ENUMERATION2`. The generated code is read out of the BRF by
  the linker (`LIST-BRF-CODE NAME,,,"NAME:CODE"`). That listing has no source line numbers,
  and it prints data words as instructions too.
- **Do not build as user SYSTEM.** SYSTEM on this pack is at its file limit: `ATTEMPT TO
  CREATE TOO MANY FILES`. The oracle builds as its own user.
- **A new user may have 256 files, and a load leaves about six.** With more than 42 sources
  in one boot the linker said `ATTEMPT TO CREATE TOO MANY FILES` and then `Brl message: No
  program-file specified` for every later one. The script gives its user all 16 object
  blocks (`ndtool --giveobjblocks`, 4096 files).
- **At most 256 files can be put on the pack copy for one boot.** The 257th file `ndtool`
  puts for the oracle's user is not found by SINTRAN: the linker says `NO SUCH FILE
  NAME` to its `LOAD` (measured 2026-10-13 with 428 objects in one boot: the first 256
  loaded, none behind them). The script refuses more than 256 by name; the gate
  `e2e_nd100` runs a long list in several boots. Why SINTRAN does not see them was not
  looked into (the user has all 16 object blocks; the files SINTRAN makes itself behind
  the 256th are fine).
- **The boot is not over when the console goes quiet.** The pack's start-up job is silent for
  seconds and then prints more. A log in during the gap loses the next command. The script
  waits for the start-up job's last line (`ND100_BOOT_MARK`).
- **Source files need CR LF and even parity.** Without parity the summary line says
  `(PARITY ERRORS)`; with LF only the compiler counts one line more.
- **The summary line appears twice**, and `LINE:    100` with a bare carriage return is printed
  every 100 lines; in a raw log it sticks to the front of the next line.
- **The compiler can leave or hang on a bad source.** `KW16` ends with ` - ASSERT VIOLATION AT
  136747B` and no summary line; `BE34` prints two errors and never finishes. Both are reported
  as a failed compile, and the batch goes on.
- **"run: ok" means the prompt came back.** A program that the PLANC runtime ends with `NO
  ROUTINEERROR HANDLER, ERRETURN=000007B` (`BE04`) still counts as run; the message is in
  `output.txt`.
- **An undefined entry still gives a `:PROG`.** `LIST-ENTRIES-UNDEFINED` prints `NAME....addr U`
  and `EXIT` says `Brl message: Undefined entries`. The oracle calls that a failed load.
- **INTEGER is 16 bits, and a constant that does not fit is cut to 16 bits without a
  message.** `100000 =: k` compiles with 0 diagnostics and stores -31072.
- **A program with no output still gives one empty line** in `output.txt`, as on the ND-500.

## An object of our own: NAME.BRF in place of a source

A file whose name ends in `.BRF` is taken as an object that is already there: it is put on
the pack copy as it is (no parity), PLANC-100 is not run for it, and the load and run
stages are the same. `summary.txt` then starts with `object: given as a BRF file`. This is
how the test `e2e_nd100` loads what our compiler made with the real BRF-LINKER, beside the
real compiler's object, in one boot:

```
tools/oracle/planc100-oracle.sh --batch OUTROOT OHELLO.BRF RHELLO.BRF
```

## The documents with listing lines are generated

`docs/be-nd100/long-patterns.md`, `module-patterns.md`, `move-patterns.md` and sections
2.10 to 2.13 of `data-patterns.md` are made from the templates in
`tools/oracle/doc-templates/` by `tools/oracle/gendoc100.py TEMPLATE OUT.md
LISTING-DIRECTORY...`: a template line `@@ NAME a b` becomes the lines of `NAME.CODE`
from the octal address a to b, so no listing line is typed. Run `run-probes100.sh` on
the probes a template names first (it writes `oracle-out/nd100/NAME/NAME.CODE`), then
the generator, then `check-code-lines.py` on the result. The template
`data-patterns-2.10-2.13.tpl` is a part: its output replaces those four sections of
`data-patterns.md` by hand.

`const-patterns.md` and `store-patterns.md` are made the same way, each from its
template (`const-patterns.tpl`, `store-patterns.tpl`), and so are `pair-patterns.md`,
`place-patterns.md` and `handler-patterns.md`. The generator writes NO file and ends with
1 when a template line finds nothing: look at its exit status.

## Probes that are written by a program

Some probes of `tests/oracle100` are made by a generator, so that a new one (another
distance, another constant) is one line:

| generator | probes | what they settle |
|---|---|---|
| `genkg100.py DIR` | KG1 to KGJ | arithmetic between constants (`docs/be-nd100/const-patterns.md`) |
| `probes100/genp1.py` | LF, LG, LH, LJ, LK, LN | 32-bit values (`long-patterns.md`) |
| `probes100/genp2.py`, `genp4.py` | LQ; LR, LT | which operand goes where; values that are never negative |
| `probes100/genp3.py`, `genp5.py` | QA117 to QG119 | where a list stands in front of a 32-bit relation |
| `probes100/genp6.py` | QP1 to QP4, LU (and LQ, LS from the LQ that is there) | a constant pair on a list |
| `probes100/genp7.py` | SH1, SH2 | multiplication by a power of two |
| `probes100/genp8.py` | EL5 to EL9, ELA, ELB, ELC | two operands with an array element (`pair-patterns.md`), the store order that was left out, a local loaded from X |
| `probes100/genp9.py` | MX1, MX2, DA10 | BYTES with an odd lowest index, the entry of an exported array (`place-patterns.md`) |
| `probes100/genp10.py` | HN1, MC1 | handlers and MONITOR_CALL, measured and not built (`handler-patterns.md`) |

The `probes100` ones write into the folder the variable `PROBE_DIR` names (default
`tests/oracle100`); run them from their own folder (`genp2.py`, `genp4.py`, `genp6.py`
and `genp7.py` import `genp1.py`, which writes its six probes each time). Run on
2026-10-13 they made 56 probes, each the same as the file in `tests/oracle100`. A probe is measured again with `run-probes100.sh` after it is made.

## Finding the places where our object differs, and running the chat

Two folders of scripts from round eleven (each file has its own head comment):

- `nd100-diff/` - `cmp.sh NAME` compiles NAME with ours and compares it with the real object
  (`tests/nd100-golden`, or the folder of a probe run); `sweep.sh` does it for every golden
  object in about four seconds (run it after EVERY change of the back end; the gate once at
  the end); `lst.py` lays our assembly text and the real object side by side by instruction
  and prints the blocks that differ (insert, delete, replace) - how the five places of the
  chat client were found in 25 968 words; `dis.sh`, `img2bin.py`, `side.py` list the words of
  a unit with their kind; `order.py` reads the order of the arrays of a routine from a
  `.CODE` file. Set `ND100_BUILD` (the build folder), `ND100_WORK` (a work folder of your own)
  and `BRFDUMP`.
- `chat100-run/` - the chat server and client of the ND-100 on real SINTRAN: `prep.sh`
  (a copy of `ND-PLANC.IMG` with the four program files put on it), `start100.sh` (your own
  nd100x with a telnet port of your own, XMSG started), `pair100.sh` (a server on the telnet
  terminal, a client on the console, a script of lines), `cmpdec.sh` and `cmpuniq.sh` (the
  decoded text of two runs compared), `cross.sh`, `stop.sh` (by the recorded PIDs).
  `docs/chat/status.md` 11c has what it measured.

## Not done

Two-bank programs, `PROG-FILE` inside the compiler, `MONITOR_CALL`, the newer PLANC-100 I01,
and input typed at the program were not run. See "Not verified" in the findings.
