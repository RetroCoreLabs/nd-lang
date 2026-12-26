# The LIST- commands (commands)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Sources:** nd-lang `docs/measurements/list-commands-2026-12-26.md` (which LIST- commands ndmonlib builds) and
the lane-2 pages named in each row. The manual test is test 132 (LIST-FILES in test 128, LIST-REENTRANT in test 131).

**What they do:** each prints a list from SINTRAN III's tables: users, entered directories, open files, batch
processes, initial commands, servers and so on. Several ask `OUTPUT FILE:` when no file is given.

## Real SINTRAN III and sintranx (build m19)

| Command | Real SINTRAN III (lane 2) | sintranx m19 |
|---|---|---|
| `LIST-USERS ,TERMINAL` | `USER 0 : PACK-ONE:SYSTEM` and on, one a line (ue-installer-commands-lane2-2026-12-21.md) | the same form |
| `LIST-DIRECTORIES-ENTERED,,TERMINAL` | two empty lines, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, a line per floppy (boots 129, 161) | the same form |
| `LIST-OPEN-FILES,,` | `FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1`, also as the first command after log-in (boot 197) | no file: two empty lines, `@` |
| `LIST-RTOPEN-FILES TERMINAL` | PROMAN's `PMA-ERS-BUFFER:DATA` early in a session, later two empty lines | two empty lines |
| `LIST-BATCH-PROCESS` | `1 IDLE,    NO USER LOGGED IN`, `2 PASSIVE` ... (batch-and-initial-commands-lane2-2026-12-09.md) | the same form, processes 1 to 5 |
| `LIST-BATCH-QUEUE 1` | `EMPTY` | `EMPTY` |
| `LIST-INITIAL-COMMANDS` | `OUTPUT FILE:`, then the initial commands, one a line | the same form |
| `LIST-RT-ACCOUNT` | `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME` | the same |
| `LIST-SERVERS` | `OUTPUT FILE:`, the heading and NKSERV, NKNAME, PROMAN, EVMESG, BOPCOM, MTSERV | the heading only (XMSG servers; XMSG is parked) |
| `LIST-TERMINATION-HANDLING B` | `OUTPUT FILE:`, then `NO TERMINATION DEFINED!` when nothing is defined (termination-handling-lane2-2026-12-20.md) | the same |
| `LIST-FRIENDS ,,` | `FRIEND 0 : RT`, `ACCESS : READ, WRITE, APPEND, COMMON` on a pack with a friend | `@` only; not compared (no friend in the test root) |
| `LIST-TIME-QUEUE` | RTSLI, TIMRT, MTSERV, BPTMP, PROMAN, XMFIDO, BOPCOM, NKNAME, NKSERV, one per line, an empty line, `@` (boot 197) | two empty lines, `@` |
| `LIST-RT-PROGRAMS` | `OUTPUT FILE:`. With `LIST-RT-PROGRAMS TERMINAL` (boot 231): the header `NAME  RT-DESC  PRIOR STATUS    P-REG  T.LEFT  INTERV   ACTUAL SEGM`, an empty line, one line per RT program (110 lines: 71 built-in programs from `DUMMY  12071B      0 READY    40442B` to `DMASL`, some ending in `RTOFF`; then BAK01 to BAK34 and BCH01 to BCH05), an empty line, then `@` | `OUTPUT FILE:`. With `LIST-RT-PROGRAMS TERMINAL`: the same header, empty lines and layout, but a different list: 103 lines, BAK01 to BAK99 (priority 64, P-REG 0B) and DSDS, DSBS, IDMS, IDTS; no built-in programs and no BCH. BAK01 to BAK34 have the same RT-DESC addresses as on real SINTRAN (23337B to 24665B). Plan question Q126 |
| `LIST-RT-DESCRIPTION` | passive screen and after-end form (rt-commands-lane2-2026-12-06.md); a running program not measured | built at the prompt for a program RT never started |

## Open

- LIST-OPEN-FILES and the scratch file: ndmonlib BUGS M231. The scratch file is open from log-in on real SINTRAN III.
- LIST-RT-DESCRIPTION of a started program: ndmonlib BUGS M74 (also M77, M78, M161, M164); boot 191 (row LRTD1).
- Ten LIST- commands have no row in ndmonlib at all (LIST-TITLE, LIST-SEGMENT, LIST-DEVICE, LIST-EXECUTION-QUEUE,
  LIST-SPOOLING-QUEUE, LIST-SPOOLING-FORM, LIST-REMOTE-QUEUE, LIST-DEVICE-FUNCTIONS, LIST-DEFAULT-SUBSYSTEM,
  LIST-ALL-OPEN-FILES); boot 192 (row LST1).

## Build m23

Manual tests 132 (with the m23 notes after test 143) and 144. On m23 the rows above are unchanged, except
`LIST-TIME-QUEUE`, which now stops by name, and `LIST-RT-DESCRIPTION`, which gives `ILLEGAL PARAMETER` for every
name (real, boot 191: the program's description). LIST-SPOOLING-QUEUE, LIST-SPOOLING-FORM and LIST-REMOTE-QUEUE are
the same as real, byte for byte; LIST-TITLE, LIST-EXECUTION-QUEUE and LIST-SEGMENT stop by name; LIST-DEVICE,
LIST-DEVICE-FUNCTIONS, LIST-DEFAULT-SUBSYSTEM, LIST-ALL-OPEN-FILES and LIST-MASS-STORAGE-UNITS are not built.
