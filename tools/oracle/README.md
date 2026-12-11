# The oracle: the real ND-500 tool chain, scripted

`planc500-oracle.sh` runs one PLANC source through the **real** PLANC-500 G compiler, the **real**
ND Linker B01 and the **real** `PLANC-LIB`, all inside the nd500x emulator, and collects what came
out. The new compiler is checked against this - same source in, compare:

| what | file in the output directory | compared with |
|---|---|---|
| diagnostics | `diagnostics.txt` | our front end's messages |
| generated code | `NAME.LIST` (every source line followed by the NRF groups and the disassembled instructions the compiler emitted for it) | our ND-500 back end's assembly |
| object | `NAME.NRF` | what `ndlink`'s NRF converter writes |
| linked domain | `NAME.DOM` | what `ndlink` writes |
| program output | `output.txt` | the same program built by us, on the ND-500 or on the host |

The real tools are the oracle for *agreement*, not the specification. When the manual and the
oracle disagree, that is a finding to write down, not a reason to copy the oracle.

## Running it

It runs on the WSL side, where nd500x and the SINTRAN root live:

```
wsl -e bash -lc "/mnt/<drive>/.../tools/oracle/planc500-oracle.sh tests/oracle/traps/TRAP2.PLNC"
```

Defaults: nd500x at `~/repos/nd500x/build/bin/nd500x`, SINTRAN root `~/ND500USERS`, user `GUEST`,
output under `./oracle-out/<NAME>/`. Override with `ND500X`, `SINTRAN_ROOT`, `SINTRAN_USER`,
`ORACLE_TIMEOUT`, `ORACLE_INPUT` (text to feed the program) and the second argument (output dir).

The source goes into the user folder with even parity in bit 7, as SINTRAN stores text, through
ndmonlib's `ndparity COPY-IN` (default `~/repos/ndmonlib/build/bin/ndparity`, override with
`NDPARITY`; build it with `cmake --build <ndmonlib build> --target ndparity`). The output folder's
`NAME.PLNC` keeps the plain 7-bit text. See `tools/image/README.md` and ndmonlib `docs/parity.md`.

Requirements in the SINTRAN root: `SYSTEM/PLANC-500-G00.DOM`, `SYSTEM/LINKER-B01.DOM`,
`SYSTEM/PLANC-LIB.NRF`, `SYSTEM/LINKER-AUTO-PLNC.JOB`. The script checks the first two and stops
with a message if they are missing.

**Every run gets a private root.** The script makes `$ORACLE_WORK/npc-oracle-run.XXXXXX`
(`ORACLE_WORK` defaults to `$HOME`) with `SYSTEM` a link to the real `SYSTEM` and new empty user
folders, runs the compile, the link and the program there, and removes it when it ends (it only
removes a directory under `ORACLE_WORK` whose name starts with `npc-oracle-run.`). So a file a
probe writes is gone for the next probe and the next run (BUGS.md H22). `SINTRAN_ROOT` is only
read: its `SYSTEM` folder. `ORACLE_PERSISTENT_ROOT=1` gives the old behaviour (everything in
`SINTRAN_ROOT/GUEST`); no stored probe needs it.

Exit status 0 means: 0 diagnostics, a DOM was produced, and the program ran to `MON 0B`. Anything
else is 1, and `summary.txt` says which stage failed. Partial results are kept.

## Things that look like emulator bugs and are not

- **A listing name without a type overwrites your source.** `COMPILE X,X,X` sends the listing to
  `X:SYMB`, which is the source file. The script always writes `X:LIST` and `X:NRF`.
- **`OBLIST ON` is "INVALID COMMAND"** in version G. The working form is `OPTION OBLIST ON`
  (interactive) or `$OPTION OBLIST ON` in the source.
- **The summary line appears twice** ("N LINES COMPILED. D DIAGNOSTICS." after COMPILE and again
  at EXIT). The script keeps the first.
- **Source files need CR LF line ends.** LF-only is read as one line. 7-bit is fine; the parity
  bit is not required.
- **The listing interleaves oddly** - the compiler buffers a few source lines ahead of the code it
  prints for them, so a code block for line 12 can appear after the text of line 27. The line
  number in the second column of each code line says which source line it belongs to; sort on
  that, not on file order.

## The other lane: real SINTRAN on nd100x

The standalone nd500x shell answers monitor calls itself and has no monitor to report traps to.
For questions about what the *real* ND-500 monitor does, boot real SINTRAN III on nd100x with its
ND-5000 configuration (`nd100x --config ND5000.ini`, SMD pack `ND5000.IMG`, telnet on port 9000),
copy the source onto the pack with `ndtool`, log in over telnet, `@ND-500` / `DEFINE-SWAP-FILE` /
`PLACE-DOMAIN` / `RUN` the compiler and linker on the machine, and copy the results back out.
Not scripted yet; see the `nd500-apps` and `sintran-install` notes for the exact bring-up order
and the things that look like faults and are not.

### Lane 2 scripted, and several runs at the same time

The scripts in `tools/image` (`lane2-probes.sh` for ND-500 programs, `lane2-nd100.sh` for ND-100 MAC
probes, `lane2-commands.sh` for typed commands) each boot their own private copy of the pack in the
OUT-DIR they are given. Everything a run uses is inside that OUT-DIR: the pack copy, `machine.ini`,
the keyboard fifo, the console log, the PIDs. The machine has no telnet and no debugger port unless
asked for. So **several lane-2 runs may run at once, with no lock**, as long as:

- each run has its **own OUT-DIR** (a script refuses a directory whose session is still running);
- a run that needs a second terminal sets **`LANE2_TELNET_PORT=auto`**. The run picks a free port
  from `LANE2_PORT_RANGE` (default `21000-21999`), holds it in `/tmp/lane2-ports/PORT` for its life,
  and writes it to `OUT-DIR/telnet.port`. A fixed port number still works, but must be private to
  that run. Ports 5190, 5800, 5811, 5850 and 9000 are never picked.

Before the second terminal connects, the run checks that the port is listened on by its own nd100x
PID; if not, it stops (exit 2) and prints nd100x's `bind() failed` line. Before this check, two runs
given the same port went on silently, the second run's terminal 2 typing into the FIRST run's machine
(measured 2026-12-11: nd100x logs `telnet: bind() failed on port N (err 98)` and keeps running).

Measured 2026-12-11, all at once on private packs: three `lane2-probes.sh` runs of AD01 (each
compile, link and run equal to lane 1, outputs byte-equal to each other), three `lane2-commands.sh`
runs (transcripts equal apart from clock times), three with `LANE2_TELNET_PORT=auto` (ports 21000,
21001, 21002, each terminal 2 on its own machine), two `lane2-nd100.sh` runs (program output equal to
a single run apart from the clock second). The shared nd100x binary (`ND100X`) is read by every run;
a rebuild of it while runs start is not guarded against.

## Measured with it

- `docs/measurements/nd500-traps-2026-10-11.md` - what divide by zero and integer overflow do in a
  default-linked PLANC program (nothing: no traps are enabled).

## The real ND-500 Assembler: `asm500-oracle.sh`

`asm500-oracle.sh SOURCE.SYMB OUTDIR` runs one ND-500 assembly source through the **real** ND-500
Assembler 2.15 (ND-10311, `ASSEMBLER-500:PROG`, 13 JANUARY 1982) and writes `OUTDIR/NAME.LIST`,
`OUTDIR/NAME.NRF` and `OUTDIR/console.txt`. The assembler is an ND-100 program: nd100x runs it in
shell mode (no SINTRAN, ndmonlib answers the monitor calls), under `script` because it reads its
commands from a terminal only. Each run has its own temporary SINTRAN root, removed at the end.
The source goes in as `planc500-oracle.sh` puts it: CR LF line ends, 7-bit, flagged with ndparity.

Needs `ASSEMBLER500_PROG` (the program file, version 2.15; not in this repository and not in the
archive, which has 2.13), `ND100X`, `NDPARITY` and `script`; without one it prints NOT RUN and exits 2.
With `ASM500_CODE=1` it types `LIST GENERATED-CODE` before `ASSEMBLE`, so the listing also holds the
bytes of every instruction, in octal.
Measured with it: the words the assembler does not know, `docs/measurements/asm500-unknown-words-2026-12-05.md`.
Checked 2026-12-05 with the HELLO example of NDInsight `Developer/ND500/ASSEMBLER-500-GUIDE.md`: its
object, linked with `ndlink`, prints `HELLO FROM THE ND-500 ASSEMBLER` on nd500x.

## The ND-100 oracle

`planc100-oracle.sh`, `run-probes100.sh` and the shell lane without a SINTRAN boot
(`shell100.py`, `shell-not-trusted.txt`): `README-ND100.md`. The shell lane is the default
from 2026-12-11; `ORACLE_SHELL=0` (scripts) and `E2E100_SHELL=0` (`e2e_nd100`) run on SINTRAN only.
