# LIST-SEGMENT of a segment that exists: what L07 prints (carve and prediction, MON lane high, 2026-12-28)

For ndmonlib BUGS M234 and Q156: the prediction to read boot 766 against, so the build can follow at once. Read from
NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis` and `segments/003-S3CP.bin` (load base
030000B). Labels: **[R]** read in the code or the data; **[M]** measured; **[NV]** NOT VALIDATED.

## The routine

The command table gives LIST-SEGMENT at LISTS 072412B **[R]** (`command-processor/cmdtable-L07.generated.md` row 36).

1. 072414B-072415B: the question text at 033363B, `SEGMENT (NAME OR NUMBER (OCT)): `, then the field reader through
   072533B = 035720B **[R]**. It returns the segment number in A. How a NAME becomes the number there was not read
   **[NV]** (the unknown-name answer ILLEGAL SEGMENT NAME of boot 772 comes from that reader).
2. 072416B-072422B: the number must be above 0 and below the word at 004015B (through 072534B); otherwise the text at
   031402B, `ILLEGAL SEGMENT NUMBER` **[R]** (boot 192 measured 0 and the empty answer **[M]**).
3. 072423B-072432B: MOVEW of 8 words from the segment table: address = number * 10B (072535B) + the word at 004321B
   (through 072536B), into the command processor's buffer at 145116B (072537B) **[R]**. So an entry is 8 words.
4. The print, each text through B-35 and each number through 040325B (072542B), each line ended by CRLF 026750B
   (072544B) **[R]**:

| Line | Texts and values, in order |
|---|---|
| 1 | CR LF (the `$` that starts the text at 072221B), `FIRST PAGE:   `, entry word 2; ` LENGTH:    `, entry word 3; CR LF |
| 2 | `SEGMENT FILE: `, entry word 5 shifted right 13 (its top 3 bits); ` MASS. ADR: `, entry word 4; CR LF |
| 3 | the names of the bits set in entry word 6, each followed by its space, from bit 15 down; CR LF |
| 4 | the names of the bits set in entry word 5, the same way; CR LF |

The command loop then adds its own CR LF before the `@`.

5. Numbers (040325B): octal, right-justified in 7 places, then `B` (boot 192: `      0B`, `    376B` **[M]**).
6. The bit names, from the tables at 072352B (word 6) and 072372B (word 5); a zero pointer prints nothing **[R]**:

| Bit | Word 6 | Word 5 |
|---|---|---|
| 15 | WPM | - |
| 14 | RPM | - |
| 13 | FPM | - |
| 12 | WIP | - |
| 11 | PGU | - |
| 10 | RING2 | - |
| 9 | RING1 | DEMAND |
| 5 | - | FIXC |
| 4 | - | REE-SUB |
| 3 | PITFIXED | PROTECT |
| 1 | FIX | INHIB |
| 0 | NOCLEAR | OK |

Word 5's bits 15-13 are the segment file number (line 2), and its table has no names for them. The `OK` text has no
space after it in the data **[R]**; whether the printer adds one was not read **[NV]**. The loop runs X from 0 to 16
(17 steps); step 16 reads the first word of the next table, which is 0 for both **[R]**.

## Checked against boot 192 (LIST-SEGMENT 1, SYSTEM) [M]

`~/mlow-keep/b192-session.log`: after the echo CR LF, `\r\nFIRST PAGE:         0B LENGTH:        376B\r\nSEGMENT FILE:
      0B MASS. ADR:       0B\r\nWPM RPM FPM RING1 \r\n\r\n\r\n@`. This fits the routine: word 2 = 0, word 3 = 376B,
word 5 = 0, word 4 = 0, word 6 with bits 15, 14, 13 and 9 set (161000B), word 5 with no bits set (the empty line 4).

## Prediction for boot 766 (NV until it lands)

For any segment, the same four lines filled from its 8-word entry, numbers as `%7oB`. ndmonlib can print it only
for a segment whose entry it knows: the first page, length, segment file, mass address and the two flag words. Its
segment list (SEGMENTS.JSON, mon_segments.c) keeps a name, a number and a file, not these words, so the build needs
those values from somewhere measured (the open question for Q156), or the entry stops by name.

## Open

- How the field reader at 035720B turns a name into the number **[NV]**.
- Where the words of the table at 004321B come from for a segment ndmonlib loads itself **[NV]**.
