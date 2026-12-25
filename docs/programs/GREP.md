# GREP - search a text file for a string, version 1.0

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program calls itself `Grep version 1.0  1991-04-04`. Its questions
are in Swedish.

**What it is for:** it finds the lines of a text file that hold a given string, and lists them or
counts them.

**Status in sintranx:** both the list and the count work on a small text file. Not compared with
real SINTRAN III.

## Where it is

`(SYSTEM)GREP:PROG` in the test root.

## Use

GREP prints nothing when it starts. **The first line you type is the file to search**; then it
asks three questions:

| Question | Meaning | Answer |
|---|---|---|
| (none) | the file to search | `APPT:SYMB` |
| `Ge str{ng ?` | the string to find | `HELLO` |
| `Ge utfil ( *=Terminal ) ?` | where to write the result | `*` for the terminal |
| `Ge Option ( <L(ist)>/S(hort) ) ?` | list the lines, or only count them | `L` or `S` |

With a file `APPT:SYMB` holding the three lines `HELLO WORLD`, `SECOND LINE`, `HELLO AGAIN`:

```
@GREP
APPT:SYMB
Ge str{ng ? HELLO
Ge utfil ( *=Terminal ) ? *
Ge Option ( <L(ist)>/S(hort) ) ? L
########## Grep version 1.0  1991-04-04 #############
 Searching in (PACK-ONE:SYSTEM)APPT:SYMB;1
+++++++++++ (PACK-ONE:SYSTEM)APPT:SYMB;1+++++++++++
HELLO WORLD
HELLO AGAIN
@
```

With `S` the end is:

```
########## Grep version 1.0  1991-04-04 #############
 Number of matches in (PACK-ONE:SYSTEM)APPT:SYMB;1 is     2
@
```

`{` in `Ge str{ng` is where the Swedish letter would be shown.

## What does not work yet

- Nothing known to be wrong. But because there is no prompt for the file name, typing the search
  word first makes GREP take it as the file name, and it finds nothing.
- File names with wildcards, writing the result to a file, and big files were not tried.
