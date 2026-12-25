# ACCOUNTS-2183A - the SINTRAN III accounting program

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** the SINTRAN III Accounting System, ND-10315B. It describes the accounting file
`ACCOUNTS:DATA` and a service program with the same kind of questions, but its wording differs
from this version, so it is for another version.

**What it is for:** it reads the accounting file, where SINTRAN III records who used the machine
and for how long, and writes reports from it. The program calls itself
`SINTRAN III ACCOUNTING PROGRAM`, `SUT-2183A`.

**Status in sintranx:** it starts and asks its questions the same as on real SINTRAN III. The
test root has no accounting file, so no report was made.

## Where it is

`(BPUN-FILES)ACCOUNTS-2183A:BPUN` in the test root.

## Use

```
@LOAD-BINARY (BPUN-FILES)ACCOUNTS-2183A

SINTRAN III ACCOUNTING PROGRAM
SUT-2183A

DO YOU WANT TO RESET THE ACCOUNTS FILE ? :      NO
ACCOUNTING FILE NAME (DEFAULT IS ACCOUNTS:DATA)
ACCOUNTING FILE NAME (DEFAULT IS ACCOUNTS:DATA)
```

Each RETURN on an empty line gives the same question again: with no `ACCOUNTS:DATA` there is no
default to take. Real SINTRAN III does the same. ESCAPE leaves it (`USER BREAK AT   23752B`, the
same address on both).

When a file name is typed, for example `"ZZACC:DATA"`, the program goes on to
`LIST FILE (DEFAULT IS LINE-PRINTER) :`, which also repeats on an empty line. That step was not
compared with real SINTRAN III.

## Limits

- No report has been made: the test root has no accounting data.
