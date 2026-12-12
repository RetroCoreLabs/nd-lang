# COSMOS user commands on lane 2, and the same lines in sintranx (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), one machine, a private copy of the base pack
(`~/repos/nd100x/ND5000.IMG`, only read), logged in as SYSTEM on terminal 1. Run by an AI session in WSL; no real
ND hardware. XMSG kernel and XMSG-COMMAND release M. The command lists are those of
`tools/image/lane2-cosmos-user.sh` (`ct` and `rf`); the runs quoted here were made from the same lists in two
scratch scripts before they were put into that file. Item ids (CT1, RF7, ...) are those of `src/docs/cosmos-coverage.md` in the sintranx repository
and of NDInsight `Operations/Cosmos/COSMOS-USER-COMMANDS-COMPACT.md` (the COSMOS User Guide ND-60.163.4).

The CONNECT-TO program is `(SYSTEM)COS-CONN-TO-E02:PROG` (prints "VERSION - E02 , September 25, 1987"), put on the
pack with ndtool, the same file sintranx's tests use. The pack has no COSMOS file-access segments loaded.

sintranx: master 07c7c05 plus another session's uncommitted `src/tad` changes, ndmonlib pin 0ebfc8c, built in a
build folder of its own; one sintranx, system 100 LANE2, through its MCP server.

## 1. CONNECT-TO (`ct`)

Before CONNECT-TO: `SET-AVAILABLE`, `XMSG-COMMAND` with `DEFINE-LOCAL-SYSTEM 100` and
`DEFINE-REMOTE-NAME 100,LANE2,100`, `START-TADADM`.

Raw console bytes (session.log) where they matter; otherwise the text with CR taken out.

| Item | Typed | Lane 2 printed | sintranx |
|---|---|---|---|
| CT1 | `COS-CONN-TO-E02` | `COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987` / `C-T: ` | the same |
| CT9 | `HELP,,,` | `HELP,,,\r\n` then `The ASCII character : 0 octal, will terminate your connection if` / `typed twice within 3 seconds.After you log out, the remote connection` / `can be terminated by typing this character once.` / empty line / the seven commands, each indented 10 spaces with two spaces after the name: `HELP  <COMMAND: >`, `LIST-SYSTEMS  <SYSTEM-NAME: >`, `CONNECT-TO  <SYSTEM NAME: >`, `LIST-LOCAL-CHARACTER`, `LIST-TIMEOUT-VALUES`, `EXIT`, `SERVICE-PROGRAM` | the same text, but **no CR LF after the typed `HELP,,,`** (`HELP,,,The ASCII ...`) |
| CT11 | `LIST-LOCAL-CHARACTER` | `LIST-LOCAL-CHARACTER\r\n\r\nOCTAL VALUE OF LOCAL CHARACTER: 0` / `C-T: ` | `LIST-LOCAL-CHARACTER\r\nOCTAL VALUE ...`: **one CR LF fewer** |
| CT12 | `LIST-TIMEOUT-VALUES` | `TIMEOUT ON` / `Number of minutes inactive when not logged in: 1` / `Number of minutes inactive when logged in    : 30` | the same text |
| CT10 | `LIST-SYSTEMS`, RETURN at `SYSTEM-NAME: ` | header `!  S Y S T E M                              !  SYSTEM   ! T-ACC !   T A D S   !`, `!Number ! Name    (synonyms)                !S t a t u s!Running!In use! Free !`, a rule line, then `! 100   ! LANE2 ............................! < LOCAL > !  YES  !   0  !  10  !` | the three header lines, then `[STOP] 200B XMSGFunction: XFM2P of the magic number of a closed port: A D X after XEIMA on the ND-100 are not measured`; the program ends with a dump |
| CT10 | `LIST-SYSTEMS LANE2` | the same table, one row | not tried (the program had ended) |
| CT17 | `CONNECT-TO NOSUCH` | empty lines, `UNSUCCESSFUL CONNECT:` / `Unknown remote system name NOSUCH`, back at `C-T: ` | `[STOP] 200B XMSGFunction: XROUT: a secure XSLET to *TADADM on a remote system: not measured` |
| CT19 | `XYZZY` | `Illegal command` | not reached (program stopped) |
| CT19 | `LIST` | `Ambiguous command` | not reached |
| CT13 | `EXIT` | `@` | `@` |
| CT3 | `COS-CONN-TO-E02 LANE2` | `=== CONNECTION ESTABLISHED ===` / `    (REMOTE AND LOCAL SYSTEMS ARE THE SAME)` / `    TAD LOGICAL UNIT NO: 768` / `    LOCAL CHARACTER IS : 0 (ascii value)` / `    (Allowed idle time: 1 minute)` | the same |
| CT4 | ESCAPE, `SYSTEM` RETURN RETURN | date line, `SINTRAN III - VSX/500 L`, `--- RETROCORE EMULATED L ---`, `ENTER`, `PASSWORD:`, `OK`, `(Allowed idle time: 30 minutes)`, `R@` | the same without the RETROCORE line (that line is the lane-2 pack's own banner text) |
| CT6 | one NUL (the local character), then 6 s, then `WHO-IS-ON` | **nothing** for the NUL; `WHO-IS-ON` answered on the remote (`===>    768  SYSTEM`) | the same |
| CT5 | two NULs | `-- DISCONNECTED FROM: LANE2 --` / `Returning to: LANE2 , as user: SYSTEM` / `@` | the same |

Lane 2 against the manual (lane 2 decides; both written down):

- The banner is version E02 of 1987; the manual shows version D of 1985.
- CT3: lane 2 adds `(REMOTE AND LOCAL SYSTEMS ARE THE SAME)` for a connection to itself, indents the lines four
  spaces and writes `LOCAL CHARACTER IS : 0 (ascii value)` (manual p. 13: `LOCAL CHARACTER IS: 0 (ASCII value)`).
- CT6: the manual (p. 17) shows `-- To disconnect, RETYPE local-character --` after one local character. Lane 2
  printed nothing, and the connection stayed.
- CT9: same words as the manual, but `seconds.After` with no space, and indented.
- CT10: the table has `Running` and `In use` / `Free` column titles and `< LOCAL >`, and dots after the name.
- CT17, CT19: `Illegal command`, `Ambiguous command`, `UNSUCCESSFUL CONNECT:` / `Unknown remote system name NOSUCH`
  as in the manual.

## 2. File commands with a name on another system (`rf`)

Every line below was typed twice: before any XMSG definition, and after `DEFINE-LOCAL-SYSTEM 100` /
`DEFINE-REMOTE-NAME 100,LANE2,100`. Both times lane 2 printed the same.

| Typed | Lane 2 | sintranx (no COSMOS link) |
|---|---|---|
| `LIST-FILES NOSUCH(SYSTEM).,,` | `FILE-ACCESS REENTRANT SEGMENTS NOT LOADED` | `LIST-FILES: not done: a file name on another system: no COSMOS file-access client in this host (BUGS.md M91)` |
| `LIST-FILES LANE2(SYSTEM).,,` | the same 260B text | not tried |
| `LIST-FILES NOSUCH(SYSTEM).ABC:SYMB,,` | the same | the M91 stop |
| `FILE-STATISTICS NOSUCH(SYSTEM).ABC:SYMB,,` | the same | `FILE-STATISTICS: not in sintranx yet` |
| `CREATE-FILE NOSUCH(SYSTEM)."ABC:SYMB",0` | the same | `ILLEGAL CHARACTER IN PARAMETER` (**wrong answer**; fixed in ndmonlib 91c9ccc: stops by name) |
| `DELETE-FILE NOSUCH(SYSTEM).ABC:SYMB` | the same | stop "the character '(' in a file name" (fixed in ndmonlib 91c9ccc: stops as a file on another system) |
| `COPY-FILE "X1:SYMB",NOSUCH(SYSTEM).ABC:SYMB` | `"NOSUCH(SYSTEM).ABC:SYMB"` then the 260B text | the M91 stop |
| `COPY-FILE NOSUCH(SYSTEM)."ABC:SYMB",X2:SYMB` | `"X2:SYMB"` / `NO SUCH FILE NAME` (the local source is looked at first) | not tried |
| `OPEN-FILE NOSUCH(SYSTEM).ABC:SYMB,R` | the 260B text | `OPEN-FILE: not in sintranx yet` |
| `LIST-FILES .ABC,,` (no default remote system set) | the 260B text | stop "a character other than A-Z, 0-9, -, :, ; and brackets" |
| `LIST-FILES NOSUCH.ABC,,` (no user) | the 260B text | the M91 stop |
| `LIST-FILES NOSUCH(SYSTEM(PW)).ABC,,` | the 260B text | not tried |

So on SINTRAN III L every one of these commands takes `SYS(USER).NAME`, `SYS.NAME` and `.NAME` as a file on another
system, before any XMSG system is defined; with the file-access segments not loaded the answer is always 260B
`FILE-ACCESS REENTRANT SEGMENTS NOT LOADED`. What SINTRAN prints for an unknown system or a refusal **with** the
segments loaded was not measured: this pack cannot show it.

SET-DEFAULT-REMOTE-SYSTEM, SET-REMOTE-MODE, SET-LOCAL-MODE (after the XMSG definitions):

```
@SET-DEFAULT-REMOTE-SYSTEM
REMOTE SYSTEM NAME: NOSUCH
USER NAME: SYSTEM
PASSWORD:
PROJECT PASSWORD:
@LIST-FILES .ABC,,

FILE-ACCESS REENTRANT SEGMENTS NOT LOADED
@SET-REMOTE-MODE
@SET-LOCAL-MODE
@
```

The prompts are `REMOTE SYSTEM NAME: `, `USER NAME: `, `PASSWORD: `, `PROJECT PASSWORD: ` (the manual, p. 37:
`Remote system name:`, `Remote user name:`, `Password:`, `Project Password:`). An unknown system name is taken
without a word. SET-REMOTE-MODE and SET-LOCAL-MODE print nothing. In sintranx all three say "not in sintranx yet".
