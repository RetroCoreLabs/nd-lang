# PREP2B - pad a program file to whole pages

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** its own text says it "reads a :PROG file dumped in 2-bank mode and writes it to
the specified output file while filling in the missing file pages that cause problems when trying
to ftp these type of files (NO SUCH PAGE)". In short: it copies a program file and writes a filler
page where the original has none, so the copy can be sent over a network whole.

**Status in sintranx:** it copies a program file and the copy runs. Tried on one file. Not compared
with real SINTRAN III.

## Where it is

In the test root as `(CVS)PREP2B:PROG`.

## Run it

Make the output file first, then give the input and output names:

```
@CREATE-FILE ZZP:PROG,0
@(CVS)PREP2B
This program reads a :PROG file dumped in 2-bank mode
...
Output file size will be 129 pages ~ 250 kbytes
Enter input file name: (SYSTEM)MULTI-FUNCTION:PROG
Enter output file name: ZZP:PROG
Bytes in input file:            36864
Total pages to write:               19
Success on block:                0
...
Success on block:               17
No data found bl.no :               18 ..write data to fill missing page
PROGRAM END
@
```

The output file is 19 pages (38912 bytes), one page more than the 36864-byte input, and not the
129 pages the start text names. Run as a program, `ZZP` prints the same report as
`(SYSTEM)MULTI-FUNCTION`. Whether the program also works without the `CREATE-FILE` first was not
tried.
