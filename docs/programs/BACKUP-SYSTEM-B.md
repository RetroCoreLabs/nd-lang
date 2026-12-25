# BACKUP-SYSTEM-B - back up and copy users' files

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found for this version.

**What it is for:** by its commands, making backup volumes and copying users' files to and from
them: `COPY-USERS-FILES`, `CREATE-VOLUME`, `LIST-VOLUME`.

**Status in sintranx:** it starts, lists its commands and leaves. No backup was tried; it needs a
tape or floppy. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)BACKUP-SYSTEM-B:BPUN` in the test root.

## Start it

As SYSTEM, type `LOAD-BINARY BACKUP-SYSTEM-B`. Loading takes some seconds: wait for the prompt
before typing. It prints `BACKUP-SYSTEM / VERSION: B.` and the prompt `BA-SY:`.

`HELP` asks `COMMAND:`. An empty answer lists the commands:

```
DESCRIBE-ALL-COMMANDS
COPY-USERS-FILES
CREATE-VOLUME <VOLUME-NAME>
              <DEVICE-NAME>
              <DEVICE-UNIT>
LIST-VOLUME <DEVICE-NAME>
            <DEVICE-UNIT>
            <FILE-NAME  >
            <OUTPUT-FILE>
SERVICE-PROGRAM-CUF
EXIT
```

`EXIT` goes back to `@`.

## What does not work yet

- No backup or copy was tried.
