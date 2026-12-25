# SYSTEM-CONFIG - show the system configuration, version A00

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program calls itself `SYSTEM CONFIGURATION A00`.

**What it is for:** it prints a short status of the machine: the ND-500 family, the operating
system, its revision and the local CPU.

**Status in sintranx:** it runs to the end. **One line differs from real SINTRAN III:** the local
CPU (see below).

## Where it is

`(N500-USER-TEST)SYSTEM-CONFIG:PROG` in the test root. Give the user name: as SYSTEM, the bare
name `SYSTEM-CONFIG` answers `NO SUCH FILE NAME`.

## Use

```
@(N500-USER-TEST)SYSTEM-CONFIG
*********************************
***  SYSTEM CONFIGURATION A00 ***
*********************************
Status on system 100. 100:
No ND500 family !
Operating syst.:  SINTRAN III VSX/500 -
Revision.......: 000000
Local CPU......: ND-100/CX - 48 bit
@
```

## What does not work yet

- **`Local CPU......` differs.** Real SINTRAN III on the nd100x emulator prints
  `Local CPU......: Illigal !!`; sintranx prints `ND-100/CX - 48 bit`. The comparison is in
  the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`), section 21.
- `No ND500 family !` is printed on real SINTRAN III too.
