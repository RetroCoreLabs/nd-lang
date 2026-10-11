# The ND-100 oracle: what was found, and how

Measured 2026-10-12 on the WSL side. Every statement below came out of a command that was run;
the command, or the file its output is kept in, is named with it. What was not run is in the
last section, "Not verified".

The result: `tools/oracle/planc100-oracle.sh` compiles a PLANC source with the real PLANC-100
(version F), loads it with the real BRF-LINKER against the real `PLANC-1BANK` library, and runs
it, all inside SINTRAN III booted in the `nd100x` emulator. `tools/oracle/README-ND100.md` says
how to use it.

## 1. The emulator

| fact | shown by |
|---|---|
| The emulator is `~/repos/nd100x/build/bin/nd100x`, version 1.0.22 | `nd100x --help` first line: `nd100x 1.0.22 (git dc401d1-dirty, built 2026-10-11 21:21:50)` |
| A machine is described by an INI file given with `--config FILE`; with no `--config` it reads `nd100x.ini` from the current directory | `nd100x --help`, section `--config=FILE`; the sample files `nd100x.ini`, `ND5000.ini`, `nd100-cosmos.ini`, `tpe.ini` in the repository root |
| `--pipe` reads the console keyboard from stdin and writes the console to stdout, unbuffered | `nd100x --help` (`--pipe`), `docs/pipe-automation.md` in the nd100x repository, and every run of the oracle |
| `[machine] rtc = ticks` drives the clock from the number of instructions run instead of the host clock | `nd100x --help` (`--rtc=MODE`); effect measured in section 5 |
| The emulator's own `--monitor` shell loads `:PROG` files without SINTRAN but answers no monitor calls on the ND-100 | `docs/HANDOFF_SHELL_PROG_AND_MON_SEAM.md` in the nd100x repository: "nd100x has NO MON glue yet". Not tried; the oracle boots real SINTRAN instead |
| A file-system tool `ndtool` (0.0.7) is on the PATH | `which ndtool`; `ndtool -h` prints `ndtool 0.0.7 - NDFS disk image tool` |

## 2. Which disk image

Every pack image in the nd100x repository root was listed with `ndtool -t IMAGE` and searched
for `PLANC`, `BRF-LINK`, `NRL` and `:BRF`:

| image | PLANC-100 | runtime library | loader |
|---|---|---|---|
| `BIGDISK0-K-100.IMG` | `(SYSTEM)PLANC-100-F00:PROG` | `(SYSTEM)PLANC-1BANK-F00:BRF`, `PLANC-2BANK-F00:BRF` | `(SYSTEM)BRF-LINKER-C01:PROG` |
| `WD0-SINTRAN-M.IMG` | `(SYSTEM)PLANC-100-F00:PROG` | `(SYSTEM)PLANC-1BANK-F00:BRF` (no 2-bank) | `(SYSTEM)BRF-LINKER-C01:PROG` |
| `SMD0-L.IMG`, `smd0-az.img` | `(SYSTEM)PLANC-100-C:PROG` | `PLANC-1BANK-E:BRF`, `PLANC-2BANK-E:BRF` | `(BPUN-FILES)NRL-1935I:BPUN`, `NRL-1935J:BPUN` |
| `ND5000.IMG` | none (only `PLANC-500-G00:DOM`, `PLANC-LIB:NRF`) | - | `(SYSTEM)BRF-LINKER-C01:PROG` |
| `SMD0.IMG`, `SMD0-org.IMG`, `WD0.IMG`, `WD0-M.IMG` | none | - | - |

The oracle uses **`BIGDISK0-K-100.IMG`**: it has the compiler, both libraries and the linker,
and it is an SMD pack, which the plain SMD controller boots. The same image also holds
`(SYSTEM)MON-CALL-1B-A00:BRF`, `MON-CALL-2B-A00:BRF` and `MON-CALL-NAMES-A:DATA` (the monitor
call package), not used yet.

`ndtool -i` on it: volume `PACK-ONE`, 38400 pages, 17459 free, 14 users, 907 files.

A newer compiler, PLANC-100 **I01**, exists only as loose files in the owner's ND archive tree
on the Windows side (`PLANC-100-A-I01:PROG`, `PLANC-100-B-I01:PROG`, `PLANC-1BANK-I01:BRF`,
`PLANC-2BANK-I01:BRF`, found with `find ... -iname "*PLANC-100*"`). It is on none of the pack
images above and was not installed or run.

### The image is never written

The oracle copies the image into its run directory (`~/npc-nd100-oracle/run.<pid>/pack.IMG`)
for every run and works on the copy. The copy is deleted when the run ends.

### A user of our own

`ndtool -u` shows user `SYSTEM` holding 253 files. Creating one more file as SYSTEM fails:

```
Brl: PROGRAM-FILE "BE01"
Brl message:
ATTEMPT TO CREATE TOO MANY FILES
```

So the oracle adds a user `NPC` with 3000 pages to the copy (`ndtool --useradd NPC 3000
pack.IMG`) and builds there. Logging in as that user needs no password. A program on SYSTEM
(`PLANC-100-F00`, `BRF-LINKER-C01`) and a library on SYSTEM (`PLANC-1BANK-F00`) are found from
user NPC by their bare names; seen in every run.

## 3. How a session is driven

`nd100x --config oracle.ini --pipe < fifo > session.log`. The script keeps the fifo open for
writing, so the emulator never reads end of file, and sends one command at a time. Before the
next command it waits until the last thing in `session.log` is a new line followed by the
prompt of whoever is listening:

| who | prompt | seen in |
|---|---|---|
| SINTRAN | `@` | every log |
| PLANC-100 | `*` | `compile.log` |
| BRF-LINKER | `Brl: ` | `load.log` |

Log in: press ESCAPE, SINTRAN prints `ENTER`, send the user name, RETURN, RETURN (empty
password); it prints `PASSWORD:`, `OK` and `@`. Leave with `LOGOUT`; SINTRAN prints the time
and `--EXIT--`.

ESCAPE while a program runs stops it: SINTRAN prints `USER BREAK AT  166110B` and gives `@`.
The oracle uses that to get the session back after a stage that does not finish.

### The boot is not over when the text stops

The pack's own start-up job prints this on the console, with a silence of several seconds in
the middle:

```
SINTRAN III RUNNING -
PAGES FOR SWAPPING:   3336B
... ENNS0-COSMOS Ethernet II Option : B01 ...
... ENNS0-POSU Error during startup.
                    Device already reserved. PIOC-MONITOR in use?CHATSV: room open, ...
***12.11.15 TERMINAL    670:
*** START COSMOS BASIC MODULE ***
 12.11.18      8 JUNE   1988
 SINTRAN III - VSX/500 K
```

A first version of the script logged in as soon as two seconds passed with no new character.
SINTRAN answered `ENTER` and `OK` in the gap, but the first command typed afterwards was lost
and the compile stage timed out. The script now waits for the line `START COSMOS BASIC MODULE`
(the variable `ND100_BOOT_MARK`), then for two silent seconds, then presses ESCAPE. The
`ENNS0-POSU Error during startup` line is the start-up job looking for an Ethernet card the
oracle's machine does not have; nothing the oracle uses depends on it.

The machine the oracle starts (its `oracle.ini`): CPU `ND100CX`, `mms = 2`, `fpp = 48`,
`rtc = ticks`, 4 MB, one SMD controller with the pack copy as unit 0, boot `smd.0.0`. The
first three and the memory size are taken from `nd100-cosmos.ini`, the owner's configuration
for this pack; its Ethernet section is left out.

## 4. How files go in and out

In, before the boot: `ndtool -p --put HOSTFILE NPC/NAME:PLNC pack.IMG`. `-p` sets even parity
on every byte.

Out, after the emulator has been stopped: `ndtool -x -o DIR -F "NPC/*" pack.IMG`, which writes
`NAME.LIST`, `NAME.BRF`, `NAME.CODE`, `NAME.PROG`. The files written inside SINTRAN were there
after `LOGOUT` followed by stopping the emulator, in every run.

What the source file must look like, measured with the eight-line hello program:

| source on the pack | what PLANC-100 F said |
|---|---|
| CR LF line ends, even parity (`-p`) | `      9 LINES COMPILED.       0 DIAGNOSTICS.` |
| CR LF line ends, no parity | `      9 LINES COMPILED. (PARITY ERRORS)       0 DIAGNOSTICS.` |
| LF only, even parity | `     10 LINES COMPILED.       0 DIAGNOSTICS.` |

So parity is wanted, and LF-only compiles but counts one line more. The oracle always writes
CR LF with parity. The listing and code files the tools write have no parity bit set
(`xxd NAME.LIST`).

## 5. How long it takes

| what | seconds | measured with |
|---|---|---|
| boot until the start-up job's last line, wall clock (`rtc` default) | 20.0 | the exploring script's time stamps |
| the same with `rtc = ticks` | 7.3 | the same |
| boot and log in, in the oracle | 9 to 11 | `summary.txt`, the `time:` line |
| one probe, own boot (`planc100-oracle.sh HELLO.PLNC`) | 14 | `time` |
| ten probes, one boot (`--batch`) | 58 to 60 | `time` |
| one probe inside a batch | 1 to 6 | `summary.txt` of each |
| the 24 probes of `tests/oracle100` in one boot | 160, of which 61 is the one probe that hangs the compiler | the batch's last line |

## 6. The compiler

`@PLANC-100-F00` answers `- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F` and prompts
`*`. Its `HELP`:

```
CALL-HIERARCHY <ON/OFF>
COMPILE <SOURCE FILE> <LIST FILE> <OBJECT FILE>
CONSTANT <IDENTIFIER>=<CONSTANT VALUE>,...
CROSS-REFERENCE <WORK FILE-NAME>
DEBUG-MODE <ON/OFF>
DEFINE <NAME> <OCTAL VALUE> <P/D>
EXIT
INCLUDE <SOURCE FILE>
LIBRARY-MODE <ON/OFF>
LINE-BIAS <LINE-NUMBER>
LINKAGE-REFERENCE <WORK FILE NAME>
LIST <ON/OFF>
LOAD <FILE-NAME>
MODULE-LIBRARY-MODE <ON/OFF>
MESSAGE-TO-TERMINAL <MESSAGE>
ND100-EXTENDED <ON/OFF>
OPTION <OPTIONS>
PROG-FILE <PROG FILE>
REAL-PRECISION <NO-OF-DIGITS>
SEPARATE-DATA <ON/OFF>
```

`OPTION` followed by `HELP` lists three options: `SQUEEZE <ON/OFF>`, `ARRAY-INDEX-CHECK
<ON/OFF>`, `BOOLEAN2-ENUMERATION2 <ON/OFF>`. **There is no `OBLIST`**: PLANC-100 F cannot list
its generated code. The code listing comes from the linker instead (section 7).

The command the oracle gives: `COMPILE NAME:PLNC,"NAME:LIST","NAME"`. A name in double quotes
is created if it is not there; the object gets type `:BRF` by default (RM Appendix A 0.3).
The answer is the diagnostics and a summary line, in the same form as PLANC-500 G:

```
      9/MAIN  *** ERROR   - ILLEGAL DATA TYPE "RW"
     12 LINES COMPILED.       1 DIAGNOSTICS.
```

Things that look like faults of the harness and are not:

- **The summary line comes twice**, after `COMPILE` and again at `EXIT`, as on the ND-500.
- **`LINE:    100` followed by a bare carriage return** is printed every 100 source lines. On a
  screen the next text overwrites it; in a raw log it sticks to the front of the next line
  (`xxd` of the session log: `4c49 4e45 3a20 2020 2031 3030 0d20 ...`). The oracle drops it the
  way a screen would.
- **The listing is the source with line numbers and the messages under the lines they belong
  to.** A BRF file is written even when there are errors (`LEX02.BRF`, 4 diagnostics).
- **The compiler can stop on its own.** `KW16` (a variable named `RANGEERROR`) prints its
  warning, then ` - ASSERT VIOLATION AT 136747B`, and SINTRAN's `@` comes back with no summary
  line. The oracle reports `compile: failed (PLANC-100 stopped without a summary line ...)`.
- **The compiler can hang.** `BE34` (two modules, an imported array without bounds) prints two
  `ARRAY BOUNDS MISSING` errors and then nothing for 120 seconds. The oracle presses ESCAPE
  (`USER BREAK AT  166110B`), reports the time-out and goes on with the next probe.

## 7. The loader and the code listing

`@BRF-LINKER-C01` answers `- BRF Linker -  210721C01` and prompts `Brl: `. Its `HELP` is two screens
of commands, with `type any character to continue` between them. The sequence the oracle
types is the one in the owner's `CHATTS:MODE` on the same pack (also in the NDInsight
repository, `SINTRAN/XMSG/SINTRAN-CHAT/CHATTS.MODE`):

```
Brl: PROGRAM-FILE "BE01"
Brl: LOAD BE01
FREE: P 001436-177777
Brl: LIBRARY-MODE ON
Brl: LOAD PLANC-1BANK-F00
PLANC-1BANK-F00
FREE: P 004136-177777
Brl: LIST-ENTRIES-UNDEFINED
Brl: LIST-ENTRIES-DEFINED
MAIN.......625    5UTI4.....1476    5SPASI....2642    5ERROR....2756
5GETNO....3037    5OUTBYT...3117    5INBYT....3135    5IMOD.....3157
5IMU......3213    5IDV......3262    MON1......3447    MON2......3454
1BANK.....3463    5PGTB.....3512    5INIT.....3532    5ENTR.....3742
5ERET.....3771    5LEAV.....3777    5STCO.....4041    5MSG......4061
5QUIT.....4122    *.........4136
Brl: LIST-BRF-CODE BE01,,,"BE01:CODE"
Brl: EXIT
```

- `LIST-ENTRIES-UNDEFINED` prints nothing when all is well. With a routine that is imported
  and defined nowhere it prints `NOWHERE....500 U`, and `EXIT` then adds `Brl message:
  Undefined entries`; the `:PROG` is still written. The oracle calls that a failed load.
- `LIST-BRF-CODE <file>,<first unit>,<last unit>,<output file>` writes a listing of the BRF
  file: every BRF group with its octal load address, and every loaded word also as an ND-100
  instruction. This is `NAME.CODE`, the file to compare a back end's output with. Data words
  are printed as instructions too (the text `HE` shows as `44105 LDA * 105`).
- `PROGRAM-INFORMATION BE01` gives `Start, Restart  : 000625B - 000625B`,
  `Program         : 000000B - 004135B`, `Data            : 177777B - 000000B`.

The program is started by typing its name at SINTRAN: `@BE01`. Its output is everything
between that line and the next `@`.

## 8. What the oracle counts as a good run

Exit 0 means: the compiler's summary line said 0 diagnostics, the linker printed no `Brl
message` and no undefined entry and a `:PROG` came off the pack, and after the program was
started SINTRAN's `@` came back before the time-out.

That last test is weaker than the ND-500 oracle's "exited through MON 0B". `BE04` ends with
`NO ROUTINEERROR HANDLER, ERRETURN=000007B` printed by the PLANC runtime and is still counted
as run: the prompt came back. The message is in `output.txt` and in the golden `.out` file, so
a comparison sees it; the exit status does not.

## 9. Not verified

- **PLANC-100 I01.** Only version F (1985) was run. The I01 files are not on any pack image.
- **Two-bank programs** (`SEPARATE-DATA ON`, `PLANC-2BANK-F00`). Not run.
- **`PROG-FILE` inside the compiler** (RM Appendix A 0.7, and the owner's `BUILD-PLANC.MODE`),
  where the compiler loads the library itself. Not run; the oracle uses the linker so that it
  has a BRF, a load log and a code listing.
- **`DEBUG-MODE`, `CROSS-REFERENCE`, `LINKAGE-REFERENCE`, `ND100-EXTENDED`, the three
  `OPTION`s.** Listed by `HELP`, not tried.
- **`MONITOR_CALL`.** The monitor call package is on the pack; no probe used it.
- **`ORACLE_INPUT`** (text typed at the running program). The code path is there; no probe
  reads input, so it was never exercised.
- **What a program that dies in SINTRAN looks like** (an illegal instruction, a memory
  protect violation). No probe did that, so the oracle has no test for it beyond "the prompt
  came back".
- **Files on the pack when the emulator is stopped without `LOGOUT`.** Every run logged out
  first.
- **Two oracle runs at the same time.** Each has its own run directory; not tried.
- **Why LF-only source counts one more line**, and why `BE34` hangs the compiler. Seen, not
  explained.
- **The other images.** `WD0-SINTRAN-M.IMG` and `SMD0-L.IMG` (PLANC-100 C) were listed, not
  booted.
