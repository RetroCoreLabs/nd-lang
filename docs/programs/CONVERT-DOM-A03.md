# CONVERT-DOM-A03 - convert old ND-500 domains to the ND Linker format

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** CONVERT-DOMAIN, ND-211229. **Manual:** ND Linker User Guide and Reference Manual,
ND-860289, Appendix F "The CONVERT-DOMAIN Program".

**What it is for:** it turns ND-500 domains and segments made by the old Linkage-Loader (files of
type `:PSEG`, `:DSEG` and `:LINK`) into the format of the ND Linker (`:DOM` and `:SEG`). The
manual says that, started with no parameters, it gives the prompt `CONV:` and works like the
Linker.

**Status in sintranx:** it converts the old-format domain `(DOMAIN-USER)LINKAGE-LOAD-H02` into a
new `:DOM` file, and the new domain starts. Run as DOMAIN-USER this works on the test root as it
is; run as SYSTEM it needs the real access words on DOMAIN-USER's files (see below). Not compared
with real SINTRAN III.

## Where it is

`(DOMAIN-USER)CONVERT-DOM-A03:DOM` in the test root. It belongs to the user DOMAIN-USER, and
other users may not read it: as SYSTEM, `ND (DOMAIN-USER)CONVERT-DOM-A03` answers
`NOT READ ACCESS`.

## Start it

Log out (`LOGOUT`), press ESCAPE, and log in as `DOMAIN-USER` with an empty password. Type
`SET-TERMINAL-TYPE ,93`, then `ND CONVERT-DOM-A03`:

```
- Convert Domain, Version A03            January 24,  1989
- CONV entered:                    Date: December 25  1996  Time: 06:21
CONV: CONVERT-DOM:INIT
% This program converts domains and segments from :PSEG/:DSEG/:LINK
% format to :DOM/:SEG format. If you need help, press the help key.
CONV: EXIT
@
```

The date is the machine's date; the time is the time of day.

## Convert a domain

The test root holds one old-format domain, `(DOMAIN-USER)LINKAGE-LOAD-H02` (`:PSEG`, `:DSEG` and
`:LINK`). At `CONV:` type `CONVERT-DOMAIN`, the name of the new domain in quotes, and the old one:

```
CONV: CONVERT-DOMAIN
Destination domain: "LL-NEW"
Source domain: (PACK-ONE:DOMAIN-USER)LINKAGE-LOAD-H02

 >> Converting debug part for segment 22
 >> Converting link part for segment 22
 >> Converting program segment 22
 >> Converting data segment 22
 >> Finished
CONV: EXIT
@
```

You type `(DOMAIN-USER)LINKAGE-LOAD-H02`; the program writes out the full name. The new file is
`LL-NEW:DOM` under the user you are logged in as. `LIST-FILES LL-NEW` shows
`FILE 10 : (PACK-ONE:DOMAIN-USER)LL-NEW:DOM;1`. The new domain is the Linkage-Loader again:

```
@ND LL-NEW
ND-Linkage-Loader - H.02    3. March 1988  Time: 16:48
Nll entered: 25. December 1996  Time: 22: 0
Nll: EXIT
@
```

## Run it as SYSTEM

In the test root, DOMAIN-USER's folder has no side files (`.xat`), so every file there takes
DOMAIN-USER's default access, which gives the public no rights. As SYSTEM the program cannot read
them: `ND (DOMAIN-USER)CONVERT-DOM-A03` answers `NOT READ ACCESS`. On the floppies the files came
from, the public may read them (read with `ndtool --stat`):

| Files | Floppy | Public | Friend | Own |
|---|---|---|---|---|
| `CONVERT-DOM-A03` `:DOM`, `:HELP`, `:INIT` | `211229A03-XX-01D` | READ | READ, WRITE, APPEND, COMMON, DIRECTORY | the same as friend |
| `DESCRIPTION-FILE:DESC`, `LINKAGE-LOAD-H02` `:PSEG`, `:DSEG`, `:LINK` | `210319H02-XX-01D` | READ | READ, WRITE, APPEND, COMMON, DIRECTORY | the same as friend |
| `SCRATCH-SEG-01` `:PSEG`, `:DSEG`, `:LINK` | `10177H00-1S` | READ | READ | READ, WRITE, APPEND, DIRECTORY |

The first two rows are the access word 3777B (2047). Whether `DESCRIPTION-FILE:DESC` had the same
word once installed under DOMAIN-USER is not known; the floppy's copy belongs to FLOPPY-USER.

The conversion runs as SYSTEM when these five files of DOMAIN-USER have a side file holding
`{"rights": 2047}`: `CONVERT-DOM-A03.DOM.xat`, `DESCRIPTION-FILE.DESC.xat`, and
`LINKAGE-LOAD-H02.PSEG.xat`, `.DSEG.xat` and `.LINK.xat`; and when `CONVERT-DOM-A03.DOM`, `.HELP` and
`.INIT` are copied into SYSTEM and started as `ND CONVERT-DOM-A03`. The new file is then
`(PACK-ONE:SYSTEM)LL-NEW:DOM`. Started as `ND (DOMAIN-USER)CONVERT-DOM-A03` with the side files in
place was not tried here.

## What does not work yet

- Only `LINKAGE-LOAD-H02` has been converted; the other commands at `CONV:` were not tried.
