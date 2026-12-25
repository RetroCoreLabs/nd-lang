# BACKUP-SYS-I05 - the BACKUP-SYSTEM, version I05

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** BACKUP User Guide, ND-60.250.1 EN.

**What it is for (from the manual):** the Backup System copies users' files to a backup volume
(a disc, a floppy or a tape) and back, lists what is on a volume and deletes old copies from it.
Its prompt is `Ba-sy:`.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (lane 2, section 23 of
[the comparison page](../measurements/nd100-instruction-diffs-2026-12-23.md)). The HELP list below
ran on sintranx but has **not been compared with real SINTRAN yet**. No copy was made with it.

## Where it is

`(UTILITY)BACKUP-SYS-I05:PROG` in the test root. The floppy 210337I05-XX-01D (ND-210337, I05)
holds it. An older version is [BACKUP-H06](BACKUP-H06.md).

## Start it

```
@(UTILITY)BACKUP-SYS-I05
BACKUP-SYSTEM ver I05 881107
Ba-sy:
```

## Commands that were run

| You type | You see |
|---|---|
| `HELP`, then RETURN at `Command name:` | the 10 commands with their parameters: DESCRIBE-ALL-COMMANDS, COPY-USERS-FILES, MULTIUSER-COPY, DEVICE-COPY, RECREATE-FILES-AND-USERS, CREATE-VOLUME, DELETE-VOLUME-FILES, LIST-VOLUME, SERVICE-PROGRAM-CUF, EXIT |
| `EXIT` | the `@` prompt |

## Not checked

Copying files (COPY-USERS-FILES), making a volume (CREATE-VOLUME) and listing one (LIST-VOLUME)
were not run. The manual's chapters 2 and 3 show them step by step.
