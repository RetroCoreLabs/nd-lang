# SERVICE-PICDISP - send settings to a PICDISP display program

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not found.

**What it is for:** in its own words, "to send messages to a selected PICDISP display program. The
messages are used to set delay parameters, debug flags etc." The PICDISP programs are on user
OTS-CRS-SOURC-1 in the test root; none of them runs in sintranx (see
[STARTED-NOT-WORKING](STARTED-NOT-WORKING.md)).

**Status in sintranx:** starts, takes the machine name, HELP lists its commands, and EXIT leaves it.
No message was sent to a display program. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)SERVICE-PICDISP:PROG` in the test root (md5 dd73ef5e14f733fb2ba13a1ac564d908).

## Start it

As SYSTEM, type `SERVICE-PICDISP`. You see a box with the program's purpose, then:

```
This program needs information of which
computer it executes one, please enter
the machine name according to the list:
(Default name = C4)
 KARK
 C1
 C2
 C3
 C4
Enter machine name:
```

## Commands that were run

| At | You type | You see |
|---|---|---|
| `Enter machine name:` | `C4` | the prompt `=>` |
| `=>` | `HELP` | the command list below, then `=>` |
| `=>` | `?` | `No such command: ?` |
| `=>` | `EXIT` | `@` |

The list that HELP prints:

```
SET-DELAY-TIME <n*20 mS.>
EXIT
CC
DEFINE-DISPLAY-PROGRAM <number>
TAG-DEBUG <on/off>
HELP
FREEZE
RUN
LOAD-SNAPSHOT
BACKTRACK
ALARM-PRINTOUT <on/off>
```

## What does not work yet

- None of the message commands (SET-DELAY-TIME to ALARM-PRINTOUT) was tried: no PICDISP display program
  is running to receive them.
- The program makes six XMSG calls (MON 200B) at start. Each returned at P+1; what they set up was not
  looked at. XMSG work is parked in sintranx.
