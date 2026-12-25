# BRF-EDITOR - list and change BRF object files

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The SINTRAN utility programs list (ND-10022S) names BRF-EDITOR as part of
the Subsystem Package (ND-10005/10044).

**What it is for:** BRF-EDITOR works on BRF files, the object files that compilers write and that
the BRF linker loads. Its own HELP list shows what it does: list the units and entries of a file,
copy, append, fetch and delete units, rename a symbol, and make library files.

**Status in sintranx:** starts, answers HELP, lists the entries of a BRF library and exits. Only
`HELP`, `LIST-ENTRIES` and `EXIT` were tried. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)BRF-EDITOR:PROG` in the test root.

## Start it

```
@BRF-EDITOR

BRF-EDITOR 83.12.01

*
```

`*` is its prompt. `HELP` lists its commands, from `EXCHANGE-UNITS <SOURCE FILE> <DESTINATION FILE>`
to `MAKE-LIBRARY-FILE  <SOURCE FILE> <DESTINATION FILE>`.

## List the entries of a library

This lists the PLANC run library `PLANC-1BANK-I01:BRF` (in SYSTEM). Press RETURN at
`OUTPUT FILE:` to get the list on the terminal.

```
*LIST-ENTRIES PLANC-1BANK-I01:BRF
OUTPUT FILE:
     2  5BLACK  LIB
     2  5BLACK  ENTR
     3   5OPFI  LIB
     3   5CLFI  LIB
...
   120  FREE_P  LIB
   120  FREE_P  ENTR

*EXIT

@
```

Each line is the unit number, a symbol name, and `LIB` or `ENTR`. The list goes from unit 2 to
unit 120.

## Not tried

The commands that change a file (`EXCHANGE-UNITS`, `APPEND-FILE`, `DELETE-UNITS`,
`RENAME-SYMBOL`, `MAKE-LIBRARY-FILE` and the others). Whether they work is not known.
