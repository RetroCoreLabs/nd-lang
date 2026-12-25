# NOTIS-BG - NOTIS Business Graphics, version C04

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** NDInsight has only the floppy program descriptions for version B04 (ND-10724B, 48-bit
floating point, and ND-10758B, 32-bit). No user guide for version C04 was found. NOT VALIDATED.

**What it is for:** it makes business charts (line, column, bar, pie, text) and keeps them in the
NOTIS archive. Its top menu is `Create  Work-area  Archive  Services`. The program calls itself
`NOTIS-BG version C04`.

**Status in sintranx:** it starts, a line chart can be made, and the chart can be stored in the
archive. Fetching it back does not work yet. Not compared with real SINTRAN III.

## Before you start

On your own copy of the root, two things must be set:
- **NOTIS needs disc pages.** In `USERS.JSON`, NOTIS has `ndfs.pages_reserved` 0 (and 7236 pages
  used). Set it to 20000. With 0, every file NOTIS-BG makes fails with error 73B.
- **The printer list.** Copy `BG-PRINTERS-C01:SYMB` from the NOTIS-BG floppy to SYSTEM as
  `BG-PRINTERS:SYMB`. A copy is in `~/app-keep/nti-m8/fl/BG-PRINTERS-C01.SYMB`.

## Start it

Type `SET-TERMINAL-TYPE ,93`, then log out and log in as NOTIS (empty password):

```
@NOTIS-BG
BG: Create  Work-area  Archive  Services
    Chart-description  Data-table  Page
 NOTIS-BG version C04
```

Menu choices are single keys, with **no RETURN**: the first letter of the word.

## Make a line chart and store it

1. Press `C` (Create), `C` (Chart-description), `L` (Line). The chart form comes:
   ```
   Chart-description: 1  (Unnamed)         Chart type: Line        Form: Chart
       Chart type                : /Line??????
       Chart position (hor ver)  : /0???  5???
       Chart size (width height) : /270?  190?
   ```
2. Press `A` (Archive): the line `Fetch  Store  List  Delete  Export` comes. Press `S` (Store).
3. The store form asks `drawer`, `folder`, `document` and `description`. Type `SINTRAN` and
   RETURN, RETURN, `"APPCH"` and RETURN, then RETURN for the description.
4. You should see ` Chart description stored in archive`. The file `(NOTIS)APPCH:CDBG`
   (1519 bytes) is made.

## What does not work yet

- **Archive, Fetch does not bring the chart back.** The application lane got `RR: Unknown system`.
  In one try for this page, with drawer `SINTRAN` and document `"APPCH"`, the answer was
  `Cannot create and fetch a document. Create chart data or page`. Neither answer has been
  compared with real SINTRAN III.
- **Leaving the program was not found.** ESCAPE does not leave it. The right key or command is not
  checked.
- Data tables, pages, drawing on the screen and printing were not tried.
