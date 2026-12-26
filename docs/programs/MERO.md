# MERO - merges dictionary parts (NOVA*STATUS text retrieval)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program names itself part of the NOVA*STATUS text retrieval system.

**What it is for:** by its own HELP text, it merges the dictionary parts that the program CONO makes
for a text database, or merges a dictionary for new documents into the old one.

**Status in sintranx:** starts, and HELP lists its commands. No database was merged: the test root
has no NOVA*STATUS database. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)MERO:PROG` in the test root (md5 90d17bef5846738236c4a65614a7c099). The same banner and
`COMMAND:` prompt come from `(SYSTEM)CONO` and `(SYSTEM)DCON`, which belong to the same system.

## Start it

As SYSTEM, type `MERO`. You see a box of stars with `N O V A * S T A T U S`,
`TEXT RETRIEVAL SYSTEM`, `PROGRAM` and `M E R O`, then the prompt ` COMMAND: `.

ESCAPE leaves the program (`USER BREAK AT ...`, then `@`).

## Commands that were run

| You type | You see |
|---|---|
| `HELP` | `THIS PROGRAM MERGES DICTIONARY PARTS.` and the list of commands: `NEW,<DBNAME>`, `UPDATE,<DBNAME>`, `I1,<FILENAME>`, `I2,<FILENAME>`, `W1,<FILENAME>`, `W2,<FILENAME>`, `OUT,<FILENAME>` (input, work and output files), `SAVE,I1` .. `SAVE,W2` (keep those files), and `END` (end of the commands, start merging). Then ` COMMAND: ` again. |
| `?`, `LIST`, `EXIT`, `STOP`, `QUIT` | `ILLEGAL COMMAND`, then ` COMMAND: ` |

## CONO and DCON

`(SYSTEM)CONO:PROG` (md5 e20a51e37c4281df1a519ae1a7d27813) and `(SYSTEM)DCON:PROG` (md5
3d9b0033bf74079f6ac46610c96ca7e1) show the same box and ` COMMAND: ` prompt. Their HELP texts:

- CONO: `THIS PROGRAM INVERTS THE RAW TEXT.`, `THIS IS A QUITE TIME CONSUMING PROCESS!`, and the commands
  `NEW`, `UPDATE`, `DIUPDATE` (with a database name), `INPUT`, `COMMON` (with a file name),
  `DOCUMENT`, `PARAGRAPH`, `SENTENCE`, `WORD` (separators) and `END`. It also names `INITIAL`, `LIST`,
  `TEXTOUT`, `OUT1`, `OUT2`, `PRIVACY`, `PASSWORD`, `EXCLUDE`, `REPLACE`, `PREFIX`, `SPECIAL`, `ALPHA`,
  `STANDARD`, `STOP`, `STACK`, `TREE`, `HASH` and `BATCH`, and says to see the users guide.
- DCON: `THIS PROGRAM SCANS THE DICTIONARY OF THE DATA BASE AND WRITES A SEQUENTIAL DICTIONARY WHERE
  REFERENCES TO SPECIFIED DOCUMENTS ARE DELETED`, with the commands `DATABASE`, `INPUT`, `OUTPUT`,
  `INDEX`, `DELETE,N,M,...`, `LOGDEL` and `END`.

ESCAPE leaves both. Neither was given a database.

## What does not work yet

- Nothing was merged; there is no database to merge. What `END` does with no files was not tried.
- The only way out that was found is ESCAPE. Whether `END` with no input also leaves is not known.
