# What the RT LOADER writes, and keeping it between sintranx starts (test-system lane, 2026-12-18)

Question 27 on the plan page (`test-system-layout-2026-12-13.md`, "Questions for Ronny"): should the RT
loader's work survive a sintranx restart, and where should it be kept. Ronny's answer of 2026-12-18: "do #1,
but we should probably analyse the segment md documents in NDInsight to learn more, even if most of them are
LLM-made. So we may need to carve more SINTRAN code to be 100% sure how to do this right." Option 1 is a file
of ndmonlib's own under the root's SINTRANX folder, written on each change and read at start
(`rt-loader-state-kept-2026-12-17.md`).

This page: the NDInsight claims this work relies on, each checked against the symbol list or measured on
lane 2; four lane-2 runs that show what the RT LOADER writes to the pack and what is there after SINTRAN III
is started again; and what ndmonlib now keeps. Numbers are octal unless marked dec. A page is 1024 words.

## 1. The NDInsight claims, checked

Read: NDInsight `SINTRAN/OS/11-RT-SEGMENTS-AND-SEGFIL.md` sections 1-3 and
`SINTRAN/OS/22-READING-RT-AND-SEGMENT-TABLES-FROM-MEMORY.md` sections 2, 3 and 6, the RT LOADER manual
(`Reference-Manuals/ND-60.051.8 EN SINTRAN III - Real Time Loader.md`), and the list of carved L07 segments
(`tools/sintran-segment-carver/versions/L-VSX-500/segments`).

| Claim (where) | Checked how | Result |
|---|---|---|
| Segment-table entry is 8 words: SEGLI 0, PRESE 1, LOGAD 2, SEGLE 3, MADR 4, FLAG 5, SGSTA 6, BPAGL 7 (ch. 11 §1.1, ch. 22 §3.3) | L07 `SYMBOL-1-LIST.SYMB.TXT` (NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07`) | the same values |
| RT description is 26B (22 dec) words: TLINK 0, STATU 1, INPRI 2, PRITY 3, DTIM1 4, STADR 10, SEGM1 11, SEGM2 12, WLINK 13, ACT1S 14, ACT2S 15, INIPR 16, ACTPR 17, BRESL 20, RSEGM 21, RTDLG 25; 5RTSI = 26 (ch. 22 §2.2) | the same symbol list | the same values |
| RTSTA 4020, RTEND 4323, SEGTB 4320, SEGST 4321 (ch. 22 §2.1, §3.1) | the same symbol list | the same values |
| The segment table on disc is itself a segment in SEGFIL0:DATA, S3ISGT (27), at page 1275 on the L packs (ch. 11 §1.2) | `ndtool --segments` on lane 2's pack ("segment table at page 1275 of SYSTEM/SEGFIL0:DATA"); run RTP1 below wrote disc page 1403 = 128 + 1275, which `ndtool` places in S3ISGT page 0 | measured |
| Segment file 0 starts at disc page 128, a segment's page P is at disc page 128 + MADR + P (ch. 11 §2.1-2.2) | `ndtool --segments`: segment 135 MADR 63, disc page 191; RTP1 wrote disc page 191 | measured |
| Segment names are 8-word "DEFINED SEGMENT NAME" records, type 25, name packed 6 bits a character, in RTFIL:DATA and in segment S3RTFIL (10) (ch. 22 §6.5, ch. 11 §1.3) | RTFIL:DATA taken off lane 2's pack before and after DEFINE-SEGMENT-NAME RTPSEG,135 | measured: one record more, `000004 112101 030507 000135 000000 000025 000135`, decodes to RTPSEG; and pages 0, 1 and 63 of S3RTFIL written |
| The RT description holds no name; RT program names are in the linker symbol table only (ch. 22 §2.5) | RTFIL:DATA | only partly right: RTFIL:DATA also holds a name record for each RT program, the system's (DUMMY at 12071, STSIN at 12117, RTERR, ...) and the loader's (REGSA at 15123); see section 3 |
| Save copy, image copy and running copy of system segments; a cold start copies save over image, a warm start loads the image copy (ch. 11 §3, from `PH-P2-OPPSTART.NPL`) | not read in the NPL here | NOT VALIDATED here. What was measured: after lane 2's start, the RT description came back as the image data page S3IDPIT held it (section 2); which kind of start lane 2's boot is was not read |

Not used, so not checked: the record counts per pack, the C# sketch of chapter 11 section 9, RTCOMMON and the
ND-500 sections.

**Carving.** The RT LOADER's own code is segment 4, S3RTL (carved, `segments/004-S3RTL.bin`, not disassembled).
It was not needed for option 1: the layouts above are the symbol list's and the writes were measured on the pack.
It is needed before ndmonlib could write SINTRAN's own files (option 3), or to answer the open points in section 5.

## 2. Lane 2: what the RT LOADER writes, and what is there after a new start

Command files in `tools/image/lane2-commands/` (RTP1 to RTP4), run with `tools/image/lane2-commands.sh` as
SYSTEM, `LANE2_FILES` = REGSA:BRF (the lane-2 BRF of sintranx `src/tests/data`). RTP2 and RTP4 start from the pack
RTP1 and RTP3 left (`ND_BASE_IMAGE`), so they see SINTRAN III started again from a pack the loader had written.
The pages each run wrote were found by comparing the packs page by page and placing each page with
`ndtool --segments`.

| Run | Typed | Seen |
|---|---|---|
| RTP1 | `RT-LOADER`, `NEW-SEGMENT 135,2,,,`, `DECLARE-PROGRAM REGSA` (blank address), `LOAD REGSA,135,`, `END-LOAD`, `DEFINE-SEGMENT-NAME RTPSEG,135`, `LIST-SEGMENT-NAMES`, `WHAT-IS REGSA`, `EXIT-LOADER`, `LIST-RT-DESCRIPTION REGSA` | `RTPSEG 135` listed first; `REGSA 15123 DECLARED RT-PROGRAM`; LIST-RT-DESCRIPTION REGSA: ILLEGAL PARAMETER |
| RTP2 (new start after RTP1) | `LIST-RT-DESCRIPTION REGSA`, `RT-LOADER`, `LIST-SEGMENT-NAMES`, `WHAT-IS REGSA`, `WHAT-IS RTPSEG`, `EXIT-LOADER`, `RT REGSA` | ILLEGAL PARAMETER; `RTPSEG 135` listed; `REGSA 15123 DECLARED RT-PROGRAM`; `RTPSEG 135 DEFINED SEGMENT NAME`; RT REGSA: ILLEGAL PARAMETER |
| RTP3 | as RTP1, plus `CHANGE-RT-DESCRIPTION` REGSA, priority 50, segment one 135, ring 2 (the answers of RTL7), then `LIST-RT-DESCRIPTION REGSA` and `RT REGSA` | INITIAL `135B 0B 1B 1B 2 50B`, ACTUAL `0B 0B 0B 0B 0 50B`, START ADDRESS 0B, CPU 0, registers 0; RT REGSA ran (printed its six registers) |
| RTP4 (new start after RTP3) | `LIST-RT-DESCRIPTION REGSA`, `RT REGSA`, `RT-LOADER`, `WHAT-IS REGSA`, `WHAT-IS RTPSEG` | INITIAL the same, ACTUAL `0B 0B 0B 0B 0 0B`, START ADDRESS 0B, CPU 0, registers 0; RT REGSA ran; `REGSA 15123 135 0 DEFINED RT-PROGRAM`; `RTPSEG 135 DEFINED SEGMENT NAME` |

Pages written (disc page = page of the 78 643 200-byte pack, 2048 bytes each):

| Page | What it is (`ndtool --segments`) | RTP1 | RTP3 | after the new start (RTP2, RTP4) |
|---|---|---|---|---|
| 191 | segment 135 (RTPSEG) page 0: the loaded words | written | written | not written |
| 1403 | S3ISGT (27) page 0: the image copy of the segment table | written | written | not written |
| 1151 | S3IDPIT (44) page 4: the image copy of the data page, which holds the RT descriptions | not written | written | not written |
| 2159, 2160, 2222 | S3RTFIL (10) pages 0, 1 and 63 | written | written | not written |
| RTFIL:DATA | the loader's file (3154 bytes before, 3186 after: two records more) | written | written | not changed |

Other pages changed too. Pages of S3XMSGD, S3XMFI, S3IPRMA (0-2, 42, 43), S3IBOPC and pages outside the
segment files changed in the runs with the loader and in the runs without it: SINTRAN's own swapping and
logging (NOT VALIDATED one by one). Changed in both loader runs (RTP1, RTP3) and in neither run after a new
start: S3CP page 0, S3INKNA page 1, S3IERWD pages 0 and 2, S3IPRMA pages 11 and 12. Whether the loader writes
those or its run only made SINTRAN swap them out is NOT VALIDATED; ndmonlib keeps nothing of them.

**The RT description on disc.** In RTP3 the words that changed in S3IDPIT page 4 are all inside REGSA's
description at 15123 (logical 14000 is the page's first word): STATU (1) = 2 (bit 1, in use), INPRI (2) = 50
(the priority), SEGM1 (11) = 135, INIPR (16) = 004216 (the initial page tables and ring), BRESL (20) = 15123
(the reservation list, empty: it points at itself). PRITY (3), the actual priority, is 0 on disc; in memory
it was 50B before the new start, which is why ACTUAL shows 50B in RTP3 and 0B in RTP4. RTP4 read the same 22
words from the pack. The description is written as part of a whole page, so its other words (STADR and the rest)
are on disc as they were in memory: 0 here.

## 3. The name records in RTFIL:DATA

RTFIL:DATA (lane 2's pack, user SYSTEM) is one first word, the number of records, then the 8-word records:
000305 (197) and 1577 words before RTP1 and RTP3, 000307 (199) and 1593 words after them, (1577 - 1) / 8 = 197
and (1593 - 1) / 8 = 199. The two new records came last. Counted from the name, as chapter 22 counts them, a
record is:

| Word | Segment name (type 25) | RT program |
|---|---|---|
| 0-2 | name, 6 bits a character, right-justified (ch. 22 §6.5) | the same |
| 3 | segment number | segment one (WHAT-IS REGSA showed it as its second number, 135) |
| 4 | 0 | segment two (WHAT-IS showed 0) |
| 5 | 25 | low byte the type: 26 DECLARED RT-PROGRAM (REGSA in RTP1), 27 DEFINED RT-PROGRAM (REGSA after CHANGE-RT-DESCRIPTION); high byte the priority (REGSA: 024027 = 50B and 27) |
| 6 | segment number | the RT description address (WHAT-IS showed it first, 15123) |
| 7 | 0 | NOT VALIDATED: 0 for REGSA (start address 0), 040441 for DUMMY, 006101 for STSIN; it may be the start address |

The REGSA record before and after CHANGE-RT-DESCRIPTION: `011024 072301 000000 000000 000026 015123` then
`011024 072301 000135 000000 024027 015123` (words 1-6; word 0 is the record before's last word).

## 4. What ndmonlib now keeps (option 1)

ndmonlib 01aba5f and f923689 (`src/support/mon_rt.c`, `mon_rt_store_save`; test `test_rt_loader` `kept_between_starts`, 4 checks
failed before the code): after each RT LOADER line the loader's work is written to the SINTRAN root:

- `SINTRANX/RT-LOADER.json`: each RT program's place, name, RT description address, INITIAL line (segments one
  and two, NPIT, APIT, ring, priority) and start address; each loader segment's number, ring, pages, name,
  DEMAND, background, page table, RF protection, its BRF list, and the load addresses of its two word areas.
- `SINTRANX/RT-LOADER/<segment in octal>.WORDS` and `<segment>-UPPER.WORDS`: the segment's words, written only
  when they changed; files of a released segment are removed.

At the first use of the table after a start the file is read back, once; the root must be set by then, as
sintranx does (its `core_start_call` sets the root before `mon_init`). Setting the RT host reads nothing
(f923689: in 01aba5f it read the file, and the release build of `test_host_services` crashed). Programs start PASSIVE with ACTUAL 0B 0B 0B 0B 0 0B,
never started, CPU time 0 and registers 0, as RTP4 showed. A line whose work cannot be written stops by name.
What is not kept, because lane 2 does not show it on the pack or it was not measured: the run state (actual
line, started, CPU time, registers, REPEAT), RTOFF, the user who started it, the RT account block and
termination handling.

This is ndmonlib's own file, not SINTRAN's layout: WRITE-SEGMENT's MASS ADDR. column (the segment's page in
SEGFIL0) still cannot be printed true, and programs that read SEGFIL0:DATA or RTFIL:DATA would not find the
loader's work there (option 3 of question 27).

## 5. Open

- Which start lane 2's boot is (a warm start from the image copies, or a cold one): not read. The RT
  description came back as S3IDPIT held it.
- RTP1 and RTP2: LIST-RT-DESCRIPTION and RT of a program that is only declared gave ILLEGAL PARAMETER both
  before and after the new start, and S3IDPIT was not written. ndmonlib keeps a declared-only program as a
  program (it did so before this change too); whether SINTRAN has an RT description for it at all is not known.
- Word 7 of an RT program's RTFIL record: not known.
- Whether the registers and CPU time a program had after a run are on the pack after a new start: RTP4 showed 0,
  but REGSA's register block was not listed after its run in RTP3, so that run does not tell.
- RTOFF, START-RT-ACCOUNT's block and termination handling across a new start: not measured.
