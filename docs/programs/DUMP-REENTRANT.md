# DUMP-REENTRANT - make a subsystem from a :BPUN file (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2, nd-lang `docs/measurements/dump-reentrant-bpun-lane2-2026-12-13.md`.
The manual test is test 131.

**What it does:** loads the blocks of a :BPUN file into a new reentrant segment, and enters the subsystem name,
start and restart address in the list that LIST-REENTRANT prints. The segment holds the pages from the block's
first page to its last; the other words of those pages come from the RT loader's buffer, not from the terminal's
memory.

## Questions and answers on real SINTRAN III

| Typed | Real SINTRAN III printed |
|---|---|
| `DUMP-REENTRANT DR1 0 0 (SYSTEM)DRA` | an empty line, `@`; LIST-REENTRANT `0B 0B 132B DR1` |
| `DUMP-REENTRANT DR2 5 6 (SYSTEM)DRA DRS2` | an empty line, `@`; listed `5B 6B 133B DR2`, segment named DRS2 |
| `DUMP-REENTRANT DR3 -1 -1 (SYSTEM)DRA` | an empty line, `@`; listed `177777B 177777B` |
| `DUMP-REENTRANT,DR5,0,1,(SYSTEM)DRA:BPUN` | an empty line, `@` |
| `DUMP-REENTRANT DRQ` | `START ADDRESS (OCT): `, `RESTART ADDRESS (OCT): `, `FILE NAME:` (no question for a segment name), an empty line, `@` |
| `DR3` (the subsystem's name) | `A`, `@` (the probe program ran) |

DRA and the other files are small probe files made for that page.

## In sintranx (build m19)

| Typed | sintranx printed |
|---|---|
| `DUMP-REENTRANT BSB 0 0 (SYSTEM)BACKUP-SYSTEM-B` | `@`; LIST-REENTRANT `0B 0B 213B BSB` |
| `DUMP-REENTRANT DRQ` | `DUMP-REENTRANT: not done: DUMP-REENTRANT with a parameter missing (its questions are not built)` |
| `DUMP-REENTRANT DR2 5 6 (SYSTEM)RONNY DRS2` | `DUMP-REENTRANT: not done: a :BPUN that ends inside its block or before its checksum (not measured)`. Real SINTRAN III with the same file (boot 196): `END OF FILE`, `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`, no segment made, `DR2` gives `NO SUCH FILE NAME` |

## Open

- The questions (DRQ above) are not built.
- Where a subsystem with start -1 starts; a name already used; another user (the measurement page, section 4).
