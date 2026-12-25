# TF-MAIN-N09 - NOTIS-TF, version N09

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not found for this version. NDInsight has ND-63.041.1 (NOTIS-TF-M new functions,
Norwegian, October 1985); whether it describes N09 is NOT VALIDATED.

**What it is for:** NOTIS-TF is the NOTIS text filing program. It asks for a "drawer" and a
"folder" (where texts are kept). The program calls itself `NOTIS-TF version N09 ND-210079  1988-12-06`.

**Status in sintranx:** the start and the first two questions are the same as on real SINTRAN III
(lane 2), logged in as NOTIS. Nothing more has been done with it.

## Where it is

`(NOTIS)TF-MAIN-N09:PROG` in the test root.

## Start it

Log in as NOTIS (name `NOTIS`, empty password), then:

```
@TF-MAIN-N09
Failed to read Conversation Language from User Environment
NOTIS-TF version N09 ND-210079  1988-12-06
Drawer name:  HELP
Folder name:
```

Lane 2 shows the same four lines. ESCAPE ends it with `USER BREAK AT    2176B`.

## What does not work yet

- `Failed to read Conversation Language from User Environment` is printed on real SINTRAN III too.
  Why it is printed is not checked.
- `HELP` at `Drawer name:` is taken as a drawer name; nothing after `Folder name:` was tried, on
  either system. Opening, writing or filing a text has not been tried.
