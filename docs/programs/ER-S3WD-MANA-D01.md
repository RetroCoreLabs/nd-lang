# ER-S3WD-MANA-D01 - the SINTRAN III Watchdog Manager

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** by its command list, it starts and stops the SINTRAN III watchdog of the error
reporting system (ERS) and sets where its reports go.

**Status in sintranx:** starts, HELP lists its commands, and `EXIT` leaves it. No watchdog command was
run. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)ER-S3WD-MANA-D01:PROG` in the test root (md5 8fc01126ac2d81b8b38120b196fb2683).

## Start it

As SYSTEM, type `ER-S3WD-MANA-D01`. You see
`ERS/SINTRAN III Watchdog Manager  Version D01 March 22, 1990` and the prompt `WD-MAN:`.

## Commands that were run

| You type | You see |
|---|---|
| `HELP` | `Command name /All/:` |
| RETURN at `Command name /All/:` | the commands and their parameters: `CC <Comment>`, `EXIT`, `HELP <Command>`, `REPORT-WRAPAROUND <Confirmation>`, `REQUEST-STATUS`, `SELECT-ERRORDEVICE-PARAMETERS <Severity level> <Write parameter list?>`, `SELECT-SUPPRESS-PARAMETERS <Number of reports> <Time limit>`, `SELECT-WRITE-PARAMETERS <Write to error device?> <Write to log file?>`, `START-SINTRAN-WATCHDOG`, `STOP-SINTRAN-WATCHDOG <Confirmation>`; then `WD-MAN:` |
| `EXIT` | `@` |

## What does not work yet

- None of the watchdog commands was tried, so whether sintranx answers them is not known.
