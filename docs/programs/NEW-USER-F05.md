# NEW-USER-F05 - list a user's files by kind

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known.

**What it is for:** it lists the files of a user by kind: allocated, contiguous, spooling,
peripheral, terminal and temporary files, and searches for a file. The program calls itself
`N E W - U S E R          (ND/CK-880114F05 (Prel. F06))`. Its prompt is `New-User :`.

**Status in sintranx:** HELP, LIST-TEMPORARY-FILES and EXIT work. The other commands were not tried.
Not compared with real SINTRAN III.

## Where it is

In the test root as `(SYSTEM)NEW-USER-F05:PROG`.

## Commands

`HELP` asks `COMMAND :` (RETURN for all) and `OUTPUT FILE :`. With `TERMINAL` it lists:

```
EXIT
HELP
NEW-USER
LIST-ALLOCATED-FILES
LIST-CONTIGUOUS-FILES
LIST-SPOOLING-FILES
LIST-PERIPHERAL-FILES
LIST-TERMINAL-FILES
LIST-TEMPORARY-FILES
SEARCH-FILE
LIST-USERS-FILES
```

## Example

`USER NAME :` answered with RETURN means the user you are logged in as.

```
@(SYSTEM)NEW-USER-F05
N E W - U S E R          (ND/CK-880114F05 (Prel. F06))
New-User : LIST-TEMPORARY-FILES
USER NAME :
OUTPUT FILE : TERMINAL
 Temporary files on user  SYSTEM            Time: 11:26:58 - 25 December   1996
/--- File identification ----/ Physical /- Access rights -/---- Number of ----/
 No.  Name            Type Vn type devno  Pub.  Fr.   Own   pages     bytes
----+----------------+----+--+----+-----+-----+-----+-----+-------+------------
 No temporary files found on user SYSTEM
New-User : EXIT
--- EXIT---
@
```

## Things to know

- Type each command slowly, one key at a time, when typing from a script. Keys sent all at once
  can be lost (a sintranx fault being worked on).
