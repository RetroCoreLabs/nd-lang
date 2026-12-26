# S3CFG-COPY - SINTRAN III configuration (screen program)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not found. The screen gives the product number ND-211024E01. The only ND-211024 document found is the label of the C01 floppy (SINTRAN III Configuration Program, `S3-CONFIG-C00:PROG` and `DDBTABLES-E07:VTM`), which says nothing about how to use it. The test root also has
`(SYSTEM)S3-CONFIG-E01:PROG`, which was not run.

**What it is for:** a full-screen program that shows the SINTRAN III configuration by topic
(background programs, communication, LAMU, SCSI, XMSG, nucleus and more), and by its menu can
generate a new one.

**Status in sintranx:** starts, shows its menu, and shows the BACKGROUND and IO-COMM figures. How to
leave it and how to edit a value were not found. Nothing was generated. Not compared with real
SINTRAN III.

## Where it is

`(SYSTEM)S3CFG-COPY:PROG` in the test root (md5 b36a7e61b84e2f0dab17128cbbdc28f9).

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `S3CFG-COPY`. A box headed
`SINTRAN III configuration` and `ND-211024E01` shows the menu:

```
BACKGROUND     IO-COMM     LAMU      SCSI     XMSG         NUCLEUS
VARIOUS        DISPLAY     PRINT     HELP     GENERATE     EXIT
CONFIG:
```

## What was seen

| You type | You see |
|---|---|
| RETURN (cursor on BACKGROUND) | a table with the columns Current, Next, Max and Input: `Number of TADs` 10, `Number of batch processors` 5, `Number of spooling programs` 8, `Number of background programs` 34, `Background allocation` Present, `Number of Symbolic Debugger segments` 8, `Number of ND-500 processes` 48, `Number of remote file access segments` 16, `System segment size` 5, `Mon ADP` 0. Below it: `Return: ↖ or .` and `Field info: HELP or ?`. |
| `.`, then `EXIT` and RETURN | the IO-COMM table: `Number of HDLC connections` 11, `Number of synchronous modems on HDLC` 6, `Number of X.21 connections` 1, and three tables to edit (`Define spooling device numbers`, `Define HDLC interface as HDLC or modem`, `Define printer type`, edited with `<>` or `E`). The typed `EXIT` ended up as `1??` in the X.21 Input field. |

## What does not work yet

- How to leave the program was not found. Typing `EXIT` inside a table goes into a field, and
  ESCAPE changed nothing on the screen within 5 seconds.
- Where the Current values come from (the running system or a file) is not known.
- LAMU, SCSI, XMSG, NUCLEUS, VARIOUS, DISPLAY, PRINT, HELP and GENERATE were not tried.
