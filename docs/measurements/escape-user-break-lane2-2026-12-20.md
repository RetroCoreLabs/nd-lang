# ESCAPE in a running program: lane 2 and sintranx, 2026-12-20

Measured by lane B for the Phase 2 items P2-1 and P2-2 of `test-system-layout-2026-12-13.md` (the 11 programs whose
ESCAPE answer differed in the Phase 2 sweep). Measurement only; no handler was changed.

## 1. How it was measured

**Lane 2** (real SINTRAN III VSX/500 L on nd100x, `tools/image/lane2-commands.sh`): each program on its own boot of
a private copy of the lane-2 pack, logged in as SYSTEM, its :PROG put from the owner's test root
(`LANE2_FILES=.../SYSTEM/NAME.PROG=SYSTEM/NAME:PROG`), four at a time. The commands file of each run:

```
^@ *$	25	NAME
KEYS	20	\033
SLEEP	20
KEYS	20	\033
SLEEP	10
```

That is: type the name, wait 25 s, ESCAPE, wait 20 s, ESCAPE again, wait 10 s. Lane 2 has no monitor-call log for an
ND-100 program under SINTRAN (nd100x `--mon-log` is for its own shell mode only), so which MON calls the programs
make on lane 2 was not seen.

**sintranx**: build c0ecab5 (sintranx 5bd6bb8 with the same pins, a private copy of `~/m2-sxpin/sintranx`), a
private copy of the test root with no XMSG link, port 5861, `--mon-log`. The same steps through the MCP server:
type the name, 25 s, ESCAPE, 20 s, ESCAPE, 10 s, reading the terminal's raw output after each.

**The program files**: every 16-bit word of each :PROG searched for 153071B (MON 71B, DisableEscape) and 153072B
(MON 72B, EnableEscape). The encoding was checked on TELEFIX-A-RECE-C, whose sintranx log shows a 71B call: its
file has 153071B once, at word 5641B.

## 2. What SINTRAN prints for a user break

On lane 2 every break has this form (the transcript drops CR and shows each line):

```
<the program's last line>
                                   <- empty line: CR LF before the text
USER BREAK AT <address>B
@
```

The address is octal, right-aligned in 7 places after `AT ` (so `AT    2176B`, `AT  154020B`, `AT     304B`). sintranx
prints the same form when it breaks a program: `\r\nUSER BREAK AT  154020B\r\n@` (CC-COM-100, raw bytes).

## 3. Results, program by program

| Program | lane 2, ESCAPE 1 | lane 2, ESCAPE 2 | sintranx, ESCAPE 1 | sintranx, ESCAPE 2 | sintranx log at the time |
|---|---|---|---|---|---|
| GREP | `USER BREAK AT    2176B`, `@` | `@` | `\r\n@`, no USER BREAK line | `\r\n@` | 17 calls; ends in 1B InByte: "ESCAPE while MONED read the line, the program ends" |
| FONTLOAD | `USER BREAK AT    2176B`, `@` | `@` | `\r\n@`, no USER BREAK line | `\r\n@` | 14 calls; the same 1B ending |
| CC-COM-100 | `USER BREAK AT  154020B` | `@` | `USER BREAK AT  154020B` | `\r\n@` | 15 calls; 1B InByte "stopped: User break (ESCAPE)" - **same as SINTRAN** |
| FMAC-1920C | `USER BREAK AT   54300B` | `@` | `USER BREAK AT   74616B` | `\r\n@` | no monitor call in 25 s |
| PG-EDITOR-K66 | nothing | `USER BREAK AT     304B` | `USER BREAK AT      22B` | `\r\n@` | 39366 calls in the 27B/323B/34B/33B loop |
| TLX-RP1-B00 | nothing | nothing | the ESC byte `\x1b` echoed | nothing | 117199 calls in the loop |
| OR-INVEDIT-C00 | nothing | nothing | `\x1b` echoed | nothing | 99011 calls in the loop |
| PG-BATCH-2-K66 | nothing | nothing | `\x1b` echoed | nothing | 94630 calls in the loop |
| PG-BATCH-3-K66 | nothing | nothing | `USER BREAK AT     271B` | `\r\n@` | 57959 calls in the loop |
| PG-JULIE-K66 | nothing | nothing | `USER BREAK AT      23B` | `\r\n@` | 57882 calls in the loop |
| PG-UTILITY-K66 | nothing | `USER BREAK AT   37361B` | `\x1b` echoed | `USER BREAK AT      22B` | 139342 calls in the loop |

**The same program does not answer the same way every run** on lane 2. In the Phase 2 comparison the night before
(the same pack, the same 25 s), FMAC-1920C broke at 144046B (now 54300B), TLX-RP1-B00 broke at 304B on the first
ESCAPE (now no answer to either), and PG-EDITOR-K66 broke at 37313B on the first (now nothing, then 304B). GREP and
FONTLOAD gave 2176B both nights. So for the programs in the segment loop and for FMAC-1920C, whether an ESCAPE is
taken, and the address, depend on where the program is when it comes. In those, both systems take some ESCAPEs and
not others; one run each does not show a rule.

## 4. Turning ESCAPE off (71B)

- **No program of the 11 called MON 71B in sintranx** in the 55 s of the run (0 calls of 71B and 72B in every log).
- In the files: the four PG-*-K66 programs of P2-2 and PG-EDITOR-K66 each hold one 153071B with 153072B four words
  after it (PG-EDITOR-K66 at 170663B/170667B, PG-BATCH-2-K66 164335B/164341B, PG-BATCH-3-K66 133562B/133566B,
  PG-JULIE-K66 175033B/175037B, PG-UTILITY-K66 124133B/124137B). GREP, CC-COM-100, FMAC-1920C, FONTLOAD,
  TLX-RP1-B00 and OR-INVEDIT-C00 hold neither.
- So the ESCAPEs that lane 2 did not take were not, as far as sintranx's run of the same code shows, turned off by
  71B. That the programs take the same path on lane 2 for those 55 s is an assumption: lane 2's calls were not seen.
  What does keep them out on lane 2 was not found.

## 5. Two differences that hold every run

1. **ESCAPE while a program waits in 1B InByte for a line** (GREP, FONTLOAD): SINTRAN prints CR LF,
   `USER BREAK AT` and the address (2176B for both, both nights), CR LF, `@`. sintranx ends the program and prints
   only CR LF `@` (ndmonlib's 1B: "ESCAPE while MONED read the line, the program ends"). In CC-COM-100, whose 1B
   reads a single character with echo set by 3B, sintranx already prints the line, with the same address as SINTRAN
   (154020B; its 1B returns to 154021B). Where 2176B comes from (it is not GREP's 1B return address 044730B nor
   FONTLOAD's 012277B in sintranx) was not found.
2. **An ESCAPE that is not taken is not echoed** on lane 2: the transcripts hold no ESC byte after the program was
   typed (the transcript cleaner, `nd-session.sh` `clean`, removes only `ESC [` sequences, CR, NUL and BEL, so a bare
   ESC would stay). sintranx writes the byte back, `\x1b`, to the terminal (TLX-RP1-B00, OR-INVEDIT-C00,
   PG-BATCH-2-K66, PG-UTILITY-K66).

## 6. For the core lane (test-first)

- Item 1: a program in 1B line input gets ESCAPE: the terminal must show `\r\nUSER BREAK AT` + address right-aligned
  in 7 + `B\r\n@`. The address SINTRAN shows (2176B in both programs) is still to be measured before a test can pin
  it.
- Item 2: an ESCAPE that does not break the program writes nothing to the terminal.
- P2-2 (ESCAPE taken or not in the segment loop) needs a different measurement: ESCAPE at known points of the loop
  on lane 2, with the P register seen (nd100x breakpoint or ring dump), before anything can be built.
