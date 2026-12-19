# ENTER-DIRECTORY of the main pack's own unit (lane 2, 2026-12-19)

For sintranx and ndmonlib BUGS M153 (the owner's decision 2026-12-19: which drive and pack name the root folder
is, is set per root in `SINTRANX/settings/PACK.json`). Measured by Claude for the owner on lane 2: SINTRAN III
VSX/500 L on nd100x with its emulated ND-5000, a private copy of the nd100x repository's `ND5000.IMG`; no real
ND hardware. Driven with `tools/image/lane2-commands.sh` as SYSTEM (`ND_WORK_USER=SYSTEM`). The pack's main
directory is PACK-ONE on DISC-75MB-1 unit 0 (its initial command `ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0`).

## Results

| Typed at `@` | Answer (after the echo's CR LF) |
|---|---|
| `ENTER-DIRECTORY PACK-ONE,DISC-75MB-1,0` (the main pack itself) | CR LF `UNIT OCCUPIED` CR LF `@` |
| `ENTER-DIRECTORY ,DISC-75MB-1,0` (no name) | CR LF `UNIT OCCUPIED` CR LF `@` |
| `ENTER-DIRECTORY PACK,DISC-75MB-1,0` (a shortened name) | CR LF `UNIT OCCUPIED` CR LF `@` |
| `ENTER-DIRECTORY PACK-ONE,DISC-75MB-1,1` (unit 1: no disc on this machine) | CR LF `TRANSFER ERROR` CR LF `@`, then a runtime error report |

So every ENTER-DIRECTORY of the main pack's own unit answers `UNIT OCCUPIED`, whatever name is given; another
name (`NOPACK`) gave the same on 2026-12-10 (`initial-command-fails-lane2-2026-12-10.md`).

The report after unit 1, as printed:

```
ERROR   * 16B:63B * 1988-12-16 09:35:16 * BAK01.7775B
          SINTRAN III Runtime System
          Disk transfer error
          Device name.............DISC-75MB-1
          Unit number.............1
          Memory address..........1042000B
          Disk address............0B
          Transfer amount.........2
          Status..................20030B
          Function................100B
```

## Spoiled in this run

- `LIST-DIRECTORIES-ENTERED` typed alone asks `DIRECTORY NAME: `; the run's next line was typed as the answer, so
  the space-separated form `ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0` was never typed as a command (its
  `NO SUCH FILE NAME` is the answer to the question). The same happened to the last `LIST-DIRECTORIES-ENTERED`.
