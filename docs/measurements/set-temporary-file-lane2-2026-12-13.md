# SET-TEMPORARY-FILE and MON 233B on lane 2, and LIST-FILES from 70B (2026-12-13)

Machine: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (lane 2), a private copy of the pack each run.
At the @ prompt: `tools/image/lane2-commands.sh` as user LANE2 (class 0), with a 7-byte text put on the pack as
`LANE2/WRIT:DATA`. From an ND-100 program: `tools/image/lane2-nd100.sh` as user SYSTEM, programs made with the real
MAC and BRF-LINKER of the pack. The carve beside it: NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/mon-analysis/233B-SetTemporaryFile/README.md`.

## 1. At the @ prompt (STF1.cmds)

| Typed | Printed |
|---|---|
| `CREATE-FILE TMPA:DATA,0` (also OUTB:DATA, TWO:DATA), `CREATE-FILE CONT:DATA,2` | nothing |
| `CREATE-FILE "TWO:DATA;2",0` | ILLEGAL CHARACTER IN PARAMETER |
| `SET-TEMPORARY-FILE TMPA:DATA` | nothing |
| `FILE-STATISTICS TMPA:DATA` | `(INDEXED FILE)(TEMPORARY FILE)`, 0 PAGES, 0 BYTES (before the mark: no type line at all) |
| `SET-TEMPORARY-FILE TMPA:DATA` again | FILE TYPE ALREADY DEFINED |
| `SET-TEMPORARY-FILE CONT:DATA` (contiguous, 2 pages) | FILE TYPE ALREADY DEFINED |
| `SET-TEMPORARY-FILE WRIT:DATA` (indexed, 1 page, 7 bytes) | FILE TYPE ALREADY DEFINED |
| `SET-TEMPORARY-FILE TWO:DATA`, then `TWO:DATA;1` | nothing, then FILE TYPE ALREADY DEFINED |
| `COPY-FILE TMPA:DATA,WRIT:DATA` (write into the temporary file) | nothing; TMPA:DATA then 1 PAGE, 7 BYTES, OPENED 1 TIME, still temporary |
| `COPY-FILE OUTB:DATA,TMPA:DATA` (read it) | nothing; **TMPA:DATA then 0 PAGES, 0 BYTES**, OPENED 2 TIMES, OPENED FOR READ set, still `(INDEXED FILE)(TEMPORARY FILE)`; OUTB:DATA has the 7 bytes |
| `LIST-FILES` | all five files, TMPA:DATA among them (the object entry stays) |

The first runs typed the names without a type (`SET-TEMPORARY-FILE TMPA` with only TMPA:DATA there): NO SUCH FILE
NAME. Every `FILE-STATISTICS` asks `OUTPUT FILE:`; an empty answer lists to the terminal.

## 2. Names, other users, log-out (STF2.cmds)

| Typed | Printed |
|---|---|
| `SET-TEMPORARY-FILE TS` (TS:SYMB there, made empty) | nothing; TS:SYMB is then `(INDEXED FILE)(TEMPORARY FILE)` |
| `SET-TEMPORARY-FILE TD` (only TD:DATA there) | NO SUCH FILE NAME |
| `SET-TEMPORARY-FILE (SYSTEM)TEST:SYMB` | NO SUCH FILE NAME (whether SYSTEM has TEST:SYMB on this pack was not looked at) |
| `SET-TEMPORARY-FILE (NOUSER)X:DATA` | NO SUCH USER NAME IN MAIN DIRECTORY |
| `SET-TEMPORARY-FILE T#D:DATA` | ILLEGAL CHARACTER IN PARAMETER |
| `SET-TEMPORARY-FILE TD:DATA`, `COPY-FILE TD:DATA,WRIT:DATA` | nothing; TD:DATA 1 PAGE, 7 BYTES, temporary |
| `LOGOUT`, log in again, `LIST-FILES`, `FILE-STATISTICS TD:DATA` | TD:DATA still there with 1 PAGE, 7 BYTES, temporary: a log-out deletes nothing |

So a name with no type is `NAME:SYMB` here, not `:DATA` as the manual says (ND-60.128.5 SET-TEMPORARY-FILE:
"default type = :DATA"). The contents go only at the close after a read.

## 3. What the carve says it does

`MCTAB[233B]` = `STEFI` 106052B, mode 3, `MSTMP` 120236B. The body at 120246B reads the object entry and refuses
with 103B (FILE TYPE ALREADY DEFINED) when any of bits 0-11 of the file type word (entry bytes 28-29) is set; else
it sets bit 8 and bit 3 (indexed). That is what section 1 shows: a new empty file has type word 0 (no type line),
a written indexed file has bit 3, a contiguous file bit 4, a marked file bits 3 and 8.

## 4. From an ND-100 program (probes MOYR, MOYS, MOYV, MOYW)

As SYSTEM, `tools/image/lane2-nd100.sh`. Each line: case number, S (skip) or N (P+1), then A D T X after the call.

MOYR, MON 233 with X the text and A 11B, D 22B, T 33B loaded:

| Case | Text | Answer |
|---|---|---|
| 04 | `T233A:DATA'` (made empty by 70B CREATE-FILE before) | S, A D T as loaded |
| 05 | the same again | N, A 103B (FILE TYPE ALREADY DEFINED), D T as loaded |
| 06 | `T233B'` (T233B:SYMB there) | S |
| 07 | `NOSUCH:DATA'` | N, A 056B |
| 10 | `(SYSTEM)T233C:DATA'` | S |
| 11 | `T2#3:DATA'` | N, A 021B |

Then 70B `COPY-FILE T233A:DATA,MOYR:MAC` wrote the temporary file and `COPY-FILE T233C:DATA,T233A:DATA` read it:
off the pack afterwards (`ndtool -t`), T233A:DATA 0 bytes 0 pages, T233C:DATA 4533 bytes.

MOYS, MOYV, MOYW: two files each, made by 70B CREATE-FILE, marked by MON 233 (skip each), filled by 70B
COPY-FILE from the probe's own :MAC (4852 bytes, 3 pages), then MON 50B with the access code and MON 43B
(both skip). Off the pack afterwards:

| File | Access code | After the close |
|---|---|---|
| TA | 1 sequential read | 0 bytes, 0 pages |
| TB | 3 random read | 0 bytes, 0 pages |
| TC | 2 random read or write | 4852 bytes, 3 pages |
| TD | 4 sequential read or write | 4852 bytes, 3 pages |
| TE | 0 sequential write | 0 bytes, 3 pages |
| TF | 5 sequential write append | 4852 bytes, 3 pages |

So the contents go at a close after an open for read only (codes 1 and 3). Code 0 left 0 bytes but kept the
pages; whether a file that is not temporary does the same after an open with code 0 was not measured here.
Codes 8 and 9 were not tried.

## 5. LIST-FILES from 70B (probe MOYP)

`tools/image/nd100-probes/MOYP.MAC`, as SYSTEM: 70B with `WHO-IS-ON`, `LIST-FILES MOY,TERMINAL`, `WHO-IS-ON`.
All three came back without a key. Case 2 printed the five SYSTEM files that start MOY (`FILE 92 :
(PACK-ONE:SYSTEM)MOYR:MAC;1` ... `FILE 100 : (PACK-ONE:SYSTEM)MOYP:BRF;1`), the first line straight after the
probe's `000002:` (nothing before it), each line ending CR LF, then the normal return with A D T X as loaded
(`N 000024 000001 000002 000003`). So the wait of `LIST-FILES MOY` and `LIST-FILES MOY,` (probes MOYL, MOYN,
`s85-command-lines-70b-lane2-2026-12-13.md`) comes from the output file left out: with it given, nothing waits.
What SINTRAN asks there was still not seen.
An output file other than the terminal was not measured from a program.

## 6. Codes 8 and 9, and files the program never closed (probes MOYX, MOYY)

`tools/image/nd100-probes/MOYX.MAC`, as SYSTEM, built from MOYV: TG and TH made, filled with 4880 bytes (3
pages) and marked temporary with 233B, as in section 4. Their access word on the pack (`ndtool --stat`):
public R, friend RWA, own RWAD.

| File | MON 50B code | Answer | After |
|---|---|---|---|
| TG (indexed) | 8 (10B) | P+1 (error), A 102B | 4880 bytes, 3 pages |
| TH | 9 (11B) | opened, file number 101B; MON 43B closed it (skip) | 4880 bytes, 3 pages |

So code 8 was refused on a file the owner may not give that code to, and neither code emptied the file.
Code 8 on a contiguous temporary file was not measured.

`tools/image/nd100-probes/MOYY.MAC`: TI and TJ opened with code 1 and left open; the program ended with
MON 0 and no MON 43B. Off the pack afterwards both were 0 bytes and 0 pages: the end of the program closed
them as a close would, and an open for read emptied them (section 4, codes 1 and 3).

ndmonlib already behaved so; its test `test/unit/test_temporary_file.c`
`test_close_codes_8_9_and_end` checks the three cases.
