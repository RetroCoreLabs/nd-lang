# SINTRAN III @ commands in sintranx: status (2026-12-21)

What this is: which of SINTRAN III's 252 @ commands sintranx carries out, built from the code and the existing measurement pages. No new lane-2 runs were made for it. Written by lane B for the coordinator, 2026-12-21.

Sources, as read on 2026-12-21:

- the command list: ndmonlib `metadata/sintran_commands.txt`, 252 names, from HELP,,, on lane 2 (sintran-commands-2026-11-30.md);
- what is carried out: the command table in ndmonlib `src/support/mon_command_line.c` (91 rows), CHANGE-PASSWORD in `src/support/mon_command.c`, and the three TADADM commands in sintranx `src/tad/tad.c`;
- what the user sees: sintranx `src/shell/shell.c`.

## Count

| | Commands |
|---|---|
| Works: built, with no stop in its run function | 50 |
| Partly: built, but some forms stop with `NAME: not done: ...` | 44 |
| Does not work: `NAME: not in sintranx yet` | 158 |

How the count was made:

- "Works" means the command has a row that can be typed at @, and the row's run function holds no stop text ("not measured", "not built", "not done", "not known", "not yet").
- Only the run function itself was searched, not the functions it calls. So a command counted as working can still stop on a form handled deeper down. Read it as "no known stop", not as "tested in every form".
- "Partly" covers four kinds:
  - 35 built commands with stops;
  - CHANGE-PASSWORD;
  - the three TADADM commands;
  - 5 rows that work only when a program calls them through MON 70B. Typed at @ they say "not in sintranx yet", because their row has no @ form.

What the user sees (sintranx shell.c):
- a command with no row prints `NAME: not in sintranx yet` (MON_COMMAND_NO_ROW, line 910);
- a form that was not measured prints `NAME: not done: <reason>` (MON_COMMAND_NOT_SUPPORTED, line 914).

For every command that does not work, the same holds unless the line says more:
- **What happens:** `NAME: not in sintranx yet`, and nothing is done.
- **Why:** not built; ndmonlib BUGS M57 says "RECOVER and the other commands are not in the list (MON_COMMAND_NO_ROW)".
- **What is needed:** the command's questions and answers measured on lane 2, then a row in `mon_command_line.c`, as the 91 built ones were made.
- **Open question:** whatever the measurement has to answer. Nothing more specific is known unless a line says so.

Where a measurement page names the command, it is given. Most of these names appear only in the HELP list of sintran-commands-2026-11-30.md, which says nothing about how the command behaves.

## Commands that do not work, by use

### Files (42)

- **RFILE**: not in sintranx yet; also named in file-routines-library-2026-10-20.md, mon-usage-ranking-2026-12-17.md.
- **WFILE**: not in sintranx yet; also named in file-routines-library-2026-10-20.md, mon-usage-ranking-2026-12-17.md.
- **DEFINE-SPOOLING-FILE-MESSAGE**: not in sintranx yet.
- **CREATE-NEW-VERSION**: not in sintranx yet; also named in log-in-out-2026-12-02.md, s3fs-vs-ndfs-c-2026-12-19.md, sintran-commands-2026-12-02.md.
- **ALLOCATE-FILE**: not in sintranx yet.
- **ALLOCATE-NEW-VERSION**: not in sintranx yet.
- **EXPAND-FILE**: not in sintranx yet; also named in log-in-out-2026-12-02.md.
- **SET-TERMINAL-FILE**: not in sintranx yet.
- **SET-PERIPHERAL-FILE**: not in sintranx yet; also named in operator-available-schedule-2026-12-09.md, s3fs-vs-ndfs-c-2026-12-19.md, sintranx-b2-sweep-2026-12-10.md.
- **DUMP-OBJECT-ENTRY**: not in sintranx yet; also named in sintran-commands-2026-12-02.md.
- **CHANGE-OBJECT-ENTRY**: not in sintranx yet; also named in simula-nd100-2026-12-14.md.
- **FILE-STATISTICS**: not in sintranx yet; also named in 215b-lane2-2026-12-17.md, command-params-lane2-2026-12-09.md, cosmos-user-commands-lane2-2026-12-09.md.
- **OPEN-FILE**: not in sintranx yet; also named in cosmos-user-commands-lane2-2026-12-09.md, friends-2026-12-09.md, mon-175b-2026-12-02.md.
- **SET-BLOCK-SIZE**: not in sintranx yet; also named in d100-copy-cosmos-fa-2026-12-09.md.
- **SET-PERMANENT-OPEN**: not in sintranx yet.
- **SET-BYTE-POINTER**: not in sintranx yet.
- **SET-BLOCK-POINTER**: not in sintranx yet.
- **RESERVE-FILE**: not in sintranx yet; also named in log-in-out-2026-12-02.md, s3fs-vs-ndfs-c-2026-12-19.md.
- **RELEASE-FILE**: not in sintranx yet.
- **WHERE-IS-FILE**: not in sintranx yet.
- **RTOPEN-FILE**: not in sintranx yet.
- **RTCONNECT-FILE**: not in sintranx yet.
- **RTCLOSE-FILE**: not in sintranx yet.
- **SCRATCH-OPEN**: not in sintranx yet.
- **DUMP-PAGE**: not in sintranx yet.
- **CHANGE-PAGE**: not in sintranx yet; also named in simula-nd100-2026-12-14.md.
- **DUMP-BIT-FILE**: not in sintranx yet.
- **CHANGE-BIT-FILE**: not in sintranx yet; also named in simula-nd100-2026-12-14.md.
- **LIST-RTOPEN-FILES**: not in sintranx yet.
- **DELETE-SPOOLING-FILE**: not in sintranx yet.
- **GIVE-SPOOLING-PAGES**: not in sintranx yet.
- **TAKE-SPOOLING-PAGES**: not in sintranx yet.
- **SPOOLING-PAGES-LEFT**: not in sintranx yet; also named in s3fs-vs-ndfs-c-2026-12-19.md.
- **SET-DEFAULT-FILE-ACCESS**: not in sintranx yet.
- **RESERVE-OPEN-FILE-ENTRIES**: not in sintranx yet; also named in s3fs-vs-ndfs-c-2026-12-19.md.
- **RELEASE-OPEN-FILE-ENTRIES**: not in sintranx yet.
- **RTRESERVE-OPEN-FILE-ENTRIES**: not in sintranx yet.
- **RTRELEASE-OPEN-FILE-ENTRIES**: not in sintranx yet.
- **TAKE-OBJECT-BLOCKS**: not in sintranx yet; also named in object-blocks-on-disc-2026-12-19.md, s3fs-vs-ndfs-c-2026-12-19.md, user-file-limit-2026-12-18.md.
- **SET-INITIAL-FILE-ACCESS**: not in sintranx yet.
- **LIST-ALL-OPEN-FILES**: not in sintranx yet; also named in log-in-out-2026-12-02.md.
- **FILE-SYSTEM-ERROR-MESSAGES**: not in sintranx yet.

### Directories and users (34)

- **RTENTER**: not in sintranx yet.
- **INIT-ACCOUNTING**: not in sintranx yet; also named in moncall-241b-project-password-2026-12-09.md.
- **START-ACCOUNTING**: not in sintranx yet; also named in rt-accounting-2026-12-12.md.
- **STOP-ACCOUNTING**: not in sintranx yet.
- **RESTART-USER**: not in sintranx yet.
- **SET-USER-PARAMETERS**: not in sintranx yet.
- **CREATE-DIRECTORY**: not in sintranx yet.
- **RENAME-DIRECTORY**: not in sintranx yet.
- **SET-DEFAULT-DIRECTORY**: not in sintranx yet.
- **DUMP-DIRECTORY-ENTRY**: not in sintranx yet.
- **CHANGE-DIRECTORY-ENTRY**: not in sintranx yet; also named in simula-nd100-2026-12-14.md.
- **RENAME-USER**: not in sintranx yet.
- **DUMP-USER-ENTRY**: not in sintranx yet.
- **CHANGE-USER-ENTRY**: not in sintranx yet; also named in simula-nd100-2026-12-14.md.
- **DIRECTORY-STATISTICS**: not in sintranx yet.
- **USER-STATISTICS**: not in sintranx yet; also named in object-blocks-on-disc-2026-12-19.md, operator-available-schedule-2026-12-09.md, sintranx-b2-sweep-2026-12-10.md.
- **TEST-DIRECTORY**: not in sintranx yet.
- **REGENERATE-DIRECTORY**: not in sintranx yet.
- **COPY-DIRECTORY**: not in sintranx yet.
- **SAVE-DIRECTORY**: not in sintranx yet.
- **FORWARD-SPACE-PRINT**: not in sintranx yet.
- **BACKSPACE-PRINT**: not in sintranx yet.
- **SET-MAIN-DIRECTORY**: not in sintranx yet.
- **RESERVE-DIRECTORY**: not in sintranx yet; also named in s3fs-vs-ndfs-c-2026-12-19.md.
- **UNRESERVE-DIRECTORY**: not in sintranx yet; also named in s3fs-vs-ndfs-c-2026-12-19.md.
- **CLEAR-DEFAULT-DIRECTORY**: not in sintranx yet.
- **CLEAR-MAIN-DIRECTORY**: not in sintranx yet.
- **LIST-MASS-STORAGE-UNITS**: not in sintranx yet.
- **DEFINE-MASS-STORAGE-UNIT**: not in sintranx yet.
- **DELETE-MASS-STORAGE-UNIT**: not in sintranx yet.
- **UNLOCK-DIRECTORY**: not in sintranx yet.
- **SET-MASS-STORAGE-SIZE**: not in sintranx yet; also named in scsi-disc-answers-2026-12-18.md.
- **SET-DIRECTORY-UNAVAILABLE**: not in sintranx yet.
- **SET-DIRECTORY-AVAILABLE**: not in sintranx yet.

### Printing and spooling (14)

- **PRINT-HISTOGRAM**: not in sintranx yet.
- **START-SPOOLING**: not in sintranx yet; also named in operator-available-schedule-2026-12-09.md, sintranx-user-sweep-2026-12-09.md.
- **STOP-SPOOLING**: not in sintranx yet; also named in operator-available-schedule-2026-12-09.md, sintranx-b2-sweep-2026-12-10.md, sintranx-user-sweep-2026-12-09.md.
- **ABORT-PRINT**: not in sintranx yet.
- **LIST-SPOOLING-QUEUE**: not in sintranx yet; also named in lane-b-round12-2026-12-14.md, lane-b-round9-2026-12-14.md.
- **RESTART-PRINT**: not in sintranx yet.
- **SET-NUMBER-OF-PRINT-COPIES**: not in sintranx yet.
- **DEFINE-SPOOLING-CONDITIONS**: not in sintranx yet.
- **STOP-PRINT**: not in sintranx yet.
- **START-PRINT**: not in sintranx yet.
- **MOVE-SPOOLING-QUEUE-ENTRY**: not in sintranx yet.
- **REMOVE-FROM-SPOOLING-QUEUE**: not in sintranx yet.
- **SET-SPOOLING-FORM**: not in sintranx yet.
- **LIST-SPOOLING-FORM**: not in sintranx yet.

### Terminals (9)

- **MAIL**: not in sintranx yet.
- **LIST-TITLE**: not in sintranx yet; also named in 262b-machine-variants-lane2-2026-12-18.md, batch-jobs-2026-12-09.md.
- **DEFINE-ESCAPE-CHARACTER**: not in sintranx yet; also named in escape-local-other-terminal-lane2-2026-12-10.md.
- **DEFINE-DEFAULT-SUBSYSTEM**: not in sintranx yet.
- **LIST-DEFAULT-SUBSYSTEM**: not in sintranx yet.
- **DEFAULT-SUBSYSTEM-ENABLE**: not in sintranx yet.
- **DEFAULT-SUBSYSTEM-DISABLE**: not in sintranx yet.
- **DEFINE-LOCAL-CHARACTER**: not in sintranx yet.
- **UE-AUTOMATIC-LOGIN**: not in sintranx yet; also named in fortran500-2026-12-02.md, monb7-2026-12-14.md.

### Batch, mode and termination (9)

- **CONTINUE**: not in sintranx yet; also named in log-in-out-2026-12-02.md.
- **INITIAL-COMMAND**: not in sintranx yet; also named in initial-command-fails-lane2-2026-12-10.md.
- **WAIT-FOR-OPERATOR**: not in sintranx yet.
- **APPEND-REMOTE**: not in sintranx yet; also named in append-remote-batch-lane2-2026-12-12.md.
- **LIST-REMOTE-QUEUE**: not in sintranx yet.
- **DELETE-REMOTE-QUEUE-ENTRY**: not in sintranx yet.
- **NEXT-INITIAL-COMMAND**: not in sintranx yet; also named in initial-command-fails-lane2-2026-12-10.md.
- **SET-REMOTE-MODE**: not in sintranx yet; also named in cosmos-user-commands-lane2-2026-12-09.md.
- **CLEAR-BATCH-QUEUE**: not in sintranx yet.

### Devices (8)

- **IOSET**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **DEVICE-FUNCTION**: not in sintranx yet.
- **EXECUTE-IOX**: not in sintranx yet.
- **LIST-DEVICE**: not in sintranx yet; also named in core-round29-2026-12-14.md, operator-available-schedule-2026-12-09.md.
- **LIST-DEVICE-FUNCTIONS**: not in sintranx yet; also named in sintranx-b2-sweep-2026-12-10.md.
- **RESERVE-DEVICE-UNIT**: not in sintranx yet; also named in log-in-out-2026-12-02.md, s3fs-vs-ndfs-c-2026-12-19.md.
- **RELEASE-DEVICE-UNIT**: not in sintranx yet.
- **COPY-DEVICE**: not in sintranx yet.

### Network (XMSG, TADs, remote systems) (4)

- **OPCOM**: not in sintranx yet; also named in inline-asm100-2026-10-18.md, nd100-shift-32-proof-2026-10-20.md.
- **START-SERVERS**: not in sintranx yet; also named in batch-and-initial-commands-lane2-2026-12-09.md, batch-jobs-2026-12-09.md, test-system-layout-2026-12-13.md.
- **SET-DEFAULT-REMOTE-SYSTEM**: not in sintranx yet; also named in cosmos-user-commands-lane2-2026-12-09.md.
- **RESET-DEFAULT-REMOTE-SYSTEM**: not in sintranx yet.

### RT programs, segments and memory (32)

- **RECOVER**: not in sintranx yet; also named in bpun-start-s98-2026-12-13.md, nd100-compilers-shell-2026-11-30.md, odd-length-prog-files-2026-12-02.md.
- **DUMP**: not in sintranx yet.
- **LOOK-AT**: not in sintranx yet; also named in commands-hold-files-batch-2026-12-09.md, operator-available-schedule-2026-12-09.md, sintranx-user-sweep-2026-12-09.md.
- **STATUS**: not in sintranx yet; also named in 323b-carve-2026-12-18.md, ada-link-load-2026-12-01.md, fortran500-2026-12-02.md.
- **COPY**: not in sintranx yet.
- **MEMORY**: not in sintranx yet; also named in batch-jobs-2026-12-09.md, change-datafield-terminal-lane2-2026-12-12.md, free-page-architecture-2026-12-18.md.
- **LIST-EXECUTION-QUEUE**: not in sintranx yet.
- **ABSET**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **CONCT**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **DSCNT**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **FIX**: not in sintranx yet.
- **PRSRV**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **ENTSG**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.
- **FIXC**: not in sintranx yet.
- **LIST-SEGMENT**: not in sintranx yet; also named in rt-loader-ueseg-lane2-2026-12-18.md, simula-nd100-2026-12-14.md, test-content-lane2-2026-12-17.md.
- **ABORT-JOB**: not in sintranx yet.
- **DMAC**: not in sintranx yet.
- **GET-RT-NAME**: not in sintranx yet.
- **RESTART-SYSTEM**: not in sintranx yet; also named in log-in-out-2026-12-02.md, s3cp-command-table-lane2-2026-12-11.md, sintran-command-lines-2026-12-02.md.
- **RT-PROGRAM-LOG**: not in sintranx yet.
- **START-HISTOGRAM**: not in sintranx yet.
- **SINTRAN-SERVICE-PROGRAM**: not in sintranx yet; also named in batch-and-initial-commands-lane2-2026-12-09.md, batch-jobs-2026-12-09.md, change-datafield-terminal-lane2-2026-12-12.md.
- **SET-MEMORY-CONTENTS**: not in sintranx yet.
- **INITIALIZE-BACKGROUND-PROGRAMS**: not in sintranx yet.
- **START-PROGRAM-LOG**: not in sintranx yet.
- **STOP-PROGRAM-LOG**: not in sintranx yet.
- **COLD-START**: not in sintranx yet; also named in s3cp-command-table-lane2-2026-12-11.md, sintran-command-lines-2026-12-02.md, test-system-layout-2026-12-13.md.
- **MEMORY-LIMITS**: not in sintranx yet.
- **PLACE-PROGRAM**: not in sintranx yet; also named in program-load-object-entry-2026-12-09.md.
- **CLEAR-REENTRANT-SEGMENT**: not in sintranx yet.
- **ALTON**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md, npl-reverse-disk-2026-12-20.md.
- **ALTOFF**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md.

### System (6)

- **STOP-SYSTEM**: not in sintranx yet; also named in log-in-out-2026-12-02.md, s3cp-command-table-lane2-2026-12-11.md, sintran-command-lines-2026-12-02.md.
- **UPDAT**: not in sintranx yet; also named in mon-usage-ranking-2026-12-17.md, round19-lane2-2026-12-13.md, s3cp-command-table-lane2-2026-12-11.md.
- **DEFINE-HISTOGRAM**: not in sintranx yet.
- **STOP-HISTOGRAM**: not in sintranx yet.
- **DEFINE-SYSTEM-HISTOGRAM**: not in sintranx yet.
- **AUTOMATIC-ND5000-ERROR-MESSAGES**: not in sintranx yet.

## Commands that partly work

Each line gives the forms that stop, as the stop texts in the code say (at most two shown). Each stop is a form that was not measured on lane 2. The fix is to measure that form on lane 2, then build it.

### Files

- **CREATE-FILE**: stops on 1 form(s): a file on another system. Lane 2 took it as one (FILE-ACCESS REENTRANT SEGMENTS NOT * LOADED there, nd-lang docs/measurements/cosmos-user-commands-lane2-2026-12-09.md section 2); not built here. */ if (mon_command_is_remote_name(name)) return no(why, why_max,. Rule for a file in another user's directory, measured on lane 2: it needs the DIRECTORY right at the level that applies to the caller (friend, otherwise public). COMMON does not matter. Without it SINTRAN prints NOT DIRECTORY ACCESS. 70B never skips, and the file gets the owner's default access ([create-file-friend-access-lane2-2026-12-20.md](create-file-friend-access-lane2-2026-12-20.md)).
- **DELETE-FILE**: stops on 1 form(s): DELETE-FILE of a file on another system: not built (COSMOS remote file access.
- **CONNECT-FILE**: stops on 5 form(s): CONNECT-FILE with more than three parameters (not measured; CONNECT-FILE with a name with no type or in quotes (not measured.
- **CLOSE-FILE**: stops on 4 form(s): CLOSE-FILE with more than one parameter (not measured; CLOSE-FILE with an empty file number (not measured.
- **LIST-OPEN-FILES**: stops on 2 form(s): LIST-OPEN-FILES with a second parameter (not measured; LIST-OPEN-FILES with an open file that is not a file on the pack (not measured.
- **SET-TEMPORARY-FILE**: stops on 3 form(s): SET-TEMPORARY-FILE with an empty file name: not measured; SET-TEMPORARY-FILE of a file on another system: not measured.
- **APPEND-SPOOLING-FILE**: works only from a program (MON 70B). Typed at @ it says `not in sintranx yet`, because there is no @ form. Needed: the @ form measured on lane 2, then the row's PROMPT door.
- **DELETE-USERS-FILES**: works only from a program (MON 70B). Typed at @ it says `not in sintranx yet`, because there is no @ form. Needed: the @ form measured on lane 2, then the row's PROMPT door.

### Directories and users

- **ENTER-DIRECTORY**: stops on 2 form(s): ENTER-DIRECTORY without a directory name, device name and unit: not measured; ENTER-DIRECTORY with a unit that is not a decimal number: not measured.
- **RELEASE-DIRECTORY**: stops on 2 form(s): RELEASE-DIRECTORY without one directory name: not measured; if (strcmp(d.name, name) != 0) continue; /* The main directory (index 0, the system's pack): lane 2 printed FILES OPEN ON THIS DIRECTORY * (041B) as SYSTEM and as LANE2 right after log-in, with none of the user's own files open (nd-lang * command file RLD1, docs/measurements/round19-lane2-2026-12-13.md section 4): SINTRAN III's own * files there are open while it runs. Another entered directory was not measured. */ if (i == 0) return refuse(041); /* Another entered directory with no file open on it: lane 2 printed nothing and the floppy was gone from * LIST-DIRECTORIES-ENTERED (nd-lang core-round29-2026-12-14.md section 4, FLE1 and FLE2). With a file open * on it: not measured. */ if (d.host_root[0] != '\0' && files_open_under(d.host_root)) return no(why, why_max,.
- **DELETE-USER**: stops on 1 form(s): DELETE-USER of a user who is logged in (not measured.
- **LIST-RT-ACCOUNT**: stops on 1 form(s): .
- **CHANGE-PASSWORD**: built in `mon_command.c`. It stops on an empty or third parameter, a space between the parameters, a password of word 0, or one over 255 characters.
- **LIST-DIRECTORIES-ENTERED**: works only from a program (MON 70B). Typed at @ it says `not in sintranx yet`, because there is no @ form. Needed: the @ form measured on lane 2, then the row's PROMPT door.

### Terminals

- **STOP-TERMINAL**: stops on 5 form(s): STOP-TERMINAL with an empty answer to TERMINAL NUMBER: (not measured; STOP-TERMINAL with a negative number (not measured.
- **SET-TERMINAL-TYPE**: stops on 1 form(s): if (t != mon_session()) { /* Another terminal (nd-lang docs/measurements/set-terminal-type-other-2026-12-09.md, lane 2 STA1 and * STA2): refused for every user but SYSTEM; SYSTEM sets it, used or not (36, 39, 880: GET gave it back), * in the same records MON 17B of another device writes (mon_17B set_other). User RT: not measured. */ if (strcmp(mon_session()->user,.
- **TERMINAL-STATUS**: works only from a program (MON 70B). Typed at @ it says `not in sintranx yet`, because there is no @ form. Needed: the @ form measured on lane 2, then the row's PROMPT door.

### Batch, mode and termination

- **APPEND-BATCH**: stops on 8 form(s): APPEND-BATCH with more than three parameters (not measured; APPEND-BATCH with an empty file name (not measured.
- **ABORT-BATCH**: stops on 3 form(s): ABORT-BATCH with more than one parameter (not measured; ABORT-BATCH with an empty batch number (not measured.
- **SCHEDULE**: stops on 4 form(s): SCHEDULE with a number this long (not measured; SCHEDULE with a parameter that is not an octal number (not measured.
- **LIST-BATCH-QUEUE**: stops on 1 form(s): LIST-BATCH-QUEUE with more than one parameter (not measured.
- **HOLD**: stops on 3 form(s): HOLD with an octal count other than 1B (not measured; HOLD with a negative count (how long it waits is not known.
- **OPERATOR**: stops on 1 form(s): OPERATOR without a text inside a MODE job (not measured.
- **DELETE-BATCH-QUEUE-ENTRY**: stops on 2 form(s): DELETE-BATCH-QUEUE-ENTRY without its three parameters (not measured; DELETE-BATCH-QUEUE-ENTRY naming the input as the queue lists it (not measured.
- **LIST-TERMINATION-HANDLING**: stops on 3 form(s): LIST-TERMINATION-HANDLING by another user than SYSTEM: not measured; LIST-TERMINATION-HANDLING other than RT or BACKGROUND: not measured.
- **NEXT-TERMINATION-COMMAND**: stops on 2 form(s): NEXT-TERMINATION-COMMAND with no command: not measured; NEXT-TERMINATION-COMMAND with nothing defined: not measured.

### Devices

- **CLEAR-DEVICE**: stops on 5 form(s): CLEAR-DEVICE with more than one parameter (not measured; CLEAR-DEVICE with a parameter of this form (not measured.
- **GET-ERROR-DEVICE**: stops on 1 form(s): GET-ERROR-DEVICE before SET-ERROR-DEVICE (SINTRAN's own value not measured.

### Network (XMSG, TADs, remote systems)

- **START-TADADM**: carried out by sintranx itself (`tad/tad.c`), not by ndmonlib. A form that is not built prints `START-TADADM: not done: ...` (ndmonlib M80 for TADs and TADADM, M79 for XMSG to other systems).
- **STOP-TADADM**: carried out by sintranx itself (`tad/tad.c`), not by ndmonlib. A form that is not built prints `STOP-TADADM: not done: ...` (ndmonlib M80 for TADs and TADADM, M79 for XMSG to other systems).
- **TADADM**: carried out by sintranx itself (`tad/tad.c`), not by ndmonlib. A form that is not built prints `TADADM: not done: ...` (ndmonlib M80 for TADs and TADADM, M79 for XMSG to other systems).

### RT programs, segments and memory

- **INTV**: stops on 1 form(s): INTV with an interval of 0 (not measured.
- **PRIOR**: stops on 2 form(s): PRIOR without its priority on the line (not measured; PRIOR with a priority that is not a decimal number 0-255 (not measured.
- **UNFIX**: stops on 3 form(s): UNFIX by another user than SYSTEM (not measured; UNFIX with no segment (not measured.
- **ABORT**: stops on 1 form(s): ABORT of an RT program that ran and is not running (not measured.
- **LIST-RT-DESCRIPTION**: stops on 1 form(s): LIST-RT-DESCRIPTION of an RT program that RT has started (not built.
- **DUMP-REENTRANT**: stops on 8 form(s): DUMP-REENTRANT by another user than SYSTEM (not measured; DUMP-REENTRANT with more than five parameters (not measured.
- **LIST-REENTRANT**: stops on 1 form(s): LIST-REENTRANT with a subsystem name (not measured.
- **DELETE-REENTRANT**: stops on 3 form(s): DELETE-REENTRANT with more than one parameter (not measured; DELETE-REENTRANT with an empty name (not measured.
- **DEFINE-REENTRANT-PROGRAM**: stops on 4 form(s): DEFINE-REENTRANT-PROGRAM by another user than SYSTEM (not measured; DEFINE-REENTRANT-PROGRAM with more than four parameters (not measured.
- **PRLS**: works only from a program (MON 70B). Typed at @ it says `not in sintranx yet`, because there is no @ form. Needed: the @ form measured on lane 2, then the row's PROMPT door.

### System

- **LIST-TIME-QUEUE**: stops on 3 form(s): LIST-TIME-QUEUE with a parameter (not measured; LIST-TIME-QUEUE of more than 16 programs: the columns are not measured.
- **CLADJ**: stops on 2 form(s): CLADJ by a time that is not whole seconds (not built; CLADJ on a pinned clock (not built.
- **SET-UNAVAILABLE**: stops on 3 form(s): SET-UNAVAILABLE without a text inside a MODE job (not measured; SET-UNAVAILABLE with a text that does not end in $ (the log-in's text not measured.

## Commands that work (no known stop)

- **Files**: RENAME-FILE, SET-FILE-ACCESS, LIST-FILES, COPY-FILE, GIVE-OBJECT-BLOCKS
- **Directories and users**: GOTO-USER, ENTER, CREATE-USER, GIVE-USER-SPACE, TAKE-USER-SPACE, LIST-USERS, CLEAR-PASSWORD, CREATE-FRIEND, DELETE-FRIEND, SET-FRIEND-ACCESS, LIST-FRIENDS, START-RT-ACCOUNT, STOP-RT-ACCOUNT, SET-INITIAL-FRIEND-ACCESS
- **Terminals**: LOGOUT, WHO-IS-ON, TIME-USED, CC, HELP, TERMINAL-MODE, GET-TERMINAL-TYPE, DISABLE-ESCAPE-FUNCTION, ENABLE-ESCAPE-FUNCTION, SET-LOCAL-MODE
- **Batch, mode and termination**: BATCH, LIST-BATCH-PROCESS, MODE, LIST-INITIAL-COMMANDS, DEFINE-TERMINATION-HANDLING, ENABLE-TERMINATION-HANDLING, DISABLE-TERMINATION-HANDLING
- **Devices**: SET-ERROR-DEVICE
- **Network (XMSG, TADs, remote systems)**: LIST-SERVERS
- **RT programs, segments and memory**: LOAD-BINARY, PLACE-BINARY, RT-LOADER, RT, SET, RTON, RTOFF, LIST-RT-PROGRAMS, DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT
- **System**: DATCL, SET-AVAILABLE

## Not covered here

- Commands inside a MODE job, and commands through 70B from ND-500 programs, can differ from the @ prompt. This page counts the @ prompt only.
- Wrong answers, where a command runs but prints something different from SINTRAN, are not found by reading the code. They are known only where a measurement page compared them, and those comparisons are not repeated here.
