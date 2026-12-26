# LOAD-REENTRANT-SEGMENT - load a :PROG into a named segment (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2, nd-lang `docs/measurements/reentrant-segments-2026-12-04.md`. The manual
test is test 131.

**What it does:** loads a program file into a free segment and gives the segment a name, so a program can find it
with MON 322B. The manual (ND-60.128.5) gives `@LOAD-REENTRANT-SEGMENT <file name>,<segment name>`, permitted only
for user SYSTEM. The NOTIS-DS installer uses it.

## Questions and answers on real SINTRAN III

| Typed | Real SINTRAN III printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` | an empty line, `@`; afterwards `ndtool --segments` lists `132 DS1D` (56 pages) |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG2-D04 DS2D` | an empty line, `@`; segment 133B DS2D (42 pages) |
| RT-LOADER `LIST-FREE-SEGMENTS` afterwards | 132B, 133B and 134B gone from the list |

## In sintranx (build m19)

| Typed | sintranx printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (NOTIS)DS-SEG1-D04 DS1D` | `LOAD-REENTRANT-SEGMENT: not done: LOAD-REENTRANT-SEGMENT to segment name DS1D, which a segment has (not measured)`: the test root already has a segment DS1D |

## Open

- A segment name that already exists: boots 189 and 190.
- Why 32B, 33B and 34B were listed free and not taken: ndmonlib BUGS M64.
