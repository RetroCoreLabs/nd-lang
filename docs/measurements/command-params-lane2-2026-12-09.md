# Empty and missing command parameters on lane 2 (2026-12-09)

Why: the owner typed `@li-fi,,,,` in a test sintranx and got `NO SUCH FILE NAME`. This page holds what
real SINTRAN III VSX/500 L does with the same lines, and how its file system reads the parameters.

Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, on a private copy of
`~/repos/nd100x/ND5000.IMG`, run by `tools/image/lane2-commands.sh` (three runs). The work user LANE2
had three files put on the copy: `A:SYMB`, `AB:DATA`, `XY:SYMB`. Every form was typed with RETURN; a
question was answered with an empty RETURN. No real ND hardware is used.

## 1. How S3FS reads a parameter (carve, SINTRAN III L07)

Source: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/006-S3FS.dis` and
`003-S3CP.dis`, read word by word. All addresses octal.

- The command word: S3CP SINCO (`051611B`) looks the word up with COMAB (`035344B`); the word ends at
  any character that is not a letter, digit, `*` or `-`, and that character is given back for the
  command to read (ABL1 `035457B`, item 2 of `re/command-processor`).
- LIST-FILES is S3FS LIFIL (`155476B`), FILE-STATISTICS is FILST (`155500B`), the same body with the
  SSK bit set. COPY-FILE (`126312B`) and LIST-USERS (`145374B`) call the same reader.
- The reader is **CLPAR (`044777B`)**. One call reads one parameter from the line buffer (`144744B`)
  at the read position (B-145, cell `144033B`):
  - spaces are passed over (`045125B`-`045144B`);
  - if the line ends there (CR), the parameter is **missing**: at the terminal the question is printed
    and a new line is read into the same buffer (`046026B`-`046103B`); inside a MODE or batch job
    (B-103 not 0) the parameter is empty and nothing is asked (`046026B`-`046034B`);
  - else the characters up to a space, a comma or CR are the parameter, at most 80 (`045145B`-`045203B`);
    the **one** space or comma that ended it is taken (`045204B`), CR is not;
  - so a comma straight away is an **empty** parameter, and `A ,B` is A, an empty one, then B.
- The question text comes with the call: `SSFILE NAME: '` (DFSNA `043474B`), `SFOUTPUT FILE: '`
  (DOUTF `043775B`); the first two letters are the kind of parameter, the rest is printed.
- The output file: COLFI (`033571B`) calls CLPAR for OUTPUT FILE:; an **empty** name takes the default
  file, the terminal (`033604B`-`033617B`), with no open by name.
- A command reads only the parameters it wants. What follows on the line is not read.

## 2. LIST-FILES

| Typed | Questions | Printed |
|---|---|---|
| `li-fi` | `FILE NAME:` (RETURN), `OUTPUT FILE:` (RETURN) | A:SYMB, AB:DATA, XY:SYMB |
| `li-fi,,,,` | none | A:SYMB, AB:DATA, XY:SYMB |
| `li-fi ,,` | none | all three |
| `li-fi  , ,` | none | all three |
| `li-fi ,` | `OUTPUT FILE:` | all three |
| `li-fi ,terminal` | none | all three |
| `li-fi ,,terminal` | none | all three |
| `li-fi (sys)` | `OUTPUT FILE:` | every SYSTEM file |
| `li-fi (sys).` | `OUTPUT FILE:` | `FILE-ACCESS REENTRANT SEGMENTS NOT LOADED` |
| `li-fi a` | `OUTPUT FILE:` | A:SYMB, AB:DATA |
| `li-fi a,` | `OUTPUT FILE:` | A:SYMB, AB:DATA |
| `li-fi a,,` | none | A:SYMB, AB:DATA |
| `li-fi a,terminal` | none | A:SYMB, AB:DATA |
| `li-fi a ,terminal` | none | A:SYMB, AB:DATA |
| `li-fi a  terminal` | none | A:SYMB, AB:DATA |
| `li-fi a , terminal` | none | A:SYMB, AB:DATA |
| `li-fi a b` | none | `NO SUCH FILE NAME` (output file B) |
| `li-fi ,a` | none | nothing on the terminal (output file A) |
| `li-fi xy,,` | none | XY:SYMB |
| `li-fi q,,` | none | nothing (no file starts Q) |

A listed file is one line `FILE n : (PACK-ONE:LANE2)A:SYMB;1`, right after the echo of the line.
**An empty file name lists every file of the user; an empty output file is the terminal.**

## 3. FILE-STATISTICS

`fi-st`, `fi-st,,,,`, `fi-st ,,`, `fi-st ,terminal`, `fi-st ,,terminal`, `fi-st a`, `fi-st a,terminal`
and `fi-st (sys)` asked and selected exactly as LIST-FILES above; each file line is followed by its
statistics lines (access, opened, created, pages and bytes).

## 4. COPY-FILE

`co-fi` is `AMBIGUOUS COMMAND` on this system (6 forms tried), so `copy-file` was typed.

| Typed | Questions | Printed |
|---|---|---|
| `copy-file` | `DESTINATION FILE:`, `SOURCE FILE:` (RETURN to both) | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file,,,,` | none | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file ,,` | none | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file c1` | `SOURCE FILE:` | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file c2,` | `SOURCE FILE:` | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file c7,,` | none | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file ,a` | none | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file c6 ,a` | none | `""` then `AMBIGUOUS FILE NAME` |
| `copy-file c3,a` | none | `"C3"` then `NO SUCH FILE NAME` |
| `copy-file c4,a,` | none | `"C4"` then `NO SUCH FILE NAME` |
| `copy-file c5 a` | none | `"C5"` then `NO SUCH FILE NAME` |

`copy-file c6 ,a` is the line that tells the two readings apart: the space ends C6, the comma is an
empty source file, and A is not read. That is CLPAR as read in section 1.

## 5. Other commands

| Typed | Questions | Printed |
|---|---|---|
| `li-us,,` | `OUTPUT FILE:` | the ten users |
| `li-us ,,` | none | the ten users |
| `li-us` | `USER NAME:`, `OUTPUT FILE:` | the ten users |
| `li-us ,` | `OUTPUT FILE:` | the ten users |
| `who-is-on,,` | none | `===>      1  LANE2`, `670  SYSTEM` |
| `cr-fi q1 ,0` | none | nothing; Q1:DATA made |
| `cr-fi q2,,` | none | nothing; Q2:DATA made |

`li-us,,` asks and `li-us ,,` does not: one comma straight after the command word is the separator
between the word and the parameters, as a space is; the comma after it is the empty first parameter,
then the line ends.
