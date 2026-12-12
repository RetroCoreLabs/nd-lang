# A domain load, a reentrant segment install and their files' object entries (2026-12-09)

Question (ndmonlib BUGS M48, after `program-load-object-entry-2026-12-09.md`): what does starting a domain on the
ND-500 do to the object entry of its :DOM file, or of its :DESC, :PSEG and :DSEG files, and what do
DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT do to the :PROG they read? Read with MON 215B GetObjectEntry
before and after each step.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of the
base pack ND5000.IMG, no telnet port; no real ND hardware), logged in as SYSTEM, the swapper started first
(`lane2_boot_login`).

## 1. Probes and files

- `tools/image/nd100-probes/MONWL.MAC`: MONWK.MAC with the object numbers 52B to 103B (26 rows): AUTOMAKE-500-C00:DOM
  56B, PLANC-500-G00:DOM 62B, DESCRIPTION-FILE:DESC 64B, LINKER-B01:DOM 66B, LED-B03:PSEG 71B and :DSEG 72B,
  SCRATCH-SEG-01:PSEG 73B and :DSEG 74B.
- `tools/image/nd100-probes/MONWM.MAC`: the same for 120B to 151B: HELLO:DOM 122B, PHELLO:DOM 126B, and the files put
  on the pack: PMONWL:PROG 134B, PMONWM:PROG 140B, PRSA:PROG 141B, PRSB:PROG 142B (PRSA and PRSB are copies of
  PMONWL:PROG, used only as the source files of the two reentrant commands).

Both assembled with FMAC-1408D and linked with BRF-LINKER-C01 by `tools/image/lane2-nd100.sh` (0 diagnostics), then
put on a fresh pack copy by `tools/image/lane2-commands.sh` (`ND_WORK_USER=SYSTEM`) with command file
`tools/image/lane2-commands/DLE1.cmds`. Entry words (octal, numbered from 0) as in the earlier page: 0 header, 19
open count, 22-23 last opened for read.

## 2. What was typed and what it printed

| typed | printed |
|---|---|
| `ND PHELLO` | `HELLO FROM PLANC!`, `@` |
| `ND HELLO` | `HELLO from C!`, `program HELLO terminated`, the times, `@` |
| `ND AUTOMAKE-500-C00` | `ND-500 - AUTOMAKE - Version C00  April 27, 1987`, `Auto:`; ESCAPE: `*** N500 USER BREAK WHEN EXECUTING MONITOR CALL AT:  1    145070B ***`, `@` |
| `ND LED-B03` | the list of terminal types, `What is your terminal type?`; ESCAPE: `*** N500 USER BREAK ...  1    653177B ***`, `@` |
| `DUMP-PROGRAM-REENTRANT XRSA (SYSTEM)PRSA XRSAG` | an empty line, `@` |
| `XRSA` | (the subsystem is the MONWL probe: its rows), `@` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)PRSB,XRSBG` | an empty line, `@` |

## 3. The changes, word by word

Every word of every entry was compared between one dump and the next of the same object. All changes (the probes'
own :PROG files, counted at each of their runs as in the earlier page, are left out):

| step | object | changed |
|---|---|---|
| ND PHELLO | 126B PHELLO:DOM | w0 110000 -> 110001, w19 4 -> 5, w23 123462 -> 114265 |
| ND PHELLO | 132B PMA-ERS-BUFFER:DATA | w0 154000 -> 110000, w18 1 -> 0, w29 000027 -> 004023 (a SINTRAN file; once, at the first ND-500 run) |
| ND HELLO | 122B HELLO:DOM | w0 110000 -> 110001, w19 7 -> 10, w23 123435 -> 114301 |
| ND AUTOMAKE-500-C00 | 56B AUTOMAKE-500-C00:DOM | w0 100000 -> 100001, w19 0 -> 1, w22-23 000000 000000 -> 115440 114311 |
| ND LED-B03 | 64B DESCRIPTION-FILE:DESC | w19 161 -> 162, w23 116271 -> 114517 (w0 unchanged) |
| ND LED-B03 | 71B LED-B03:PSEG | w0 100000 -> 100001, w19 10 -> 11, w23 122705 -> 114517 |
| ND LED-B03 | 72B LED-B03:DSEG | w0 100000 -> 100001, w19 10 -> 11, w23 122705 -> 114517 |
| DUMP-PROGRAM-REENTRANT | 141B PRSA:PROG | w19 0 -> 1, w22-23 0 0 -> 115440 114627 |
| XRSA (the subsystem started) | 141B PRSA:PROG | nothing |
| LOAD-REENTRANT-SEGMENT | 142B PRSB:PROG | w19 0 -> 1, w22-23 0 0 -> 115440 114643 |

115440 1143xx and 1145xx are 1988-12-16, the emulated machine's clock at the step. SCRATCH-SEG-01:PSEG and :DSEG,
LINKER-B01 and PLANC-500-G00 did not change. Bit 0 of word 0 stayed set on PHELLO:DOM and HELLO:DOM in every later
dump of the run (after AUTOMAKE-500-C00 and LED-B03 ran).

## 4. Result

- A domain started on the ND-500 adds 1 to its :DOM's open count and sets the last-read date, as a :PROG load does,
  and also sets bit 0 of word 0, which stays set after the program ends and after other domains run. What the bit
  means and when SINTRAN III clears it (log-out, a new boot) were not measured.
- An old-format domain (LED-B03) counts DESCRIPTION-FILE:DESC (word 0 unchanged) and its :PSEG and :DSEG (bit 0 of
  word 0 set). The run was broken with ESCAPE at the program's first question.
- DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT each count their :PROG once (count and read date); starting the
  subsystem does not touch the file.
- Not measured: a :LINK file, a domain run twice, a domain that fails to load.

Built in ndmonlib 8bed831 (BUGS M48): `mon_config_set_domain`, through which nd500x places every domain, counts the
domain's files (`mon_file_domain_loaded`) and the walk entry sets word 0 bit 0 on a file placed since the process
started. The two reentrant commands already counted their :PROG through their own open of it.

## 5. The three programs, before and after

sintranx built against ndmonlib (`make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...`, /mnt left out of PATH), a copy of
the test root, logged in as SYSTEM, each program started and left to run.

- Before (ndmonlib fb4ec06, `program-load-object-entry-2026-12-09.md` section 6): UE-RENAME-A00, UE-RENAME-A01 and
  UEER-RENAME-D00 stopped at 215B of SYSTEM object 22B, (SYSTEM)AUTOMAKE-500-C00:DOM: "the walk entry's open count:
  loads of a program file are not counted".
- After (ndmonlib 8bed831 and the working tree of `~/repos/ndmonlib` it was built from; sintranx 75a3962; each
  program alone in its own sintranx, `--user SYSTEM`, MCP port 5904, a fresh copy of the test root, the `run` tool
  with 420 s): all three walk SYSTEM's objects with 215B past 22B to the end (UE-RENAME-A00 made 261 monitor calls,
  UE-RENAME-A01 4053) and stop at MON 54B DeleteFile: "no ND-100 calling form (no calling.nd100 block in its YAML)",
  A 47B, D 1. That stop is row 20 of `src/docs/not-implemented-stops.md` in the sintranx repository.
