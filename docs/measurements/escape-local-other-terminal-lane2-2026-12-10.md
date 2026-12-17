# 230B, 227B and 276B on a terminal other than 1 (lane 2, 2026-12-10)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack. No D100 and
none of the ports 5800, 5811, 5850 or 5190 were used; the second terminal was on private port 21747.

Why: in sintranx, CONNECT-TO (COS-CONN-TO-E02) and the programs UTBILDNING, ERFAR-S, STOP-OSEBERG, BACKUP-H02
and BACKUP-H06 stopped at "GetEscLocalChars (230B) on a terminal other than 1" (`not-implemented-stops.md`
row 14). ndmonlib stopped 230B, 227B SetEscLocalChars and 276B EnableLocal by name on any terminal but 1 because
only the console had been measured (`escape-local-chars-2026-12-07.md`, `local-function-2026-12-07.md`;
ndmonlib BUGS M87).

## How it was run

1. `tools/image/lane2-nd100.sh` with `RUN_TIMEOUT=25` and the probes `ELOCA`, `ELOCB`, `LOCFA`, `LOCFB` from
   `tools/image/nd100-probes/` (unchanged): the real FMAC-1408D and BRF-LINKER-C01 made `PELOCA:PROG` ..
   `PLOCFB:PROG` on user SYSTEM of a fresh copy of the pack, and ran each once on terminal 1 (the same
   answers as on 2026-12-07; LOCFB, with no key typed, was left with ESCAPE).
2. `tools/image/lane2-commands.sh` with `ND_BASE_IMAGE` = the pack of step 1, `ND_WORK_USER=SYSTEM`,
   `LANE2_TELNET_PORT=21747`. The machine offers terminals 39, 48, 49 and 50 to the telnet client
   (`lane2-term2.py`); RETURN at its menu took the next free one, terminal 39. The commands, in order
   (`2:` lines type on terminal 39):

```
@	30	SET-AVAILABLE
2:KEYS	10	<RETURN, at the terminal server's menu>
2:ESC	30	ENTER
2:KEYS	30	SYSTEM\r\r
2:@	30	WHO-IS-ON
2:@	60	PELOCA
2:@	60	PELOCB
2:@	60	PLOCFA
@	60	PELOCA
2:W	30	PLOCFB
2:KEYS	20	\000
2:ESC	20	@
2:@	30
@	60	PELOCA
2:EXIT	30	LOGOUT
```

Without SET-AVAILABLE first, ESCAPE on terminal 39 printed `SYSTEM UNAVAILABLE` and no ENTER prompt.

## Result (console text of terminal 39, from the transcript)

```
SYSTEM
PASSWORD:
OK
@WHO-IS-ON

          1  SYSTEM
===>     39  SYSTEM
        670  SYSTEM
@PELOCA

000001 N 000033 000001
000000 N 000033 000000
000200 N 000033 000200

@PELOCB

000227 000033 N 000033 000001
000230 N 000033 000001
000227 000433 N 000433 000001
000230 N 000433 000001
000227 000033 N 000033 000001
000230 N 000033 000001

@PLOCFA

000277 S 000000
000276 S 000000
000276 S 000000
000277 S 000000
000277 S 000000

@PLOCFB

000276 S 000000 000031
W
E 000004 000006 004214 000031 177777
000277 S 000000

@
```

The one NUL was typed after the `W` line (the transcript's own separator lines there are left out above).
PELOCA on terminal 1, run between PLOCFA and PLOCFB and again after PLOCFB, gave the same three lines as above
both times.

- **230B** (ELOCA): back at P+1, A 000033B (local character 0, ESCAPE 33B) for T 1, 0 and 200B, T as it was -
  the same as on terminal 1.
- **227B** (ELOCB): back at P+1 with A and T as loaded; 230B after each gave what was set (000033B, 000433B,
  000033B) - the same as on terminal 1.
- **276B** (LOCFA): the skip return with A 0, also twice in a row; 277B the same - as on terminal 1.
- **The LOCAL key** (LOCFB): the NUL (terminal 39's local character, per 230B) typed while the program waited in
  267B with a 276B handler on sent it to the handler with A 4, D 6, T 4214B, X 31B, L 177777B, and the 267B did
  not come back - the same registers as on terminal 1.

## Where SINTRAN keeps the two characters

From the NPL sources (NDInsight `SINTRAN/NPL-SOURCE/NPL/`), not from a run:

- Each terminal's input datafield has the word `CESCP` (offset 177762B = -16B in `N500-SYMBOLS.SYMB`): the
  left byte is the local character, the right byte the escape character (`MP-P2-TAD.NPL` lines 605-608:
  `CESCP/\377=:LAST % ESCAPE`, `CESCP SHZ-10=:LAST % LOCAL CHARACTER`; the terminal driver tests both bytes,
  `MP-P2-TERM-DRIV.NPL` line 38 and others).
- At start every terminal's datafield gets the same value `ZCESCP` (`PH-P2-OPPSTART.NPL` lines 2674 and 2825).
  This fits the run: terminals 1 and 39 both answered 000033B.
- The DEFINE-ESCAPE-CHARACTER command sends a change on to a TAD (`CSDAE` in `RP-P2-TAD.NPL`).

The resident worker MGDAE (047072B, `MON-CALL-INDEX.md`) was not disassembled.

## What was built from it

ndmonlib 13a33bb (BUGS M87): 230B, 227B, 276B and the LOCAL key work on any terminal; the two characters and the
handler are kept in the session record, where device 1 is the own terminal. Still stopped by name: a program
with no terminal. Not measured: a TAD (remote) terminal, an RT program, an escape character other than 33B, the
ND-500 form.
