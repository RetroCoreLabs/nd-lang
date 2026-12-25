# TF-LIB-COMPRESS - make the NOTIS-TF macro library smaller

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** its own start text says it "will remove unnecessary blanks, line feeds etc.
from the NOTIS-TF standard library", so the macros take less room while TF runs. It is meant to be
run once when NOTIS is installed. The input library must be in 16-bit format.

**Status in sintranx:** it reads the library and writes a smaller copy. Tried on one file. Not
compared with real SINTRAN III.

## Where it is

In the test root as `(NOTIS)TF-LIB-COMPRESS:PROG`. The library tried is
`(NOTIS)NOTIS-TF-SW-N05:LIB` (87930 bytes).

## Run it

The output file must exist first; without it the program answers `NO SUCH FILE NAME` and asks
again.

```
@CREATE-FILE ZZTF:LIB,0
@(NOTIS)TF-LIB-COMPRESS
This program will remove unnecessary blanks, line feeds etc. from the NOTIS-TF standard library.
...
Input file (default type :LIB): (NOTIS)NOTIS-TF-SW-N05:LIB
Output file (default type :LIB): ZZTF:LIB
Suppress IR-directives ("N" if no) ?
@
```

The last question was answered with RETURN only. Which answer that counts as was not checked.

`ZZTF:LIB` came out 52944 bytes. Its first part matches the input; after it, the input's comment
heading (`MAKROS F\R SVERIGE` between rows of `*`) is gone and the macro definitions follow straight
on. Whether TF runs with the smaller library was not tried.

**Test 114. Compress the TF library.** Type `CREATE-FILE ZZTF:LIB,0`, then
`(NOTIS)TF-LIB-COMPRESS`. At `Input file (default type :LIB):` type `(NOTIS)NOTIS-TF-SW-N05:LIB`,
at `Output file (default type :LIB):` type `ZZTF:LIB`, and at `Suppress IR-directives ("N" if no) ?`
press RETURN. You should be back at `@`. `FILE-STATISTICS ZZTF:LIB` should show a file smaller than
the input. Then `DELETE-FILE ZZTF:LIB`.
