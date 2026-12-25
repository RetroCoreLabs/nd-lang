# BACKUP-H06 - the BACKUP-SYSTEM, version H06

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** BACKUP User Guide, ND-60.250.1 EN. (Which version of the program that edition
describes is **NOT VALIDATED**.)

**What it is for (from the manual):** the same as [BACKUP-SYS-I05](BACKUP-SYS-I05.md): copying
users' files to a backup volume and back.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (lane 2, section 25 of
[the comparison page](../measurements/nd100-instruction-diffs-2026-12-23.md)). The HELP list below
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
