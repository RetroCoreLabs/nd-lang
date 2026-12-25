# CONVERT-DOM-A03 - convert old ND-500 domains to the ND Linker format

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** CONVERT-DOMAIN, ND-211229. **Manual:** ND Linker User Guide and Reference Manual,
ND-860289, Appendix F "The CONVERT-DOMAIN Program".

**What it is for:** it turns ND-500 domains and segments made by the old Linkage-Loader (files of
type `:PSEG`, `:DSEG` and `:LINK`) into the format of the ND Linker (`:DOM` and `:SEG`). The
manual says that, started with no parameters, it gives the prompt `CONV:` and works like the
Linker.

**Status in sintranx:** it starts as DOMAIN-USER and gives `CONV:`; `EXIT` leaves. No domain has
been converted. Not compared with real SINTRAN III.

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

## What does not work yet

- Nothing is known to be wrong, but no old-format domain has been converted, so the conversion
  itself is untested.
