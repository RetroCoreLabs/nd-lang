# FILE-MAN-EN-B - the File Manager of User Environment, version B (English)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found in NDInsight for the File Manager itself. NOT VALIDATED.

**What it is for:** the install mode file calls it "File Manager B-Version". It belongs to User
Environment. What it does is not covered here.

**Status in sintranx:** the install runs and the program starts, but it stops at once because it
cannot find its error message file. Nothing else can be done with it yet. Not compared with real
SINTRAN III.

## Where it is

It is installed from the floppy `211089B01-EN-01D`. Use a **private copy of the root**: the install
changes USER-ENVIRONMENT, UTILITY and SYSTEM, and it dumps a new reentrant program.

## Install

Put the floppy in FLOPPY-DISC-1 unit 0, then as SYSTEM:

```
@ENTER-DIRECTORY ,FLOPPY-DISC-1,0
@MODE (211089B01-EN-01D:FLOPPY-USER)FILE-MAN-INSTALL:MODE,,,
```

The mode file:
- copies `FILE-MAN-EN-B00:PROG` and `FILE-MAN-LOAD-B:MODE` to USER-ENVIRONMENT
  (`FILE-MAN-PRI-B00:PROG` is there already: `FILE ALREADY EXISTS`);
- copies `UE-ERMSG-EN-B06:ERR` to SYSTEM;
- runs `FILE-MAN-LOAD-B:MODE`, which ends with
  `@dump-program-reentrant file-man-EN-b (user-environment)file-man-EN-b fmEN`.

`LIST-REENTRANT` then shows `FILE-MAN-EN-B` on segment 214B.

## Start it

```
@FILE-MAN-EN-B
 The error message file:           UE-ERMSG-EN-B             is not available.
@
```

(Before that text the program sends a few screen-control codes, which show as `QPL10\PL20\...`
when the output is saved as plain text.)

## What does not work yet

- **It stops at the start** with `The error message file: UE-ERMSG-EN-B is not available.` The
  install copied `UE-ERMSG-EN-B06:ERR` to SYSTEM, and SYSTEM also has `UE-ERMSG-EN-B00:ERR`.
  Which file and which user the program really looks for, and whether real SINTRAN III finds it,
  is NOT VALIDATED.
- Two install lines are not in sintranx: `Delete-users-files FILE-MAN N` answers
  `DELETE-USERS-FILES: not in sintranx yet` (twice). The install goes on without them.
- `delete-file ue-ermsg-en-b00:err` answers `NOT DIRECTORY ACCESS`. Whether real SINTRAN gives the
  same is NOT VALIDATED.
