# TPE-MON-100-B00 - the Test Program Executor monitor

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** Test Program Description for ND-100/110, ND-830005.3 EN, chapter 1 "TPE Monitor".

**What it is for (from the manual):** the TPE monitor loads and runs Norsk Data's hardware test
programs (CPU, cache, disc, floppy and terminal tests). It is meant for field-service engineers.
Under SINTRAN it starts as `@TPE-MON <file name>`, or alone and then `LOAD-PROGRAM`.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (section 21 of
the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`)). The commands below
ran on sintranx but have **not been compared with real SINTRAN yet**. **EXIT does not work today**
(see below).

## Where it is

`(ND5000-SEMICS)TPE-MON-100-B00:PROG` in the test root.

## Start it

```
@(ND5000-SEMICS)TPE-MON-100-B00
    TPE Monitor, ND-100 series - Version: B00 - 1988-02-18
The command HELP gives you the full list of available commands
TPE>
```

## Commands that were run

| You type | You see |
|---|---|
| `HELP`, then RETURN at `Command:` | the program writes `All-commands` after `Command:`; one more RETURN prints the list (MODE, DATCL, ... UPDAT) |
| `PROGRAM-STATUS` | `TPE PROGRAM STATUS:` with the date and time, the TPE version, console and printer device `37D / 45B`, and `Test Program file name.......: No test program` |
| `EXIT` | **fails**: `[STOP] ReleaseResource (123B) from an ND-100 program: a bad device number or IOFlag was not measured`, `[STOP] at P=054527: ...` and the `@` prompt. The program asked to release its terminal (monitor call 123B) and sintranx does not carry that call out for this case yet |

The device number (37D) is the number of the terminal the program runs on, so it may differ.
