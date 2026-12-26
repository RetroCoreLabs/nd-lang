# Stops by name in ndmonlib's handlers from 200B up: which ones a lane-2 record now measures

MON lane high, 2026-12-26, for the coordinator. ndmonlib at e276dc0. XMSG (200B) is left out. This page names
lane-2 boots by their number in MON lane low's keep folder (WSL `~/mlow-keep/bNNN-*`).

## Result

No stop in this range is answered by a record that ndmonlib has not used yet. So **nothing is built from this
audit**. Every stop below is either still unmeasured, or a host limit that no lane-2 run can settle.

The five places where a newer record looked as if it might answer a stop were read in full. In each, the record
measured a neighbouring case that ndmonlib already builds:
- **252B:** boots 128 (MHR3) and 139 (MHR7) measured T 377B, -1 and -2. Neither measured a file number 100B-177B
  that is not open, which is the stopped case.
- **257B:** probes M2QT, M2QU and M2QV measured names of files that are not open, and that is built. The stops are
  for open files and other name forms.
- **206B:** row MLB169's installer gives (1,3), which is built. The stop is for (0,3) and Flag above 3.
- **263B:** boot 76 (M2DN) measured file numbers that are not open: P+1, A 033B. That is built at handler line 90.
  The stop left is the ND-500 form.
- **310B and 313B:** probe M2OT measured the own terminal by its number, which is built and tested. The stop is for
  other devices.

## How this was checked, and what it does not cover

1. Every `mon_request_halt` in `src/handlers/mon_2xxB_*.c` to `mon_5xxB_*.c`, 251 of them in 66 handlers. A text
   built at run time is shown by the literal strings next to it.
2. For each stop, the date of its line (git blame), against two kinds of record for that call written on or after
   that date:
   - new-planc `docs/measurements` pages named for the call;
   - new-planc lane-2 rows (`tools/image/lane2-commands/*.cmds`) whose header or MON line names the call.
3. For every such row, the header lines that name the call were read. Where a header matched a stopped case, the
   boot's transcript was read (the five cases above, and the 215B boots).
4. The kind of each stop is decided from its text, by these rules:
   - **ND-500 form:** the text names an ND-500 program.
   - **host limit:** the text names the host, the console, USERS.JSON, the root or the front end.
   - **case:** anything else.
   This sorting comes from the words, not from reading each case.

Not covered:
- A record that does not name the call in its file name or header.
- Boots whose MON trace holds the call with the stopped registers by chance (a program, not a probe). The traces
  were not searched case by case.
- Stops inside the shared support code (the file layer, mon_file_table.c), which several handlers pass on (marked
  "a file-layer reason").
- 15 stops whose text comes from a helper and was not read (321B: 8, 323B: 4, 334B: 2, 274B: 1).

## Table

Columns: the call; how many stops it has; the stop texts (shortened, `n` for a number filled in at run time); what
measures them; the next step; the ndmonlib BUGS entries named next to the stop.

| Call | Stops | Stop text | Measured by | Next step | BUGS |
|---|---|---|---|---|---|| 201B | 1 | MSize n) not measured | none found | lane-2 probe per case | - |
| 205B | 5 | Debug (205B) function 0 from a session with no RT description: not measured; Debug (205B) function 0 from an RT program: not measured; Debug (205B) function 0: a third debugger slot (two measured, MXSDB not read); Debug (205B) function n from an ND-100 program: not measured / host limits (1) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | M113 |
| 206B | 1 | 206B TerminationHandling with EnDisFlag n and Flag n: not measured | MLB169 (2026-12-26): the installer gives (1,3), already built | none for (0,3) or Flag above 3 | - |
| 212B | 1 | ND-500 form (1) | none found | ND-500 probe | - |
| 213B | 7 | GetDirUserIndexes (213B): a second colon in the name; a character not measured; a name with no apostrophe in 34 bytes; a file-layer reason / ND-500 form (1) / host limits (2) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 214B | 1 | GetUserName (214B): .. | none found | lane-2 probe per case | - |
| 215B | 2 | the file layer gave an answer 215B does not know / ND-500 form (1) | boots 262, 271, 275 (this page set: mon-215b-carve-2026-12-26.md) | nothing for the ND-500 form; ND-500 probe | M108 |
| 216B | 3 | SetObjectEntry (216B) of a file on another computer: not measured; the file layer gave an answer 216B does not know / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 217B | 3 | GetAllFileIndexes (217B) from an ND-100 program: a directory or user index above 377B is not built; GetAllFileIndexes (217B): .. | none found | lane-2 probe per case | M115 |
| 220B | 1 | DirectOpen (220B) from an RT program that was not started by user SYSTEM or RT is not built | none found | lane-2 probe per case | - |
| 221B | 4 | : '..' with %o pages -> %o / ND-500 form (1) / host limits (2) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 222B | 1 | ND-500 form (1) | none found | ND-500 probe | - |
| 227B | 3 | SetEscLocalChars (227B) from an RT program or a program with no terminal was not measured; SetEscLocalChars (227B) with an escape character other than 33B was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 230B | 4 | GetEscLocalChars (230B) from a program with no terminal was not measured; GetEscLocalChars (230B) from an RT program was not measured; GetEscLocalChars (230B) with an escape character other than 33B was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 232B | 3 | , old_name, new_name, (unsigned)r, name_refused ? ; RenameFile (232B) '..' to '..': %.150s / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 233B | 4 | SetTemporaryFile (233B) '..': %.140s; SetTemporaryFile (233B) from an RT program: not measured; SetTemporaryFile (233B) with an empty name: not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 235B | 1 | ND-500 form (1) | none found | ND-500 probe | - |
| 236B | 2 | SetPermanentOpen (236B) of n, no open file of the program: not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | M215 |
| 237B | 4 | : IN: FileName=.. public=.. friend=.. own=..; SetFileAccess (237B) from the ND-100: a name longer than 64 characters after its directory part (not measured); SetFileAccess (237B) from the ND-100: a text with no apostrophe in its 64 or 16 bytes, or a byte with bit 7 set, was not measured; SetFileAccess (237B) with fewer than four arguments was not measured on SINTRAN III | none found | lane-2 probe per case | M105 |
| 241B | 4 | NewUser (241B) with a name in brackets: one such case was measured (021B), not the rule; NewUser (241B): .. / host limits (2) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 242B | 2 | ND-500 form (1) / host limits (1) | none found | ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 243B | 3 | GetDirNameIndex (243B): a directory name with no apostrophe in 17 bytes (not measured) / ND-500 form (1) / host limits (1) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 244B | 4 | GetDirEntry (244B) from the ND-100, directory n: ..; no directory record for an entered directory / ND-500 form (1) / host limits (1) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | M105, M207 |
| 245B | 5 | GetNameEntry (245B) name index n was not measured on SINTRAN III; entered device was not measured on SINTRAN III; hold, is set for the main directory / ND-500 form (1) / host limits (1) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | M209 |
| 250B | 3 | GetDefaultDir (250B) from the ND-100: a user name that is not 1 to 16 characters ended by an apostrophe was not measured; directory 0 was measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | M104 |
| 251B | 5 | CopyPage (251B) with a file number that is no open file: not measured; CopyPage (251B) with the first page past the source's end: the answer is not measured; CopyPage (251B): reading page n of the source gave %03o: not measured; CopyPage (251B): writing page n of the destination gave %03o: not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 252B | 2 | BackupClose (252B) with a file number that is not open: not measured / ND-500 form (1) | boots 128 (MHR3) and 139 (MHR7), transcripts read: 377B, -1, -2 only | none for a file number 100B-177B that is not open; ND-500 probe | - |
| 254B | 3 | GetErrorDevice (254B) from the ND-100: a user on terminal 1 whose background program is not known (not measured); was measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | M104 |
| 255B | 2 | PIOCFunction (255B): only functions 5 and 7 by user SYSTEM from a background program were measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 256B | 8 | FullFileName (256B) '..': %.160s; FullFileName (256B) '..': a directory or user name this long (not measured); FullFileName (256B): an entered directory name this long; FullFileName (256B): the full name %.120s is longer than 63 characters (not measured); a short user name that fits two users of the directory (not measured) / host limits (3) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 257B | 5 | OpenFileInfo (257B) from an ND-100 program on a file opened with access 6 or above was not measured; OpenFileInfo (257B) from an ND-100 program with a name that shortens two open files was not measured; OpenFileInfo (257B) from an ND-100 program with a version or a second user part in the name was not measured; OpenFileInfo (257B) from an ND-100 program with another user or a directory in the name was not measured; OpenFileInfo (257B) from an ND-100 program with quotes in the name was not measured | M2QT, M2QU (2026-12-22), M2QV (2026-12-23): names of files not open; built (handler lines 156, 290, 314) | none for the stopped cases | - |
| 260B | 2 | UserControl (260B) from an RT program was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 262B | 1 | III gives on that machine is not measured | none found | lane-2 probe per case | - |
| 263B | 5 | GetDeviceType (263B) on device n was not measured on SINTRAN III; GetDeviceType (263B): IOFlag 1 on the file number of a second TERMINAL open was not measured on SINTRAN III; GetDeviceType (263B): device 1 from a terminal that is an MTAD line was not measured on SINTRAN III; GetDeviceType (263B): this IOFlag was not measured on SINTRAN III / ND-500 form (1) | G2DT2 (ND-500, terminals), MLB76 (M2DN, file numbers, 2026-12-25), 263b-mtad page (2026-12-17) | boot 76 read: P+1, A 033B for 105B, 150B, 177B not open; built (handler line 90). None for the stopped cases; ND-500 probe | - |
| 267B | 8 | 267B TimeOut after a 1B miss under No Wait, ended by an XMSG message to the program's woken port: the state of the No Wait early end afterwards is not measured; 267B TimeOut after a 1B miss under No Wait, with bytes already waiting when it starts: not measured; 267B TimeOut after a 1B miss under No Wait: ESCAPE typed during the wait is not measured; 267B TimeOut: No Wait is on for the own terminal and a byte read or an earlier 267B has come after the 1B that found no byte, not the measured early end and byte rea... | M2TU, MONZN (MHR12, MHR14), MONTO; MHR21 queued for the armed ESCAPE | MHR21 when it lands; host limits: no lane-2 run, fix in ndmonlib or the front end | M68, M89 |
| 272B | 2 | ND-500 form (1) / host limits (1) | none found | ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 273B | 3 | GetFileName (273B) from the ND-100 of a remote file (bit 15 of A, %06oB): not measured; the file layer gave an answer 273B does not know / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | M140 |
| 274B | 4 | GetFileIndexes (274B) from the ND-100: a name with no apostrophe in 64 bytes, or a byte with bit 7 set, was not measured; registers; not measured / ND-500 form (1) / texts from helpers, not read (1) | none found | lane-2 probe per case; ND-500 probe; read the helper | M105 |
| 276B | 2 | EnableLocal (276B) from an RT program or a program with no terminal was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 277B | 2 | DisableLocal (277B) from an RT program or a program with no terminal was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 302B | 3 | OnEscLocalFunction (302B) after an ESCAPE kept while it was off, with a user escape handler on (300B), was not measured; OnEscLocalFunction (302B) from a program with no terminal was not measured (NPL: error 33B) / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 303B | 2 | OffEscLocalFunction (303B) from a program with no terminal was not measured (NPL: error 33B) / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 306B | 4 | GetTerminalMode (306B) from an RT program was not measured; GetTerminalMode (306B) of a device other than 0, 1, 200B and 777B was not measured; GetTerminalMode (306B) of a terminal nobody uses: its start mode (10B on SINTRAN III) is not kept / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 310B | 6 | (1) is measured; In8AndFlag (310B): ESCAPE after bytes read with a user escape handler (300B) on: not measured; In8AndFlag (310B): the program waits for input on device 1B and the input has ended; and before a break character (not measured) / ND-500 form (1) / host limits (1) | M2OT (2026-12-22): the own terminal by number, built and tested | none for another device; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end | M84 |
| 313B | 5 | InBufferState (313B) from an ND-100 RT program was not measured; InBufferState (313B) from an ND-100 program of a device other than 0 and 1 was not measured; InBufferState (313B) on logical device n: only the own terminal is measured / host limits (2) | M2OT, USC2: the own terminal by number, built | none for another device; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 315B | 3 | background program; is not built / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 317B | 3 | ExecuteCommand (317B) of an empty program file: NO SUCH PAGE, the caller ends, as under SINTRAN III; ExecuteCommand (317B) started another program; the caller ends, as under SINTRAN III; ExecuteCommand (317B): '%.60s': %.100s | none found | lane-2 probe per case | - |
| 320B | 1 | UELogin (320B): only one parameter holding 36 was measured under SINTRAN III (153B) | none found | lane-2 probe per case | - |
| 321B | 21 | (count n) was not measured; UEAdministrator (321B) function 7 after a program that ended neither by 0B, 65B nor a user break: not measured; UEAdministrator (321B) function 8 in the case where SINTRAN III does not refuse it (174B) is not built; UEAdministrator (321B) function n with T n (another terminal): not measured; UEAdministrator (321B) functions 3 and 4 on another terminal's flags: not measured; here: whether SINTRAN III has a datafield for it is not known; terminal with a user logged in (only function 7 w... | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end; read the helper | M42 |
| 322B | 1 | ND-500 form (1) | none found | ND-500 probe | - |
| 323B | 9 | SEGMENT NO. %o; SEGMENT NO. %o (or ERROR 15 if the number is above SGMAX, not known here) / ND-500 form (1) / host limits (2) / texts from helpers, not read (4) | none found | lane-2 probe per case; ND-500 probe; host limits: no lane-2 run, fix in ndmonlib or the front end; read the helper | - |
| 325B | 5 | BatchModeEcho (325B) after a batch job is not measured; BatchModeEcho (325B) at @ after a job with a mask other than the job's is not measured; BatchModeEcho (325B) in a MODE job with a mask other than 1, 2, 4, 5, 10B or 20B is not measured; BatchModeEcho (325B) in a batch job with a mask other than 4 is not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | M115 |
| 327B | 9 | FileSystemFunction (327B) from the ND-100: function n on n is not ; FileSystemFunction (327B) function 1: only an open disk file was measured under SINTRAN III; FileSystemFunction (327B) function 2 with fewer than three arguments was not measured on SINTRAN III; FileSystemFunction (327B) function 3 from the ND-100: a full name longer than the buffer the call was measured with; FileSystemFunction (327B) function 4 is not built; FileSystemFunction (327B): this function is not implemented (not measured under SINTRA... | none found | lane-2 probe per case | - |
| 330B | 3 | TerminalStatus (330B) of a number that is no terminal of this SINTRAN was not measured; TerminalStatus (330B) of a terminal with a user: the text after the minutes is not understood / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 331B | 3 | DiskMirroring (331B) from a background program of a user other than SYSTEM: not measured; DiskMirroring (331B) from an RT program: not measured; is not measured | none found | lane-2 probe per case | M113 |
| 332B | 5 | TerminalLineInfo (332B) from a program with no terminal was not measured; TerminalLineInfo (332B) from an RT program was not measured; TerminalLineInfo (332B) of a device other than 1 and the own terminal was not measured; TerminalLineInfo (332B) with a function code other than 0 to 3 was not measured / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 334B | 4 | GetErrorMessage (334B) for error number n was not measured on SINTRAN III; not measured on SINTRAN III / texts from helpers, not read (2) | none found | lane-2 probe per case; read the helper | - |
| 336B | 9 | MON 336B IOMTY: function %o not carried out: stopped; TerminalFunction (336B) from an ND-100 program: function 12B on a line with 8-bit characters (TINFO 58BIT) was not measured; TerminalFunction (336B): function 12B on a line with 8-bit characters (TINFO 58BIT) was not measured under SINTRAN III; TerminalFunction (336B): function n with array size 0 was not measured; n, array length n, was not measured or is not kept; not carried out; not measured; was not measured / host limits (1) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 343B | 2 | Configuration (343B): function n, index n, subindex n: .. / ND-500 form (1) | none found | lane-2 probe per case; ND-500 probe | - |
| 347B | 1 | ND-500 form (1) | none found | ND-500 probe | - |
| 413B | 6 | FileNotAsSegment (413B) naming another segment than the file's was not measured; FileNotAsSegment (413B) of a file not connected as a segment was not measured; FileNotAsSegment (413B) of a file that is not open was not measured; FileNotAsSegment (413B) of a number that is no mass-storage file was not measured; FileNotAsSegment (413B) with no argument was not measured / host limits (1) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 421B | 11 | GetActiveSegment (421B): a domain with segments other than segment 1 alone is not measured; GetActiveSegment (421B): the name of a domain owned by another user than the one running it is not measured; GetActiveSegment (421B): the names do not fit in 2048 bytes; also a scratch segment or a file's; no owner or name; segment and a file's / host limits (5) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 422B | 1 | host limits (1) | none found | host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 503B | 3 | DVIO (511B) from another terminal than the own one was not measured; InputString (503B): ESCAPE with a user escape handler (300B) on: not measured; values outside -1 to 8 are not carried out for 511B | none found | lane-2 probe per case | M84 |
| 504B | 4 | DVIO (511B) to a character device that is no terminal was not measured; DVIO (511B) to another terminal than the own one was not measured; OutputString (504B) to a terminal nobody is connected to: on SINTRAN III it never returned / host limits (1) | none found | lane-2 probe per case; host limits: no lane-2 run, fix in ndmonlib or the front end | - |
| 511B | 1 | DVIO (511B) of another terminal whose output part is reserved: reading the input of another terminal is not built | none found | lane-2 probe per case | - |
