# planc-run - compile one PLANC program and run it

`planc-run` does every step from source to running program, on the PC, the ND-500 or the ND-100, and prints what
the program printed. The VS Code commands "run on PC / ND-500 / ND-100" call it. Source of everything below: the head
comment of `src/planc/run/planc_run.c`.

```text
planc-run [--on host|500|100] [-I DIR]... [--work DIR] [--planc PATH] FILE.PLNC
          100 also: FILE.PLNC OTHER.PLNC...   (the units of one program, the main one first)
  host: [--cc PATH] [--runtime DIR] [--lib FILE] [--debug PORT] [--gdbserver PATH] [--users FILE]
  500:  [--as PATH] [--ndlink PATH] [--nd500x PATH] [--sintran-root DIR] [--user NAME]
        [--planc-lib FILE] [-l FILE]... [--input LINE]... [--timeout SECONDS] [--users FILE] [--debug PORT]
  100:  [--nd100-as PATH] [--nd100x PATH] [--image FILE] [--input LINE]... [--debug PORT] [--keep-machine]
  500, 100: [--terminal]
```

(`--debug PORT` works on all three machines; on the ND-500 see [debugger](tool-debugger.md).)

## On the PC (`--on host`, the default)

```bash
$ planc-run --on host --work /tmp/w hello.PLNC
planc-run: ./USERS.JSON made from .../tools/sintran-users.json (the root had no user file)
Hello, world!
```

Steps: `planc --emit c` to `WORK/NAME.c`, the C compiler with `libplanc` to `WORK/NAME`, then the program runs on
this terminal. The program reads and writes in its SINTRAN root, which is the folder in `PLANC_SINTRAN_ROOT`, else the
current folder: that is why it wrote `USERS.JSON` into the current folder above. An existing `USERS.JSON` is never
changed.

## On the ND-500 (`--on 500`)

```bash
export ND500X=~/repos/nd500x/build/bin/nd500x SINTRAN_ROOT=~/npc-oracle-root
export NDLINK_PLANC_LIB=$SINTRAN_ROOT/SYSTEM/PLANC-LIB.NRF
planc-run --on 500 hello.PLNC          # Hello, world!
```

Steps: `planc --target 500`, `nd500-as -L`, `ndlink ... -l PLANC-LIB`, then `nd500x --monitor` in a SINTRAN root of
its own (`SYSTEM` a link to the real one, a new empty user folder), which is given the domain's name, the `--input`
lines and `EXIT`. The work folder keeps `NAME.s`, `NAME.o`, `NAME.DOM`, `NAME.ndlink.log` and the emulator's log.
POSIX only. A program with `MONITOR_CALL` needs `-l MON-CALL-LIB-A00.NRF` (it is linked before PLANC-LIB).

## On the ND-100 (`--on 100`)

```bash
export ND100X=~/repos/nd100x/build/bin/nd100x ND100_IMAGE=~/repos/nd100x/BIGDISK0-K-100.IMG
planc-run --on 100 hello.PLNC          # Hello, world!   (5 s on 2026-12-12)
```

Steps: `planc --target 100 -g`, `nd100-as -u`, `aout2brf -S -b BASE`, then `tools/oracle/planc100-oracle.sh` loads it
with the real BRF-LINKER and PLANC-1BANK and runs it. That script runs in nd100x's shell mode by default (no SINTRAN
boot, the monitor calls answered by ndmonlib) and falls back to a real SINTRAN boot when needed
([tool-oracle.md](tool-oracle.md)). `--keep-machine`, `--debug` and `--terminal` always take the SINTRAN way. 18 to 31 s
a run was measured earlier with a SINTRAN boot per run. Several source files make one program, the one with the main program first.

## Options

| Option | Machine | Environment variable | Default |
|---|---|---|---|
| `--on host\|500\|100` | all | | host |
| `-I DIR` | all | | given to planc |
| `--work DIR` | all | | `planc-run` in `TMPDIR`/`TEMP`/`TMP`, else `/tmp`. Files are kept after the run |
| `--planc PATH` | all | | the planc of this build |
| `--cc PATH`, `--runtime DIR`, `--lib FILE` | host | | the C compiler CMake found, `src/planc/runtime/`, the `libplanc` of this build |
| `--debug PORT` | host | | runs under gdbserver on PORT ([debugger](tool-debugger.md)) |
| `--gdbserver PATH` | host | `GDBSERVER` | gdbserver |
| `--users FILE` | host, 500 | `PLANC_RUN_USERS` | `sintran-users.json` beside the runtime, else `tools/sintran-users.json` |
| `--as PATH` | 500 | `ND500_AS` | nd500-as |
| `--ndlink PATH` | 500 | | the ndlink of this build |
| `--nd500x PATH` | 500 | `ND500X` | none |
| `--sintran-root DIR` | 500 | `SINTRAN_ROOT` | none (only its `SYSTEM` folder is read) |
| `--user NAME` | 500 | `SINTRAN_USER` | GUEST |
| `--planc-lib FILE` | 500 | `NDLINK_PLANC_LIB` | none |
| `-l FILE` | 500 | | more libraries, before PLANC-LIB |
| `--timeout SECONDS` | 500 | | 120 |
| `--input LINE` | 500, 100 | | lines the program reads; on 500 `EXIT` follows them |
| `--terminal` | 500, 100 | | the program reads this terminal while it runs; not with `--input` or `--debug` |
| `--nd100-as PATH` | 100 | `ND100_AS` | nd100-as |
| `--nd100x PATH` | 100 | `ND100X` | none |
| `--image FILE` | 100 | `ND100_IMAGE` | none (only read; a copy is used) |
| `--debug PORT` | 100, 500 | | the emulator's debugger on PORT ([debugger](tool-debugger.md)) |
| `--keep-machine` | 100 | | one SINTRAN stays up between runs in `WORK/nd100-machine`, at most `ND100_KEEP_LIFE` s (3600) |

## Exit status

host: the program's own exit status. 500 and 100: 0 when the program came to its end. 2 a wrong command line or a
target not built; 3 planc did not compile the source; 4 the next tool did not take what planc wrote, or ndlink did not
link it; 5 a step could not be started or something is missing; 6 the program did not come to its end under the
emulator.
