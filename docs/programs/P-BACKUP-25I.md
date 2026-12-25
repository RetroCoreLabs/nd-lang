# P-BACKUP-25I - the backup system, version 25I

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not known for this version.

**What it is for:** copying users and files between discs and backup volumes. The program calls
itself `BACKUP-SYSTEM / 25I Pre870610`. Its prompt is `Ba-sy:`.

**Status in sintranx:** starts, HELP and EXIT work. No backup was run. Not compared with real
SINTRAN III.

## Where it is

In the test root as `(SYSTEM)P-BACKUP-25I:PROG`.

## Commands

`HELP` asks `Command name:`; RETURN lists them all:

```
DESCRIBE-ALL-COMMANDS <Output file>
COPY-USERS-FILES (Destination type: Subcommand) (Source type: Subcommand)
   (Manual selection: Subcommand)
MULTIUSER-COPY (Destination type: Subcommand) (Source type: Subcommand)
   <Manual user check?> (Manual selection: Subcommand)
DEVICE-COPY <Destination device name> <Destination device unit and optional sub>
   <Source device name> <Source device unit and optional subunit> (Function: Su)
RECREATE-FILES-AND-USERS <Destination directory name> <Parameter file name>
   <Manual user check?> <Manual file check?>
CREATE-VOLUME <Volume name> <Device name>
   <Device unit>
DELETE-VOLUME-FILES <Volume name> <Device name>
   <Device unit> <Generation of first file to delete> <File name>
LIST-VOLUME <Device name> <Device unit>
   <File name> <Output file>
SERVICE-PROGRAM-CUF (Cuf-serv: Subcommands)
EXIT
```

`EXIT` goes back to `@`. See also [BACKUP-SYS-I05](BACKUP-SYS-I05.md) and
[BACKUP-H06](BACKUP-H06.md).
