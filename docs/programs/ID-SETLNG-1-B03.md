# ID-SETLNG-1-B03 - NOTIS-ID language setting program, version B03

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not found. ND-63.011.2 (NOTIS-ID User Guide) does not name this program. What it is for
is NOT VALIDATED. It asks for a binary file and a program file.

**Status in sintranx:** the start and the first two questions are the same as on real SINTRAN III
logged in as NOTIS. Nothing more has been done with it.

## Where it is

`(NOTIS)ID-SETLNG-1-B03:PROG` in the test root.

## Start it

Log in as NOTIS, then:

```
@ID-SETLNG-1-B03
Binary file (:D100): HELP
:PROG file name (:PROG):
```

The default file type is shown in brackets. Real SINTRAN III shows the same lines. ESCAPE ends it with
`USER BREAK AT    2176B`.

## What does not work yet

- Nothing past the second question has been tried, on either system. Which binary file to give
  it is not known, so do not answer the questions with real files of the test root.
