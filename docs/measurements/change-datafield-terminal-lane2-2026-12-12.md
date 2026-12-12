# CHANGE-DATAFIELD on a terminal's datafields, and what TERMINAL-MODE changes in them (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack for each run, user
SYSTEM on terminal 1, `lane2-commands.sh` with `ND_WORK_USER=SYSTEM`. Commands files
`tools/image/lane2-commands/CDF2.cmds` (first read) and `CDF3.cmds` (every field name, before and after TERMINAL-MODE,
and a write). Terminal 39 (logical device 47B) had no telnet connection in these runs.

Why: ndmonlib PLAN C9 (one datafield record per logical device) and BUGS M122/M125 (terminal-mode bit 10B).

Field names and offsets: the manual ND-60.112.01 (Appendix A, Data Fields), section "Terminal, Inbyte" (DTxxR) and
"Terminal, Out Byte" (DTxxW); the symbol lists in NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/` agree for the ones checked
(TINFO=177733 = -45B, CTTYP=177761 = -17B, DFLAG=177766 = -12B). No carve of the SINTRAN-SERVICE-PROGRAM command
was read: NDInsight's L-VSX-500 carve has no folder for it.

## 1. The dialogue

```
@SINTRAN-SERVICE-PROGRAM

*CHANGE-DATAFIELD 1 I
MEMORY? Y
IMAGE? Y
SAVE-AREA? Y
 MEMORY   IMAGE  SAVE-AREA
DFLAG/ 000000  000001  000001  
CTTYP/ 000000  000000  000000  
TINFO/ 000000 
NOT EXISTING IN IMAGE/SAVE-AREA
CTYTP/?
0/
ONLY SYMBOLIC DISPLACEMENTS ARE ALLOWED FOR TERMINALS/TADS IN IMAGE/SAVE AREA
.
*
```

- The command takes the logical device number and `I` (input datafield) or `O` (output datafield), then asks three
  questions: `MEMORY?`, `IMAGE?`, `SAVE-AREA?`. The header line names the columns asked for.
- The user then types a field name followed by `/`. SINTRAN prints its value in each column, in octal, and waits.
  RETURN leaves the value as it is; an octal number and RETURN writes it. `.` ends the command and gives `*`.
- An unknown name gives `?` (`CTYTP/?`: the System Supervisor manual's spelling CTYTP is not a name here, CTTYP is).
  A name that exists only in memory gives its memory value and `NOT EXISTING IN IMAGE/SAVE-AREA`. TSTATE gives
  `NOT EXISTING IN VSX VERSION`.
- A number in place of a name (`0/`) is refused with image or save-area asked for:
  `ONLY SYMBOLIC DISPLACEMENTS ARE ALLOWED FOR TERMINALS/TADS IN IMAGE/SAVE AREA`. Memory only with a number was not tried.
- The input-datafield names typed with `O` give values that are not those fields (CTTYP/ 142714, DFLAG/ 054615 for
  `1 O`): the names are input-datafield offsets, and CHANGE-DATAFIELD reads them at the same offset in whichever
  datafield was asked for.
- `HELP` in the service program asks `COMMAND:` and `OUTPUT FILE:`; with RETURN and `TERMINAL` it lists every
  service command (CHANGE-DATAFIELD, CHANGE-VARIABLE, CHANGE-TABLE, ... LAMU-CONNECTIONS).

## 2. The fields, field by field (CDF3)

Values in octal; "mem" = shown in memory only (`NOT EXISTING IN IMAGE/SAVE-AREA`). Three values = memory, image,
save-area. Terminal 1 has SYSTEM logged in; terminal 39 nobody.

| Field (offset, manual) | 1 I | 47B I (terminal 39) | 1 I after `TERMINAL-MODE,Y,Y,Y,Y` | 1 I after `TERMINAL-MODE,N,N,N,N` |
|---|---|---|---|---|
| ROUSPEC (-21) | 0 0 0 | 0 0 0 | 0 0 0 | 0 0 0 |
| CTTYP (-17) | 0 0 0 | 0 0 0 | 0 0 0 | 0 0 0 |
| TSPEED (-14) | 177777 177777 177777 | 210 210 210 | 177777 177777 177777 | 177777 177777 177777 |
| CNTREG (-13) | 44205 44005 44005 | 44005 44005 44005 | 44205 44005 44005 | 44205 44005 44005 |
| DFLAG (-12) | **0** 1 1 | 1 1 1 | **4000** 1 1 | **0** 1 1 |
| ECHOTAB (-11) | 6530 mem | 6510 mem | 6530 mem | 6530 mem |
| BRKTAB (-10) | 6440 mem | 6420 mem | 6440 mem | 6440 mem |
| LAST (-7) | 215 mem | 0 mem | 215 mem | 215 mem |
| TMSUB (-6) | 45342 mem | 45342 mem | 45342 mem | 45342 mem |
| TMR (-5) | 177773 mem | 177774 mem | 177773 mem | 177773 mem |
| HDEV (-3) | 300 mem | 370 mem | 300 mem | 300 mem |
| STDRIV (-2) | 55006 mem | 55006 mem | 55006 mem | 55006 mem |
| DRIVER (-1) | 55011 mem | 55011 mem | 55011 mem | 55011 mem |
| RESLINK (0) | 23337 mem | 0 mem | 23337 mem | 23337 mem |
| RTRES (1) | 23337 mem | 0 mem | 23337 mem | 23337 mem |
| BWLINK (2) | 53607 mem | 53737 mem | 53607 mem | 53607 mem |
| TYPRING (3) | 114040 114040 114040 | 114040 114040 114040 | same | same |
| ISTATE, MLINK, DERROR | 0 mem | 0 mem | 0 mem | 0 mem |
| MFUNC | 33477 mem | 33477 mem | 33477 mem | 33477 mem |
| IOTRANS | 45667 mem | 45667 mem | 45667 mem | 45667 mem |
| STDEV | 3550 mem | 3550 mem | 3550 mem | 3550 mem |
| SETDV | 46104 mem | 46104 mem | 46104 mem | 46104 mem |
| DFOPP | 142200 mem | 142200 mem | 142200 mem | 142200 mem |
| BUFST, MAX | 124, 110 mem | 124, 110 mem | same | same |
| BHOLD, HENTE, CFREE, FYLLE | 1, 26, 107, 45 mem | 0, 0, 110, 0 mem | 1, 43, 107, 62 mem | 1, 36, 107, 55 mem |
| BSTATE (22) | 1 mem | 0 mem | 1 mem | 1 mem |
| DBPROG (24) | 23337 23337 23337 | 23571 23571 23571 | same | same |
| FLAGB (42) | 42 mem | 40 mem | 42 mem | 42 mem |
| TINFO (-45) | 0 mem | 0 mem | **200** mem | **0** mem |

Names that gave `?` (not known to CHANGE-DATAFIELD on this system): NCBRK, CCESC, BRKMAX, TTIMR, DBADDR, RIFIL,
BCHISTS, BREGLOCK, DBPREG, DBCTPRI; in the output datafield SCREEN, EMPTFLAG, TMFR, ROFIL, BCHOSTS, CBUADR, NOCHAR,
CNOCHAR, XNOCHAR, SBHOLD. MINBHOLD (output) is known: 134 for `1 O`.

- The type CTTYP is kept in all three columns, but the commands change only memory (section 3).
- DFLAG of terminal 1 is 0 in memory and 1 in image and save-area; terminal 39 has 1 in all three.
- BSTATE: 1 on terminal 1 with SYSTEM at the `@` prompt (manual: 1 = command mode), 0 on terminal 39 with nobody on it
  (0 = not logged in). In TTF1 (section 4) it was 11B after ESCAPE at `ENTER`, 1 after the log-in.
- FLAGB: 42B on terminal 1 (bits 1 and 5: 5ESCON, 5OLBRK in the manual), 40B on terminal 39 with nobody on it; in
  TTF1, 40B before ESCAPE, 42B after it.

## 3. What a write changes (CDF3, end)

```
*CHANGE-DATAFIELD 47B I
MEMORY? Y
IMAGE? N
SAVE-AREA? N
 MEMORY  
CTTYP/ 000000  135
CTTYP/ 000135  
.
```

After it, `GET-TERMINAL-TYPE 39` printed `TERMINAL TYPE:      93` (it had printed 0 before). A second
CHANGE-DATAFIELD with all three columns showed `CTTYP/ 000135  000000  000000`: the write went to memory only.
So GET-TERMINAL-TYPE of terminal 39 reads CTTYP of the input datafield in memory.

`SET-TERMINAL-TYPE 39,93` gave the same: memory 135, image 0, save-area 0 (TTF1).

## 4. TERMINAL-MODE and the mode bit 10B

From the table, `TERMINAL-MODE,Y,Y,Y,Y` on terminal 1 changed, of the named fields, only:

- DFLAG 0 -> 4000B, bit 11: the manual's "converts all characters from terminal to uppercase" (capital letters, the
  first parameter);
- TINFO 0 -> 200B, bit 7: the manual's "carriage return delay" (the second parameter).

`TERMINAL-MODE,N,N,N,N` put both back to 0. The third (stop on full page) and fourth (log out on missing carrier)
parameters changed none of the fields CHANGE-DATAFIELD knows by name. FLAGB stayed 42B the whole time: its bit 3
(10B, 5LOGOUT "log out on missing carrier" in the manual) was 0 before, after Y,Y,Y,Y and after N,N,N,N.

The 306B GetTerminalMode answer was 10B (bit 3 set) right after a log-in and after `TERMINAL-MODE,N,N,N,N`
(`get-terminal-mode-2026-12-07.md`, `terminal-mode-over-login-2026-12-12.md`). So **306B's bit 3 does not come from
FLAGB bit 3**, nor from any field read here that stayed the same. Where 306B takes bit 3 from (and so why N,N,N,N
leaves it) is not known: the worker GTMOD 046716B and MTERM 046535B (52B) have no carve folder (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/MON-CALL-INDEX.md`). Fields CHANGE-DATAFIELD does not know by
name (the `?` list, and the whole output datafield by offset) were not read; the stop-on-full-page bit is not in
any field read here.

One measured fact that fits a constant 10B: FLAGB bit 5 (40B, 5OLBRK "missing carrier on output" in the manual) was
set in every read of this page, terminal 1 and 39, logged in or not, before and after both TERMINAL-MODE commands.
That 306B takes its bit 3 from there is not shown by these runs.

## Not measured

The output datafield by offset with memory only; CHANGE-DATAFIELD of a TAD; a write into image or save-area and what
a restart then does; the fields while terminal 39 is logged in.
