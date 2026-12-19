# Plan: every SINTRAN III command
**Next:** SET-LOCAL-MODE: not built; it is the command that stops the most real programs when they give it with 70B (ADA-INST-DD-A00, INSTALL-ADA-A00 and one more, [sintranx src/docs/not-implemented-stops.md](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md) Programs row 6); measure it on lane 2 and build it.
One section per command that `HELP,,,` lists on lane 2 (252 commands, ndmonlib `metadata/sintran_commands.txt`).
The plan holds outstanding work only.

> **Rules for this document**
>
> 1. Anyone who changes how a command behaves in ndmonlib or sintranx updates that command's section here in
>    the same commit (and in the summary table). Fixed items are deleted, never ticked. When nothing is left, the
>    section says "Done: matches real SINTRAN III", followed by the evidence.
> 2. Every claim names its source: a manual page, a measurement page or a test name.
> 3. The behaviour to copy is real SINTRAN III as it runs on the emulator (lane 2). The manual is the text users
>    see. Differences between the two go in the differences list,
>    `docs/sintran-commands-manual-differences.md` (written separately; a link once it is in the repository).
> 4. Plain words.

## How the state was found

Generated once, 2026-12-09, from ndmonlib 91c9ccc and sintranx 9b8020f, then kept by hand under rule 1:

- **not built:** no row with the prompt door in ndmonlib `src/support/mon_command_line.c` (rows `{"NAME", doors,
  ...}`), and not one of the three commands sintranx carries out itself (`src/tad/tad.c`: TADADM, START-TADADM,
  STOP-TADADM). sintranx answers such a command `NAME: not in sintranx yet` (`src/shell/shell.c`).
- **partly done:** it has such a row (or is one of the three). None is marked done: no command has yet been
  compared form by form against lane 2, so none can be said to match.
- **Stops by name** are the texts in `no(why, ...)` / `not_measured(why, ...)` / `snprintf(why, ...)` in the
  command's handler and the `mon_command_*` functions it calls directly; a stop deeper down is not listed.
- **Tests:** the cases in ndmonlib `test/commands/commands.json` run in ndmonlib test `sintran_commands` and
  sintranx test `commands_console`; more @-prompt tests are in ndmonlib `test/unit/test_command_line.c`.
- **Measurement pages:** a page in `docs/measurements/` is listed when it holds the command name (a name without a
  hyphen only as `@NAME` or `` `NAME``).
- **How to measure:** a command file in `tools/image/lane2-commands/`, run by `tools/image/lane2-commands.sh`.
- **Format lines** give the command's form from the manual page named beside it, in our own notation (the one of
  section 4 of `docs/spec/expressions-statements.md`): the command name and every mark typed as shown are in
  double quotes, a parameter is a lower-case name with hyphens, `[ x ]` may be left out, `{ x }` zero or more
  times, `|` or. A comma at the end of a form is there because the manual prints one.
- Known stops: [not-implemented-stops.md](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands).

## Summary

62 partly done, 190 not built, 0 done.

| Command | State | Open items |
|---|---|---|
| [RECOVER](#recover) | not built | 4 |
| [CONTINUE](#continue) | not built | 4 |
| [GOTO-USER](#goto-user) | partly done | 4 |
| [DUMP](#dump) | not built | 4 |
| [LOAD-BINARY](#load-binary) | partly done | 4 |
| [PLACE-BINARY](#place-binary) | partly done | 4 |
| [LOGOUT](#logout) | partly done | 2 |
| [LOOK-AT](#look-at) | not built | 4 |
| [STATUS](#status) | not built | 4 |
| [DATCL](#datcl) | partly done | 2 |
| [RT-LOADER](#rt-loader) | partly done | 4 |
| [COPY](#copy) | not built | 4 |
| [MEMORY](#memory) | not built | 4 |
| [STOP-SYSTEM](#stop-system) | not built | 4 |
| [LIST-TIME-QUEUE](#list-time-queue) | not built | 4 |
| [LIST-EXECUTION-QUEUE](#list-execution-queue) | not built | 4 |
| [RT](#rt) | partly done | 10 |
| [SET](#set) | not built | 4 |
| [ABSET](#abset) | not built | 4 |
| [INTV](#intv) | not built | 5 |
| [CONCT](#conct) | not built | 4 |
| [DSCNT](#dscnt) | not built | 4 |
| [PRIOR](#prior) | not built | 4 |
| [UPDAT](#updat) | not built | 4 |
| [CLADJ](#cladj) | not built | 4 |
| [FIX](#fix) | not built | 4 |
| [UNFIX](#unfix) | not built | 4 |
| [ABORT](#abort) | partly done | 4 |
| [PRSRV](#prsrv) | not built | 4 |
| [PRLS](#prls) | not built | 4 |
| [RTON](#rton) | partly done | 2 |
| [RTOFF](#rtoff) | partly done | 3 |
| [IOSET](#ioset) | not built | 4 |
| [ENTSG](#entsg) | not built | 4 |
| [FIXC](#fixc) | not built | 4 |
| [LIST-SEGMENT](#list-segment) | not built | 4 |
| [LIST-RT-DESCRIPTION](#list-rt-description) | partly done | 3 |
| [BATCH](#batch) | partly done | 4 |
| [APPEND-BATCH](#append-batch) | partly done | 4 |
| [ABORT-BATCH](#abort-batch) | partly done | 5 |
| [ABORT-JOB](#abort-job) | not built | 4 |
| [LIST-BATCH-PROCESS](#list-batch-process) | partly done | 2 |
| [MODE](#mode) | partly done | 1 |
| [TERMINAL-STATUS](#terminal-status) | not built | 4 |
| [STOP-TERMINAL](#stop-terminal) | partly done | 2 |
| [DMAC](#dmac) | not built | 4 |
| [SCHEDULE](#schedule) | partly done | 6 |
| [RTENTER](#rtenter) | not built | 4 |
| [WHO-IS-ON](#who-is-on) | partly done | 3 |
| [TIME-USED](#time-used) | partly done | 4 |
| [INIT-ACCOUNTING](#init-accounting) | not built | 4 |
| [START-ACCOUNTING](#start-accounting) | not built | 4 |
| [STOP-ACCOUNTING](#stop-accounting) | not built | 4 |
| [LIST-BATCH-QUEUE](#list-batch-queue) | partly done | 4 |
| [GET-RT-NAME](#get-rt-name) | not built | 4 |
| [DEVICE-FUNCTION](#device-function) | not built | 4 |
| [CC](#cc) | partly done | 1 |
| [SET-UNAVAILABLE](#set-unavailable) | partly done | 7 |
| [SET-AVAILABLE](#set-available) | partly done | 2 |
| [SET-ERROR-DEVICE](#set-error-device) | partly done | 4 |
| [INITIAL-COMMAND](#initial-command) | not built | 4 |
| [HELP](#help) | partly done | 1 |
| [HOLD](#hold) | partly done | 4 |
| [TERMINAL-MODE](#terminal-mode) | partly done | 4 |
| [RESTART-SYSTEM](#restart-system) | not built | 4 |
| [ENTER](#enter) | partly done | 2 |
| [DUMP-REENTRANT](#dump-reentrant) | not built | 4 |
| [LIST-REENTRANT](#list-reentrant) | partly done | 3 |
| [DELETE-REENTRANT](#delete-reentrant) | partly done | 5 |
| [RFILE](#rfile) | not built | 4 |
| [WFILE](#wfile) | not built | 4 |
| [OPERATOR](#operator) | partly done | 7 |
| [WAIT-FOR-OPERATOR](#wait-for-operator) | not built | 4 |
| [RESTART-USER](#restart-user) | not built | 4 |
| [RT-PROGRAM-LOG](#rt-program-log) | not built | 4 |
| [DEFINE-HISTOGRAM](#define-histogram) | not built | 4 |
| [START-HISTOGRAM](#start-histogram) | not built | 4 |
| [STOP-HISTOGRAM](#stop-histogram) | not built | 4 |
| [PRINT-HISTOGRAM](#print-histogram) | not built | 4 |
| [EXECUTE-IOX](#execute-iox) | not built | 4 |
| [APPEND-REMOTE](#append-remote) | not built | 4 |
| [LIST-REMOTE-QUEUE](#list-remote-queue) | not built | 4 |
| [DELETE-BATCH-QUEUE-ENTRY](#delete-batch-queue-entry) | partly done | 4 |
| [DELETE-REMOTE-QUEUE-ENTRY](#delete-remote-queue-entry) | not built | 4 |
| [SINTRAN-SERVICE-PROGRAM](#sintran-service-program) | not built | 4 |
| [NEXT-INITIAL-COMMAND](#next-initial-command) | not built | 4 |
| [LIST-DEVICE](#list-device) | not built | 4 |
| [LIST-RT-PROGRAMS](#list-rt-programs) | partly done | 3 |
| [SET-MEMORY-CONTENTS](#set-memory-contents) | not built | 4 |
| [INITIALIZE-BACKGROUND-PROGRAMS](#initialize-background-programs) | not built | 4 |
| [CLEAR-DEVICE](#clear-device) | not built | 4 |
| [LIST-DEVICE-FUNCTIONS](#list-device-functions) | not built | 4 |
| [MAIL](#mail) | not built | 4 |
| [LIST-TITLE](#list-title) | not built | 4 |
| [LIST-INITIAL-COMMANDS](#list-initial-commands) | partly done | 3 |
| [SET-TERMINAL-TYPE](#set-terminal-type) | partly done | 5 |
| [GET-TERMINAL-TYPE](#get-terminal-type) | partly done | 1 |
| [DEFINE-SPOOLING-FILE-MESSAGE](#define-spooling-file-message) | not built | 4 |
| [DISABLE-ESCAPE-FUNCTION](#disable-escape-function) | partly done | 2 |
| [ENABLE-ESCAPE-FUNCTION](#enable-escape-function) | partly done | 2 |
| [DEFINE-ESCAPE-CHARACTER](#define-escape-character) | not built | 4 |
| [DEFINE-SYSTEM-HISTOGRAM](#define-system-histogram) | not built | 4 |
| [START-PROGRAM-LOG](#start-program-log) | not built | 4 |
| [STOP-PROGRAM-LOG](#stop-program-log) | not built | 4 |
| [GET-ERROR-DEVICE](#get-error-device) | partly done | 4 |
| [OPCOM](#opcom) | not built | 4 |
| [DEFINE-TERMINATION-HANDLING](#define-termination-handling) | not built | 4 |
| [LIST-TERMINATION-HANDLING](#list-termination-handling) | not built | 4 |
| [ENABLE-TERMINATION-HANDLING](#enable-termination-handling) | not built | 4 |
| [DISABLE-TERMINATION-HANDLING](#disable-termination-handling) | not built | 4 |
| [SET-USER-PARAMETERS](#set-user-parameters) | not built | 4 |
| [NEXT-TERMINATION-COMMAND](#next-termination-command) | not built | 4 |
| [DEFINE-DEFAULT-SUBSYSTEM](#define-default-subsystem) | not built | 4 |
| [LIST-DEFAULT-SUBSYSTEM](#list-default-subsystem) | not built | 4 |
| [DEFAULT-SUBSYSTEM-ENABLE](#default-subsystem-enable) | not built | 4 |
| [DEFAULT-SUBSYSTEM-DISABLE](#default-subsystem-disable) | not built | 4 |
| [DEFINE-LOCAL-CHARACTER](#define-local-character) | not built | 4 |
| [TADADM](#tadadm) | partly done | 3 |
| [START-TADADM](#start-tadadm) | partly done | 3 |
| [STOP-TADADM](#stop-tadadm) | partly done | 3 |
| [SET-REMOTE-MODE](#set-remote-mode) | not built | 5 |
| [SET-LOCAL-MODE](#set-local-mode) | not built | 5 |
| [COLD-START](#cold-start) | not built | 4 |
| [MEMORY-LIMITS](#memory-limits) | not built | 4 |
| [PLACE-PROGRAM](#place-program) | not built | 4 |
| [DUMP-PROGRAM-REENTRANT](#dump-program-reentrant) | partly done | 6 |
| [DEFINE-REENTRANT-PROGRAM](#define-reentrant-program) | not built | 4 |
| [LOAD-REENTRANT-SEGMENT](#load-reentrant-segment) | partly done | 4 |
| [CLEAR-REENTRANT-SEGMENT](#clear-reentrant-segment) | not built | 4 |
| [ALTON](#alton) | not built | 4 |
| [ALTOFF](#altoff) | not built | 4 |
| [CREATE-DIRECTORY](#create-directory) | not built | 4 |
| [RENAME-DIRECTORY](#rename-directory) | not built | 4 |
| [ENTER-DIRECTORY](#enter-directory) | not built | 4 |
| [RELEASE-DIRECTORY](#release-directory) | partly done | 4 |
| [SET-DEFAULT-DIRECTORY](#set-default-directory) | not built | 4 |
| [LIST-DIRECTORIES-ENTERED](#list-directories-entered) | not built | 4 |
| [DUMP-DIRECTORY-ENTRY](#dump-directory-entry) | not built | 4 |
| [CHANGE-DIRECTORY-ENTRY](#change-directory-entry) | not built | 4 |
| [CREATE-USER](#create-user) | partly done | 2 |
| [DELETE-USER](#delete-user) | partly done | 4 |
| [RENAME-USER](#rename-user) | not built | 4 |
| [GIVE-USER-SPACE](#give-user-space) | partly done | 3 |
| [TAKE-USER-SPACE](#take-user-space) | partly done | 7 |
| [LIST-USERS](#list-users) | partly done | 2 |
| [DUMP-USER-ENTRY](#dump-user-entry) | not built | 4 |
| [CHANGE-USER-ENTRY](#change-user-entry) | not built | 4 |
| [CHANGE-PASSWORD](#change-password) | partly done | 2 |
| [CLEAR-PASSWORD](#clear-password) | partly done | 3 |
| [CREATE-FRIEND](#create-friend) | partly done | 2 |
| [DELETE-FRIEND](#delete-friend) | partly done | 1 |
| [SET-FRIEND-ACCESS](#set-friend-access) | partly done | 1 |
| [LIST-FRIENDS](#list-friends) | partly done | 4 |
| [CREATE-FILE](#create-file) | partly done | 19 |
| [CREATE-NEW-VERSION](#create-new-version) | not built | 4 |
| [ALLOCATE-FILE](#allocate-file) | not built | 4 |
| [ALLOCATE-NEW-VERSION](#allocate-new-version) | not built | 4 |
| [EXPAND-FILE](#expand-file) | not built | 4 |
| [DELETE-FILE](#delete-file) | partly done | 8 |
| [RENAME-FILE](#rename-file) | partly done | 1 |
| [SET-TERMINAL-FILE](#set-terminal-file) | not built | 4 |
| [SET-PERIPHERAL-FILE](#set-peripheral-file) | not built | 4 |
| [SET-FILE-ACCESS](#set-file-access) | partly done | 5 |
| [LIST-FILES](#list-files) | partly done | 18 |
| [DUMP-OBJECT-ENTRY](#dump-object-entry) | not built | 4 |
| [CHANGE-OBJECT-ENTRY](#change-object-entry) | not built | 4 |
| [DIRECTORY-STATISTICS](#directory-statistics) | not built | 4 |
| [USER-STATISTICS](#user-statistics) | not built | 4 |
| [FILE-STATISTICS](#file-statistics) | not built | 5 |
| [OPEN-FILE](#open-file) | not built | 5 |
| [CONNECT-FILE](#connect-file) | partly done | 7 |
| [CLOSE-FILE](#close-file) | partly done | 7 |
| [LIST-OPEN-FILES](#list-open-files) | partly done | 5 |
| [SET-BLOCK-SIZE](#set-block-size) | not built | 4 |
| [SET-PERMANENT-OPEN](#set-permanent-open) | not built | 4 |
| [SET-BYTE-POINTER](#set-byte-pointer) | not built | 4 |
| [SET-BLOCK-POINTER](#set-block-pointer) | not built | 4 |
| [RESERVE-FILE](#reserve-file) | not built | 4 |
| [RELEASE-FILE](#release-file) | not built | 4 |
| [WHERE-IS-FILE](#where-is-file) | not built | 4 |
| [RTOPEN-FILE](#rtopen-file) | not built | 4 |
| [RTCONNECT-FILE](#rtconnect-file) | not built | 4 |
| [RTCLOSE-FILE](#rtclose-file) | not built | 4 |
| [SCRATCH-OPEN](#scratch-open) | not built | 4 |
| [DUMP-PAGE](#dump-page) | not built | 4 |
| [CHANGE-PAGE](#change-page) | not built | 4 |
| [DUMP-BIT-FILE](#dump-bit-file) | not built | 4 |
| [CHANGE-BIT-FILE](#change-bit-file) | not built | 4 |
| [TEST-DIRECTORY](#test-directory) | not built | 4 |
| [REGENERATE-DIRECTORY](#regenerate-directory) | not built | 4 |
| [COPY-DIRECTORY](#copy-directory) | not built | 4 |
| [COPY-FILE](#copy-file) | partly done | 11 |
| [RESERVE-DEVICE-UNIT](#reserve-device-unit) | not built | 4 |
| [RELEASE-DEVICE-UNIT](#release-device-unit) | not built | 4 |
| [SAVE-DIRECTORY](#save-directory) | not built | 4 |
| [COPY-DEVICE](#copy-device) | not built | 4 |
| [LIST-RTOPEN-FILES](#list-rtopen-files) | not built | 4 |
| [START-SPOOLING](#start-spooling) | not built | 4 |
| [STOP-SPOOLING](#stop-spooling) | not built | 4 |
| [ABORT-PRINT](#abort-print) | not built | 4 |
| [LIST-SPOOLING-QUEUE](#list-spooling-queue) | not built | 4 |
| [LIST-SERVERS](#list-servers) | partly done | 2 |
| [APPEND-SPOOLING-FILE](#append-spooling-file) | not built | 4 |
| [DELETE-SPOOLING-FILE](#delete-spooling-file) | not built | 4 |
| [GIVE-SPOOLING-PAGES](#give-spooling-pages) | not built | 4 |
| [TAKE-SPOOLING-PAGES](#take-spooling-pages) | not built | 4 |
| [SPOOLING-PAGES-LEFT](#spooling-pages-left) | not built | 4 |
| [RESTART-PRINT](#restart-print) | not built | 4 |
| [SET-DEFAULT-FILE-ACCESS](#set-default-file-access) | not built | 4 |
| [DELETE-USERS-FILES](#delete-users-files) | not built | 4 |
| [SET-TEMPORARY-FILE](#set-temporary-file) | partly done | 4 |
| [SET-NUMBER-OF-PRINT-COPIES](#set-number-of-print-copies) | not built | 4 |
| [FORWARD-SPACE-PRINT](#forward-space-print) | not built | 4 |
| [BACKSPACE-PRINT](#backspace-print) | not built | 4 |
| [DEFINE-SPOOLING-CONDITIONS](#define-spooling-conditions) | not built | 4 |
| [STOP-PRINT](#stop-print) | not built | 4 |
| [START-PRINT](#start-print) | not built | 4 |
| [MOVE-SPOOLING-QUEUE-ENTRY](#move-spooling-queue-entry) | not built | 4 |
| [REMOVE-FROM-SPOOLING-QUEUE](#remove-from-spooling-queue) | not built | 4 |
| [SET-SPOOLING-FORM](#set-spooling-form) | not built | 4 |
| [LIST-SPOOLING-FORM](#list-spooling-form) | not built | 4 |
| [START-RT-ACCOUNT](#start-rt-account) | not built | 4 |
| [START-SERVERS](#start-servers) | not built | 4 |
| [STOP-RT-ACCOUNT](#stop-rt-account) | not built | 4 |
| [LIST-RT-ACCOUNT](#list-rt-account) | partly done | 5 |
| [SET-MAIN-DIRECTORY](#set-main-directory) | not built | 4 |
| [RESERVE-DIRECTORY](#reserve-directory) | not built | 4 |
| [UNRESERVE-DIRECTORY](#unreserve-directory) | not built | 4 |
| [SET-DEFAULT-REMOTE-SYSTEM](#set-default-remote-system) | not built | 5 |
| [RESET-DEFAULT-REMOTE-SYSTEM](#reset-default-remote-system) | not built | 4 |
| [RESERVE-OPEN-FILE-ENTRIES](#reserve-open-file-entries) | not built | 4 |
| [RELEASE-OPEN-FILE-ENTRIES](#release-open-file-entries) | not built | 4 |
| [RTRESERVE-OPEN-FILE-ENTRIES](#rtreserve-open-file-entries) | not built | 4 |
| [RTRELEASE-OPEN-FILE-ENTRIES](#rtrelease-open-file-entries) | not built | 4 |
| [CLEAR-DEFAULT-DIRECTORY](#clear-default-directory) | not built | 4 |
| [CLEAR-MAIN-DIRECTORY](#clear-main-directory) | not built | 4 |
| [UE-AUTOMATIC-LOGIN](#ue-automatic-login) | not built | 4 |
| [CLEAR-BATCH-QUEUE](#clear-batch-queue) | not built | 4 |
| [GIVE-OBJECT-BLOCKS](#give-object-blocks) | not built | 4 |
| [TAKE-OBJECT-BLOCKS](#take-object-blocks) | not built | 4 |
| [SET-INITIAL-FRIEND-ACCESS](#set-initial-friend-access) | partly done | 2 |
| [SET-INITIAL-FILE-ACCESS](#set-initial-file-access) | not built | 4 |
| [LIST-MASS-STORAGE-UNITS](#list-mass-storage-units) | not built | 4 |
| [DEFINE-MASS-STORAGE-UNIT](#define-mass-storage-unit) | not built | 4 |
| [DELETE-MASS-STORAGE-UNIT](#delete-mass-storage-unit) | not built | 4 |
| [UNLOCK-DIRECTORY](#unlock-directory) | not built | 4 |
| [SET-MASS-STORAGE-SIZE](#set-mass-storage-size) | not built | 4 |
| [SET-DIRECTORY-UNAVAILABLE](#set-directory-unavailable) | not built | 4 |
| [SET-DIRECTORY-AVAILABLE](#set-directory-available) | not built | 4 |
| [LIST-ALL-OPEN-FILES](#list-all-open-files) | not built | 4 |
| [FILE-SYSTEM-ERROR-MESSAGES](#file-system-error-messages) | not built | 4 |
| [AUTOMATIC-ND5000-ERROR-MESSAGES](#automatic-nd5000-error-messages) | not built | 4 |

## RECOVER

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RECOVER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RECOVER" subsystem-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 216, format `"@RECOVER" subsystem-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [program-load-object-entry-2026-12-09.md](measurements/program-load-object-entry-2026-12-09.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## CONTINUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CONTINUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CONTINUE"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 58, format `"@CONTINUE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@CONTINUE` or `` `CONTINUE`` ).

## GOTO-USER

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- ndmonlib carries out the command as measured on lane 2 ([load-place-goto](measurements/load-place-goto-2026-12-10.md), command files `LBP1`, `LBP2`) and as S3CP's code reads (ndmonlib `src/support/mon_binary.c`, bdd2cb9): it asks `NUMBER (OCT): `; ILLEGAL PARAMETER (a word), NOT OCTAL NUMBER (an 8 or 9); an empty field or answer takes the last address written (a program start, LOAD-BINARY's start, GOTO-USER's own number); 16 bits (200000 and -1 ran).
- Not measured, stopped by name: GOTO-USER's default before any program of the log-in; a :BPUN that ends inside its block or before its checksum; a block past 177777B (sintranx, nd100x `nd100_run_place`); which addresses CHKAD (015435B) refuses; the refusal `COMMAND ILLEGAL WHEN CU...` (031315B) GOTO-USER gives when no program was placed.

**Evidence:**

- Manual ND-60.128.5 page 155, format `@GOTO-USER <address>`.
- `commands.json`: cases, questions and refusals from [load-place-goto](measurements/load-place-goto-2026-12-10.md); enabled yes.
- Measurement pages that name it: [load-place-goto-2026-12-10.md](measurements/load-place-goto-2026-12-10.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-stops-2026-12-02.md](measurements/sintranx-stops-2026-12-02.md).

## DUMP

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP" file-name "," start-address "," restart-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 130, format `"@DUMP" file-name "," start-address "," restart-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LOAD-BINARY

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- ndmonlib carries out the command as measured on lane 2 ([load-place-goto](measurements/load-place-goto-2026-12-10.md), command files `LBP1`, `LBP2`) and as S3CP's code reads (ndmonlib `src/support/mon_binary.c`, bdd2cb9): it asks `FILE NAME: `; the default type :BPUN; NO SUCH FILE NAME, AMBIGUOUS FILE NAME (empty answer), END OF FILE (no 125001B and start, no `!`; the preamble's numbers are six digits each), CHECKSUM ERROR (words placed, not started). A file that ends inside its block or before its checksum: END OF FILE, the words read placed, not started, GOTO-USER's default kept ([bpun-short-block](measurements/bpun-short-block-2026-12-14.md), ndmonlib f6014f1).
- Not measured, stopped by name: GOTO-USER's default before any program of the log-in; a block past 177777B (sintranx, nd100x `nd100_run_place`); which addresses CHKAD (015435B) refuses; the refusal `COMMAND ILLEGAL WHEN CU...` (031315B) GOTO-USER gives when no program was placed.

**Evidence:**

- Manual ND-60.128.5 page 191, format `@LOAD-BINARY <file name>`.
- `commands.json`: cases, questions and refusals from [load-place-goto](measurements/load-place-goto-2026-12-10.md); enabled yes.
- Measurement pages that name it: [load-place-goto-2026-12-10.md](measurements/load-place-goto-2026-12-10.md), [odd-length-prog-files-2026-12-02.md](measurements/odd-length-prog-files-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-stops-2026-12-02.md](measurements/sintranx-stops-2026-12-02.md).

## PLACE-BINARY

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- ndmonlib carries out the command as measured on lane 2 ([load-place-goto](measurements/load-place-goto-2026-12-10.md), command files `LBP1`, `LBP2`) and as S3CP's code reads (ndmonlib `src/support/mon_binary.c`, bdd2cb9): it asks `FILE NAME: `; no preamble read; an empty line when placed; CHECKSUM ERROR (words placed); END OF FILE (no `!`). A file that ends inside its block or before its checksum: END OF FILE, the words read placed ([bpun-short-block](measurements/bpun-short-block-2026-12-14.md)).
- Not measured, stopped by name: GOTO-USER's default before any program of the log-in; a block past 177777B (sintranx, nd100x `nd100_run_place`); which addresses CHKAD (015435B) refuses; the refusal `COMMAND ILLEGAL WHEN CU...` (031315B) GOTO-USER gives when no program was placed.

**Evidence:**

- Manual ND-60.128.5 page 209, format `@PLACE-BINARY <file name>`.
- `commands.json`: cases, questions and refusals from [load-place-goto](measurements/load-place-goto-2026-12-10.md); enabled yes.
- Measurement pages that name it: [load-place-goto-2026-12-10.md](measurements/load-place-goto-2026-12-10.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-stops-2026-12-02.md](measurements/sintranx-stops-2026-12-02.md).

## LOGOUT

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 193) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 193, format `"@LOGOUT"`.
- ndmonlib `src/support/mon_command_line.c` row `LOGOUT` (doors `PROMPT`, handler `run_logout`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [connect-to-sintranx-lane2-2026-12-08.md](measurements/connect-to-sintranx-lane2-2026-12-08.md), [connect-to-sintranx-lane2-run2-2026-12-08.md](measurements/connect-to-sintranx-lane2-run2-2026-12-08.md), [d100-copy-connect-to-2026-12-09.md](measurements/d100-copy-connect-to-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md), [tad-logout-lane2-2026-12-08.md](measurements/tad-logout-lane2-2026-12-08.md), [tadadm-fd-poll-lane2-2026-12-08.md](measurements/tadadm-fd-poll-lane2-2026-12-08.md), [tadadm-fd-step-lane2-2026-12-08.md](measurements/tadadm-fd-step-lane2-2026-12-08.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md), [xmsg-receive-with-current-2026-12-06.md](measurements/xmsg-receive-with-current-2026-12-06.md).

## LOOK-AT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LOOK-AT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LOOK-AT" space-reference [ "," additional-parameter ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 194, format `"@LOOK-AT" space-reference [ "," additional-parameter ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## STATUS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `STATUS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STATUS"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 285, format `"@STATUS"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [ada-link-load-2026-12-01.md](measurements/ada-link-load-2026-12-01.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md).

## DATCL

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 69) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 69, format `"@DATCL"`.
- ndmonlib `src/support/mon_command_line.c` row `DATCL` (doors `PROMPT`, handler `run_datcl`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [tadadm-hold-loop-lane2-2026-12-08.md](measurements/tadadm-hold-loop-lane2-2026-12-08.md).

## RT-LOADER

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "RT-LOADER with parameters (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 236) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- ndmonlib `src/support/mon_command_line.c` row `RT-LOADER` (doors `PROMPT`, handler `run_rt_loader`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [list-rt-commands-2026-12-09.md](measurements/list-rt-commands-2026-12-09.md), [reentrant-segments-2026-12-04.md](measurements/reentrant-segments-2026-12-04.md), [rt-list-description-lane2-2026-12-06.md](measurements/rt-list-description-lane2-2026-12-06.md), [rt-loader-cosmos-modes-lane2-2026-12-09.md](measurements/rt-loader-cosmos-modes-lane2-2026-12-09.md), [rt-loader-dialogue-2026-12-06.md](measurements/rt-loader-dialogue-2026-12-06.md), [rt-loading-lane2-2026-12-05.md](measurements/rt-loading-lane2-2026-12-05.md), [rt-start-lane2-2026-12-06.md](measurements/rt-start-lane2-2026-12-06.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## COPY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `COPY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@COPY" to-device "," from-device` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 59, format `"@COPY" to-device "," from-device`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [and-or-xor-2026-10-18.md](measurements/and-or-xor-2026-10-18.md), [d20-rest-nd100-2026-10-19.md](measurements/d20-rest-nd100-2026-10-19.md), [for32-write-bytes-2026-10-18.md](measurements/for32-write-bytes-2026-10-18.md), [inline-asm100-2026-10-18.md](measurements/inline-asm100-2026-10-18.md), [local-arrays-32bit-nd100-2026-10-19.md](measurements/local-arrays-32bit-nd100-2026-10-19.md), [moncalls-nd100-first-2026-11-30.md](measurements/moncalls-nd100-first-2026-11-30.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [on-overflow-nd100-2026-10-19.md](measurements/on-overflow-nd100-2026-10-19.md), [product-slot-nd100-2026-10-21.md](measurements/product-slot-nd100-2026-10-21.md), [real-nd100-2026-10-19.md](measurements/real-nd100-2026-10-19.md), [real8-nd100-2026-11-29.md](measurements/real8-nd100-2026-11-29.md), [record-arrays-nd100-2026-10-18.md](measurements/record-arrays-nd100-2026-10-18.md), [record-inner-arrays-behind-addresses-nd100-2026-10-19.md](measurements/record-inner-arrays-behind-addresses-nd100-2026-10-19.md), [record-inner-arrays-nd100-2026-10-19.md](measurements/record-inner-arrays-nd100-2026-10-19.md), [rt-start-lane2-2026-12-06.md](measurements/rt-start-lane2-2026-12-06.md), [shift-abs-pow-2026-10-18.md](measurements/shift-abs-pow-2026-10-18.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [standard-routines-nd100-2026-10-19.md](measurements/standard-routines-nd100-2026-10-19.md), [terminal-settings-program-end-2026-12-07.md](measurements/terminal-settings-program-end-2026-12-07.md).

## MEMORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `MEMORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@MEMORY" low-address "," high-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 198, format `"@MEMORY" low-address "," high-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@MEMORY` or `` `MEMORY`` ).

## STOP-SYSTEM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `STOP-SYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-SYSTEM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 292, format `"@STOP-SYSTEM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-TIME-QUEUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-TIME-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-TIME-QUEUE"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 188, format `"@LIST-TIME-QUEUE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-EXECUTION-QUEUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-EXECUTION-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-EXECUTION-QUEUE"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 171, format `"@LIST-EXECUTION-QUEUE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RT

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "RT of a loaded RT program: no host runs RT programs here (sintranx plan-xmsg 5b step 5)" - measure that form on lane 2, then build it.
- Stops by name: "RT of an RT program that runs (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "RT of an RT program after RTOFF (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "RT of a program with a segment two (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "RT of a program whose NPIT and APIT differ (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "RT of a program of a ring other than 2 (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "RT of a program whose segment one holds no loaded words (not measured)" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 235) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**
- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- ndmonlib `src/support/mon_command_line.c` row `RT` (doors `PROMPT`, handler `run_rt`).
- `commands.json`: 3 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class: user RT passes class 1.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class: SYSTEM passes class 1.
- Measurement pages that name it: [rt-152b-124b-105b-lane2-2026-12-06.md](measurements/rt-152b-124b-105b-lane2-2026-12-06.md), [rt-commands-lane2-2026-12-06.md](measurements/rt-commands-lane2-2026-12-06.md), [rt-loading-lane2-2026-12-05.md](measurements/rt-loading-lane2-2026-12-05.md), [rt-start-lane2-2026-12-06.md](measurements/rt-start-lane2-2026-12-06.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md), [xmsg-rt-xfprv-xfwak-2026-12-06.md](measurements/xmsg-rt-xfprv-xfwak-2026-12-06.md).

## SET

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `SET: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET" program "," number-of-time-units "," time-unit` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 250, format `"@SET" program "," number-of-time-units "," time-unit`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [backend-2026-10-11.md](measurements/backend-2026-10-11.md), [export-names-2026-10-19.md](measurements/export-names-2026-10-19.md), [types-2026-10-12.md](measurements/types-2026-10-12.md).

## ABSET

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `ABSET: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ABSET" program-name "," second "," minute "," hour` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 29, format `"@ABSET" program-name "," second "," minute "," hour`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@ABSET` or `` `ABSET`` ).

## INTV

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `INTV: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@INTV" program-name "," number-of-time-units "," time-unit` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@INTV` or `` `INTV`` ).

## CONCT

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `CONCT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CONCT" program-name "," logical-device-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 56, format `"@CONCT" program-name "," logical-device-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@CONCT` or `` `CONCT`` ).

## DSCNT

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `DSCNT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DSCNT" program-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 129, format `"@DSCNT" program-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@DSCNT` or `` `DSCNT`` ).

## PRIOR

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `PRIOR: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@PRIOR" program "," priority` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 213, format `"@PRIOR" program "," priority`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@PRIOR` or `` `PRIOR`` ).

## UPDAT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `UPDAT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@UPDAT" minute "," hour "," day "," month "," year` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 306, format `"@UPDAT" minute "," hour "," day "," month "," year`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-date-window-2026-12-01.md](measurements/sintran-date-window-2026-12-01.md), [year-1926-2026-12-01.md](measurements/year-1926-2026-12-01.md).

## CLADJ

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `CLADJ: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLADJ" number-of-time-units "," time-unit` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 47, format `"@CLADJ" number-of-time-units "," time-unit`. The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)). The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@CLADJ` or `` `CLADJ`` ).

## FIX

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `FIX: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@FIX" segment-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 146, format `"@FIX" segment-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@FIX` or `` `FIX`` ).

## UNFIX

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `UNFIX: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@UNFIX" segment-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 304, format `"@UNFIX" segment-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@UNFIX` or `` `UNFIX`` ).

## ABORT

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "ABORT of an RT program that ran and is not running (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 25) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- ndmonlib `src/support/mon_command_line.c` row `ABORT` (doors `PROMPT`, handler `run_abort`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [rt-commands-lane2-2026-12-06.md](measurements/rt-commands-lane2-2026-12-06.md), [rt-loader-dialogue-2026-12-06.md](measurements/rt-loader-dialogue-2026-12-06.md), [rt-loading-lane2-2026-12-05.md](measurements/rt-loading-lane2-2026-12-05.md), [xmsg-rt-xfprv-xfwak-2026-12-06.md](measurements/xmsg-rt-xfprv-xfwak-2026-12-06.md).

## PRSRV

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `PRSRV: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@PRSRV" logical-device-number "," input-output "," program` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 215, format `"@PRSRV" logical-device-number "," input-output "," program`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@PRSRV` or `` `PRSRV`` ).

## PRLS

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `PRLS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@PRLS" logical-device-number "," input-output` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Lane 2 as LANE2 (class 0): `PRLS 1,0`, `PRLS 77,0` and `PRLS` printed PROTECTED COMMAND with no question; ndmonlib's class check gives the same ([ranked-70b-commands-lane2-2026-12-13.md](measurements/ranked-70b-commands-lane2-2026-12-13.md)). As SYSTEM not measured.
- Manual ND-60.128.5 page 214, format `"@PRLS" logical-device-number "," input-output`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@PRLS` or `` `PRLS`` ).

## RTON

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 243) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 243, format `"@RTON" program`.
- ndmonlib `src/support/mon_command_line.c` row `RTON` (doors `PROMPT`, handler `run_rton`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md).

## RTOFF

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 242) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- ndmonlib `src/support/mon_command_line.c` row `RTOFF` (doors `PROMPT`, handler `run_rtoff`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md).

## IOSET

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `IOSET: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@IOSET" logical-device-number "," input-output "," program-name ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 164, format `"@IOSET" logical-device-number "," input-output "," program-name ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@IOSET` or `` `IOSET`` ).

## ENTSG

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `ENTSG: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ENTSG" segment-number "," page-table "," interrupt-level "," start-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 142, format `"@ENTSG" segment-number "," page-table "," interrupt-level "," start-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@ENTSG` or `` `ENTSG`` ).

## FIXC

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `FIXC: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@FIXC" segment-number "," first-physical-page-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 147, format `"@FIXC" segment-number "," first-physical-page-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@FIXC` or `` `FIXC`` ).

## LIST-SEGMENT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-SEGMENT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.
- Not carried out: the @ prompt answers `LIST-SEGMENT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
**Evidence:**

- Manual ND-60.128.5 page 184.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-RT-DESCRIPTION

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "LIST-RT-DESCRIPTION of an RT program that RT has started (not in ndmonlib yet)" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 180) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- ndmonlib `src/support/mon_command_line.c` row `LIST-RT-DESCRIPTION` (doors `PROMPT`, handler `run_list_rt_description`).
- `commands.json`: 1 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class: an unknown RT program name.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [rt-152b-124b-105b-lane2-2026-12-06.md](measurements/rt-152b-124b-105b-lane2-2026-12-06.md), [rt-commands-lane2-2026-12-06.md](measurements/rt-commands-lane2-2026-12-06.md), [rt-list-description-lane2-2026-12-06.md](measurements/rt-list-description-lane2-2026-12-06.md), [rt-loader-cosmos-modes-lane2-2026-12-09.md](measurements/rt-loader-cosmos-modes-lane2-2026-12-09.md), [rt-loader-dialogue-2026-12-06.md](measurements/rt-loader-dialogue-2026-12-06.md), [rt-loading-lane2-2026-12-05.md](measurements/rt-loading-lane2-2026-12-05.md), [rt-start-lane2-2026-12-06.md](measurements/rt-start-lane2-2026-12-06.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md), [xmsg-background-wake-2026-12-06.md](measurements/xmsg-background-wake-2026-12-06.md), [xmsg-chat-chain-lane2-2026-12-06.md](measurements/xmsg-chat-chain-lane2-2026-12-06.md), [xmsg-rt-xfprv-xfwak-2026-12-06.md](measurements/xmsg-rt-xfprv-xfwak-2026-12-06.md).

## BATCH

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "BATCH with a parameter" - measure that form on lane 2, then build it.
- Stops by name: "BATCH by another user than SYSTEM" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 38) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 38, format `"@BATCH" [ batch-number ]`.
- ndmonlib `src/support/mon_command_line.c` row `BATCH` (doors `PROMPT`, handler `run_batch`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## APPEND-BATCH

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: an input file that does not exist (lane 2 printed `WARNING, FILE DOES NOT EXIST: (SYSTEM)BJ1:BATC`, queued the job, and the batch process then reported `Batch input error` on the error device; the error-device report is not built).
- Stops by name: TERMINAL as the output (lane 2 wrote the job's output to the terminal that typed it; not built).
- Stops by name: an input file without its type, a name in quotes, an output file that does not exist, a batch number other than 1-5 and 9, another user than SYSTEM, more than three parameters, a ninth job waiting (BATCH QUEUE FULL) - measure each on lane 2, then build it.
- Carve S3CP APPEND-BATCH 103354B (NDInsight `.../re/command-processor/MODE-BATCH/BATCH-103047.md`, "Open") and check the built forms against it.
- No case in ndmonlib `test/commands/commands.json` yet; the measured forms are in ndmonlib test `batch` (`test/unit/test_batch.c`).

**Evidence:**

- Manual ND-60.128.5 page 34, format `@APPEND-BATCH <batch no.>,<input file>,<output file>`.
- Built: ndmonlib `src/support/mon_command_line.c` row `APPEND-BATCH` (handler `run_append_batch`), queue and job in `src/support/mon_batch.c`; sintranx `src/shell/batch.c` runs the jobs in a hidden session.
- Measured: [batch-jobs-2026-12-09.md](measurements/batch-jobs-2026-12-09.md) (an empty line on success, the three questions, `NO SUCH BATCH` for 9, `BATCH PASSIVE` for a passive process, the job's output appended to the output file).
- `commands.json`: 0 case(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## ABORT-BATCH

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "ABORT-BATCH with more than one parameter (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "ABORT-BATCH with an empty batch number (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "ABORT-BATCH of this number (only 1 to 5 and 9 measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 26) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 26.
- ndmonlib `src/support/mon_command_line.c` row `ABORT-BATCH` (doors `PROMPT`, handler `run_abort_batch`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## ABORT-JOB

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ABORT-JOB: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ABORT-JOB" batch-number "," user-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 27, format `"@ABORT-JOB" batch-number "," user-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-BATCH-PROCESS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 165) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 165, format `"@LIST-BATCH-PROCESS"`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-BATCH-PROCESS` (doors `PROMPT`, handler `run_list_batch_process`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## MODE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 200) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 200, format `"@MODE" input-file "," output-file`.
- ndmonlib `src/support/mon_command_line.c` row `MODE` (doors `PROMPT`, handler `run_mode`).
- `commands.json`: 1 case(s), 2 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [ada-install-2026-12-01.md](measurements/ada-install-2026-12-01.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [rt-commands-lane2-2026-12-06.md](measurements/rt-commands-lane2-2026-12-06.md), [rt-start-lane2-2026-12-06.md](measurements/rt-start-lane2-2026-12-06.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md), [xmsg-chat-chain-lane2-2026-12-06.md](measurements/xmsg-chat-chain-lane2-2026-12-06.md).

## TERMINAL-STATUS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `TERMINAL-STATUS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@TERMINAL-STATUS" terminal-number "," interval` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Lane 2 as LANE2: `TERMINAL-STATUS 1,0` printed a heading and one line per terminal, `0,0` ILLEGAL PARAMETER, `777,0` the heading only, no parameter asks `TERMINAL NUMBER: ` ([ranked-70b-commands-lane2-2026-12-13.md](measurements/ranked-70b-commands-lane2-2026-12-13.md)). Not built yet: the columns of a busy terminal are not measured.
- Manual ND-60.128.5 page 300, format `"@TERMINAL-STATUS" terminal-number "," interval`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [tad-del-keys-2026-12-07.md](measurements/tad-del-keys-2026-12-07.md), [tad-driver-wire-2026-12-07.md](measurements/tad-driver-wire-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## STOP-TERMINAL

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Not built, stops by name: SYSTEM stopping a terminal with a user on it (lane 2 logs that user out with
  ` *** ABORTED BY SYSTEM ***`, the date line and `--EXIT--` there, its open files closed;
  [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md) section 5) and SYSTEM on its own terminal
  (the `...WAIT` and ESCOFF question). Both need sintranx to end another terminal's session
  ([not-implemented-stops.md](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands) row C7).
- Not measured, stops by name: a terminal at `ENTER`, a negative number, an empty answer to `TERMINAL NUMBER: `.

**Evidence:**

- Manual ND-60.128.5 page 294, format `@STOP-TERMINAL <terminal number>`.
- ndmonlib `src/support/mon_command_line.c` row `STOP-TERMINAL` (doors `PROMPT`, handler `run_stop_terminal`),
  ndmonlib 5289384, built from [stop-terminal-2026-12-09.md](measurements/stop-terminal-2026-12-09.md) (command
  file STT1, LANE2, RT and SYSTEM) and log-in-out-2026-12-02.md section 5. Test `command_line` stop_terminal.
- `commands.json`: 8 case(s), 1 question(s), 2 refusal(s); enabled yes. Passed in `sintran_commands`.
- Differs from the manual (RT is refused like any user but SYSTEM): the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md).

## DMAC

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**
- Not carried out: the @ prompt answers `DMAC: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `DMAC: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 128.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@DMAC` or `` `DMAC`` ).

## SCHEDULE

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "SCHEDULE with a number this long (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "SCHEDULE with a parameter that is not an octal number (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "SCHEDULE of a device 122B was not measured on" - measure that form on lane 2, then build it.
- Stops by name: "SCHEDULE of a device another user holds (SINTRAN III waits; not built)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 248) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 248, format `"@SCHEDULE" logical-device-number { "," logical-device-number }`.
- ndmonlib `src/support/mon_command_line.c` row `SCHEDULE` (doors `PROMPT`, handler `run_schedule`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md).

## RTENTER

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `RTENTER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RTENTER"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 241, format `"@RTENTER"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@RTENTER` or `` `RTENTER`` ).

## WHO-IS-ON

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "WHO-IS-ON with a parameter" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 311) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 311, format `"@WHO-IS-ON"`.
- ndmonlib `src/support/mon_command_line.c` row `WHO-IS-ON` (doors `PROMPT`, handler `run_who_is_on`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [connect-to-sintranx-lane2-2026-12-08.md](measurements/connect-to-sintranx-lane2-2026-12-08.md), [connect-to-sintranx-lane2-run2-2026-12-08.md](measurements/connect-to-sintranx-lane2-run2-2026-12-08.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-connect-to-2026-12-09.md](measurements/d100-copy-connect-to-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [moncall-317b-2026-11-30.md](measurements/moncall-317b-2026-11-30.md), [nc-hello-2026-11-30.md](measurements/nc-hello-2026-11-30.md), [nd100-calling-forms-batch3-2026-12-09.md](measurements/nd100-calling-forms-batch3-2026-12-09.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [retroserver-sintranx-2026-12-08.md](measurements/retroserver-sintranx-2026-12-08.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [set-terminal-type-forms-2026-12-09.md](measurements/set-terminal-type-forms-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [tad-del-keys-2026-12-07.md](measurements/tad-del-keys-2026-12-07.md), [tad-driver-wire-2026-12-07.md](measurements/tad-driver-wire-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md), [tadadm-fd-local-lane2-2026-12-08.md](measurements/tadadm-fd-local-lane2-2026-12-08.md), [tadadm-fd-no-ack-lane2-2026-12-08.md](measurements/tadadm-fd-no-ack-lane2-2026-12-08.md), [tadadm-fd-poll-lane2-2026-12-08.md](measurements/tadadm-fd-poll-lane2-2026-12-08.md), [tadadm-fd-step-lane2-2026-12-08.md](measurements/tadadm-fd-step-lane2-2026-12-08.md), [tadadm-fd-xfwtf-lane2-2026-12-08.md](measurements/tadadm-fd-xfwtf-lane2-2026-12-08.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## TIME-USED

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "TIME-USED: the host gives no instructions-a-second of this machine's CPU (mon_cpu_rate_set)" - measure that form on lane 2, then build it.
- Stops by name: "TIME-USED of an hour or more" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 302) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 302, format `"@TIME-USED"`.
- ndmonlib `src/support/mon_command_line.c` row `TIME-USED` (doors `PROMPT`, handler `run_time_used`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md).

## INIT-ACCOUNTING

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `INIT-ACCOUNTING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@INIT-ACCOUNTING" number-of-accounts "," max-number "," background "," [ rt "," clear-logged-information "," logging-interval "," ] spooling` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 158, format `"@INIT-ACCOUNTING" number-of-accounts "," max-number "," background "," [ rt "," clear-logged-information "," logging-interval "," ] spooling`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [moncall-241b-project-password-2026-12-09.md](measurements/moncall-241b-project-password-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-ACCOUNTING

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `START-ACCOUNTING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@START-ACCOUNTING" background [ "," rt "," clear-logged-information "," logging-interval ] [ "," nd-500 ] [ "," spooling ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 278, format `"@START-ACCOUNTING" background [ "," rt "," clear-logged-information "," logging-interval ] [ "," nd-500 ] [ "," spooling ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## STOP-ACCOUNTING

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `STOP-ACCOUNTING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-ACCOUNTING" background [ "," rt ] [ "," nd-500 ] [ "," spooling ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 286, format `"@STOP-ACCOUNTING" background [ "," rt ] [ "," nd-500 ] [ "," spooling ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-BATCH-QUEUE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: exactly one job waiting (only none and two were measured; with two the last line ends in a space before CR LF, and whether one alone has it is not known).
- Stops by name: a passive process, a number other than 1-5 and 9, another user than SYSTEM - measure on lane 2, then build.
- Carve S3CP LIST-BATCH-QUEUE 104144B and check the forms against it.

**Evidence:**

- Manual ND-60.128.5 page 166, format `@LIST-BATCH-QUEUE <batch no.>`.
- Built: ndmonlib row `LIST-BATCH-QUEUE` (handler `run_list_batch_queue`), test `batch`.
- Measured: [batch-jobs-2026-12-09.md](measurements/batch-jobs-2026-12-09.md): `BATCH NUMBER: ` asked; `EMPTY`; `      1  (SYSTEM)BJ2:BATC BO2:SYMB`; the job running is not listed.
- `commands.json`: 0 case(s); enabled yes.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [who-is-on-670-batch-lane2-2026-12-08.md](measurements/who-is-on-670-batch-lane2-2026-12-08.md).

## GET-RT-NAME

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `GET-RT-NAME: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@GET-RT-NAME" address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 150, format `"@GET-RT-NAME" address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEVICE-FUNCTION

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEVICE-FUNCTION: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEVICE-FUNCTION" peripheral-file-name "," function [ "," optional-parameter-1 [ "," optional-parameter-2 ] ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 91, format `"@DEVICE-FUNCTION" peripheral-file-name "," function [ "," optional-parameter-1 [ "," optional-parameter-2 ] ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CC

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 39) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 39, format `"@CC" text`.
- ndmonlib `src/support/mon_command_line.c` row `CC` (doors `PROMPT | MON_DOOR_70B_ND100`, handler `run_cc`).
- `commands.json`: 1 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [nd500-d6-d14-2026-10-18.md](measurements/nd500-d6-d14-2026-10-18.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [real8-2026-10-19.md](measurements/real8-2026-10-19.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md).

## SET-UNAVAILABLE

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Stops by name: "SET-UNAVAILABLE without a text inside a MODE job (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "SET-UNAVAILABLE with a text that does not end in $ (the log-in's text not measured)" - measure that form on lane 2, then build it.
- Stops by name: "SET-UNAVAILABLE with small letters (the log-in's text not measured)" - measure that form on lane 2, then build it.
- Stops by name: "SET-UNAVAILABLE with a text this long" - measure that form on lane 2, then build it.
- Stops by name: "EXTRA TEXT: " - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 274) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 274, format `"@SET-UNAVAILABLE" text`.
- ndmonlib `src/support/mon_command_line.c` row `SET-UNAVAILABLE` (doors `PROMPT`, handler `run_set_unavailable`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md).

## SET-AVAILABLE

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 251) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 251, format `"@SET-AVAILABLE"`.
- ndmonlib `src/support/mon_command_line.c` row `SET-AVAILABLE` (doors `PROMPT`, handler `run_set_available`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [connect-to-sintranx-lane2-2026-12-08.md](measurements/connect-to-sintranx-lane2-2026-12-08.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [nd100-calling-forms-batch3-2026-12-09.md](measurements/nd100-calling-forms-batch3-2026-12-09.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [tad-del-keys-2026-12-07.md](measurements/tad-del-keys-2026-12-07.md), [tad-driver-wire-2026-12-07.md](measurements/tad-driver-wire-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md), [tad-logout-lane2-2026-12-08.md](measurements/tad-logout-lane2-2026-12-08.md), [tadadm-fd-local-lane2-2026-12-08.md](measurements/tadadm-fd-local-lane2-2026-12-08.md), [tadadm-hold-loop-lane2-2026-12-08.md](measurements/tadadm-hold-loop-lane2-2026-12-08.md), [xrout-held-letter-2026-12-09.md](measurements/xrout-held-letter-2026-12-09.md).

## SET-ERROR-DEVICE

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Stops by name: "SET-ERROR-DEVICE other than 1" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 258, format `"@SET-ERROR-DEVICE" logical-device-number`.
- ndmonlib `src/support/mon_command_line.c` row `SET-ERROR-DEVICE` (doors `PROMPT`, handler `run_set_error_device`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## INITIAL-COMMAND

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `INITIAL-COMMAND: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@INITIAL-COMMAND" command-string` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 160, format `"@INITIAL-COMMAND" command-string`. The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)). The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## HELP

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 156) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 156, format `"@LIST-DEVICE-FUNCTIONS" command "," output-file`.
- ndmonlib `src/support/mon_command_line.c` row `HELP` (doors `PROMPT`, handler `run_help`).
- `commands.json`: 1 case(s), 2 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [cosmos-ct-echo-xfm2p-lane2-2026-12-09.md](measurements/cosmos-ct-echo-xfm2p-lane2-2026-12-09.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [moncall-317b-terminal-mode-2026-12-01.md](measurements/moncall-317b-terminal-mode-2026-12-01.md), [moncall-503b-432b-327b-2026-12-01.md](measurements/moncall-503b-432b-327b-2026-12-01.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## HOLD

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "HOLD with time unit 0 or above 4 (a run-time error, not modelled)" - lane 2 printed `ERROR 12 AT  52024; ILLEGAL TIME PARAMETER` and an error-device report ([hold-2026-12-09.md](measurements/hold-2026-12-09.md) section 1); build the run-time error and its report.
- Stops by name: "HOLD with a negative count" and "HOLD with a count above 32767" - lane 2 waited until ESCAPE (section 2); measure how long they wait, then build it.
- Stops by name: "HOLD with an octal count other than 1B" and "ESCAPE during HOLD in a MODE job inside another" - measure on lane 2, then build them. ESCAPE during HOLD in a batch job was not measured either.
- Through 70B from an ND-100 program, HOLD 1 and HOLD alone ask TIME UNIT: / NO. OF UNITS: and read the answer (built, ndmonlib BUGS.md M136, probe MPAP in [round24-lane2-2026-12-13.md](measurements/round24-lane2-2026-12-13.md)). Still stopped by name: ESCAPE at the question (lane 2 printed USER BREAK AT 2176B, the address not explained), an empty answer, and an answer with a comma (HOLD 1 answered 2,3 came back at P+1, probe MPAV in [round26-lane2-2026-12-13.md](measurements/round26-lane2-2026-12-13.md); how long it waited is not measured yet).
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md` (a third parameter is not read; a count of 0 with unit 0 gives no error).

**Evidence:**

- Manual ND-60.128.5 page 157, format `"@HOLD" number-of-units "," time-unit`.
- ndmonlib `src/support/mon_command_line.c` row `HOLD` (doors `PROMPT`, handler `run_hold`, `mon_command_wait_end`; the host waits: sintranx `src/shell/shell.c` hold_wait).
- `commands.json`: 10 case(s), 2 question(s), 1 refusal(s), 0 difference(s), 1 note(s); enabled yes. ndmonlib test `command_line` (the HOLD lines of hold_files_batch).
- Measurement pages that name it: [hold-2026-12-09.md](measurements/hold-2026-12-09.md), [commands-hold-files-batch-2026-12-09.md](measurements/commands-hold-files-batch-2026-12-09.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md).

## TERMINAL-MODE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "TERMINAL-MODE with no answers (SINTRAN III then asks on the terminal) was not measured from a program" - measure that form on lane 2, then build it.
- Stops by name: "TERMINAL-MODE with text other than N after the third answer was not measured" - measure that form on lane 2, then build it. Spaces between the answers and a fourth answer N are built (probes MOYC, MOYI, [s85-command-lines-70b-lane2-2026-12-13.md](measurements/s85-command-lines-70b-lane2-2026-12-13.md)); whether the fourth answer changes the mode was not measured.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 299) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 299, format `"@TERMINAL-MODE" capital-letters "," delay-after-cr "," stop-or-full-page "," logout-on-missing-carrier`.
- ndmonlib `src/support/mon_command_line.c` row `TERMINAL-MODE` (doors `PROMPT | MON_DOOR_70B_ND100 | MON_DOOR_317B`, handler `run_terminal_mode`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [moncall-317b-terminal-mode-2026-12-01.md](measurements/moncall-317b-terminal-mode-2026-12-01.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [page-stop-lane2-2026-12-09.md](measurements/page-stop-lane2-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## RESTART-SYSTEM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `RESTART-SYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESTART-SYSTEM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 232, format `"@RESTART-SYSTEM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ENTER

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 140) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 140, format `"@ENTER" user-name "," password "," project-password "," maximum-time`.
- ndmonlib `src/support/mon_command_line.c` row `ENTER` (doors `PROMPT`, handler `run_enter`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [power-and-moncalls-2026-11-29.md](measurements/power-and-moncalls-2026-11-29.md), [retroserver-sintranx-2026-12-08.md](measurements/retroserver-sintranx-2026-12-08.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md).

## DUMP-REENTRANT

**State:** built for all five parameters typed, as SYSTEM (ndmonlib cf082ec, `run_dump_reentrant` in `mon_command_line.c`, `mon_segment_dump_binary` in `mon_segments.c`). Mark in HELP,,,: `SYSTEM`.

**To do:**

- The questions when parameters are left out: measured (`START ADDRESS (OCT): `, `RESTART ADDRESS (OCT): `, `FILE NAME:`, no segment-name question), not built; stops by name.
- Starting a subsystem listed with start -1: not measured (where it starts); stops by name.
- A subsystem or segment name already there, a start that is not octal or -1, a user of class 0 other than via PROTECTED COMMAND: not measured.
- Cases in ndmonlib `test/commands/commands.json` (enabled is now true; no cases yet).

**Evidence:**

- Lane 2: `docs/measurements/dump-reentrant-bpun-lane2-2026-12-13.md` (runs DRB, NTS, SHB); test command_line `dump_reentrant_bpun`.

- Manual ND-60.128.5 page 136, format `"@DUMP-REENTRANT" subsystem-name "," start-address "," restart-address "," binary-file "," [ segment-name ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-REENTRANT

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "LIST-REENTRANT with a subsystem name (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 177) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 177, format `"@LIST-REENTRANT" [ subsystem ]`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-REENTRANT` (doors `PROMPT`, handler `run_list_reentrant`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [ada-install-2026-12-01.md](measurements/ada-install-2026-12-01.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [reentrant-segments-2026-12-04.md](measurements/reentrant-segments-2026-12-04.md), [reentrant-subsystem-start-2026-12-09.md](measurements/reentrant-subsystem-start-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## DELETE-REENTRANT

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Stops by name: "DELETE-REENTRANT with more than one parameter (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-REENTRANT with an empty name (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-REENTRANT of a subsystem in the list (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 86) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 86, format `"@DELETE-REENTRANT" name`.
- ndmonlib `src/support/mon_command_line.c` row `DELETE-REENTRANT` (doors `PROMPT`, handler `run_delete_reentrant`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [reentrant-segments-2026-12-04.md](measurements/reentrant-segments-2026-12-04.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## RFILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RFILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RFILE" file-number "," memory-address "," block-number "," number-of-words` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 234, format `"@RFILE" file-number "," memory-address "," block-number "," number-of-words`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@RFILE` or `` `RFILE`` ).

## WFILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `WFILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@WFILE" file-number "," memory-address "," block-number "," number-of-words` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 309, format `"@WFILE" file-number "," memory-address "," block-number "," number-of-words`. The help's text of the page has `RFILE` where the OCR copy had a Cyrillic letter (ndmonlib 5289384; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)). The help's text of the page has `RFILE` where the OCR copy had a Cyrillic letter (ndmonlib 5289384; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@WFILE` or `` `WFILE`` ).

## OPERATOR

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "OPERATOR without a text inside a MODE job (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "OPERATOR on another terminal than 1 (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "OPERATOR with an error device other than 1 (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "OPERATOR: no time of day" - measure that form on lane 2, then build it.
- "MESSAGE: " (OPERATOR with no text) is built through 70B from an ND-100 program: the answer printed as the message, an empty answer prints an empty message, a comma stays in the message (probes MPAP, MPAT, MPAU; [round24-lane2-2026-12-13.md](measurements/round24-lane2-2026-12-13.md), [round26-lane2-2026-12-13.md](measurements/round26-lane2-2026-12-13.md)). Still stopped by name: ESCAPE at the question (lane 2 printed USER BREAK AT 2176B, the address not explained; ndmonlib BUGS.md M136).
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 208) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 208, format `"@OPERATOR" text`.
- ndmonlib `src/support/mon_command_line.c` row `OPERATOR` (doors `PROMPT`, handler `run_operator`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md).

## WAIT-FOR-OPERATOR

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `WAIT-FOR-OPERATOR: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@WAIT-FOR-OPERATOR"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 308, format `"@WAIT-FOR-OPERATOR"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESTART-USER

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `RESTART-USER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESTART-USER" logical-device-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 233, format `"@RESTART-USER" logical-device-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RT-PROGRAM-LOG

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**
- Not carried out: the @ prompt answers `RT-PROGRAM-LOG: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `RT-PROGRAM-LOG: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 237.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-HISTOGRAM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-HISTOGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-HISTOGRAM" program-name "," start-address "," interval` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 74, format `"@DEFINE-HISTOGRAM" program-name "," start-address "," interval`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-HISTOGRAM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `START-HISTOGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@START-HISTOGRAM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 279, format `"@START-HISTOGRAM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## STOP-HISTOGRAM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `STOP-HISTOGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-HISTOGRAM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 287, format `"@STOP-HISTOGRAM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## PRINT-HISTOGRAM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `PRINT-HISTOGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@PRINT-HISTOGRAM" output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 212, format `"@PRINT-HISTOGRAM" output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## EXECUTE-IOX

**State:** not built. Mark in HELP,,,: `RT`.

**To do:**

- Not carried out: the @ prompt answers `EXECUTE-IOX: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@EXECUTE-IOX" value "," device-register-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 143, format `"@EXECUTE-IOX" value "," device-register-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## APPEND-REMOTE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `APPEND-REMOTE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@APPEND-REMOTE" remote-computer "," input-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 35, format `"@APPEND-REMOTE" remote-computer "," input-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-REMOTE-QUEUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-REMOTE-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-REMOTE-QUEUE" remote-computer` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 178, format `"@LIST-REMOTE-QUEUE" remote-computer`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-BATCH-QUEUE-ENTRY

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Find on lane 2 which spelling takes an entry off: `1,BJ4:BATC,BO4:SYMB` (as typed in the APPEND-BATCH) answered `NO SUCH ENTRY` while the queue listed `(SYSTEM)BJ4:BATC BO4:SYMB`. Until then a name equal to a listed one stops by name.
- Stops by name: fewer than three parameters, a passive process, another user than SYSTEM.
- Carve S3CP DELETE-BATCH-QUEUE-ENTRY 104322B.

**Evidence:**

- Manual ND-60.128.5 page 82, format `@DELETE-BATCH-QUEUE-ENTRY <batch no.>,<input file>,<output file>`.
- Built: ndmonlib row `DELETE-BATCH-QUEUE-ENTRY` (handler `run_delete_batch_queue_entry`), test `batch`.
- Measured: [batch-jobs-2026-12-09.md](measurements/batch-jobs-2026-12-09.md).
- `commands.json`: 0 case(s); enabled yes.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-REMOTE-QUEUE-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DELETE-REMOTE-QUEUE-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DELETE-REMOTE-QUEUE-ENTRY" remote-computer "," queue-entry` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 87, format `"@DELETE-REMOTE-QUEUE-ENTRY" remote-computer "," queue-entry`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SINTRAN-SERVICE-PROGRAM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `SINTRAN-SERVICE-PROGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SINTRAN-SERVICE-PROGRAM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 276, format `"@SINTRAN-SERVICE-PROGRAM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [tad-del-keys-2026-12-07.md](measurements/tad-del-keys-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md).

## NEXT-INITIAL-COMMAND

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `NEXT-INITIAL-COMMAND: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@NEXT-INITIAL-COMMAND" command-string` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 203, format `"@NEXT-INITIAL-COMMAND" command-string`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-DEVICE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-DEVICE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-DEVICE" logical-device-number "," input-output` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 168, format `"@LIST-DEVICE" logical-device-number "," input-output`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-RT-PROGRAMS

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "LIST-RT-PROGRAMS while the RT program %s runs or waits" (an RT-LOADER program; its queue and time left are not kept) - measure that form on lane 2, then build it. The background programs BAK01-BAK99 are built: priority and state from the time slicer RTSLI (ndmonlib bf4a327, fd21e96; sintranx clock), see `measurements/rtsli-time-slicer-2026-12-09.md` section 7. BAK01 at the @ prompt shows 64 where lane 2 shows 48 (the program waits between commands, so RTSLI never gives it the escape priority).
- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 183, format `"@LIST-RT-PROGRAMS" output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-RT-PROGRAMS` (doors `PROMPT`, handler `run_list_rt_programs`).
- `commands.json`: 2 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class: RT passes class 1, the question.
- Measurement pages that name it: [list-rt-commands-2026-12-09.md](measurements/list-rt-commands-2026-12-09.md), [nd100-calling-forms-batch3-2026-12-09.md](measurements/nd100-calling-forms-batch3-2026-12-09.md), [rtsli-time-slicer-2026-12-09.md](measurements/rtsli-time-slicer-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-MEMORY-CONTENTS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-MEMORY-CONTENTS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-MEMORY-CONTENTS" contents "," low-address "," high-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 265, format `"@SET-MEMORY-CONTENTS" contents "," low-address "," high-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## INITIALIZE-BACKGROUND-PROGRAMS

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `INITIALIZE-BACKGROUND-PROGRAMS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@INITIALIZE-BACKGROUND-PROGRAMS"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 161, format `"@INITIALIZE-BACKGROUND-PROGRAMS"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CLEAR-DEVICE

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `CLEAR-DEVICE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLEAR-DEVICE" logical-device-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 50, format `"@CLEAR-DEVICE" logical-device-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [moncall-321b-fn7-2026-12-09.md](measurements/moncall-321b-fn7-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## LIST-DEVICE-FUNCTIONS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-DEVICE-FUNCTIONS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-DEVICE-FUNCTIONS" command "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 169, format `"@LIST-DEVICE-FUNCTIONS" command "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## MAIL

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `MAIL: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@MAIL" [ output-file ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 196, format `"@MAIL" [ output-file ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@MAIL` or `` `MAIL`` ).

## LIST-TITLE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-TITLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-TITLE"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 189, format `"@LIST-TITLE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-INITIAL-COMMANDS

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Stops by name: "LIST-INITIAL-COMMANDS to another output than TERMINAL" - measure that form on lane 2, then build it.
- Stops by name: "LIST-INITIAL-COMMANDS with no initial commands" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 174) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 174, format `"@LIST-INITIAL-COMMANDS" output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-INITIAL-COMMANDS` (doors `PROMPT`, handler `run_list_initial_commands`).
- `commands.json`: 1 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-TERMINAL-TYPE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "a terminal type outside -1 to 65536" - measure that form on lane 2, then build it.
- Stops by name: "SET-TERMINAL-TYPE of another terminal by user RT" - measure that form on lane 2, then build it.
- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- 1 recorded difference(s) between lane 2 and the help file in `commands.json`; carry those that concern the manual into the differences list `docs/sintran-commands-manual-differences.md`.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 273, format `"@SET-TERMINAL-TYPE" terminal-number "," terminal-type`.
- ndmonlib `src/support/mon_command_line.c` row `SET-TERMINAL-TYPE` (doors `PROMPT`, handler `run_set_terminal_type`).
- `commands.json`: 29 case(s), 2 question(s), 2 refusal(s), 1 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Case source: the manual's form ,,N (ND-60.128.5 page 273, example ,,53); 6 = VT100 (owner); lane 2 measured ,,103.
- Case source: nd-lang docs/measurements/set-terminal-type-forms-2026-12-09.md section 3 (lane 2, LANE2 on terminal 1): the reset, which sets 0.
- Case source: nd-lang docs/measurements/set-terminal-type-forms-2026-12-09.md section 3 (lane 2, LANE2 on terminal 1).
- Case source: nd-lang docs/measurements/set-terminal-type-forms-2026-12-09.md section 3 (lane 2, LANE2 on terminal 1): a space before ,, sets 0.
- Case source: nd-lang docs/measurements/set-terminal-type-forms-2026-12-09.md section 3 (lane 2, LANE2 on terminal 1): 103 is the terminal number.
- Measurement pages that name it: [moncall-503b-130b-2026-12-01.md](measurements/moncall-503b-130b-2026-12-01.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [set-terminal-type-forms-2026-12-09.md](measurements/set-terminal-type-forms-2026-12-09.md), [set-terminal-type-other-2026-12-09.md](measurements/set-terminal-type-other-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md).

## GET-TERMINAL-TYPE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 151) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 151, format `"@GET-TERMINAL-TYPE" terminal-number`.
- ndmonlib `src/support/mon_command_line.c` row `GET-TERMINAL-TYPE` (doors `PROMPT`, handler `run_get_terminal_type`).
- `commands.json`: 3 case(s), 1 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2): no such terminal.
- Measurement pages that name it: [set-terminal-type-forms-2026-12-09.md](measurements/set-terminal-type-forms-2026-12-09.md), [set-terminal-type-other-2026-12-09.md](measurements/set-terminal-type-other-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md).

## DEFINE-SPOOLING-FILE-MESSAGE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-SPOOLING-FILE-MESSAGE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-SPOOLING-FILE-MESSAGE" text "," printing-message-independent-of-spooling-conditions` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 79, format `"@DEFINE-SPOOLING-FILE-MESSAGE" text "," printing-message-independent-of-spooling-conditions`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DISABLE-ESCAPE-FUNCTION

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add the lane-2 cases of [escape-function-2026-12-10.md](measurements/escape-function-2026-12-10.md) sections 1 and 2 (empty, own number, `1,2`, `X`, 0/2/670, another terminal by LANE2 and by SYSTEM).
- Still stopped by name in ndmonlib (BUGS M94), each to be measured: user RT for another terminal; a terminal of the system nobody uses; a TAD terminal (what the driver sends); another terminal from a program by a user other than SYSTEM; `NAME` alone and `NAME 1` from a program; a MODE job.
- Compare every form, parameter, question and refusal in the manual (page 126) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 126, format `@DISABLE-ESCAPE-FUNCTION <terminal number>`.
- ndmonlib `src/support/mon_command_line.c` row `DISABLE-ESCAPE-FUNCTION` (doors `PROMPT | MON_DOOR_70B_ND100`, handler `run_disable_escape`; from a program `escape_from_program`, 70B and 317B), ported from S3CP CDESC/CEESC 075671B (ndmonlib d30fd50).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [escape-function-2026-12-10.md](measurements/escape-function-2026-12-10.md), [create-user-entry-and-escape-function-2026-12-09.md](measurements/create-user-entry-and-escape-function-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ENABLE-ESCAPE-FUNCTION

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add the lane-2 cases of [escape-function-2026-12-10.md](measurements/escape-function-2026-12-10.md) sections 1 and 2 (empty, own number, `1,2`, `X`, 0/2/670, another terminal by LANE2 and by SYSTEM).
- Still stopped by name in ndmonlib (BUGS M94), each to be measured: user RT for another terminal; a terminal of the system nobody uses; a TAD terminal (what the driver sends); another terminal from a program by a user other than SYSTEM; `NAME` alone and `NAME 1` from a program; a MODE job.
- Compare every form, parameter, question and refusal in the manual (page 138) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 138.
- ndmonlib `src/support/mon_command_line.c` row `ENABLE-ESCAPE-FUNCTION` (doors `PROMPT | MON_DOOR_70B_ND100`, handler `run_enable_escape`; from a program `escape_from_program`, 70B and 317B), ported from S3CP CDESC/CEESC 075671B (ndmonlib d30fd50).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [escape-function-2026-12-10.md](measurements/escape-function-2026-12-10.md), [create-user-entry-and-escape-function-2026-12-09.md](measurements/create-user-entry-and-escape-function-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## DEFINE-ESCAPE-CHARACTER

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-ESCAPE-CHARACTER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-ESCAPE-CHARACTER" terminal-number "," value-of-escape-char` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 73, format `"@DEFINE-ESCAPE-CHARACTER" terminal-number "," value-of-escape-char`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-SYSTEM-HISTOGRAM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-SYSTEM-HISTOGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-SYSTEM-HISTOGRAM" level "," start-address "," interval` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 80, format `"@DEFINE-SYSTEM-HISTOGRAM" level "," start-address "," interval`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-PROGRAM-LOG

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `START-PROGRAM-LOG: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@START-PROGRAM-LOG" interrupts-sample` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 281, format `"@START-PROGRAM-LOG" interrupts-sample`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## STOP-PROGRAM-LOG

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `STOP-PROGRAM-LOG: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-PROGRAM-LOG" output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 289, format `"@STOP-PROGRAM-LOG" output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## GET-ERROR-DEVICE

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Stops by name: "GET-ERROR-DEVICE before SET-ERROR-DEVICE (SINTRAN's own value not measured)" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 149) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 149, format `"@GET-ERROR-DEVICE"`.
- ndmonlib `src/support/mon_command_line.c` row `GET-ERROR-DEVICE` (doors `PROMPT`, handler `run_get_error_device`).
- `commands.json`: 1 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## OPCOM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `OPCOM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@OPCOM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 205, format `"@OPCOM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@OPCOM` or `` `OPCOM`` ).

## DEFINE-TERMINATION-HANDLING

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-TERMINATION-HANDLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-TERMINATION-HANDLING" rt-or-background ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 81, format `"@DEFINE-TERMINATION-HANDLING" rt-or-background ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-TERMINATION-HANDLING

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-TERMINATION-HANDLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-TERMINATION-HANDLING" rt-or-background "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 187, format `"@LIST-TERMINATION-HANDLING" rt-or-background "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ENABLE-TERMINATION-HANDLING

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ENABLE-TERMINATION-HANDLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ENABLE-TERMINATION-HANDLING" rt-or-background "," terminal-number ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 139, format `"@ENABLE-TERMINATION-HANDLING" rt-or-background "," terminal-number ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DISABLE-TERMINATION-HANDLING

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DISABLE-TERMINATION-HANDLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DISABLE-TERMINATION-HANDLING" rt-or-background "," terminal-number ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 127, format `"@DISABLE-TERMINATION-HANDLING" rt-or-background "," terminal-number ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-USER-PARAMETERS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-USER-PARAMETERS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-USER-PARAMETERS" p1 "," p2 "," p3 "," p4 "," p5` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 275, format `"@SET-USER-PARAMETERS" p1 "," p2 "," p3 "," p4 "," p5`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## NEXT-TERMINATION-COMMAND

**State:** not built. Mark in HELP,,,: `SYSTEM`.
- Not carried out: the @ prompt answers `NEXT-TERMINATION-COMMAND: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
**To do:**

- Not carried out: the @ prompt answers `NEXT-TERMINATION-COMMAND: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 204.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-DEFAULT-SUBSYSTEM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-DEFAULT-SUBSYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-DEFAULT-SUBSYSTEM" subsystem-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 72, format `"@DEFINE-DEFAULT-SUBSYSTEM" subsystem-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-DEFAULT-SUBSYSTEM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-DEFAULT-SUBSYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-DEFAULT-SUBSYSTEM" output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 167, format `"@LIST-DEFAULT-SUBSYSTEM" output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFAULT-SUBSYSTEM-ENABLE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEFAULT-SUBSYSTEM-ENABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFAULT-SUBSYSTEM-ENABLE" terminal-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 71, format `"@DEFAULT-SUBSYSTEM-ENABLE" terminal-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFAULT-SUBSYSTEM-DISABLE

**State:** not built. Mark in HELP,,,: `-`.
- Not carried out: the @ prompt answers `DEFAULT-SUBSYSTEM-DISABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
**To do:**

- Not carried out: the @ prompt answers `DEFAULT-SUBSYSTEM-DISABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 70.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-LOCAL-CHARACTER

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-LOCAL-CHARACTER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-LOCAL-CHARACTER" terminal-number "," value-of-local-character` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 75, format `"@DEFINE-LOCAL-CHARACTER" terminal-number "," value-of-local-character`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## TADADM

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Carried out by sintranx (`src/tad/tad.c`), not by ndmonlib; it has no case in `commands.json` (`enabled` is false there) - add one that runs at the sintranx console.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 295) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 295, format `"@TADADM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [tad-driver-wire-2026-12-07.md](measurements/tad-driver-wire-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md).

## START-TADADM

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Carried out by sintranx (`src/tad/tad.c`), not by ndmonlib; it has no case in `commands.json` (`enabled` is false there) - add one that runs at the sintranx console.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 284) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 284.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [connect-to-sintranx-lane2-2026-12-08.md](measurements/connect-to-sintranx-lane2-2026-12-08.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-connect-to-2026-12-09.md](measurements/d100-copy-connect-to-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [retroserver-sintranx-2026-12-08.md](measurements/retroserver-sintranx-2026-12-08.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [tad-del-keys-2026-12-07.md](measurements/tad-del-keys-2026-12-07.md), [tad-driver-wire-2026-12-07.md](measurements/tad-driver-wire-2026-12-07.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md), [tad-logout-lane2-2026-12-08.md](measurements/tad-logout-lane2-2026-12-08.md), [tadadm-fd-local-lane2-2026-12-08.md](measurements/tadadm-fd-local-lane2-2026-12-08.md), [tadadm-fd-poll-lane2-2026-12-08.md](measurements/tadadm-fd-poll-lane2-2026-12-08.md), [tadadm-fd-step-lane2-2026-12-08.md](measurements/tadadm-fd-step-lane2-2026-12-08.md), [tadadm-hold-loop-lane2-2026-12-08.md](measurements/tadadm-hold-loop-lane2-2026-12-08.md).

## STOP-TADADM

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Carried out by sintranx (`src/tad/tad.c`), not by ndmonlib; it has no case in `commands.json` (`enabled` is false there) - add one that runs at the sintranx console.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 293) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 293, format `"@STOP-TADADM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [tad-login-lane2-2026-12-07.md](measurements/tad-login-lane2-2026-12-07.md).

## SET-REMOTE-MODE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-REMOTE-MODE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 269, format `"@SET-REMOTE-MODE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-LOCAL-MODE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-LOCAL-MODE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 263, format `"@SET-LOCAL-MODE"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## COLD-START

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `COLD-START: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@COLD-START" [ terminal-number ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 55, format `"@COLD-START" [ terminal-number ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## MEMORY-LIMITS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `MEMORY-LIMITS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@MEMORY-LIMITS" low-program-address "," high-program-address ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 199, format `"@MEMORY-LIMITS" low-program-address "," high-program-address ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## PLACE-PROGRAM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `PLACE-PROGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@PLACE-PROGRAM" file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 210, format `"@PLACE-PROGRAM" file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [program-load-object-entry-2026-12-09.md](measurements/program-load-object-entry-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DUMP-PROGRAM-REENTRANT

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Stops by name: "DUMP-PROGRAM-REENTRANT with more than three parameters" - measure that form on lane 2, then build it.
- Stops by name: "DUMP-PROGRAM-REENTRANT without a subsystem name" - measure that form on lane 2, then build it.
- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 135) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 135, format `"@DUMP-PROGRAM-REENTRANT" subsystem "," program-file [ "," segment-name ]`.
- ndmonlib `src/support/mon_command_line.c` row `DUMP-PROGRAM-REENTRANT` (doors `PROMPT`, handler `run_dump_program_reentrant`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [domain-load-object-entry-2026-12-09.md](measurements/domain-load-object-entry-2026-12-09.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [reentrant-segments-2026-12-04.md](measurements/reentrant-segments-2026-12-04.md), [reentrant-segments-over-another-2026-12-09.md](measurements/reentrant-segments-over-another-2026-12-09.md), [reentrant-segments-short-bank1-2026-12-09.md](measurements/reentrant-segments-short-bank1-2026-12-09.md), [reentrant-subsystem-start-2026-12-09.md](measurements/reentrant-subsystem-start-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md).

## DEFINE-REENTRANT-PROGRAM

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-REENTRANT-PROGRAM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-REENTRANT-PROGRAM" program-name "," start-address "," restart-address "," segment-number-or-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 77, format `"@DEFINE-REENTRANT-PROGRAM" program-name "," start-address "," restart-address "," segment-number-or-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## LOAD-REENTRANT-SEGMENT

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 192) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 192, format `"@LOAD-REENTRANT-SEGMENT" file-name "," segment-name`.
- ndmonlib `src/support/mon_command_line.c` row `LOAD-REENTRANT-SEGMENT` (doors `PROMPT`, handler `run_load_reentrant`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [domain-load-object-entry-2026-12-09.md](measurements/domain-load-object-entry-2026-12-09.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [reentrant-segments-2026-12-04.md](measurements/reentrant-segments-2026-12-04.md), [reentrant-segments-over-another-2026-12-09.md](measurements/reentrant-segments-over-another-2026-12-09.md), [reentrant-segments-short-bank1-2026-12-09.md](measurements/reentrant-segments-short-bank1-2026-12-09.md), [reentrant-segments-write-2026-12-09.md](measurements/reentrant-segments-write-2026-12-09.md), [reentrant-subsystem-start-2026-12-09.md](measurements/reentrant-subsystem-start-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md).

## CLEAR-REENTRANT-SEGMENT

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `CLEAR-REENTRANT-SEGMENT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLEAR-REENTRANT-SEGMENT" segment-name-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 53, format `"@CLEAR-REENTRANT-SEGMENT" segment-name-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ALTON

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ALTON: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"ALTON"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 33, format `"ALTON"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@ALTON` or `` `ALTON`` ).

## ALTOFF

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ALTOFF: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"ALTOFF"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 32, format `"ALTOFF"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- No measurement page names it (searched `docs/measurements/` for `@ALTOFF` or `` `ALTOFF`` ).

## CREATE-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CREATE-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CREATE-DIRECTORY" directory-name "," device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ] "," bit-file-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 63, format `"@CREATE-DIRECTORY" directory-name "," device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ] "," bit-file-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RENAME-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RENAME-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RENAME-DIRECTORY" old-directory-name "," new-directory-name ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 223, format `"@RENAME-DIRECTORY" old-directory-name "," new-directory-name ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ENTER-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ENTER-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ENTER-DIRECTORY" directory-name "," device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 141, format `"@ENTER-DIRECTORY" directory-name "," device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [ada-install-2026-12-01.md](measurements/ada-install-2026-12-01.md), [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [connect-to-remote-lane2-2026-12-08.md](measurements/connect-to-remote-lane2-2026-12-08.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md).

## RELEASE-DIRECTORY

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "RELEASE-DIRECTORY of a directory that is entered" and "without one directory name" - measure them on lane 2 (as SYSTEM, a directory that is entered; the question asked with no parameter), then build them.

**Evidence:**

- Measured on lane 2 as SYSTEM ([measurements/moncall-334b-237b-nd100-2026-12-10.md](measurements/moncall-334b-237b-nd100-2026-12-10.md) section 5): a name that is not entered (`ND-10624A`, `NODIR`) prints a blank line and `DIRECTORY NOT ENTERED`; no name asks `DIRECTORY NAME: `; `PACK`, `PACK-ONE` and the empty answer print a blank line and `FILES OPEN ON THIS DIRECTORY`. Still to measure: a user of class 0, and a directory that can be released. INSTALL-GAMES-NO stops at it through 70B (`RELEASE-DIRECTORY ND-10624A`, [stops row 20](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md)).
- Manual ND-60.128.5 page 219, format `"@RELEASE-DIRECTORY" directory-name`.
- ndmonlib `src/support/mon_command_line.c` row `RELEASE-DIRECTORY` (door `PROMPT`, handler `run_release_directory`).
- `commands.json`: 1 case (RELEASE-DIRECTORY NOSUCH-DIR: DIRECTORY NOT ENTERED); enabled yes.
- Lane 2: [ranked-70b-commands-lane2-2026-12-13.md](measurements/ranked-70b-commands-lane2-2026-12-13.md) (RNK1, LANE2).

## SET-DEFAULT-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-DEFAULT-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-DEFAULT-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 255, format `"@SET-DEFAULT-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-DIRECTORIES-ENTERED

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-DIRECTORIES-ENTERED: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-DIRECTORIES-ENTERED" directory-name "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 170, format `"@LIST-DIRECTORIES-ENTERED" directory-name "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DUMP-DIRECTORY-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP-DIRECTORY-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP-DIRECTORY-ENTRY" device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ] "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 132, format `"@DUMP-DIRECTORY-ENTRY" device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ] "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CHANGE-DIRECTORY-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CHANGE-DIRECTORY-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CHANGE-DIRECTORY-ENTRY" device-name "," unit [ "," ( "F" | "R" ) "," subunit ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 42, format `"@CHANGE-DIRECTORY-ENTRY" device-name "," unit [ "," ( "F" | "R" ) "," subunit ]`. The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)). The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CREATE-USER

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "CREATE-USER with another directory than PACK-ONE" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 68) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 68, format `"@CREATE-USER" [ directory-name ":" ] user-name`.
- ndmonlib `src/support/mon_command_line.c` row `CREATE-USER` (doors `PROMPT`, handler `run_create_user`).
- `commands.json`: 1 case(s), 1 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [create-user-entry-and-escape-function-2026-12-09.md](measurements/create-user-entry-and-escape-function-2026-12-09.md), [friends-2026-12-09.md](measurements/friends-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md).

## DELETE-USER

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "DELETE-USER: the host folder of the user cannot be read" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-USER of a user who is logged in (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 89) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 89, format `"@DELETE-USER" [ directory-name ":" ] user-name`.
- ndmonlib `src/support/mon_command_line.c` row `DELETE-USER` (doors `PROMPT`, handler `run_delete_user`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RENAME-USER

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RENAME-USER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RENAME-USER" [ directory-name ":" ] old-user-name "," new-user-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 225, format `"@RENAME-USER" [ directory-name ":" ] old-user-name "," new-user-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## GIVE-USER-SPACE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "GIVE-USER-SPACE: USERS.JSON has no " - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 154) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 154, format `"@GIVE-USER-SPACE" [ directory-name ":" ] user-name "," number-of-pages`.
- ndmonlib `src/support/mon_command_line.c` row `GIVE-USER-SPACE` (doors `PROMPT`, handler `run_give_user_space`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [user-environment-2026-12-02.md](measurements/user-environment-2026-12-02.md), [user-environment-lane2-2026-12-05.md](measurements/user-environment-lane2-2026-12-05.md).

## TAKE-USER-SPACE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "TAKE-USER-SPACE by a user other than SYSTEM" - measure that form on lane 2, then build it.
- Stops by name: "TAKE-USER-SPACE without both parameters (its questions)" - measure that form on lane 2, then build it.
- Stops by name: "TAKE-USER-SPACE of a page count that is not 0 or more" - measure that form on lane 2, then build it.
- Listed in [sintranx src/docs/not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 298) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C2](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 298, format `"@TAKE-USER-SPACE" [ directory-name ":" ] user-name "," number-of-pages`.
- ndmonlib `src/support/mon_command_line.c` row `TAKE-USER-SPACE` (doors `PROMPT`, handler `run_take_user_space`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## LIST-USERS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "the SINTRAN root has no readable " - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 190) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 190, format `"@LIST-USERS" [ directory-name ":" ] user-name "," output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-USERS` (doors `PROMPT`, handler `run_list_users`).
- `commands.json`: 1 case(s), 1 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [command-params-lane2-2026-12-09.md](measurements/command-params-lane2-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DUMP-USER-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP-USER-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP-USER-ENTRY" directory-name "," user-number "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 137, format `"@DUMP-USER-ENTRY" directory-name "," user-number "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CHANGE-USER-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CHANGE-USER-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CHANGE-USER-ENTRY" directory-name "," user-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 46, format `"@CHANGE-USER-ENTRY" directory-name "," user-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CHANGE-PASSWORD

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 45) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 45, format `"@CHANGE-PASSWORD" old-password "," new-password`.
- ndmonlib `src/support/mon_command_line.c` row `CHANGE-PASSWORD` (doors `PROMPT`, handler `NULL`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CLEAR-PASSWORD

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "CLEAR-PASSWORD by user RT" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 52) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 52, format `"@CLEAR-PASSWORD" user-name`.
- ndmonlib `src/support/mon_command_line.c` row `CLEAR-PASSWORD` (doors `PROMPT`, handler `run_clear_password`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CREATE-FRIEND

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "USERS.JSON: " - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 66) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.

**Evidence:**

- Manual ND-60.128.5 page 66, format `@CREATE-FRIEND <user name>`.
- ndmonlib `src/support/mon_command_line.c` row `CREATE-FRIEND` (doors `PROMPT`, handler `run_create_friend`); test `command_line` friends.
- `commands.json`: 3 case(s) (ndmonlib 5289384: a new friend gets READ; NO SUCH USER NAME IN MAIN DIRECTORY); enabled yes. Passed in `sintran_commands` and sintranx `commands_console`.
- Differs from the manual (READ, not RWA; sintranx matches real SINTRAN III): the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md).
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md) (FRA1, FRA2), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## DELETE-FRIEND

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 84) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.

**Evidence:**

- Manual ND-60.128.5 page 84, format `@DELETE-FRIEND <user name>`.
- ndmonlib `src/support/mon_command_line.c` row `DELETE-FRIEND` (doors `PROMPT`, handler `run_delete_friend`); test `command_line` friends.
- `commands.json`: 1 case(s) (ndmonlib 5289384: NO SUCH USER NAME); enabled yes. Passed in `sintran_commands` and sintranx `commands_console`.
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md) (FRA1), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## SET-FRIEND-ACCESS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 260) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.

**Evidence:**

- Manual ND-60.128.5 page 260 (printed 254), format `@SET-FRIEND-ACCESS <friend name>,<access type>`.
- ndmonlib `src/support/mon_command_line.c` row `SET-FRIEND-ACCESS` (doors `PROMPT`, handler `run_set_friend_access`); test `command_line` friends.
- `commands.json`: 5 case(s) (ndmonlib 5289384: an empty access gives NONE; NO SUCH USER NAME); enabled yes. Passed in `sintran_commands` and sintranx `commands_console`.
- Differs from the manual (an empty access is NONE, not "no change"; sintranx matches real SINTRAN III), and the printed page's "see see": the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md).
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md) (FRA1), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## LIST-FRIENDS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "LIST-FRIENDS with a name of 17 characters or more" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FRIENDS with a character other than A-Z, 0-9 and - in the name" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 173) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 173, format `"@LIST-FRIENDS" user-name "," output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-FRIENDS` (doors `PROMPT`, handler `run_list_friends`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## CREATE-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "a parameter text this long" - measure that form on lane 2, then build it.
- Stops by name: "a file name this long" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE without a file name, or a name that starts with a character other than A-Z, 0-9 or \"" - measure that form on lane 2, then build it.
- Stops by name: "a file type this long" - measure that form on lane 2, then build it.
- Stops by name: "a file type that is not A-Z" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with a name character other than A-Z, 0-9 or -, or without the page count" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with spaces before a comma or at the end" - measure that form on lane 2, then build it. A space before the page count is built (XMSG-IN-L03, probe MOYD, [s85-command-lines-70b-lane2-2026-12-13.md](measurements/s85-command-lines-70b-lane2-2026-12-13.md)).
- Stops by name: "a page count this long" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with more than two parameters" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with an empty page count" - measure that form on lane 2, then build it.
- Stops by name: "a file name ndmonlib cannot place on the host" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with a page count above 2147483647" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with more pages than the user's quota or the room on the disk (the text SINTRAN III prints was not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with an empty file name" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE of a file on another system: not built (COSMOS remote file access, nd-lang docs/cosmos-coverage.md RF7)" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE of a file on another system: not built (COSMOS remote file access, sintranx src/docs/cosmos-coverage.md RF7)" - measure that form on lane 2, then build it.
- Stops by name: "CREATE-FILE with a version above 1 (the host keeps one version)" - measure that form on lane 2, then build it.
- Stops by name: "no logged-in user is set" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 65) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 65, format `"@CREATE-FILE" file-name "," number-of-pages`.
- ndmonlib `src/support/mon_command_line.c` row `CREATE-FILE` (doors `PROMPT | PROGRAMS`, handler `run_create_file`).
- `commands.json`: 2 case(s), 2 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [ada-install-2026-12-01.md](measurements/ada-install-2026-12-01.md), [ada-link-load-2026-12-01.md](measurements/ada-link-load-2026-12-01.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [friends-2026-12-09.md](measurements/friends-2026-12-09.md), [list-rt-commands-2026-12-09.md](measurements/list-rt-commands-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [mon-175b-2026-12-02.md](measurements/mon-175b-2026-12-02.md), [moncall-t2-2026-11-30.md](measurements/moncall-t2-2026-11-30.md), [moncalls-m10-2026-11-30.md](measurements/moncalls-m10-2026-11-30.md), [moncalls-m8-2026-11-30.md](measurements/moncalls-m8-2026-11-30.md), [nd100-calling-forms-batch2-2026-12-09.md](measurements/nd100-calling-forms-batch2-2026-12-09.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [sintran-date-window-2026-12-01.md](measurements/sintran-date-window-2026-12-01.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## CREATE-NEW-VERSION

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CREATE-NEW-VERSION: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CREATE-NEW-VERSION" file-name "," number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 67, format `"@CREATE-NEW-VERSION" file-name "," number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## ALLOCATE-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ALLOCATE-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ALLOCATE-FILE" file-name "," page-address "," number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 30, format `"@ALLOCATE-FILE" file-name "," page-address "," number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## ALLOCATE-NEW-VERSION

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ALLOCATE-NEW-VERSION: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ALLOCATE-NEW-VERSION" file-name "," page-address "," number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 31, format `"@ALLOCATE-NEW-VERSION" file-name "," page-address "," number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## EXPAND-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `EXPAND-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@EXPAND-FILE" file-name "," number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 144, format `"@EXPAND-FILE" file-name "," number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "a parameter text this long" - measure that form on lane 2, then build it.
- Stops by name: "a file name this long" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-FILE without a file name (SINTRAN may ask for it; not measured)" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-FILE with more than the file name" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-FILE answer %d has no measured text" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-FILE of a file on another system: not built (COSMOS remote file access, nd-lang docs/cosmos-coverage.md RF11)" - measure that form on lane 2, then build it.
- Stops by name: "DELETE-FILE of a file on another system: not built (COSMOS remote file access, sintranx src/docs/cosmos-coverage.md RF11)" - measure that form on lane 2, then build it.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 83, format `"@DELETE-FILE" file-name`.
- ndmonlib `src/support/mon_command_line.c` row `DELETE-FILE` (doors `PROMPT | PROGRAMS`, handler `run_delete_file`).
- `commands.json`: 1 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [ada-install-2026-12-01.md](measurements/ada-install-2026-12-01.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## RENAME-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (page 224) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 224, format `"@RENAME-FILE" old-file-name "," [ new-object-name ] [ ":" new-type ]`.
- ndmonlib `src/support/mon_command_line.c` row `RENAME-FILE` (doors `PROMPT`, handler `run_rename_file`).
- `commands.json`: 1 case(s), 2 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: nd-lang docs/measurements/sintran-command-lines-2026-12-02.md section 2 (lane 2, LANE2).
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## SET-TERMINAL-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-TERMINAL-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-TERMINAL-FILE" file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 272, format `"@SET-TERMINAL-FILE" file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-PERIPHERAL-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-PERIPHERAL-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-PERIPHERAL-FILE" file-name "," logical-device-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 267, format `"@SET-PERIPHERAL-FILE" file-name "," logical-device-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## SET-FILE-ACCESS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "SET-FILE-ACCESS with a parameter text this long" - measure that form on lane 2, then build it.
- Stops by name: "SET-FILE-ACCESS with parameters that do not fit" - measure that form on lane 2, then build it.
- Stops by name: "SET-FILE-ACCESS from an ND-100 program with a parameter left out: SINTRAN asks at the terminal (MONSF 12); not built" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 259) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 259.
- ndmonlib `src/support/mon_command_line.c` row `SET-FILE-ACCESS` (doors `PROMPT | MON_DOOR_70B_ND100`, handler `run_set_file_access`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [moncall-241b-project-password-2026-12-09.md](measurements/moncall-241b-project-password-2026-12-09.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [timeout-restart-flag-2026-12-08.md](measurements/timeout-restart-flag-2026-12-08.md).

## LIST-FILES

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- From an ND-100 program's 70B, `LIST-FILES MOY` and `LIST-FILES MOY,` (no output file) do not come back until a key is typed (probes MOYL, MOYN); ndmonlib stops by name there. With `,TERMINAL` it comes back without a key and is built (probe MOYP, [set-temporary-file-lane2-2026-12-13.md](measurements/set-temporary-file-lane2-2026-12-13.md) section 5). Still to measure from a program: what SINTRAN asks without an output file, and an output file other than TERMINAL.
- Stops by name: "LIST-FILES of a version to an output file" - measure that form on lane 2, then build it.
- Stops by name: "a parameter text this long" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES with more than three parameters or a space in one" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES with more than three parameters" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES to an output file other than TERMINAL (only a name that is no file was measured: NO SUCH FILE NAME)" - measure that form on lane 2, then build it.
- Stops by name: "a user name this long" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES with a user part other than (A-Z, 0-9, -)" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES (USER). with no system name while a COSMOS file-access client is there (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "a file name this long" - measure that form on lane 2, then build it.
- Stops by name: "a file type this long" - measure that form on lane 2, then build it.
- Stops by name: "a version that is not a number" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES with a version other than ;1" - measure that form on lane 2, then build it.
- Stops by name: "LIST-FILES with a character other than A-Z, 0-9, -, :, ; and brackets in the file name" - measure that form on lane 2, then build it.
- Stops by name: "no logged-in user is set" - measure that form on lane 2, then build it.
- Stops by name: "no memory for the listing" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 172) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 172, format `"@LIST-FILES" file-name "," output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-FILES` (doors `PROMPT`, `70B ND-100`, handlers `run_list_files`, `list_files_from_program`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [command-params-lane2-2026-12-09.md](measurements/command-params-lane2-2026-12-09.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [moncall-317b-2026-11-30.md](measurements/moncall-317b-2026-11-30.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [page-stop-lane2-2026-12-09.md](measurements/page-stop-lane2-2026-12-09.md), [sintran-command-lines-2026-12-02.md](measurements/sintran-command-lines-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md), [terminal-numbers-2026-12-02.md](measurements/terminal-numbers-2026-12-02.md).

## DUMP-OBJECT-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP-OBJECT-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP-OBJECT-ENTRY" [ directory-name ":" ] user-name "," object-number ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 133, format `"@DUMP-OBJECT-ENTRY" [ directory-name ":" ] user-name "," object-number ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## CHANGE-OBJECT-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CHANGE-OBJECT-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CHANGE-OBJECT-ENTRY" [ directory-name ":" ] user-name "," object-number subcommands` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 43, format `"@CHANGE-OBJECT-ENTRY" [ directory-name ":" ] user-name "," object-number subcommands`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DIRECTORY-STATISTICS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DIRECTORY-STATISTICS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DIRECTORY-STATISTICS" directory-name "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 125, format `"@DIRECTORY-STATISTICS" directory-name "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## USER-STATISTICS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `USER-STATISTICS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@USER-STATISTICS" [ directory-name ":" ] user-name "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 307, format `"@USER-STATISTICS" [ directory-name ":" ] user-name "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## FILE-STATISTICS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `FILE-STATISTICS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@FILE-STATISTICS" file-name "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 145, format `"@FILE-STATISTICS" file-name "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [command-params-lane2-2026-12-09.md](measurements/command-params-lane2-2026-12-09.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [dates-built-2026-12-02.md](measurements/dates-built-2026-12-02.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## OPEN-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `OPEN-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@OPEN-FILE" file-name "," access-type` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 206, format `"@OPEN-FILE" file-name "," access-type`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [friends-2026-12-09.md](measurements/friends-2026-12-09.md), [mon-175b-2026-12-02.md](measurements/mon-175b-2026-12-02.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## CONNECT-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "CONNECT-FILE with more than three parameters (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CONNECT-FILE with a name with no type or in quotes (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CONNECT-FILE: a lookup refusal other than NO SUCH FILE NAME (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CONNECT-FILE of a file the terminal has open, with this pair of modes (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CONNECT-FILE with this file number (only 100B-177B, 1 and empty measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 57) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 57, format `"@CONNECT-FILE" file-name "," file-number "," access-type`.
- ndmonlib `src/support/mon_command_line.c` row `CONNECT-FILE` (doors `PROMPT`, handler `run_connect_file`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## CLOSE-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "CLOSE-FILE with more than one parameter (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CLOSE-FILE with an empty file number (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CLOSE-FILE -1 with the scratch file 100B open (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CLOSE-FILE of a number outside 100B-177B (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "CLOSE-FILE: the close failed" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 54) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 54, format `"@CLOSE-FILE" file-number`.
- ndmonlib `src/support/mon_command_line.c` row `CLOSE-FILE` (doors `PROMPT`, handler `run_close_file`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [mon-175b-2026-12-02.md](measurements/mon-175b-2026-12-02.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md).

## LIST-OPEN-FILES

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "LIST-OPEN-FILES with a second parameter (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "LIST-OPEN-FILES to another output than TERMINAL" - measure that form on lane 2, then build it.
- Stops by name: "LIST-OPEN-FILES with an open file that is not a file on the pack (not measured)" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 176) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 176, format `"@LIST-OPEN-FILES" output-file`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-OPEN-FILES` (doors `PROMPT`, handler `run_list_open_files`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [nd100-compilers-shell-2026-11-30.md](measurements/nd100-compilers-shell-2026-11-30.md), [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [program-exit-open-files-2026-12-09.md](measurements/program-exit-open-files-2026-12-09.md), [sessions-2026-12-02.md](measurements/sessions-2026-12-02.md), [set-file-access-2026-12-09.md](measurements/set-file-access-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-BLOCK-SIZE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-BLOCK-SIZE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-BLOCK-SIZE" file-number "," block-size` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 253, format `"@SET-BLOCK-SIZE" file-number "," block-size`. The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)). The help's text of the page is corrected where the OCR copy had a wrong letter (ndmonlib a15a700; the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md) (b)).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-PERMANENT-OPEN

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-PERMANENT-OPEN: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-PERMANENT-OPEN" file-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 268, format `"@SET-PERMANENT-OPEN" file-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-BYTE-POINTER

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-BYTE-POINTER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-BYTE-POINTER" file-number "," byte-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 254, format `"@SET-BYTE-POINTER" file-number "," byte-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-BLOCK-POINTER

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-BLOCK-POINTER: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-BLOCK-POINTER" file-number "," block-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 252, format `"@SET-BLOCK-POINTER" file-number "," block-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESERVE-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESERVE-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESERVE-FILE" file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 228, format `"@RESERVE-FILE" file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RELEASE-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RELEASE-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RELEASE-FILE" file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 220, format `"@RELEASE-FILE" file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## WHERE-IS-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `WHERE-IS-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@WHERE-IS-FILE" file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 310, format `"@WHERE-IS-FILE" file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RTOPEN-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RTOPEN-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RTOPEN-FILE" file-name "," access-type` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 244, format `"@RTOPEN-FILE" file-name "," access-type`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RTCONNECT-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RTCONNECT-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RTCONNECT-FILE" file-name "," file-number "," access-type` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 240, format `"@RTCONNECT-FILE" file-name "," file-number "," access-type`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RTCLOSE-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RTCLOSE-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RTCLOSE-FILE" file-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 239, format `"@RTCLOSE-FILE" file-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SCRATCH-OPEN

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SCRATCH-OPEN: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SCRATCH-OPEN" file-name "," access-type` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 249, format `"@SCRATCH-OPEN" file-name "," access-type`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DUMP-PAGE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP-PAGE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP-PAGE" directory-name "," page-address "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 134, format `"@DUMP-PAGE" directory-name "," page-address "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CHANGE-PAGE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CHANGE-PAGE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CHANGE-PAGE" directory-name "," page-address` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 44, format `"@CHANGE-PAGE" directory-name "," page-address`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DUMP-BIT-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DUMP-BIT-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DUMP-BIT-FILE" directory-name "," block-number "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 131, format `"@DUMP-BIT-FILE" directory-name "," block-number "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CHANGE-BIT-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CHANGE-BIT-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CHANGE-BIT-FILE" directory-name "," block-number subcommands` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 41, format `"@CHANGE-BIT-FILE" directory-name "," block-number subcommands`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## TEST-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `TEST-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@TEST-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 301, format `"@TEST-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## REGENERATE-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `REGENERATE-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@REGENERATE-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 217, format `"@REGENERATE-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## COPY-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `COPY-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@COPY-DIRECTORY" destination-directory-name "," source-directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 61, format `"@COPY-DIRECTORY" destination-directory-name "," source-directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## COPY-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- From an ND-100 program's 70B (door built in ndmonlib 6cdec23, probes MOYA, MOYJ, [s85-command-lines-70b-lane2-2026-12-13.md](measurements/s85-command-lines-70b-lane2-2026-12-13.md)): a name left out stops by name ("COPY-FILE from an ND-100 program with other than two names"); measure what SINTRAN asks at the terminal, then build it. A `(DIR:USER)` name, as INSTALL-WP-100-L gives (`(10079L-1:FL-USER)XCOM:PROG`), is looked up as at the prompt (one lookup, `mon_name_owner`); a directory entered from a floppy was not measured at the prompt or from 70B.
- A missing source file of a user with no pages reserved: SINTRAN printed NO SPACE IN DEFAULT DIRECTORIES (`(FL-US)X`, [short-names-lane2-2026-12-19.md](measurements/short-names-lane2-2026-12-19.md) section 1), ndmonlib NO SUCH FILE NAME (ndmonlib BUGS M170): find why, then build it.
- Stops by name: "COPY-FILE to a file of another directory than the main one", "COPY-FILE to a new file in another directory than the main one", "COPY-FILE to another user's file that is there, with write access" - measure those forms on lane 2, then build them.
- Stops by name: "COPY-FILE with other than two parameters" - measure that form on lane 2, then build it.
- Stops by name: "a COPY-FILE parameter this long" - measure that form on lane 2, then build it.
- Stops by name: "no logged-in user is set" - measure that form on lane 2, then build it.
- Stops by name: "no memory for the file list" - measure that form on lane 2, then build it.
- Stops by name: "COPY-FILE with an empty name and fewer than two files, or an empty destination with a source not named in full (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "COPY-FILE with an unclosed quote" - measure that form on lane 2, then build it.
- Stops by name: "COPY-FILE with a quote in the source or inside the destination" - measure that form on lane 2, then build it.
- Stops by name: "COPY-FILE answer %d for the %s has no measured text" - measure that form on lane 2, then build it.
- No case in ndmonlib `test/commands/commands.json`: add lane-2 cases for its forms and refusals.
- Compare every form, parameter, question and refusal in the manual (page 62) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 62, format `"@COPY-FILE" destination-file "," source-file`.
- ndmonlib `src/support/mon_command_line.c` row `COPY-FILE` (doors `PROMPT`, handler `run_copy_file`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Measurement pages that name it: [command-params-lane2-2026-12-09.md](measurements/command-params-lane2-2026-12-09.md), [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [d100-copy-cosmos-fa-2026-12-09.md](measurements/d100-copy-cosmos-fa-2026-12-09.md), [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [mon-175b-2026-12-02.md](measurements/mon-175b-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintran-commands-2026-12-02.md](measurements/sintran-commands-2026-12-02.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## RESERVE-DEVICE-UNIT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESERVE-DEVICE-UNIT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESERVE-DEVICE-UNIT" device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 226, format `"@RESERVE-DEVICE-UNIT" device-name "," unit [ "," ( "F" | "R" ) ] [ "," subunit ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RELEASE-DEVICE-UNIT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RELEASE-DEVICE-UNIT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RELEASE-DEVICE-UNIT" device-name "," unit [ "," ( "F" | "R" ) ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 218, format `"@RELEASE-DEVICE-UNIT" device-name "," unit [ "," ( "F" | "R" ) ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SAVE-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SAVE-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SAVE-DIRECTORY" destination-device-name "," unit "," [ ( "F" | "R" ) "," ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 247, format `"@SAVE-DIRECTORY" destination-device-name "," unit "," [ ( "F" | "R" ) "," ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## COPY-DEVICE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `COPY-DEVICE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@COPY-DEVICE" destination-device-name "," unit "," [ ( "F" | "R" ) "," ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 60, format `"@COPY-DEVICE" destination-device-name "," unit "," [ ( "F" | "R" ) "," ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-RTOPEN-FILES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-RTOPEN-FILES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-RTOPEN-FILES" output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 182, format `"@LIST-RTOPEN-FILES" output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-SPOOLING

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `START-SPOOLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@START-SPOOLING" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 283, format `"@START-SPOOLING" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## STOP-SPOOLING

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `STOP-SPOOLING: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-SPOOLING" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 291, format `"@STOP-SPOOLING" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [operator-available-schedule-2026-12-09.md](measurements/operator-available-schedule-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## ABORT-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `ABORT-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@ABORT-PRINT" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 28, format `"@ABORT-PRINT" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-SPOOLING-QUEUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-SPOOLING-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-SPOOLING-QUEUE" peripheral-file-name "," output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 186, format `"@LIST-SPOOLING-QUEUE" peripheral-file-name "," output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-SERVERS

**State:** partly done. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Compare every form, parameter, question and refusal in the manual (no page found in the OCR manual) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- ndmonlib `src/support/mon_command_line.c` row `LIST-SERVERS` (doors `PROMPT`, handler `run_list_servers`).
- `commands.json`: 1 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [list-rt-commands-2026-12-09.md](measurements/list-rt-commands-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## APPEND-SPOOLING-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `APPEND-SPOOLING-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `APPEND-SPOOLING-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 36.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-SPOOLING-FILE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DELETE-SPOOLING-FILE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DELETE-SPOOLING-FILE" peripheral-file-name "," file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 88, format `"@DELETE-SPOOLING-FILE" peripheral-file-name "," file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## GIVE-SPOOLING-PAGES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `GIVE-SPOOLING-PAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@GIVE-SPOOLING-PAGES" number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 153, format `"@GIVE-SPOOLING-PAGES" number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## TAKE-SPOOLING-PAGES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `TAKE-SPOOLING-PAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@TAKE-SPOOLING-PAGES" number-of-pages` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 297, format `"@TAKE-SPOOLING-PAGES" number-of-pages`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SPOOLING-PAGES-LEFT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SPOOLING-PAGES-LEFT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SPOOLING-PAGES-LEFT"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 277, format `"@SPOOLING-PAGES-LEFT"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESTART-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESTART-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESTART-PRINT" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 231, format `"@RESTART-PRINT" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-DEFAULT-FILE-ACCESS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-DEFAULT-FILE-ACCESS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-DEFAULT-FILE-ACCESS" public-access "," friend-access ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 256, format `"@SET-DEFAULT-FILE-ACCESS" public-access "," friend-access ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-USERS-FILES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DELETE-USERS-FILES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DELETE-USERS-FILES" file-name [ "," manual-check ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 90, format `"@DELETE-USERS-FILES" file-name [ "," manual-check ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-TEMPORARY-FILE

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "SET-TEMPORARY-FILE with an empty file name", "with a name in quotes", "of a file on another system", another user's file, a file that is open - measure those forms on lane 2, then build them.
- The question `FILE NAME: ` is the text the S3FS body asks with (L07 carve); typing the command with no parameter was not measured on lane 2.
- A temporary file opened with access code 8 or 9 (ndmonlib BUGS M130) and closed by the end of a program were not measured.
- MON 233B from an ND-500 program and from an RT program stop by name.

**Evidence:**

- Manual ND-60.128.5 page 271, format `"@SET-TEMPORARY-FILE" file-name`.
- ndmonlib `src/support/mon_command_line.c` row `SET-TEMPORARY-FILE` (door `PROMPT`, handler `run_set_temporary_file`), the shared routine `mon_file_set_temporary` (also MON 233B), the close rule in `close_host_file`; tests `temporary_file`, `sintran_commands`.
- `commands.json`: 3 case(s), 1 difference(s) (a name with no type is :SYMB, the manual says :DATA); enabled yes.
- Lane 2: [set-temporary-file-lane2-2026-12-13.md](measurements/set-temporary-file-lane2-2026-12-13.md) (STF1, STF2, MOYR, MOYS, MOYV, MOYW) and [s85-command-lines-70b-lane2-2026-12-13.md](measurements/s85-command-lines-70b-lane2-2026-12-13.md) (a name in quotes makes the file); carve: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/mon-analysis/233B-SetTemporaryFile/README.md`.

## SET-NUMBER-OF-PRINT-COPIES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-NUMBER-OF-PRINT-COPIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `SET-NUMBER-OF-PRINT-COPIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 266.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## FORWARD-SPACE-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `FORWARD-SPACE-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@FORWARD-SPACE-PRINT" peripheral-file-name "," number-of-pages ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 148, format `"@FORWARD-SPACE-PRINT" peripheral-file-name "," number-of-pages ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## BACKSPACE-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `BACKSPACE-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@BACKSPACE-PRINT" peripheral-file-name "," number-of-pages "," number-of-lines` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 37, format `"@BACKSPACE-PRINT" peripheral-file-name "," number-of-pages "," number-of-lines`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-SPOOLING-CONDITIONS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-SPOOLING-CONDITIONS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DEFINE-SPOOLING-CONDITIONS" peripheral-file-name ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 78, format `"@DEFINE-SPOOLING-CONDITIONS" peripheral-file-name ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## STOP-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `STOP-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@STOP-PRINT" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 288, format `"@STOP-PRINT" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-PRINT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `START-PRINT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@START-PRINT" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 280, format `"@START-PRINT" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## MOVE-SPOOLING-QUEUE-ENTRY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `MOVE-SPOOLING-QUEUE-ENTRY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@MOVE-SPOOLING-QUEUE-ENTRY" peripheral-file-name "," file-name ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 202, format `"@MOVE-SPOOLING-QUEUE-ENTRY" peripheral-file-name "," file-name ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## REMOVE-FROM-SPOOLING-QUEUE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `REMOVE-FROM-SPOOLING-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@REMOVE-FROM-SPOOLING-QUEUE" peripheral-file-name "," file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 222, format `"@REMOVE-FROM-SPOOLING-QUEUE" peripheral-file-name "," file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-SPOOLING-FORM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-SPOOLING-FORM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `SET-SPOOLING-FORM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 270.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-SPOOLING-FORM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-SPOOLING-FORM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@LIST-SPOOLING-FORM" peripheral-file-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 185, format `"@LIST-SPOOLING-FORM" peripheral-file-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-RT-ACCOUNT

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Built in ndmonlib (`rt_account` in `src/support/mon_command_line.c`, test `command_line` `list_rt_commands`) from `docs/measurements/rt-accounting-2026-12-12.md` sections 2 and 5 (ACC2, ACC3): the question, the messages, no RTPROJ:DATA, one of 0 pages, a count of 0, a second parameter not read.
- Stops by name: "START-RT-ACCOUNT: RTPROJ:DATA shorter than its %u blocks (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "START-RT-ACCOUNT of %s, a name over 8 letters (not measured)" - measure that form on lane 2, then build it.
- Inside a MODE job with the parameter missing: not measured (ndmonlib BUGS M106).

**Evidence:**

- Manual ND-60.128.5 page 282, format `"@START-RT-ACCOUNT" rt-program`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## START-SERVERS

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `START-SERVERS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `START-SERVERS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## STOP-RT-ACCOUNT

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Built in ndmonlib (`rt_account` in `src/support/mon_command_line.c`, test `command_line` `list_rt_commands`) from `docs/measurements/rt-accounting-2026-12-12.md` sections 2 and 5 (ACC2, ACC3): the question, the messages, no RTPROJ:DATA, one of 0 pages, a count of 0, a second parameter not read.
- Stops by name: "STOP-RT-ACCOUNT: RTPROJ:DATA shorter than its %u blocks (not measured)" - measure that form on lane 2, then build it.
- Stops by name: "STOP-RT-ACCOUNT of %s, a name over 8 letters (not measured)" - measure that form on lane 2, then build it.
- Inside a MODE job with the parameter missing: not measured (ndmonlib BUGS M106).

**Evidence:**

- Manual ND-60.128.5 page 290, format `"@STOP-RT-ACCOUNT" rt-program`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-RT-ACCOUNT

**State:** partly done. Mark in HELP,,,: `RT`.

**To do:**

- Stops by name: "LIST-RT-ACCOUNT with entries in RTPROJ:DATA (not measured; BUGS.md M106)" - measure that form on lane 2, then build it.
- Stops by name: "LIST-RT-ACCOUNT: RTPROJ:DATA looked up gave %d (%s); only NO SUCH FILE NAME is measured" - measure that form on lane 2, then build it.
- Stops by name: "LIST-RT-ACCOUNT: the pages of RTPROJ:DATA: %s" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 179) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.
- Listed in [not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C3](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 179, format `"@LIST-RT-ACCOUNT"`.
- ndmonlib `src/support/mon_command_line.c` row `LIST-RT-ACCOUNT` (doors `PROMPT`, handler `run_list_rt_account`).
- `commands.json`: 1 case(s), 0 question(s), 1 refusal(s), 0 difference(s), 0 note(s); enabled yes.
- Case source: lane 2 bak corpus, as in ndmonlib test/unit/test_command_line.c command_class.
- Measurement pages that name it: [batch-and-initial-commands-lane2-2026-12-09.md](measurements/batch-and-initial-commands-lane2-2026-12-09.md), [list-rt-commands-2026-12-09.md](measurements/list-rt-commands-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-MAIN-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-MAIN-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-MAIN-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 264, format `"@SET-MAIN-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESERVE-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESERVE-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESERVE-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 227, format `"@RESERVE-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## UNRESERVE-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `UNRESERVE-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@UNRESERVE-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 305, format `"@UNRESERVE-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-DEFAULT-REMOTE-SYSTEM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-DEFAULT-REMOTE-SYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-DEFAULT-REMOTE-SYSTEM" system-name "," user-name "," password ","` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Listed in [not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.
- Listed in [sintranx src/docs/not-implemented-stops.md row C6](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands): read it, build what it names, delete the row part.

**Evidence:**

- Manual ND-60.128.5 page 257, format `"@SET-DEFAULT-REMOTE-SYSTEM" system-name "," user-name "," password ","`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [cosmos-user-commands-lane2-2026-12-09.md](measurements/cosmos-user-commands-lane2-2026-12-09.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESET-DEFAULT-REMOTE-SYSTEM

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESET-DEFAULT-REMOTE-SYSTEM: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESET-DEFAULT-REMOTE-SYSTEM"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 230, format `"@RESET-DEFAULT-REMOTE-SYSTEM"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RESERVE-OPEN-FILE-ENTRIES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RESERVE-OPEN-FILE-ENTRIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RESERVE-OPEN-FILE-ENTRIES" system-name "," access-id "," number-of-entries` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 229, format `"@RESERVE-OPEN-FILE-ENTRIES" system-name "," access-id "," number-of-entries`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RELEASE-OPEN-FILE-ENTRIES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RELEASE-OPEN-FILE-ENTRIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RELEASE-OPEN-FILE-ENTRIES"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 221, format `"@RELEASE-OPEN-FILE-ENTRIES"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RTRESERVE-OPEN-FILE-ENTRIES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RTRESERVE-OPEN-FILE-ENTRIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"RTRESERVE-OPEN-FILE-ENTRIES" system-name "," access-id "," number-of-entries` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 246, format `"RTRESERVE-OPEN-FILE-ENTRIES" system-name "," access-id "," number-of-entries`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## RTRELEASE-OPEN-FILE-ENTRIES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `RTRELEASE-OPEN-FILE-ENTRIES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@RTRELEASE-OPEN-FILE-ENTRIES"` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 245, format `"@RTRELEASE-OPEN-FILE-ENTRIES"`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CLEAR-DEFAULT-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CLEAR-DEFAULT-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLEAR-DEFAULT-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 49, format `"@CLEAR-DEFAULT-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CLEAR-MAIN-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `CLEAR-MAIN-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLEAR-MAIN-DIRECTORY" directory-name` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 51, format `"@CLEAR-MAIN-DIRECTORY" directory-name`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## UE-AUTOMATIC-LOGIN

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `UE-AUTOMATIC-LOGIN: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@UE-AUTOMATIC-LOGIN" all-terminals "," enable-disable [ "," terminal-number ]` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 303, format `"@UE-AUTOMATIC-LOGIN" all-terminals "," enable-disable [ "," terminal-number ]`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [fortran500-2026-12-02.md](measurements/fortran500-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## CLEAR-BATCH-QUEUE

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `CLEAR-BATCH-QUEUE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@CLEAR-BATCH-QUEUE" batch-process-number` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 48, format `"@CLEAR-BATCH-QUEUE" batch-process-number`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## GIVE-OBJECT-BLOCKS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `GIVE-OBJECT-BLOCKS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Not carried out: the @ prompt answers `GIVE-OBJECT-BLOCKS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 152.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## TAKE-OBJECT-BLOCKS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `TAKE-OBJECT-BLOCKS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@TAKE-OBJECT-BLOCKS" [ directory-name ":" ] user-name "," number-of-object-blocks` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 296, format `"@TAKE-OBJECT-BLOCKS" [ directory-name ":" ] user-name "," number-of-object-blocks`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-INITIAL-FRIEND-ACCESS

**State:** partly done. Mark in HELP,,,: `-`.

**To do:**

- Stops by name: "USERS.JSON could not be written (" - measure that form on lane 2, then build it.
- Compare every form, parameter, question and refusal in the manual (page 262) with lane 2; each one not yet in `commands.json` is measured with a command file under `tools/image/lane2-commands/` and added as a case.

**Evidence:**

- Manual ND-60.128.5 page 262, format `@SET-INITIAL-FRIEND-ACCESS <access>`.
- ndmonlib `src/support/mon_command_line.c` row `SET-INITIAL-FRIEND-ACCESS` (doors `PROMPT`, handler `run_set_initial_friend_access`); test `command_line` friends.
- `commands.json`: 4 case(s), as SYSTEM (ndmonlib 5289384: an empty access, then a new friend gets NONE); enabled yes. Passed in `sintran_commands` (the console test skips cases typed as SYSTEM).
- Differs from the manual (an empty access is NONE, not "no change"; sintranx matches real SINTRAN III): the differences list [sintran-commands-manual-differences.md](sintran-commands-manual-differences.md).
- Measurement pages that name it: [friends-2026-12-09.md](measurements/friends-2026-12-09.md) (FRA2), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md), [sintranx-user-sweep-2026-12-09.md](measurements/sintranx-user-sweep-2026-12-09.md).

## SET-INITIAL-FILE-ACCESS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-INITIAL-FILE-ACCESS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@SET-INITIAL-FILE-ACCESS" public-access "," friend-access "," own-access` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 261, format `"@SET-INITIAL-FILE-ACCESS" public-access "," friend-access "," own-access`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-MASS-STORAGE-UNITS

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-MASS-STORAGE-UNITS: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DELETE-MASS-STORAGE-UNIT" output-file` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 175, format `"@DELETE-MASS-STORAGE-UNIT" output-file`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DEFINE-MASS-STORAGE-UNIT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DEFINE-MASS-STORAGE-UNIT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `DEFINE-MASS-STORAGE-UNIT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 76.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## DELETE-MASS-STORAGE-UNIT

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `DELETE-MASS-STORAGE-UNIT: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format `"@DELETE-MASS-STORAGE-UNIT" device-name "," device-unit` with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Build it in ndmonlib (a row in `mon_command_line.c` with the prompt door), from the measurement only.
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual ND-60.128.5 page 85, format `"@DELETE-MASS-STORAGE-UNIT" device-name "," device-unit`.
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## UNLOCK-DIRECTORY

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `UNLOCK-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `UNLOCK-DIRECTORY: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-MASS-STORAGE-SIZE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-MASS-STORAGE-SIZE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `SET-MASS-STORAGE-SIZE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-DIRECTORY-UNAVAILABLE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-DIRECTORY-UNAVAILABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `SET-DIRECTORY-UNAVAILABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## SET-DIRECTORY-AVAILABLE

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `SET-DIRECTORY-AVAILABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `SET-DIRECTORY-AVAILABLE: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## LIST-ALL-OPEN-FILES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `LIST-ALL-OPEN-FILES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `LIST-ALL-OPEN-FILES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [log-in-out-2026-12-02.md](measurements/log-in-out-2026-12-02.md), [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## FILE-SYSTEM-ERROR-MESSAGES

**State:** not built. Mark in HELP,,,: `-`.

**To do:**

- Not carried out: the @ prompt answers `FILE-SYSTEM-ERROR-MESSAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `FILE-SYSTEM-ERROR-MESSAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).

## AUTOMATIC-ND5000-ERROR-MESSAGES

**State:** not built. Mark in HELP,,,: `SYSTEM`.

**To do:**

- Not carried out: the @ prompt answers `AUTOMATIC-ND5000-ERROR-MESSAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Measure on lane 2 first: a command file under `tools/image/lane2-commands/` run by `tools/image/lane2-commands.sh`, typing the manual's format with each parameter left out, wrong and right, as user SYSTEM and as a user of class 0; write the result in `docs/measurements/`.
- Not carried out: the @ prompt answers `AUTOMATIC-ND5000-ERROR-MESSAGES: not in sintranx yet` (no row in ndmonlib `src/support/mon_command_line.c`; sintranx `src/shell/shell.c`, [stops row C1](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md#commands)).
- Add cases to ndmonlib `test/commands/commands.json` (run by ndmonlib test `sintran_commands` and sintranx test `commands_console`) that fail before it is built.
- Differences from the manual go in the differences list `docs/sintran-commands-manual-differences.md`.

**Evidence:**

- Manual: no page found in the OCR copy (ndmonlib `test/commands/README.md`).
- `commands.json`: 0 case(s), 0 question(s), 0 refusal(s), 0 difference(s), 0 note(s); enabled no.
- Measurement pages that name it: [sintran-commands-2026-11-30.md](measurements/sintran-commands-2026-11-30.md).
