# 44B for a 16-character user name, and DEFINE-TERMINATION-HANDLING with blanks, lane 2 (2026-12-21)

Lane B, for the core / ndmonlib lane. The UE installer (UE-INSTALL-C01) stops in sintranx at two places:
- on its main path, at 44B GetUserEntry for `USER-ENVIRONMENT`, exactly 16 characters
  ("a user name of 16 characters or more was not measured");
- on its abort path, at 70B `DEFINE-TERMINATION-HANDLING,B,NO TERMINATION DEFINED!`.

This page measures both on real SINTRAN III.

## The rules

- A user name has at most 16 characters. With 17 or more, CREATE-USER and USER-STATISTICS print
  `TOO LONG PARAMETER`, and 44B takes the return at P+1 with A = 44B.
- A 16-character user is created like any other. In its entry the name fills words 1 to 8, all 16 bytes, with no
  apostrophe after it. A shorter name ends with an apostrophe, and the rest of the name words are 0.
- 44B finds the 16-character user by its full name and by the name in lower case. It takes the skip return with
  A = the buffer's address (as `sessions-2026-12-02.md` section 4 found for other names).
- `DEFINE-TERMINATION-HANDLING,B,<text>` takes everything after the second comma, blanks and `!` included, as the
  one command to run. `NO TERMINATION DEFINED!` is stored as a command, even though it is the same text that
  LIST-TERMINATION-HANDLING prints when nothing is defined. A typed command and 70B behave the same.

## Setup

- real SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG, logged in as SYSTEM;
- probes `tools/image/nd100-probes/UE44.MAC` (MONUS with other names) and `DTH.MAC` (MONPU, two 70B calls),
  built with `lane2-nd100.sh`;
- runs: `tools/image/lane2-commands.sh` with `lane2-commands/UEN1.cmds`, `UEN2.cmds` and `UEN3.cmds`,
  each on a fresh copy of the pack.

The base pack has no USER-ENVIRONMENT (`ndtool -u`: SYSTEM, FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, RT,
DOMAIN-USER, RONNY, TEST).

## 1. Creating users with long names (UEN1)

| Command | Answer |
|---|---|
| `USER-STATISTICS USER-ENVIRONMENT,TERMINAL` (not there yet) | nothing |
| `USER-STATISTICS USER-ENVIRONMENTX,TERMINAL` (17) | `TOO LONG PARAMETER` |
| `CREATE-USER USER-ENVIRONMEN` (15) | nothing; USER 9 |
| `CREATE-USER USER-ENVIRONMENT` (16) | nothing; USER 10 |
| `CREATE-USER USER-ENVIRONMENTX` (17), `...XY` (18) | `TOO LONG PARAMETER`, no user |

USER-STATISTICS for the new 16-character user:

```
USER 10 : PACK-ONE:USER-ENVIRONMENT
              CREATED 09.35.04  DECEMBER 16, 1988
              DEFAULT PUBLIC ACCESS : NONE
              DEFAULT FRIEND ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
              DEFAULT OWN ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
              0 PAGES USED OUT OF 0 PAGES
              MAXIMUM NUMBER OF FILES : 256
```

`ndtool -u` of the pack afterwards lists `[011] USER-ENVIRONMEN` and `[012] USER-ENVIRONMENT`.

## 2. 44B GetUserEntry (probe UE44)

A is the buffer, filled with 052525 before each call, and X is the name, ending in an apostrophe.
S = skip return, N = return at P+1. Then A and the 32 words of the buffer, in octal.

| Key | Name | Answer |
|---|---|---|
| 0 | `USER-ENVIRONMENT` (16) | `S 000426 100400 052523 042522 026505 047126 044522 047516 046505 047124 000000 115440 114304 000000 000000 000000 000000 000000 000000 000012 000000 001777 000012 000012 000000 000000 000000 000000 000000 000000 000000 000000 000000` |
| 1 | `USER-ENVIRONMENTX` (17) | `N 000044`, buffer untouched |
| 2 | `USER-ENVIRONMEN` (15) | `S 000426 100400 052523 042522 026505 047126 044522 047516 046505 047047 000000 115440 114300 000000 000000 000000 000000 000000 000000 000011 000000 001777 000011 000011 000000 ...` (the rest 0) |
| 3 | `RT` | `S 000426 100401 051124 023400 000000 000000 000000 000000 000000 000000 000000 140714 151212 115440 114201 000000 000000 000000 000000 000005 000000 002367 000005 000005 000000 ...` |
| 4 | `SYSTEM` | `S 000426 100402 051531 051524 042515 023400 000000 000000 000000 000000 000000 140714 151105 115440 114244 000000 060256 000000 041311 000000 000000 002367 000000 000000 000000 107405 000000 ...` |
| 5 | `USER-ENVIRONMENTXY` (18) | `N 000044`, buffer untouched |
| 6 | `user-environment` | the same as key 0 |
| 7 | `USER-ENV` | `N 000045` (two users fit: the 45B of sessions-2026-12-02.md) |

What the words show (word 0 is the first word of the buffer):
- Word 0: byte 0 is 201B, and byte 1 is the enter count (user-entry-enter-count-2026-12-07.md).
- Words 1 to 8: the name, two characters a word. `USER-ENVIRONMENT`: `US ER -E NV IR ON ME NT`, all 16 bytes and no
  apostrophe. `USER-ENVIRONMEN`: word 8 = 047047 = `N'`. `RT`: 051124 023400 = `RT'` and a 0 byte.
- Word 9 is 0 in all five entries.
- For the two new users, words 10 and 11 hold 115440 114304 and 115440 114300, and words 12 and 13 are 0.
  For RT and SYSTEM, words 10 and 11 hold 140714 151xxx, and words 12 and 13 hold 115440 1142xx. A reading of
  this, NOT VALIDATED: words 10 and 11 are the date created (both new users were created this run, 09.35.00 and
  09.35.04), and words 12 and 13 are the date last entered (0 for a user never logged in).
- Word 19 and words 22 and 23: 12B for USER-ENVIRONMENT, 11B for USER-ENVIRONMEN and 5 for RT. These look like
  the user index (USER 10 and 9; RT is [005]). That is NOT VALIDATED beyond these three.
- Word 21: 001777 for the two new users, and 002367 for RT and SYSTEM.

## 3. DEFINE-TERMINATION-HANDLING,B,NO TERMINATION DEFINED! (probe DTH, UEN1 to UEN3)

`LIST-TERMINATION-HANDLING,B,TERMINAL` prints the same bytes when nothing is defined and when this text is
defined: CR LF CR LF CR LF `NO TERMINATION DEFINED!` CR LF. So ENABLE-TERMINATION-HANDLING decides: with nothing
defined it prints `NO TERMINATION DEFINED!`, and with commands defined it prints the two ENABLED lines
(termination-handling-lane2-2026-12-20.md section 3).

| Run | What was done | ENABLE-TERMINATION-HANDLING,B,,, afterwards |
|---|---|---|
| UEN2 | 70B (PDTH case 1): `DEFINE-TERMINATION-HANDLING,B,NO TERMINATION DEFINED!`: nothing printed, N, A D T X 000023 000001 000002 000003 | CR LF CR LF `USER-BREAK TERMINATION ENABLED` CR LF CR LF `FATAL-ERROR TERMINATION ENABLED` CR LF CR LF |
| UEN3 | the same line typed at `@`: nothing printed | the same two ENABLED lines |

So the text is taken as a definition both ways. In UEN2, `DEFINE-TERMINATION-HANDLING,B,QQ TERMINATION DEFINED!`
typed afterwards, then LIST, printed `QQ TERMINATION DEFINED!`. The whole line after the second comma is
the command, blanks and `!` included, and it replaces the earlier one. PDTH case 2, 70B
`LIST-TERMINATION-HANDLING,B,TERMINAL`, printed `NO TERMINATION DEFINED!` and returned at P+1 with A = 000057.

Not measured: what SINTRAN does when it runs `NO TERMINATION DEFINED!` as a command after a user break.
I expect `NO` to be looked up as a command or program name, but that is a GUESS, NOT VALIDATED.

## 4. Spaces as separators and BACKGROUND in full (command file MDTB, 2026-12-23)

Lane B for MON lane low, logged in as SYSTEM, typed at `@` (typed and 70B behave the same, section 3). The SIBAS
installer (INST-SIB-100-F02) sends this line through 317B and 70B.

| Typed | Printed | LIST-TERMINATION-HANDLING,B,TERMINAL afterwards |
|---|---|---|
| `DEFINE-TERMINATION-HANDLING BACKGROUND (SYSTEM)INST-SIB-100-F02:PROG ?/CONT` | an empty line | `(SYSTEM)INST-SIB-100-F02:PROG ?/CONT` |
| `DEFINE-TERMINATION-HANDLING B QQ  X,Y` | an empty line | `QQ  X,Y` |

So a space works as the separator. BACKGROUND in full is the same as B, and the rest of the line after one separator
is the command, with its inner blanks and commas kept. As the work user LANE2, the same lines printed
`PROTECTED COMMAND` and defined nothing. Built in ndmonlib e5b0890.
