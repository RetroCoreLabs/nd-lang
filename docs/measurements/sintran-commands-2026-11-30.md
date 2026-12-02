# The SINTRAN III command list, and how a shortened command name is matched (2026-11-30)

Run by the nd-lang session. "Lane 2" is SINTRAN III VSX/500 L on the nd100x emulator with its emulated ND-5000
(a private copy of nd100x's `ND5000.IMG`, MD5 `7fa5fbba0c905ca2b828267d0d7e5fd8`; nd100x
1.0.22, git 8b911ad). Both are emulators; no real ND hardware was used. Why: ndmonlib BUGS.md
M22 - ndmonlib's 70B CallCommand could not tell a word that is no SINTRAN III command from a
command it does not carry out, because it had no list of the commands.

Where the results went:

- ndmonlib `metadata/sintran_commands.txt` - the list below as a data file, and the same list as
  a C array in `src/support/mon_command.c` (its test checks the two are equal);
- ndmonlib `include/ndmon/mon_command.h` - the matching rule and the answers of both CPUs;
- `tests/moncall/cases/M70.cases` cases 06 to 12, with goldens in `tests/moncall/golden/nd500/M70.out`
  and `tests/moncall/golden/nd100/M70.out`;
- NDInsight `Developer/MON/calls/70B_CallCommand.yaml` (the `emulation:` block and `changes:`).

## 1. `HELP,,,` - every command

Lane 2, booted, ESCAPE, logged in as SYSTEM, the command `HELP,,,` typed at the console
(`tools/image/nd-session.sh`). It printed 255 lines in one go, with no page stops, then `@`.
`RT:` in front of a command and `SYSTEM:` in front of one are what HELP printed (31 and 41 lines).
STOP-SYSTEM, RESTART-SYSTEM and COLD-START were each printed twice, on two lines next to each
other; so the list holds **252 different commands**. Below is the console text as it came, the
echoed command first:

```
HELP,,,
          RECOVER
          CONTINUE
          GOTO-USER
          DUMP
          LOAD-BINARY
          PLACE-BINARY
          LOGOUT
          LOOK-AT
          STATUS
          DATCL
RT:       RT-LOADER
          COPY
          MEMORY
SYSTEM:   STOP-SYSTEM
SYSTEM:   STOP-SYSTEM
          LIST-TIME-QUEUE
          LIST-EXECUTION-QUEUE
RT:       RT
RT:       SET
RT:       ABSET
RT:       INTV
RT:       CONCT
RT:       DSCNT
RT:       PRIOR
          UPDAT
RT:       CLADJ
RT:       FIX
RT:       UNFIX
RT:       ABORT
RT:       PRSRV
RT:       PRLS
RT:       RTON
RT:       RTOFF
          IOSET
RT:       ENTSG
RT:       FIXC
          LIST-SEGMENT
          LIST-RT-DESCRIPTION
RT:       BATCH
          APPEND-BATCH
RT:       ABORT-BATCH
          ABORT-JOB
          LIST-BATCH-PROCESS
          MODE
          TERMINAL-STATUS
          STOP-TERMINAL
RT:       DMAC
RT:       SCHEDULE
RT:       RTENTER
          WHO-IS-ON
          TIME-USED
SYSTEM:   INIT-ACCOUNTING
SYSTEM:   START-ACCOUNTING
SYSTEM:   STOP-ACCOUNTING
          LIST-BATCH-QUEUE
RT:       GET-RT-NAME
          DEVICE-FUNCTION
          CC
SYSTEM:   SET-UNAVAILABLE
SYSTEM:   SET-AVAILABLE
SYSTEM:   SET-ERROR-DEVICE
SYSTEM:   INITIAL-COMMAND
          HELP
          HOLD
          TERMINAL-MODE
SYSTEM:   RESTART-SYSTEM
SYSTEM:   RESTART-SYSTEM
          ENTER
SYSTEM:   DUMP-REENTRANT
          LIST-REENTRANT
SYSTEM:   DELETE-REENTRANT
          RFILE
          WFILE
          OPERATOR
          WAIT-FOR-OPERATOR
RT:       RESTART-USER
RT:       RT-PROGRAM-LOG
          DEFINE-HISTOGRAM
          START-HISTOGRAM
          STOP-HISTOGRAM
          PRINT-HISTOGRAM
RT:       EXECUTE-IOX
          APPEND-REMOTE
          LIST-REMOTE-QUEUE
          DELETE-BATCH-QUEUE-ENTRY
          DELETE-REMOTE-QUEUE-ENTRY
SYSTEM:   SINTRAN-SERVICE-PROGRAM
SYSTEM:   NEXT-INITIAL-COMMAND
          LIST-DEVICE
RT:       LIST-RT-PROGRAMS
          SET-MEMORY-CONTENTS
SYSTEM:   INITIALIZE-BACKGROUND-PROGRAMS
SYSTEM:   CLEAR-DEVICE
          LIST-DEVICE-FUNCTIONS
          MAIL
          LIST-TITLE
SYSTEM:   LIST-INITIAL-COMMANDS
          SET-TERMINAL-TYPE
          GET-TERMINAL-TYPE
          DEFINE-SPOOLING-FILE-MESSAGE
          DISABLE-ESCAPE-FUNCTION
          ENABLE-ESCAPE-FUNCTION
SYSTEM:   DEFINE-ESCAPE-CHARACTER
SYSTEM:   DEFINE-SYSTEM-HISTOGRAM
SYSTEM:   START-PROGRAM-LOG
SYSTEM:   STOP-PROGRAM-LOG
SYSTEM:   GET-ERROR-DEVICE
SYSTEM:   OPCOM
SYSTEM:   DEFINE-TERMINATION-HANDLING
          LIST-TERMINATION-HANDLING
          ENABLE-TERMINATION-HANDLING
          DISABLE-TERMINATION-HANDLING
          SET-USER-PARAMETERS
SYSTEM:   NEXT-TERMINATION-COMMAND
SYSTEM:   DEFINE-DEFAULT-SUBSYSTEM
          LIST-DEFAULT-SUBSYSTEM
          DEFAULT-SUBSYSTEM-ENABLE
          DEFAULT-SUBSYSTEM-DISABLE
SYSTEM:   DEFINE-LOCAL-CHARACTER
          TADADM
SYSTEM:   START-TADADM
SYSTEM:   STOP-TADADM
          SET-REMOTE-MODE
          SET-LOCAL-MODE
SYSTEM:   COLD-START
SYSTEM:   COLD-START
          MEMORY-LIMITS
          PLACE-PROGRAM
SYSTEM:   DUMP-PROGRAM-REENTRANT
SYSTEM:   DEFINE-REENTRANT-PROGRAM
SYSTEM:   LOAD-REENTRANT-SEGMENT
SYSTEM:   CLEAR-REENTRANT-SEGMENT
          ALTON
          ALTOFF
          CREATE-DIRECTORY
          RENAME-DIRECTORY
          ENTER-DIRECTORY
          RELEASE-DIRECTORY
          SET-DEFAULT-DIRECTORY
          LIST-DIRECTORIES-ENTERED
          DUMP-DIRECTORY-ENTRY
          CHANGE-DIRECTORY-ENTRY
          CREATE-USER
          DELETE-USER
          RENAME-USER
          GIVE-USER-SPACE
          TAKE-USER-SPACE
          LIST-USERS
          DUMP-USER-ENTRY
          CHANGE-USER-ENTRY
          CHANGE-PASSWORD
          CLEAR-PASSWORD
          CREATE-FRIEND
          DELETE-FRIEND
          SET-FRIEND-ACCESS
          LIST-FRIENDS
          CREATE-FILE
          CREATE-NEW-VERSION
          ALLOCATE-FILE
          ALLOCATE-NEW-VERSION
          EXPAND-FILE
          DELETE-FILE
          RENAME-FILE
          SET-TERMINAL-FILE
          SET-PERIPHERAL-FILE
          SET-FILE-ACCESS
          LIST-FILES
          DUMP-OBJECT-ENTRY
          CHANGE-OBJECT-ENTRY
          DIRECTORY-STATISTICS
          USER-STATISTICS
          FILE-STATISTICS
          OPEN-FILE
          CONNECT-FILE
          CLOSE-FILE
          LIST-OPEN-FILES
          SET-BLOCK-SIZE
          SET-PERMANENT-OPEN
          SET-BYTE-POINTER
          SET-BLOCK-POINTER
          RESERVE-FILE
          RELEASE-FILE
          WHERE-IS-FILE
          RTOPEN-FILE
          RTCONNECT-FILE
          RTCLOSE-FILE
          SCRATCH-OPEN
          DUMP-PAGE
          CHANGE-PAGE
          DUMP-BIT-FILE
          CHANGE-BIT-FILE
          TEST-DIRECTORY
          REGENERATE-DIRECTORY
          COPY-DIRECTORY
          COPY-FILE
          RESERVE-DEVICE-UNIT
          RELEASE-DEVICE-UNIT
          SAVE-DIRECTORY
          COPY-DEVICE
          LIST-RTOPEN-FILES
          START-SPOOLING
          STOP-SPOOLING
          ABORT-PRINT
          LIST-SPOOLING-QUEUE
SYSTEM:   LIST-SERVERS
          APPEND-SPOOLING-FILE
          DELETE-SPOOLING-FILE
          GIVE-SPOOLING-PAGES
          TAKE-SPOOLING-PAGES
          SPOOLING-PAGES-LEFT
          RESTART-PRINT
          SET-DEFAULT-FILE-ACCESS
          DELETE-USERS-FILES
          SET-TEMPORARY-FILE
          SET-NUMBER-OF-PRINT-COPIES
          FORWARD-SPACE-PRINT
          BACKSPACE-PRINT
          DEFINE-SPOOLING-CONDITIONS
          STOP-PRINT
          START-PRINT
          MOVE-SPOOLING-QUEUE-ENTRY
          REMOVE-FROM-SPOOLING-QUEUE
          SET-SPOOLING-FORM
          LIST-SPOOLING-FORM
RT:       START-RT-ACCOUNT
SYSTEM:   START-SERVERS
RT:       STOP-RT-ACCOUNT
RT:       LIST-RT-ACCOUNT
          SET-MAIN-DIRECTORY
          RESERVE-DIRECTORY
          UNRESERVE-DIRECTORY
          SET-DEFAULT-REMOTE-SYSTEM
          RESET-DEFAULT-REMOTE-SYSTEM
          RESERVE-OPEN-FILE-ENTRIES
          RELEASE-OPEN-FILE-ENTRIES
          RTRESERVE-OPEN-FILE-ENTRIES
          RTRELEASE-OPEN-FILE-ENTRIES
          CLEAR-DEFAULT-DIRECTORY
          CLEAR-MAIN-DIRECTORY
SYSTEM:   UE-AUTOMATIC-LOGIN
SYSTEM:   CLEAR-BATCH-QUEUE
          GIVE-OBJECT-BLOCKS
          TAKE-OBJECT-BLOCKS
          SET-INITIAL-FRIEND-ACCESS
          SET-INITIAL-FILE-ACCESS
          LIST-MASS-STORAGE-UNITS
          DEFINE-MASS-STORAGE-UNIT
          DELETE-MASS-STORAGE-UNIT
          UNLOCK-DIRECTORY
          SET-MASS-STORAGE-SIZE
          SET-DIRECTORY-UNAVAILABLE
          SET-DIRECTORY-AVAILABLE
          LIST-ALL-OPEN-FILES
          FILE-SYSTEM-ERROR-MESSAGES
SYSTEM:   AUTOMATIC-ND5000-ERROR-MESSAGES
@```

## 2. Shortened names at the console (ND-100, logged in as SYSTEM)

Typed at `@`, one at a time (the answers, as printed):

| typed | answer |
|---|---|
| `WHO` | ran WHO-IS-ON (the list of terminals and users) |
| `W-I-O` | ran WHO-IS-ON |
| `WH` | an empty line, `AMBIGUOUS COMMAND` |
| `LIST-F` | an empty line, `AMBIGUOUS COMMAND` (LIST-FILES, LIST-FRIENDS) |
| `LIST-FI` | ran LIST-FILES (it asked `FILE NAME:`) |
| `T-U` | an empty line, `AMBIGUOUS COMMAND` (TIME-USED, TAKE-USER-SPACE) |
| `TIME-U` | ran TIME-USED |
| `CRE-FI` | ran CREATE-FILE (it asked `FILE NAME:`) |
| `COPY` | ran COPY (it asked `TO DEVICE:`), though COPY-FILE, COPY-DEVICE and COPY-DIRECTORY start with COPY too |
| `DUMP` | ran DUMP (it asked `FILE NAME:`), though DUMP-PAGE and others start with DUMP |
| `XYZZY-QUUX 1`, `XYZZY-QUUX` | `"XYZZY-QUUX"`, `NO SUCH FILE NAME`: the word was taken as the name of a program file |
| `HELP CRE,,` | listed CREATE-DIRECTORY, CREATE-USER, CREATE-FRIEND, CREATE-FILE, CREATE-NEW-VERSION |
| `HELP WH` (then RETURN at `OUTPUT FILE:`) | listed WHO-IS-ON, WHERE-IS-FILE |

The rule these show: the name and each command are split into parts at `-`; a command fits when
each part of the name is the start of the same part of the command and the name has no more
parts than the command (`WHO` fits WHO-IS-ON); one command fits: it runs; more than one: AMBIGUOUS
COMMAND; a name equal to a command is that command, even when it also starts other commands
(`COPY`, `DUMP`).

## 3. Through 70B, from both CPUs (M70 cases 05 to 12)

The M70 probes (`tests/moncall/nd500/M70.PLNC`, `tests/moncall/nd100/M70.MAC`, made by
`tools/moncall/gen-probes.py`) run on lane 2: the ND-500 one with `tools/image/lane2-probes.sh`
(`LANE2_LINK_ALL=1`, work user LANE2), the ND-100 one with `tools/image/lane2-nd100.sh` (user
SYSTEM). One run each, 2026-11-30. Each text ends with an apostrophe. Files afterwards from
`ndtool -t` of the run's pack.

| case | text | ND-500 program | ND-100 program |
|---|---|---|---|
| 05 | `XYZZY-QUUX 1` | 174B, nothing printed | `"XYZZY-QUUX"`, `NO SUCH FILE NAME`, normal return |
| 06 | `WH` | 174B, nothing printed | empty line, `AMBIGUOUS COMMAND`, normal return |
| 07 | `CR-FIL M70-D:DATA,0` | file made, nothing printed, normal return | file made, nothing printed, normal return |
| 08 | `CRE M70-E:DATA,0` | **file made**, nothing printed, normal return | empty line, `AMBIGUOUS COMMAND`, normal return |
| 09 | `CREATE-FILES M70-F:DATA,0` | 174B | `"CREATE-FILES"`, `NO SUCH FILE NAME` |
| 10 | `CRE-FI-X M70-G:DATA,0` | 174B | `"CRE-FI-X"`, `NO SUCH FILE NAME` |
| 11 | `XYZZY` | 174B | `"XYZZY"`, `NO SUCH FILE NAME` |
| 12 | `C-F M70-H:DATA,0` | 174B | empty line, `AMBIGUOUS COMMAND`, normal return |

Files: ND-500 M70-A, M70-C (cases 01, 04), M70-D, M70-E; ND-100 M70-A, M70-D. No M70-F, G or H.

What this shows:

- The same part-by-part rule as at the console, on both CPUs (07: CR-FIL is CREATE-FILE; 09 and
  10: a longer part or one part more fits nothing).
- From an ND-500 program the name is matched against the commands an ND-500 program may give, not
  against all 252. The manual (ND-860228.2 EN, page 99, CallCommand) lists 29 of them. Case 08 is
  the proof: CRE fits five of the 252 (`HELP CRE,,`) and would be ambiguous, but among the 29 only
  CREATE-FILE starts with CRE, and the file was made. Case 06: WH fits two of the 252, neither of
  them one of the 29, and gave 174B.
- From an ND-500 program both "fits nothing" and "fits more than one" give the error return 174B
  and print nothing (05, 06, 09 to 12; case 12 fits CLOSE-FILE, CONNECT-FILE, COPY-FILE and
  CREATE-FILE among the 29).
- From an ND-100 program "fits more than one" prints an empty line and `AMBIGUOUS COMMAND`, and
  "fits nothing" runs the word as a program, as at the console; both come back at P+1.

The manual's list writes `@LIST-FILE` and `@LIST-OPEN-FILE`; HELP has neither, only LIST-FILES
and LIST-OPEN-FILES. ndmonlib takes the HELP names. That is an inference from the names; neither
was run through 70B.

Not measured: from an ND-500 program, a name equal to one of the 252 that is not one of the 29
(WHO-IS-ON, say); through 70B, a name equal to a command that also starts others (`COPY`).
