# DUNGEON: the opening-hours check, and why it passes or fails

DUNGEON (`(GAMES)DUNGEON:PROG`) checks the time when it starts. If the check says "closed", it
prints the black-armour text that ends "You shall not pass." and stops. In sintranx the same
start passed once in eight runs, all on the same day and hour. This page records what the check
reads and how it decides.

## How the program file maps to addresses

Program address = file word offset minus 400B. This was checked at two points: the word at
program address 117731B is `MON 113` (153113B), and the word at 103156B is `MON 2` (153002B).
Those match the two return addresses in the MON log (117732B and 103157B).

## What (GAMES)TIDER:DUN holds

The file is 309 bytes of text with the parity bit set. With the parity bit removed it reads:

| Line | Content |
|---|---|
| 1, 2 | `21111984` twice: the two OWNDAY-BEGIN dates, DDMMYYYY = 2 November 1984 |
| 3 to 6 | 24 bytes of 000 each (NUL bytes, not the digit `0`) |
| 7 to 9 | empty |
| 10 on | the help text: `The format is:`, `OWNDAY-BEGIN DDMMYYYY` (twice), `WEEKDAYS -!`, `WEEKENDS !-  one digit for each hour - 0=open, 1=closed.`, `OWNDAYS !`, `HOLIDAYS -!` |

So the four hour rows (weekdays, weekends, own days, holidays) are meant to hold 24 digits, one
per hour. In this copy they hold NUL bytes instead. How the FORTRAN read turns a NUL byte into a
number has not been checked.

## The check routine

The check is the routine at 067732B. It is called once from the start-up routine at 034206B,
which prints the "You shall not pass" text when the check returns 0 (`JAZ` at 034224B).
The routine does this, in order:

1. It reads TIDER:DUN with FORTRAN READ calls.
2. It calls MON 113B GetCurrentTime through the small library routine at 117731B, with a
   7-word buffer. Element k of the buffer is word k-1 of the MON 113B answer: 1 basic units,
   2 seconds, 3 minutes, 4 hours, 5 day, 6 month, 7 year.
3. It uses these clock words:

| Element read | MON 113B word | Use |
|---|---|---|
| 7 (070047B) | year | year minus 1981 (the constant at 070156B is 003675B = 1981) |
| 6 (070053B) | month | index into a month table, for the day number |
| 5 (070056B) | day | day minus 1, added to the day number |
| 3 (070117B) | **minutes** | the column in the hour table |

   Elements 1, 2 and 4 (units, seconds, hours) are not read.
4. It works out a day number from year, month and day, adding 365 per year (070157B =
   000555B) and one leap day. The day number modulo 7 picks the weekday or weekend row. The
   OWNDAY dates and a holiday routine at 070346B (it does an Easter-style calculation) can
   change the row.
5. At 070327B it takes A = row x 24 + element 3, and reads that cell of the table
   (`LDA I ,B ,X -170`). A non-zero cell gives 0 ("closed", you shall not pass). A zero cell
   gives 1 ("open"). The 24 comes from 070344B = 000030B.

## What this means

- **Which time word decides.** The column is element 3 of the buffer, which is the **minutes**
  word, not the hours word. Minutes run 0 to 59, but a row has only 24 cells. So from minute 24
  on, the index runs into the next row, or past the end of the table.
- **The eight runs.** All eight were at hour 23 on 25 December, so year, month, day and the row
  choice were the same in every run. Only the minute changed (29 to 33). That fits a result that
  depends on the minute. Run 6, at minute 32, passed; the runs at minutes 29, 30, 31 and 33
  failed.
- **Not validated:** that two runs in the same minute always give the same result. It needs a
  run with the clock pinned to one minute, and none was made. The values of the table cells
  past column 23 are not known either.
- **The year.** sintranx gives 1996 (003714B) for 2026 on purpose. ndmonlib's clock moves the
  host date 30 years back (`MON_DATE_YEARS_BACK` = 30 in `mon_clock.h`, used by
  `mon_date_host_to_sintran()`), and the 113B handler returns the full year. The handler's own
  notes say real SINTRAN III gave the full year too (003704B = 1988 on the measured pack). The
  year changes only the day number, so it changes only which row is picked (weekday, weekend,
  own day or holiday). It does not move the column.
- **Same as real, or a clock defect?** The word order is the manual's: SINTRAN III Monitor Calls
  (ND-860228.2 EN), MON 113B. A probe on the real SINTRAN III (VSX/500 L, run on the nd100x emulator) also showed basic units first and
  seconds in the next word. So on a real machine this program would also index the table by
  the minute. The pass or fail then depends on the minute and on what lies past column 23 of
  the table. Nothing found here points to a wrong 113B answer in sintranx. **Not validated** on
  a real machine: no DUNGEON run with a known minute has been compared.

## On real SINTRAN III (boot 115, not a clean run)

DUNGEON was run once on real SINTRAN III (VSX/500 L on the nd100x emulator), command file `DOCDUN1`.
That pack had no `(GAMES)DINDX:DAT`, and `(GAMES)DUNGEON:LOG` had the default rights, not 3135B.

- The trace shows DUNGEON's MON 113B call (return address 117732B), and then the game goes straight
  on to output from 103157B. The screen shows `I can't open "DINDX.DAT".` and then the grey-figure
  text that ends `INITIALIZATION FAILURE`, not the black-armour "You shall not pass" text. So on
  that run the hours check said "open", and the game failed later, at the missing DINDX file.
- The seven words that 113B returned are not in the trace (it logs registers only), so the minute
  of that run is not known. The rule above can therefore not be checked against this run.
- A fixed command file, `DOCDUN2`, puts DINDX:DAT on the pack, sets the log's rights, lists both
  before the run, and runs DUNGEON twice about a minute apart.

## Still open

- Run DUNGEON with the sintranx clock pinned to a chosen minute, twice per minute. That shows
  whether the result follows the minute alone.
- Read how the FORTRAN READ stores the NUL rows, and what memory follows the table.
- Run the same minutes on real SINTRAN III (lane 2) with the same TIDER:DUN, to compare.
