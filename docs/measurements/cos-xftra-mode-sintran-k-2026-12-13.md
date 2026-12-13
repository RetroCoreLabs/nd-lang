# COS-HENT on disc 110.2: its SINTRAN version, and MODE inside a mode file on SINTRAN K (2026-12-13)

Why: COS-HENT-E04:MODE calls `@MODE (UTILITY)COS-XFTRA-E:MODE` with no output file. On SINTRAN L (lane 2, round 22,
probe XFT1, `test-system-layout-2026-12-13.md`) MODE then asks `OUTPUT FILE:`, takes the next line of the new file and
aborts the job, as sintranx does. The question: which SINTRAN ran disc 110.2/HD00_imaged.img, the disc the test
root's COSMOS layout follows, and does that version's MODE answer differently?

## 1. The version of 110.2/HD00_imaged.img (read only, ndtool)

- `ndtool --segments`: "SINTRAN version K", segment table at page 461 of (SYSTEM)SEGFIL0:DATA.
- The S3COM segment (`ndtool --export-segment S3COM`, parity bit off) holds `SINTRAN III - ` + `K` + `VSX/500`.
- The machine note beside the image in the ND image archive (`110.2/MASKIN-BERG.TEXT`) says: ND-5200 COMPACT,
  `SINTRAN III - VSK/500 K`, generation (work mode no) 406B, revision (patch file) 7300B, dated 04.04.1989.
- (SYSTEM)HENT-MODE:MODE: initial commands ENTER-DIRECTORY, then BATCH and `APPEND-BATCH 1 LOAD-MODE:MODE
  SYSTEM-OUTPUT-1`; RT-LOADER READ-BINARY DMAC 7 and COS-TADADM 36.

So 110.2 runs SINTRAN III VSX/500 K.

## 2. MODE inside a mode file on SINTRAN K

There is no lane-2 copy of 110.2 itself. The nd100x repository's `BIGDISK0-K-100.IMG` is SINTRAN III VSX/500 K too
(ndtool: version K; at boot `SINTRAN III - VSX/500 K`, generation 500B, patch file 10200B, generated 8 June 1988),
a different generation from 110.2's. It booted with `tools/image/lane2-commands.sh` (ND_BASE_IMAGE set to it, a
private copy, ND_WORK_USER=SYSTEM), command file `lane2-commands/XFTK.cmds`, run by Claude. Files put:

- `(SYSTEM)XFA:MODE`, lines ending CR LF: `@CC XFA START`, `@MODE (SYSTEM)XFI:MODE`, an empty line, `@CC XFA AFTER`;
- `(SYSTEM)XFB:MODE`, CR LF: `@CC XFB START`, `@MODE (SYSTEM)XFI:MODE`, `@CC XFB NEXT`, `@CC XFB AFTER`;
- `(SYSTEM)XFI:MODE`, lines ending CR: `@CC XFI FIRST`, `@CC XFI SECOND`.

| Typed | SINTRAN K | SINTRAN L (round 22, XFA) |
|---|---|---|
| `MODE (SYSTEM)XFA:MODE,TERMINAL` | XFA START, the MODE line, XFI FIRST, XFI SECOND, XFA AFTER | `OUTPUT FILE: @CC XFI FIRST`, NO SUCH FILE NAME, BATCH JOB ABORTED |
| `MODE (SYSTEM)XFB:MODE,TERMINAL` | XFB START, the MODE line, XFI FIRST, XFI SECOND, **XFB NEXT**, XFB AFTER | not run |

On K, a MODE line with no output file inside a mode file asks nothing and takes no line: XFB NEXT, the line right
after it, still ran. So on 110.2 COS-HENT-E04 goes on past COS-XFTRA-E02, while on L it stops there. sintranx
follows SINTRAN L, the version it emulates, and was not changed.

Side note: on this K pack `MODE XFA,TERMINAL` (bare name, user SYSTEM) gave NO SUCH FILE NAME and the full name
worked; why was not looked into.
