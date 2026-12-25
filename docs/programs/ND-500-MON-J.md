# ND-500-MON-J - the ND-500/5000 Monitor

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-500 Loader/Monitor, ND-60.136.04 (chapters 6 and 7 describe the Monitor commands).

**What it is for (from the manual):** the ND-500 Monitor starts and controls ND-500 programs
(domains) from the ND-100 side, and lists domains, processes and segments.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (lane 2, section 23 of
[the comparison page](../measurements/nd100-instruction-diffs-2026-12-23.md)). The commands below
ran on sintranx but have **not been compared with real SINTRAN yet**.

## Where it is

`(SYSTEM)ND-500-MON-J:PROG` in the test root. The floppy 211305B02-XX-01D has a file of this
version under the name `ND-500-MON-J04:PROG`.

## Start it

```
@ND-500-MON-J
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000:
```

## Commands that were run

| You type | You see |
|---|---|
| `HELP`, then RETURN at `Command:` | the full command list with parameters (LIST-DOMAIN, LIST-ACTIVE-PROCESSES, PROCESS-STATUS, ... INSERT-IN-TIME-SLICE); it is longer than one screen |
| `HELP`, then `LIST-D` at `Command:` | `LIST-DOMAIN  <Domain name: >` - HELP takes the start of a name |
| `EXIT` | the `@` prompt |

## Things to know

- `LIST-DOMAIN` with RETURN at the name lists the :DOM files of the test root as
  `FILE nn : (PACK-ONE:SYSTEM)NAME:DOM;1`, then prints `DESCRIPTION FILE ERROR: DESCRIPTION-FILE`
  and `NO SUCH FILE NAME`. The manual says the Monitor reads domains from the user's
  `DESCRIPTION-FILE:DESC`. What real SINTRAN prints here is **NOT VALIDATED**, so this command is
  not in the test plan.
