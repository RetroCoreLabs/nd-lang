# How SINTRAN III starts an RT program, and a loader error inside a MODE job - lane 2 and the carve, 2026-12-06

Lane 2: SINTRAN III VSX/500 L on nd100x, console logged in as SYSTEM, run RTL6 with
`tools/image/lane2-commands.sh` (`tools/image/lane2-commands/RTL6.cmds`). No real ND hardware. The
probe `tools/image/nd100-probes/REGSA.MAC` was assembled on the pack with FMAC-1408D (000000
DIAGNOSTICS). The MODE files are `tools/image/lane2-commands/RTERRA.MODE` and `RTERRB.MODE` (CR LF,
even parity, put as `(SYSTEM)RTERRA:MODE`, `RTERRB:MODE`). Bytes below are from the run's raw console
log, parity stripped.

## 1. What RT does to the RT description (carve, L07)

RTENTRY is `RTENT=011647` (L07 `SYMBOL-1-LIST.SYMB.TXT`), in the resident common code
(NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/resident/SINTRAN-DATA_commoncode.dis`,
lines 5037-5110). RT description offsets from the same symbol list: STATU 1, STADR 10B, SEGM1 11B,
SEGM2 12B, ACT1S 14B, ACT2S 15B, INIPR 16B, ACTPR 17B, RTDLG 25B; register block offsets DPREG 0,
DXREG 1, DTREG 2, DAREG 3, DDREG 4, DLREG 5, DSREG 6, DBREG 7. With X = the RT description:

| Address | Words | Reading |
|---|---|---|
| 011666B | `LDA ,X 10` | A := STADR |
| 011676B-011702B | `COPY SX DD; LDX ,X 25; COPY 0 DT (T := 0); STATX; COPY SD DX` | the register block (X.RTDLG) word 0 = P := STADR |
| 011706B-011707B | `LDD ,X 11; STD ,X 14` | ACT1S, ACT2S := SEGM1, SEGM2 |
| 011710B-011711B | `LDA ,X 16; STA ,X 17` | ACTPR := INIPR (the page tables and ring the program runs with) |

No other register of the block is written on that path. ACTPR holds the PCR value the program runs
with (NDInsight `SINTRAN/OS/04-MMU-CONTEXT-SWITCHING.md`, `"NRPIT+ADPIT+ALEVB+ERNG2"=:RTREF.ACTPRI`).
The branch at 011672B (STADR equal to the word at P+123) was not followed.

## 2. The registers RT gives (run RTL6)

REGSA stores X, T, A, D, L, B at its first instruction, prints them on device 1, then sets
X 11, T 22, D 33, B 55, A 44 and ends with MON 0 at 000044B. RT-loaded as DEV1A was (NEW-SEGMENT
135,2,,, / DECLARE-PROGRAM / LOAD / CHANGE-RT-DESCRIPTION REGSA, 50, 135, RING 2).

```
@RT REGSA
@000000 000000 000000 000000 000000 000000          first start: X T A D L B all 0
@LIST-RT-DESCRIPTION REGSA
ACTUAL   :    135B      0B            1B   1B   2      50B      (was 0B 0B 0B 0B 0 before RT)
START ADDRESS:      0B   LAST STARTED:     3 SECS
   P      X      T      A      D      L      S      B
 000045 000011 000022 000044 000033 000064 000000 000055
@RT REGSA
@000011 000022 000044 000033 000064 000055          second start: what it left
```

- The first start gives X T A D L B = 0: the register block of a program never started, as
  LIST-RT-DESCRIPTION shows it (all zeros).
- At the end (MON 0 at 44B) the block holds the registers of that moment with P after the MON
  (000045B); L 64B is from its last JPL.
- The second RT starts with those registers and P = START ADDRESS: the carve's rule, measured.
- After the end ACTUAL = INITIAL (135B 0B 1B 1B 2 50B), as the carve copies it.
- The LIST line after a start: `START ADDRESS:%7oB   LAST STARTED:%6u SECS`. Seen: 1 and 3 SECS
  (RTL4, RTL6) and `22 BASIC TIME UNITS` (RTL3). Where SINTRAN III changes from units to seconds is
  not measured.

## 3. How the segment maps the program's pages

INITIAL NPIT 1B and APIT 1B (CHANGE-RT-DESCRIPTION with INITIAL and ALTERNATIVE PAGE TABLE blank,
REGSA, DEV1A, CHATSER): normal and alternative accesses go through the same page table. The loader
puts the first file of a segment at 0 (`rt-brf-load-lane2-2026-12-06.md`, run RTL2: L.ADR 0) and
the program ran from START ADDRESS 0B (REGSA, DEV1A) and 41102B (CHATSER) with those load
addresses: the words sit at the virtual addresses the loader gave them. Ring 2 is the ring given at
the RING prompt and in NEW-SEGMENT n,2. Not measured: which pages of the 64K outside the words
loaded the segment covers (run 1's CHATSER with NPIT 2B died with a page fault for non-demand at page
220B; with NPIT 1B it ran).

## 4. A loader error inside a MODE job (RTERRA, RTERRB)

RTERRA:MODE is `@RT-LOADER`, `LOAD NOSUCHF,2540,`, `XYZZY`, `WRITE-LOAD-ADDRESS`, `EXIT-LOADER`,
`NEW-SEGMENT 2540,2,,,`, `EXIT-LOADER`, `@cc RTERRA END`. Bytes after `MODE RTERRA,,` CR LF:

```
\r\n@RT-LOADER\r\r\n\r\n\r\nREAL TIME LOADER,  SINTRAN III VSX - L\r\n\r\n*LOAD NOSUCHF,2540,\r\n
\r\nNO SUCH FILE NAME\r\n\r\nPARAMETER NO.  1 IS ILLEGAL\r\n\r\nXYZZY\r\r\n\r\nILLEGAL COMMAND\r\n
 *** BATCH JOB ABORTED ***\r\n\r\n\r\n@
```

- LOAD of a file that is not there, onto 2540 (no NEW-SEGMENT 2540 made), answered with the file's
  error, and **the loader ended**: the next line, XYZZY, was echoed as a command processor line
  (`LINE` CR CR LF, no `*`), gave ILLEGAL COMMAND, and the job was aborted. The rest of the job
  did not run.
- Typed at the loader by hand (run 1, HELP's answer `RELEASE-SEGMENT 2529`) a file error left the
  loader at its `*` prompt; so ending the loader is what it does inside a job.

RTERRB:MODE is `@RT-LOADER`, `NEW-SEGMENT 2541,2,,,`, `@cc RTERRB AT-LINE`, `DECLARE-PROGRAM REGSB`,
an empty line, `EXIT-LOADER`, `@cc RTERRB END`:

```
*NEW-SEGMENT 2541,2,,,\r\n*@cc RTERRB AT-LINE\r\nAMBIGUOUS COMMAND\r\n*DECLARE-PROGRAM REGSB\r\n
RT-DESCRIPTION ADDRESS: \r\n*EXIT-LOADER\r\n\r\n@cc RTERRB END\r\r\n\r\n\r\n\r\n@
```

- An `@` line inside the loader part is a loader line: `@cc` is taken as a command name and gives
  AMBIGUOUS COMMAND; the loader stays. So AMBIGUOUS COMMAND does not end the loader in a job.
- NEW-SEGMENT 2541,2,,, printed no NEW SEGMENT NO line here.
- `LIST-RT-DESCRIPTION REGSB` afterwards: ILLEGAL PARAMETER (a DECLARE-PROGRAM with nothing loaded
  left no RT program).
