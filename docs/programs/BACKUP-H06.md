# BACKUP-H06 - the BACKUP-SYSTEM, version H06

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** BACKUP User Guide, ND-60.250.1 EN. (Which version of the program that edition
describes is not known.)

**What it is for (from the manual):** the same as [BACKUP-SYS-I05](BACKUP-SYS-I05.md): copying
users' files to a backup volume and back.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (section 25 of
the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`)). The HELP list below
ran on sintranx but has **not been compared with real SINTRAN yet**.

## Where it is

`(UTILITY)BACKUP-H06:PROG` in the test root.

## Start it

```
@(UTILITY)BACKUP-H06
BACKUP-SYSTEM / H06  87.01.17
Ba-sy:
```

## Commands that were run

| You type | You see |
|---|---|
| `HELP`, then RETURN at `Command name:` | the same 10 commands as version I05. One small difference: DEVICE-COPY here asks for `<Destination device unit>` and `<Source device unit>`, where I05 says "unit and optional subunit" |
| `EXIT` | the `@` prompt |

## What it needs

At the start the program opens its English message file by the short name `UE-ERMSG-EN-B`, type
`ERR`. If no file on the disc matches that name, it prints `NO SUCH FILE NAME` and no banner, and waits
until ESCAPE (seen on a SINTRAN III pack that has only `UE-ERMSG-EN-C05:ERR`). The test root has
`(SYSTEM)UE-ERMSG-EN-B00:ERR`, so in sintranx it starts normally.
