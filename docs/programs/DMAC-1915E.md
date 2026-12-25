# DMAC-1915E - DMAC

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. By its name it is a version of the DMAC macro assembler; nothing on the screen says so.

**What it is for:** not known from this run.

**Status in sintranx:** it starts and prints its name, then waits. Not compared with real
SINTRAN III.

## Where it is

`(SYSTEM)DMAC-1915E:PROG` in the test root.

## Start it

Type `DMAC-1915E`. It prints `* DMAC-1915E *` and waits with no prompt. An empty line gives
nothing. ESCAPE gives `USER BREAK AT  143446B` and `@`.

## What does not work yet

- What it expects to be typed is not known, so nothing past the start was tried.
