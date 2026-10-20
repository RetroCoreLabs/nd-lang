# The file routines of PLANC-LIB: what the library does between the call and the monitor

Measured 2026-10-20 on the real PLANC-500 G, the real ND Linker B01 and the real `PLANC-LIB` under nd500x
(`ND500X_MONLOG=1`, which prints every monitor call with its parameter words to the emulator's standard error;
the oracle script keeps that in `run.log.err`). Companion of `file-routines-2026-10-20.md`, which has the
compiler side (what the object looks like). Nothing was changed in the compiler or in nd500x.

Probes (new): `tests/oracle/filelib/M01` to `M05` (`.PLNC` = source, `.mon` = the monitor calls of the run, cut
down to the call, its IN and OUT parameter lines and the text the program printed). `T1905` was run too. The
steps below were read from the linked domain with `nd500-dis -a` (a domain holds only the library routines the
program calls). Run one with `ND500X_MONLOG=1 tools/oracle/planc500-oracle.sh X.PLNC out/X`.

**Reading the log:** the `IN  Name: 0x.. (n)` lines are the raw parameter words (decimal in brackets). The
long `[OPEN/OpenFile]: IN: ...` and `WriteToFile ... NoOfBytes=` lines print numbers in OCTAL (`NoOfBytes=24` is
20, `pos=2020` is 1040).

## The shape of every routine

Each routine is two levels. The outer one (the `#OPFI` etc. that the compiled code calls) works out the
parameters; the inner one only holds the monitor call and `IF K RET`. Neither routine makes an error code. An
error is the K flag set by the monitor, and the code in W1 is the monitor's (ERRCODE in the handler).

| Routine | Monitor call | Parameters the monitor sees | What the library does first |
|---|---|---|---|
| `#OPFI` (OPEN) | 50B OpenFile, 4 words | FileNo = 0 (always, the file number comes back), AccessCode, name descriptor, type descriptor | decode the access text (below); copy name and type to local buffers, upper-case them, end each with the byte 27B |
| `#CLFI` (CLOSE) | 43B CloseFile, 1 | the file number as given | nothing |
| `#FILO` (FILESIZE) | 62B GetBytesInFile (RMAX), 2 | file number; the size comes back in the second word and is returned in W1 | nothing (value not changed) |
| `#BLACK` (BLOCKSIZE) | 76B SetBlockSize (SETBS), 2 | file number, block size | block size = (n shifted right 1) shifted left 1: the lowest bit is cleared (`W SHA R1,-1` in the outer routine, `W SHA R1,1` in the inner) |
| `#UTFI` (OUTPUT) | 120B WriteToFile (WFILE), 5 | file number, ReturnFlag = 0, buffer address, BlockNo = the record number as given, NoOfBytes | NoOfBytes from the array bounds (below) |
| `#INFI` (INPUT) | 117B ReadFromFile (RFILE), 5 | file number, WaitFlag = 0, buffer address, BlockNo, NoOfBytes | the same |

There is also 73B SMAX (set maximum bytes) behind a routine of the same library. It is not one of the six and
was not called by any probe.

## Access text to AccessCode (M01, M02)

The outer `#OPFI` takes the FIRST TWO characters of the text (a one-character text is padded with a blank;
lower case is turned to upper case; every character after the second is ignored) (blanks are skipped, see docs/measurements/file-routines-host-2026-10-20.md; corrected 2026-10-20) and looks them up in a ten-entry
table in the program's data (domain data offset 1094H, 8 bytes per entry: two characters, two zero bytes, a
word with the code; dumped from the domain file). No match gives -1. Only then the whole text is compared
for equality with `READ` (code 11) and with `WRITE` (code 10), both upper case, no case folding. The code goes to
the monitor as it is.

| Text | AccessCode sent | nd500x answer | Probe |
|---|---|---|---|
| `W` | 0 | open | M01 |
| `R` (also `r`, ` R`) | 1 | open | M01, M02 |
| `WX` (also `Wx`, `WXA`) | 2 | open | M01, M02 |
| `RX` (also `RXA`, `RXW`, `R  X`) | 3 | open | M01, M02 |
| `RW` | 4 | open | M01 |
| `WA` (also `wa`) | 5 | open | M01, M02 |
| `WC` | 6 | open | M02 |
| `RC` | 7 | open | M02 |
| `D` | 8 | open | M02 |
| `DC` | 9 | open | M02 |
| `WRITE` | 10 | error 68 | M02 |
| `READ` | 11 | error 68 | M02 |
| `Q`, `A`, `RA`, `XX`, `XR`, `W,A`, `READ-WRITE`, `read` | -1 (FFFFFFFFH) | error 68 | M01, M02 |

So `Q` is not a text the library knows: it sends -1. The table gives the codes the ndmonlib comment in
`mon_50B_OpenFile.c` lists (0 sequential write, 1 sequential read, 2 random, 3 random read only, 4 sequential
read or write, 5 append, 6 and 7 common contiguous, 8 and 9 direct); the names of the columns are from that
comment, not measured.

## Where error 68 is made

Not in the library. The library sends -1 (or 10, 11) and nd500x's ndmonlib handler 50B refuses any access
code above 9 with `MON_ERR_NO_SUCH_ACCESS_CODE` = 68 (104B; ndmonlib `mon_50B_OpenFile.c`, "Invalid access
code" in the log). The ERRCODE the PLANC handler sees is that 68. What the real SINTRAN III monitor does with
-1, 10 or 11 is not measured here.

The other codes seen in the handler, all from nd500x's monitor handlers (names from ndmonlib `mon_errors.h`):

| Code | Case | Probe |
|---|---|---|
| 18 (022B No such page) | INPUT of record 40 of a one-page file | M03 |
| 62 (076B File already exists) | CreateFile over an existing file (my probe, not a library call) | M02 |
| 85 (125B Not open for random write) | OUTPUT to a file opened `R` and to one opened `W` | M03 |
| 90 (132B No file opened with this number) | CLOSE 77 (never opened); FILESIZE of a file just closed | M03 |
| 124 (174B Illegal parameter) | BLOCKSIZE with a value that gives 0 (n = 0 or 1) or 100000 | M03, M04 |

A failed INPUT left `n` at 2 (M03, the value printed after the handler); why is not read.

## The sizes (M03, M04, M05, T1905)

* **NoOfBytes of OUTPUT and INPUT** is the array length rounded UP to an even number of bytes:
  `((high - low + 1) + 1)` shifted right 1, then left 1. BYTES(0:19) 20, BYTES(0:18) 20, BYTES(0:0) 2,
  BYTES(3:7) 6 (M03, M04). The monitor was asked for the even number.
* **The value `OUTPUT(...) =: n` / `INPUT(...) =: n` returns** is `high - low + 1` of the array, NOT what the
  monitor moved: BYTES(0:18) gave n = 19 although 20 bytes went to the monitor; INPUT of a record that was
  never written gave n = 16 (T1905). The outer routine subtracts the bounds after the call; it does not read the
  monitor's answer.
* **The record number** goes to the monitor unchanged as BlockNo (2, 0, 40, 16, -1 seen). The byte the
  record starts at is the monitor's work: record x starts at x times the block size. nd500x's default block size
  is 512 (record 1 ended at 528, record 3 at 1556 in M03), after `100 BLOCKSIZE` it is 100 (record 3 ended at 320).
* **The 16 in T1905** is two things. `rec` is BYTES(0:15): NoOfBytes = 16, so every `n` is 16 and the
  `16 bytes` text. And `INPUT(f, k*16, rec)` with `64 BLOCKSIZE`: record 16 starts at 16 times 64 = byte 1024, the
  same place as record 2 at the default 512 (monitor positions 1040 for both), so the same `record number 2 `
  comes back. Both facts are in the log of T1905.
* **FILESIZE** returns the monitor's byte count unchanged. nd500x answers 2048 for a file made with one page
  after writes inside that page (M03, T1905), 0 for a file made with no page, 16 after one 16-byte write at
  record 0, and 5016 after a write at byte 5000 with a block size of 1000 (M05). That fits
  "the larger of the made size and the end of the last write"; only these four points were measured, the source
  of the rule in ndmonlib was not read. SINTRAN III gave 1040 for T1905 (BUGS.md B10 part 2, lane 2); it was not
  run again here.

## Name and type text (read in the code, one case run)

The name is copied up to 149 characters, the type up to 4 characters; both are upper-cased and end with the byte
27B; a literal `'M01DATA'` and `'DATA'` arrived as `M01DATA` and `DATA` (M01). The data holds the text `SYMB`
next to the access table, which the outer routine seems to use when no type is given. Not run.

## What is still unmeasured

* The real SINTRAN III answer for every row above (access codes 10, 11, -1; error codes; FILESIZE rule). Only
  T1905 and T1907 were ever run there (BUGS.md B10 part 2).
* (Answered 2026-10-20, docs/measurements/file-routines-host-2026-10-20.md: blanks of the access text are skipped, so ` R` is `R` and `R  X` is `RX`; an empty type is `SYMB`, a lower-case name is upper-cased, a type is cut at 4 characters. Still not run: a name over 149 characters.)
* A file number that is not 65: the probes all got 65 (101 octal in the log) because the file was closed each time.
* Several open files at once, the reuse of numbers, a second OPEN of an open file (monitor error 105B in
  ndmonlib, not run).
* FILESIZE of a file of several pages made by CreateFile, and what a block size above one page does to it.
* The routine behind 73B SMAX and `#OPFI`'s default-type use.
* The odd `n` after a failed INPUT (2).
