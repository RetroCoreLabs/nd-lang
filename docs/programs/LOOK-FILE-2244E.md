# LOOK-FILE-2244E - look at and change the words of a file

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** SINTRAN III Utilities Manual, ND-60.151.3 EN, chapter 2 "LOOK-FILE".

**What it is for (from the manual):** LOOK-FILE prints, changes and browses the data in a file.
It can show the data as bytes, words or characters, in octal, decimal or hexadecimal, and it can
compare two files.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (lane 2, section 23 of
[the comparison page](../measurements/nd100-instruction-diffs-2026-12-23.md)). The commands below
ran on sintranx but have **not been compared with real SINTRAN yet**.

## Where it is

`(BPUN-FILES)LOOK-FILE-2244E:BPUN` in the test root. It is on the floppies ND-10005U (Subsystem
Package) in the floppy catalogue. SYSTEM also has `LOOK-FILE-2244E:PROG`; that one was not used here.

## Start it

```
@LOAD-BINARY (BPUN-FILES)LOOK-FILE-2244E
```

You see:

```
 LOOK-FILE-2244E         Created: 16.12.1983
>>
```

`>>` is LOOK-FILE's prompt.

## Commands that were run

| You type | You see |
|---|---|
| `HELP`, then RETURN at `COMMAND:` | the list of all 21 commands, from HELP to EXPLAIN-COMMAND |
| `CALCULATE 12,+,30` | `- DECIMAL:     42   OCTAL: 000052` |
| `OPEN PED-ENG-J:HELP,,R` | a new `>>` (the file is open for reading) |
| `DUMP 0,1,10` | a header with the block number, the file name, `FORMAT: OCT` and the date, then the first 10 words of block 0: `000004 177777 177777 ...` |
| `PROGRAM-STATUS` | the open file, block size 512, access R, print format OCT, current block 0 |
| `SET-PRINT-FORMAT D`, then `DUMP 0,1,3` | the same words in decimal: `4     -1     -1` |
| `EXIT` | ` - EXIT LOOK-FILE -` and the `@` prompt |

Parameters are separated by commas. An empty place (`,,`) takes the default.

## Things to know

- The manual says each output line holds 5 words. In sintranx a line holds 7 words and 14
  characters. Which one real SINTRAN prints is **NOT VALIDATED**.
- Open a file with `,,R` (read only) when you only want to look. The default access is W (write).
