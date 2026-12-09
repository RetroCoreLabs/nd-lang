# CREATE-USER's new entry, the user entries of the lane-2 pack, and DISABLE/ENABLE-ESCAPE-FUNCTION (2026-12-09)

Who and where: an nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000,
run by `tools/image/lane2-commands.sh` as SYSTEM on a private copy of the nd100x repository's `ND5000.IMG`
(the base pack only read). No real ND hardware. Two runs, each once.

For ndmonlib BUGS M55 (44B GetUserEntry stopping on a USERS.JSON with only names and indexes) and the ND-100
game SKATTEJAKT, which stops in sintranx at MON 70B.

## 1. The user entries of the base pack (read byte for byte with norskdata-ndfs ndfs-py, read only)

Byte 1 (the enter count): SYSTEM 1, RT 1, FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, DOMAIN-USER, RONNY,
TEST 0. Words of SYSTEM and RONNY (octal):

    SYSTEM 100401 051531 051524 042515 023400 000000 000000 000000 000000 000000 140714 151105 115440 114307
           000000 060256 000000 041303 000000 000000 002367 000000 000000 000000 107405 000000 ... 000000
    RONNY  100400 051117 047116 054447 000000 000000 000000 000000 000000 000000 141147 040733 115440 116735
           000000 000764 000000 000005 000007 000000 001777 000007 000007 000000 ... 000000

The sintranx tests that give SYSTEM an enter count of 17 did not take it from this pack.

## 2. CREATE-USER M55NEW (run 1)

`CREATE-USER M55NEW` printed nothing and gave `@`. The entry on the pack afterwards (slot 11B):

    100400 046465 032516 042527 023400 000000 000000 000000 000000 000000 115440 114255 000000 000000
    000000 000000 000000 000000 000011 000000 001777 000011 000011 000000 ... 000000

Enter count 0; date created = the clock (09.34); last entered 0; 0 pages reserved and used; access 001777B;
the slot in byte 37 and in bytes 42-43 and 44-45; no friends.

## 3. DISABLE-ESCAPE-FUNCTION and ENABLE-ESCAPE-FUNCTION (runs 1 and 2)

| Typed | Printed after the echo |
|---|---|
| `DISABLE-ESCAPE-FUNCTION` | `TERMINAL NUMBER: ` |
| (answer) empty | one empty line, `@` |
| `ENABLE-ESCAPE-FUNCTION`, answer `1` | one empty line, `@` |
| `DISABLE-ESCAPE-FUNCTION,` / `DIS-ESC-FUN,` / `ENABLE-ESCAPE-FUNCTION,` | one empty line, `@` |
| `ENABLE-ESCAPE-FUNCTION 1` | one empty line, `@` |
| `DISABLE-ESCAPE-FUNCTION`, answer `ENABLE-ESCAPE-FUNCTION` | empty line, `ILLEGAL PARAMETER`, empty line, `@` |

The effect: after `DIS-ESC-FUN,`, ESCAPE typed in the ND-5000 monitor (`ND`) printed nothing and the monitor
stayed. After `ENABLE-ESCAPE-FUNCTION,`, ESCAPE there gave the `ND-5000:` prompt again.

## 4. SKATTEJAKT's 70B text

In sintranx SKATTEJAKT (and XKATTEJAKT) stop at MON 70B, P=042246, A=022035. The program's memory in its
dump (`SKATTEJAKT-001.DUMP`, MEM block, page table 1 maps page n to n) holds at word 022035:
`020040 051501 041114 042455 ...` = `  SABLE-ESCAPE-FUNCTION,'`. The same bytes are in `SKATTEJAKT.PROG` at
byte 19002 (a second copy at 24192). The word before is 042320. A is a word address (the manual's MAC
example `LDA (CMND`); ndmonlib reads the text right: the program itself passes `  SABLE-ESCAPE-FUNCTION,'`.

Typed at `@` on lane 2: `SABLE-ESCAPE-FUNCTION`, `SABLE-ESCAPE-FUNCTION,` and `XABLE-ESCAPE-FUNCTION,` each gave
`"<name>"` and `TOO LONG PARAMETER` (taken as a file name); the leading-space form `  SABLE-ESCAPE-FUNCTION,`
gave one empty line. Inside the ND-5000 monitor `SABLE-ESCAPE-FUNCTION,` gave `TOO LONG PARAMETER` too.

SKATTEJAKT itself, put on the pack as SKTEST:PROG and started in run 1: it cleared the screen (`^Y`) and wrote
screen codes for 90 seconds; no `TOO LONG PARAMETER` or other SINTRAN text. ESCAPE then gave
`USER BREAK AT   53316B`.

(Section 5 below measures the 70B text from a program.)

NOT MEASURED: whether SKATTEJAKT reached its 70B call on lane 2 at all (no MON trace of the ND-100 program was
taken), and so what SINTRAN III answers a program for `  SABLE-ESCAPE-FUNCTION,'`; the escape commands for
another terminal than 1, by a user other than SYSTEM, and from a program (70B).

## 5. 70B from an ND-100 program with SKATTEJAKT's text (runs 3 to 5)

Probes `tools/image/nd100-probes/MONSK.MAC`, `MONSL.MAC`, `MONSN.MAC`, run by `tools/image/lane2-nd100.sh` (real
FMAC-1408D and BRF-LINKER-C01 of the pack, 0 diagnostics), each once. A = the word address of the text, which ends
with an apostrophe; D T X loaded 1 2 3.

MONSK, four 70B calls in a row; the program's own lines, nothing else on the screen:

    000001: N 000022 000001 000002 000003     "  SABLE-ESCAPE-FUNCTION,"
    000002: N 000040 000001 000002 000003     "DISABLE-ESCAPE-FUNCTION,"
    000003: N 000056 000001 000002 000003     "ENABLE-ESCAPE-FUNCTION,"
    000004: N 000022 000001 000002 000003     "  SABLE-ESCAPE-FUNCTION," again

Every call: the normal return (P+1), A the address of its text, D T X as loaded, and no text printed by SINTRAN
(not the empty line the same commands print at `@`).

MONSL, MONSN, MONSM: one 70B call, then MON 1 waits for a byte of terminal 1; the run types ESCAPE.

| Probe | Text | After ESCAPE |
|---|---|---|
| MONSL | `  SABLE-ESCAPE-FUNCTION,` | `USER BREAK AT      10B` (the MON 1) |
| MONSN | `  DISABLE-ESCAPE-FUNCTION,` (two spaces first) | `USER BREAK AT      10B` |
| MONSM | `DISABLE-ESCAPE-FUNCTION,` | the byte was read: the probe printed `R000033`, then ended |

So from a program a text that begins with two spaces is not carried out: nothing is printed, the call returns at
P+1 and ESCAPE stays on; without the spaces DISABLE-ESCAPE-FUNCTION, turns ESCAPE off. (MONSM's own case line and the
lines before the MON 1 of MONSL and MONSN were not in the captured screen; only the lines shown above were.)

NOT MEASURED: one leading space; the printed text of DISABLE-ESCAPE-FUNCTION, from a program (MONSM's case line was
not captured).