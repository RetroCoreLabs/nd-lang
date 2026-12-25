# FILE-PATCHER - look at and patch the blocks of a file

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** FILE-PATCHER opens a file and shows one block at a time, as octal, as
characters or as disassembled code. It can move between blocks, search for strings and words,
and change the contents. Its own help screen lists the commands.

**Status in sintranx:** starts, shows its help, reads a text file, shows its first block as
characters, closes the file and exits. Only `H`, `R`, `A`, `C` and `E` were tried. Not compared
with real SINTRAN III.

## Where it is

`(SYSTEM)FILE-PATCHER:PROG` in the test root.

## Start it

```
@FILE-PATCHER
WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK
```

Then the screen shows `F I L E - P A T C H E R VERSION  MAY 18TH 1983` and the prompt `FP:`.
Commands are single letters, typed without RETURN. `H` shows the help screen: `+`, `-` and the
letters `A` (octal to ASCII) to `X` (extended commands), with `E - Exit`, `R - Read file` and
`C - Close file` among them.

## Read a file and show it as characters

Here the file `SORTIN:SYMB` holds the four lines `PEAR`, `APPLE`, `FIG` and `BANANA`. Type `R`,
then the file name and RETURN, then RETURN at the block size question:

```
FP: File name : SORTIN:SYMB   Block size (in words, octal) :
```

Type `A` (octal to ASCII). The screen shows the block as characters, 64 to a line:

```
Ascii of

   Byte adr.
     0000:  PEAR.APPLE.FIG.BANANA...........................................
     0100:  ................................................................
...
     1700:  ................................................................

   File is  SORTIN:PROG                                     Block no. 0
```

The bottom line says `SORTIN:PROG`, not `SORTIN:SYMB`, but the data is that of the `:SYMB` file.
Whether real SINTRAN shows the same type there is not known.

Type `C`: `Close file.` and `File closed.`. Type `E`: `Exit.` and the `@` prompt.

## Not tried

Moving between blocks, searching, the disassembler and every command that changes a file.
