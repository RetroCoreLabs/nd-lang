# ndmonlib read for a native PLANC program - 2026-10-12

ndmonlib (`external/ndmonlib`, a submodule; the revision read is `f77cdbd3`, the same one the
sibling emulator nd500x carries) stands in for the SINTRAN III monitor. This is plan step 1 of
`PLAN.md`, "Monitor calls - one implementation for every target": every handler read once for
what it needs from the host or from the ND-500 emulator, and what a native program can give it.
The binding that came out of it is `src/planc/runtime/planc_mon_ndmon.c`.

"MC" is the manual SINTRAN III Monitor Calls (ND-860228.2, `Developer/MON/Monitor Calls.md` of
the NDInsight repository). "ND5 n" is a line of the ND-500 Reference Manual ND-05.009.4. The
"adapter" is the one file through which nd500x uses ndmonlib, `src/cpu/nd500_mon_sintran.c`.

## 0. How it was read

- **In full, as they are:** every file under `include/ndmon` (10), `src/core/mon_dispatch.c`,
  `mon_params.c`, `mon_log.c`, `src/support/mon_file_table.c`, `mon_clock.c`, `mon_config.c`,
  the handlers 0B, 1B, 2B, 3B, 4B, 11B and 32B, and the adapter of nd500x.
- **In full, with comments, blank lines and `mon_log` lines taken out by a script first:** the
  other 55 handlers that are not stubs, `src/support/mon_path.c` and `mon_terminal_state.c`.
  Every line of code was read; the comments of these files were not.
- **By a program, then by eye:** the 172 stub handlers. A script took comments, the routine's
  name and the texts of the log calls out of each file and grouped the files by what was left.
  There are 14 shapes, and all 14 are the same routine but for the number of log lines:
  log the parameters, `mon_set_error(ctx, -1)`, `return MON_ERROR`. The 14 shapes were read;
  one stub file (100B) was read as it is. Every stub includes `mon.h` and nothing else.
- **`src/core/mon_registry.c`** (2813 lines): the first 60 lines and a few registrations were
  read; the rest was taken apart by a script (number, name, handler, status) and the script's
  result checked against the library itself (section 1).
- **Not read:** `test/`, `tools/`, `docs/`, `metadata/` of ndmonlib.

## 1. The count

Counted from `mon_registry.c` and the files, not taken from the README:

| | |
|---|---|
| handler files in `src/handlers` | 238 |
| registrations in `mon_register_all_handlers` (21 `mon_register`, 217 `mon_register_ex`) | 238, no number twice, every one names a file that is there |
| status `VALIDATED` | 50 |
| status `IN_PROGRESS` | 31 |
| status `NOT_IMPLEMENTED` (stubs) | 157 |

The library says the same when asked at run time (`mon_get_total_count`,
`mon_count_by_status`); the unit test `tests/host/test_mon_binding.c` holds it to these four
numbers. The README's numbers (234, 45, 17, 172) were right until ndmonlib b623bfd
(2026-11-30), where 21B, 36B, 66B and 307B got handlers (in progress); counted again at
de96316, and again at c2bce3f (421B GetActiveSegment from stub to in progress at a11c971).
Counted again at f74abf0: 220B DirectOpen from stub to in progress (b55229d); four new
handlers in progress, 15B SETUP (1db9f06), 20B WCI and 25B SetPosition (87177b5), 42B
OpenFromBuffer (6077d9c); 65B ErrorMessage from stub to in progress (bf79280). The last five
are built for the ND-100 form only: from an ND-500 program, which is the form the host
runtime uses, each stops the program by name (`mon_request_halt`, "... from an ND-500 program
was not measured"), so on the host they never give an answer.

Counted again at 91382ed (2026-12-09, from ndmonlib's `metadata/mon_status.json`, which it
makes from the registry and which `test_mon_binding.c` holds to the run-time count): 242 calls,
24 `VALIDATED`, 84 `IN_PROGRESS`, 134 `NOT_IMPLEMENTED`. New: 260B UserControl, 343B
Configuration, 512B XMSGCallA, 513B XMSGCallB. ndmonlib 66cfed3 moved 27 calls from validated to
in progress, as its evidence stands (among them 1B, 2B, 50B, 117B, 120B, 504B); their code for
this host did not change with that. Stub to handler: 14B, 44B, 105B, 124B, 140B, 200B, 227B,
230B, 241B, 242B, 267B, 276B, 277B, 302B, 303B, 306B, 322B, 323B, 330B, 332B. Each of these
24 handler files was read for two things only: none uses the emulator's machine (the host
gives none), and each stops the program by name (`mon_request_halt`) on a form it does not
carry out, 512B and 513B excepted, which go through ndmonlib's XMSG kernel. Their answers were
not held against SINTRAN III here. The rows of section 4 for these calls still say what they
said before this count.

The dispatcher never calls a stub: for status `NOT_IMPLEMENTED` it sets K through the callback,
sets `break_requested` and returns (`mon_dispatch.c` 173-226).

## 2. Start-up and shut-down

### 2.1 Every start-up, configuration and clean-up function

| Function | State it sets up | Read by | A monitor call before it |
|---|---|---|---|
| `mon_init` (`mon_dispatch.c` 35) | clears the table of handlers (512 pointers) and fills it (234 blocks from `malloc`); reads the environment variable `ND500X_PIN_CLOCK` and pins the clock; calls `mon_file_table_init` and `mon_file_table_register_cleanup`; opens `(SCRATCH)SCRATCH64:DATA` as file 100B unless that was switched off | `mon_dispatch` and the `mon_get_...` questions | the table is all NULL (static): every call is "unimplemented" - K set, `break_requested`, no crash. Names are NULL |
| `mon_shutdown` (80) | frees the 234 blocks. Closes no file | - | - |
| `mon_file_table_init` (`mon_file_table.c` 92) | zeroes the reservation table and the table of open files **without closing anything**; keeps the console pointer | every file and reservation call | the tables are static and zero: no file is open, nothing reserved - the same as after it |
| `mon_file_table_reset` (99) | `fclose` on every open file, then `mon_file_table_init`. No length is applied, no scratch file deleted | | |
| `mon_file_table_register_cleanup` (1739) | `atexit`: `mon_close_all_scratch_files`, then `mon_file_table_reset` | the C library at exit | files stay open until the process ends; scratch files stay on the disk |
| `mon_file_table_close_all_for_exit(ctx)` (151) | every open file: segment written back if `ctx` has the callback, length applied (73B or sequential write), closed. Scratch files are closed but **not** deleted. Reservations cleared | 0B, 43B with -1 or -2 | |
| `mon_close_all_scratch_files` (1818) | closes and deletes scratch files (kept when `ND500X_KEEP_SCRATCH` is set) | | |
| `mon_file_table_set_console` (1118) | the pointer to the `ConsoleIO` in use | 1B, 2B, 22B, 24B, 32B, 35B, 162B, 503B, 504B, 511B | NULL: output falls back to `putchar` on standard output; 1B answers error 3 (end of file); 503B reads nothing and asks to wait |
| `mon_install_stdio_console` (1555) | puts the host terminal into raw mode, registers `atexit` and signal handlers, sets the console to ndmonlib's own standard input/output console | as above | |
| `mon_queue_console_input`, `mon_clear_console_queue` | a console fed from a 1 MB queue, for tests; installs itself | as above; 313B reads the queue directly | |
| `mon_set_command_buffer`, `mon_reset_command_buffer_pos` (1656) | the text of logical device 0 (static, 255 bytes) and the read position | 1B and 503B with device 0; written by 12B | the buffer is empty: the first read gives a carriage return, the next asks to wait |
| `mon_terminal_state_init`, `mon_terminal_state_reset` (`mon_terminal_state.c` 96, 101) | zeroes the settings of 128 terminals (break and echo strategy, tables, escape, type, mode) | 1B, 3B, 4B, 16B, 17B, 52B, 71B, 72B, 300B, 301B, 336B, 405B, 503B, 511B | static and zero, and zero means "the SINTRAN default" everywhere (a flag `initialized` in each entry): nothing goes wrong |
| `mon_config_set_sintran_root`, `..._current_user`, `..._auto_scratch_64`, `mon_config_reset` | three static settings; defaults `.`, `GUEST`, on | every call that turns a file name into a host path (50B, 221B, 256B); `mon_init` (scratch) | the defaults |
| `mon_clock_set_deterministic`, `mon_clock_clear_deterministic` | a fixed clock | 113B, 114B, 142B, the dates of 41B and 50B | the host clock |
| `mon_clock_reset_session` (and `mon_reset_session_time` in the file of 114B) | time 0 of 114B | 114B | set at the first use of 114B |
| `mon_log_enable`, `mon_log_set_level`, `mon_log_set_callback` | the log: off by default, to standard error | everything | no log |
| `mon_set_unimpl_behavior`, `mon_set_inprogress_behavior` | what the dispatcher asks for on a stub (default: break) and on an in-progress handler (default: go on) | `mon_dispatch` | the defaults |
| `mon_set_execute_command` | the callback of 317B | 317B | NULL: 317B says "done" and does nothing |

**The order that matters, and why:**

1. the three `mon_config_...` settings before `mon_init` - it reads the scratch setting and
   needs root and user to open the scratch file;
2. `mon_init` before the first `mon_dispatch` - else every call is "unimplemented";
3. `mon_init` only once while files are open - a second one zeroes the table of open files
   without closing them and loses the 234 blocks of the first;
4. the console before the first call that reads or writes a terminal; it may be set before or
   after `mon_init` (the pointer is kept);
5. the command buffer before the program reads device 0;
6. at the end `mon_close_all_scratch_files` before `mon_file_table_close_all_for_exit`: the
   second one closes scratch files too and then nobody deletes them.

### 2.2 What nd500x does (checked line by line)

Start, `src/frontend/nd500x/nd500x.c`, function `main`:

1. 253-254 (ini file) and 407-412 (options): `mon_config_set_sintran_root`,
   `mon_config_set_current_user`, `mon_config_set_auto_scratch_64(0)`.
2. 508 `nd500_machine_init` -> `src/machine/io.c` 155 `nd500_mon_files_init` -> the adapter ->
   `mon_file_table_init`.
3. 514 `mon_init`.
4. 518 `mon_set_command_buffer(args)` when `--args` was given.
5. 670 and 821 `mon_install_stdio_console`; 814 `mon_config_set_current_user("SYSTEM")` when no
   user was set. Then the shell, `nd500x_shell.c`: `mon_set_command_buffer` before each program
   (516, 683, 818), the console for telnet or a MODE file (827, 828, 1375, 1401), the user at
   log-in (983, 992), `mon_set_execute_command` (1459), the log (1465).

End: nd500x never calls `mon_shutdown` (no call in `src`). `nd500_machine_free` (`io.c` 189)
calls `nd500_mon_files_reset` (229) -> `mon_file_table_reset`; the `atexit` handler of
`mon_init` does the rest. Leaving `mon_shutdown` out costs nothing but 234 small blocks that
are still held when the process ends.

nd500x never calls `mon_terminal_state_init` either. The coordinator's note asked whether line
102 of `mon_terminal_state.c` sets the state up when first needed: it does not - line 102 is
`mon_terminal_state_reset` calling `mon_terminal_state_init`, and nothing calls either. The
table is a zero static, and the code reads zero as the default. The call is only needed when
the library is started a second time in one process.

Everything else in the coordinator's list of nd500x's order was found as said. One thing it
left out: `mon_init` also calls `mon_file_table_init` itself and opens the scratch file.

### 2.3 What a native program does: `planc_mon_start` and `planc_mon_stop`

One place, `src/planc/runtime/planc_mon_ndmon.c`, in this order (the nd500x step it mirrors in brackets):

| Step | Call | Why here |
|---|---|---|
| 1 | `mon_config_set_sintran_root`, `..._current_user`, `..._auto_scratch_64` from `PLANC_SINTRAN_ROOT`, `PLANC_SINTRAN_USER`, `PLANC_SCRATCH_FILE` | before `mon_init` (nd500x 1) |
| 2 | `mon_log_set_level`, `mon_log_enable` from `PLANC_MON_LOG` | so that `mon_init` is logged too (nd500x: shell 1465) |
| 3 | `mon_set_unimpl_behavior(BREAK)`, `mon_set_inprogress_behavior(CONTINUE)` | global; a second start must not inherit another setting |
| 4 | `mon_init` | (nd500x 3; nd500x 2 is inside it) |
| 5 | `mon_terminal_state_init` | `mon_init` does not do it; needed for a second start |
| 6 | `mon_file_table_set_console` with the binding's own console | (nd500x 5); not `mon_install_stdio_console`, which puts the terminal into raw mode and writes around the runtime's terminal code |
| 7 | `mon_set_command_buffer` from `PLANC_COMMAND_LINE` | (nd500x 4) |
| 8 | `mon_clock_reset_session` | time 0 of 11B and 114B is the start of the program |
| 9 | `atexit(planc_mon_stop)`, once | after `mon_init`, so that it runs before ndmonlib's own handler |

Not needed by a native program: `mon_file_table_init` on its own (inside `mon_init`),
`mon_install_stdio_console`, `mon_queue_console_input`, `mon_set_execute_command`,
`mon_clock_set_deterministic` (ndmonlib reads `ND500X_PIN_CLOCK` itself), `mon_config_reset`.

`planc_mon_stop`: `mon_close_all_scratch_files`, `mon_file_table_close_all_for_exit(NULL)`,
`mon_file_table_set_console(NULL)`, `mon_shutdown`.

`planc_start` reaches `planc_mon_start` through `planc_clock_start` (`src/planc/runtime/planc_lib.c`), the
call it already made for the old clock; `planc_core.c` was not changed. A monitor call before
the start or after the stop ends the program with a message (tested). A second start while
running does nothing (tested): doing `mon_init` again would drop the open files. A start after
a stop begins from nothing (tested). The stop runs from `atexit`: at the end of the main
program, at monitor call 0, at `planc_stop`. It does not run after `abort` or a signal.

## 3. Core and support: what depends on the host or the emulator

| Where | What | For a native program |
|---|---|---|
| `mon_params.c` | every parameter helper goes through the callbacks; nothing reads program memory through a host pointer | good |
| `mon_params.c` `mon_read_param_dword`, `mon_write_param_dword`; `mon_log.c` | a 64-bit value is two words, **the low word first**. Each word is high byte first (the callback's business). ND-500 memory is high first throughout | not host dependent, but probably not what the ND-500 does; used by 263B only. Not checked against a manual (D11) |
| `mon_file_table.c` `object_entry_to_buffer`, `..._from_buffer` | the 64-byte object entry is built byte by byte, high byte first, from a host struct that never reaches program memory | good |
| the struct `ObjectEntry`, `OpenFileEntry` | host types and a `FILE*`, kept in the library's own tables | never in program memory: good |
| the callbacks `read_phys_...`, `write_phys_...` | declared for the emulator's front-end call; **no handler uses them** | the binding gives four that stop the program |
| `ctx->cpu`, `ctx->machine` | handed back to the callbacks as they are. 11B tests `ctx->cpu` for NULL; 317B, 412B, 422B hand `machine` to their callbacks | the binding gives a pointer to nothing for `cpu`; the three calls are refused |
| `ctx->return_address`, `instruction_address` | the log, and 30B (stores it into the RT description) | 0; 30B is refused |
| segment callbacks | 43B, 412B, 413B, 422B and the close-all test them for NULL before use | left NULL |
| POSIX only | `clock_gettime(CLOCK_MONOTONIC)`, `ftruncate`, `fileno`, `unlink`, `access`, `opendir`, `stat`, `mkdir`, `strcasecmp`, `localtime_r`; raw terminal mode (`termios`, `select`) with a Windows twin in `mon_file_table.c` | builds with GCC on Linux and with MinGW GCC (w64devkit); needs the compiler's extensions on (N6) |
| global state | everything is static: the table of handlers, 64 open files, 2048 reservations, 128 terminals, the command buffer, the clock, the log, two console buffers of 1 MB each | one program in one process: fine. It costs 2 MB of zero storage in every native program |
| host byte order | no use of byte order macros, no cast of a buffer to a wider host type was found in any file read | good |
| host integer width | file positions go through host `long` (`fseek`, `ftell`); a file above 2 GB cannot be handled where `long` is 32 bits (Windows). SINTRAN's own limit is 32 bits | good enough |
| environment variables | `ND500X_PIN_CLOCK`, `ND500X_KEEP_SCRATCH`, `ND500X_TERMINAL_TYPE`, and four for dumps: `ND500X_OUTST_DUMP`, `ND500X_UECOM_DUMP`, `ND500X_DVINST_DUMP`, `ND500X_DVIO_DUMP` | they work in a native program too; the names are the emulator's (N5) |
| terminal | the break key: the byte 33B from the console ends the program unless 71B switched it off (1B, 503B) | a native program reading a file that holds the byte 33B from standard input is ended; this is what an ND terminal does |

## 4. Handler by handler

"#MON_P: operands, way" is how the real library routine hands the call on (section 5): S a
single value, T a text, A an array; the way is the byte of its second table (high four bits:
which parameters go to the monitor; 08H: the result comes back in W1; 7xH: the routine gives
error 76B itself and never calls the monitor).

| Call | File `src/handlers/mon_...` | Status in the registry | #MON_P: operands, way | What it needs from the host | Can a native program give it | What happens |
|---|---|---|---|---|---|---|
| 0B LEAVE | `0B_ExitFromProgram.c` | validated | SSSSSS, 00H | the table of open files (closes them all); the halt flag | yes | runs; the program ends with exit status 0 |
| 1B INBT | `1B_InByte.c` | validated | SSSSSS, 20H | the console for devices 0-77B and terminals, the command buffer for device 0, C `FILE` for open files, the terminal's escape setting | yes | runs; end of input stops the program with a message. Finding D6: end of a file gives the byte 0 and no error |
| 2B OUTBT | `2B_OutByte.c` | validated | SSSSSS, 20H | the console, C `FILE` for open files | yes | runs. Finding D5: every device 0-77B is the one console |
| 3B ECHOM | `3B_SetEcho.c` | validated | SSSSSS, 30H | terminal settings (static table); reads the 128-bit table with the raw word callback at the operand address | yes | runs (settings are kept; only 503B and 511B use them) |
| 4B BRKM | `4B_SetBreak.c` | validated | SSSSSS, 40H | as 3B | yes | runs |
| 5B RDISK | `5B_ReadScratchFile.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 6B WDISK | `6B_WriteScratchFile.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 7B RPAGE | `7B_ReadBlock.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 10B WPAGE | `10B_WriteBlock.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 11B TIME | `11B_GetBasicTime.c` | validated | SSSSSS, 08H | `ctx->cpu` not NULL and the callback `get_instruction_count`; the time is count / 40000 | no instruction counter; time yes | runs: the binding gives time dressed as a count (section 5.3, N1) |
| 12B SETCM | `12B_SetCommandBuffer.c` | validated | T, 10H | the command buffer (static, 256 bytes) | yes | runs |
| 13B CIBUF | `13B_ClearInBuffer.c` | validated | SSSSSS, 10H | nothing: it does nothing and says it went well | yes | runs. Finding D7: no input is thrown away |
| 14B COBUF | `14B_ClearOutBuffer.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 16B MGTTY | `16B_GetTerminalType.c` | validated | SSSSSS, 20H | terminal settings; environment variable `ND500X_TERMINAL_TYPE`; type 6 when nothing is set | yes | runs. The 6 is ndmonlib's choice, not a SINTRAN fact |
| 17B MSTTY | `17B_SetTerminalType.c` | validated | SSSSSS, 20H | terminal settings | yes | runs |
| 21B M8INB | `21B_InUpTo8Bytes.c` | stub | SSA, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 22B M8OUT | `22B_OutUpTo8Bytes.c` | in progress | SA, 20H | the console; reads 8 bytes with the raw byte callback at the operand address, stops at a byte 0 | yes | REFUSED: parameter form not settled (section 6) |
| 23B B8INB | `23B_In8Bytes.c` | stub | SSA, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 24B B8OUT | `24B_Out8Bytes.c` | in progress | SA, 20H | the console or a C `FILE`; reads 8 bytes with the raw byte callback | yes | REFUSED: parameter form not settled (section 6) |
| 26B LASTC | `26B_GetLastByte.c` | stub | SSSSSS, 18H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 27B RTDSC | `27B_GetRTDescr.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 30B GETRT | `30B_GetOwnRTAddress.c` | validated | SSSSSS, 08H | writes 26 words at address F8001000H (segment 37B) with the raw word callback; `ctx->return_address`; a static flag | no: no segment 37B, no RT description | REFUSED: cannot be given |
| 31B EXIOX | `31B_IOInstruction.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 32B MSG | `32B_OutMessage.c` | validated | T, 10H | the console; the text as count + address | yes | runs (probe BE29) |
| 33B ALTON | `33B_AltPageTable.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 34B ALTOFF | `34B_NormalPageTable.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 35B IOUT | `35B_OutNumber.c` | in progress | SSSSSS, 20H | the console; C `sprintf`; takes the number as a host `int16_t` (the manual gives that range) | yes | runs |
| 36B NOWT | `36B_NoWaitSwitch.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 37B AIRDW | `37B_ReadADChannel.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 40B SPCLO | `40B_CloseSpoolingFile.c` | stub | STSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 41B ROBJE | `41B_ReadObjectEntry.c` | validated | SSSSSS, 20H | the table of open files; writes 64 bytes one by one, built high byte first by `object_entry_to_buffer` | yes | runs; names of devices (TERMINAL, INPUT ...) are ndmonlib's own |
| 43B CLOSE | `43B_CloseFile.c` | validated | SSSSSS, 10H | the table of open files; `ftruncate`, `unlink`; the segment callbacks if they are there | yes (callbacks are NULL and tested) | runs |
| 44B RUSER | `44B_GetUserEntry.c` | stub | TS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 45B GTYPR | `45B_GetTypeRing.c` | validated | SSSSSS, 40H | the table of open files | yes | runs |
| 50B OPEN | `50B_OpenFile.c` | validated | SSTT, 40H | the table of open files, the SINTRAN root and user, `fopen`, `stat`, `opendir` (short names), `mkdir` | yes | runs (unit test). Finding D8: a shift overflows an `int` when a file date is packed |
| 52B TERMO | `52B_TerminalMode.c` | validated | SSSSSS, 20H | terminal settings (stored, never used) | yes | runs |
| 53B RSEGM | `53B_GetSegmentEntry.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 54B MDLFI | `54B_DeleteFile.c` | validated | T, 10H | `fopen`, `remove`; the path is made by `mon_build_host_path`, NOT from root and user | yes | runs. Finding D9: the file is looked for in the current directory, with `.dat` added when the name has no type |
| 55B RSQPE | `55B_GetSpoolingEntry.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 56B PASET | `56B_SetUserParam.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 57B PAGET | `57B_GetUserParam.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 61B FIXC5 | `61B_MemoryAllocation.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 62B RMAX | `62B_GetBytesInFile.c` | validated | SSSSSS, 20H | the table of open files; `ftell`/`fseek` with host `long` | yes | runs |
| 63B B41NW | `63B_In4x2Bytes.c` | stub | SSA, A0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 64B ERMSG | `64B_WarningMessage.c` | validated | SSSSSS, 10H | writes a line to host standard error | yes | runs; the text is ndmonlib's, not SINTRAN's |
| 65B QERMS | `65B_ErrorMessage.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 66B ISIZE | `66B_InBufferSpace.c` | stub | SSSSSS, 18H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 67B OSIZE | `67B_OutBufferSpace.c` | in progress | SSSSSS, 18H | nothing: always 2048 | yes | runs; the 2048 is a fixed value |
| 70B COMMND | `70B_CallCommand.c` | stub | T, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 71B DESCF | `71B_DisableEscape.c` | in progress | SSSSSS, 10H | terminal settings | yes | runs |
| 72B EESCF | `72B_EnableEscape.c` | in progress | SSSSSS, 10H | terminal settings | yes | runs |
| 73B SMAX | `73B_SetMaxBytes.c` | validated | SSSSSS, 20H | the table of open files | yes | runs |
| 74B SETBT | `74B_SetStartByte.c` | validated | SSSSSS, 20H | the table of open files; `fseek` with host `long` | yes | runs |
| 75B REABT | `75B_GetStartByte.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 76B SETBS | `76B_SetBlockSize.c` | validated | SSSSSS, 20H | the table of open files | yes | runs |
| 77B SETBL | `77B_SetStartBlock.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 100B RT | `100B_StartRTProgram.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 101B SET | `101B_DelayStart.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 102B ABSET | `102B_StartupTime.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 103B INTV | `103B_StartupInterval.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 104B HOLD | `104B_SuspendProgram.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 105B ABORT | `105B_StopRTProgram.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 106B CONCT | `106B_StartOnInterrupt.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 107B DSCNT | `107B_NoInterruptStart.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 110B PRIOR | `110B_SetRTPriority.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 111B UPDAT | `111B_SetClock.c` | stub | SSSSSS, 50H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 112B CLADJ | `112B_AdjustClock.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 113B CLOCK | `113B_GetCurrentTime.c` | validated | SSSSSS, 10H | the host clock through `mon_clock`; writes 7 words with the raw word callback at the operand address | yes | runs; local time of the host |
| 114B TUSED | `114B_GetTimeUsed.c` | validated | SSSSSS, 08H | `clock_gettime(CLOCK_MONOTONIC)` (POSIX) | yes | runs; real time since the start, not processor time |
| 115B FIX | `115B_FixScattered.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 116B UNFIX | `116B_UnfixSegment.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 117B RFILE | `117B_ReadFromFile.c` | validated | SSSSSS, 50H | the table of open files; `malloc`, `fread`, `fseek` with host `long`; writes with the raw byte callback | yes | runs |
| 120B WFILE | `120B_WriteToFile.c` | validated | SSSSSS, 50H | as 117B, `fwrite` | yes | runs |
| 121B WAITF | `121B_AwaitFileTransfer.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 122B RESRV | `122B_ReserveResource.c` | validated | SSSSSS, 38H | the reservation table (static) | yes | REFUSED: parameter form not settled (section 6) |
| 123B RELES | `123B_ReleaseResource.c` | validated | SSSSSS, 20H | the reservation table | yes | runs |
| 124B PRSRV | `124B_ForceReserve.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 125B PRLRS | `125B_ForceRelease.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 126B DSET | `126B_ExactDelayStart.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 127B DABST | `127B_ExactStartup.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 130B DINTV | `130B_ExactInterval.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 131B ABSTR | `131B_DataTransfer.c` | stub | SSSSSS, 50H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 132B MCALL | `132B_JumpToSegment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 133B MEXIT | `133B_ExitFromSegment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 134B RTEXT | `134B_ExitRTProgram.c` | stub | SSSSSS, 00H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 135B RTWT | `135B_WaitForRestart.c` | stub | SSSSSS, 00H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 136B RTON | `136B_EnableRTStart.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 137B RTOFF | `137B_DisableRTStart.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 140B WHDEV | `140B_ReservationInfo.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 141B IOSET | `141B_DeviceControl.c` | stub | SSSSSS, 48H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 142B ERMON | `142B_ToErrorDevice.c` | validated | SSSSSS, 20H | writes a line to host standard error; the host clock | yes | runs |
| 143B RSIO | `143B_ExecutionInfo.c` | validated | SSSSSS, 40H | nothing: four fixed values (mode 0, input 1, output 1, user index 401B) | yes | runs; fixed values |
| 144B MAGTP | `144B_DeviceFunction.c` | in progress | SSSSSS, 50H | the table of open files; `malloc`, `fread` | yes | runs; every function but 0 does nothing and says it went well |
| 146B IPRIV | `146B_PrivInstruction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 147B CAMAC | `147B_CAMACFunction.c` | stub | SSSSSS, 60H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 150B GL | `150B_CAMACGLRegister.c` | stub | SSSSSS, 88H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 151B GRTDA | `151B_GetRTAddress.c` | stub | TS, 18H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 152B GRTNA | `152B_GetRTName.c` | stub | SA, C0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 153B IOXN | `153B_CAMACIOInstruction.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 154B ASSIG | `154B_AssignCAMACLAM.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 155B GRAPH | `155B_GraphicFunction.c` | stub | SSSSSS, 50H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 157B ENTSG | `157B_SegmentToPageTable.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 160B FIXC | `160B_FixContiguous.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 161B INSTR | `161B_InString.c` | stub | SASSS, 48H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 162B OUTST | `162B_OutString.c` | in progress | SASS, 98H | the console; reads count + address with the raw byte callback when it gets two parameters; environment variable `ND500X_OUTST_DUMP` | yes | REFUSED: parameter form not settled (section 6) |
| 164B WSEG | `164B_SaveSegment.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 165B DIW | `165B_GetInRegisters.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 167B REENT | `167B_AttachSegment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 170B US0 | `170B_UserDef0.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 171B US1 | `171B_UserDef1.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 172B US2 | `172B_UserDef2.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 173B US3 | `173B_UserDef3.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 174B US4 | `174B_UserDef4.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 175B US5 | `175B_UserDef5.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 176B US6 | `176B_UserDef6.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 177B US7 | `177B_UserDef7.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 200B XMSG | `200B_XMSGFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 201B MHDLC | `201B_HDLCfunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 206B EDTRM | `206B_TerminationHandling.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 207B RERRP | `207B_GetErrorInfo.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 212B SREEN | `212B_ReentrantSegment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 213B MUIDI | `213B_GetDirUserIndexes.c` | stub | TSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 214B GUSNA | `214B_GetUserName.c` | in progress | ASSS, D0H | the configured user name; writes 16 bytes with the raw byte callback at operand 1 | yes | REFUSED: parameter form not settled (section 6) |
| 215B DROBJ | `215B_GetObjectEntry.c` | stub | SSSSS, E0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 216B DWOBJ | `216B_SetObjectEntry.c` | stub | SSSSS, E0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 217B GUIOI | `217B_GetAllFileIndexes.c` | stub | SSSSSA, E0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 220B DOPEN | `220B_DirectOpen.c` | stub | SSTT, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 221B CRALF | `221B_CreateFile.c` | validated | TSS, 30H | SINTRAN root and user, `fopen`, `unlink`, `fseek` | yes | runs |
| 222B GBSIZ | `222B_GetAddressArea.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 227B MSDAE | `227B_SetEscLocalChars.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 230B MGDAE | `230B_GetEscLocalChars.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 231B EXPFI | `231B_ExpandFile.c` | stub | TS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 232B MRNFI | `232B_RenameFile.c` | stub | TT, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 233B STEFI | `233B_SetTemporaryFile.c` | stub | T, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 234B SPEFI | `234B_SetPeripheralName.c` | stub | TS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 235B SCROP | `235B_ScratchOpen.c` | stub | SSTT, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 236B SPERD | `236B_SetPermanentOpen.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 237B SFACC | `237B_SetFileAccess.c` | stub | TTTT, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 240B APSPE | `240B_AppendSpooling.c` | stub | TTST, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 241B SUSCN | `241B_NewUser.c` | stub | TTTS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 242B RUSCN | `242B_OldUser.c` | stub | SSSSSS, 00H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 243B FDINA | `243B_GetDirNameIndex.c` | stub | TSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 244B GDIEN | `244B_GetDirEntry.c` | stub | SSSS, D0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 245B GNAEN | `245B_GetNameEntry.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 246B REDIR | `246B_ReserveDir.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 247B RLDIR | `247B_ReleaseDir.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 250B FDFDI | `250B_GetDefaultDir.c` | stub | TSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 251B COPAG | `251B_CopyPage.c` | stub | as they are, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 252B BCLOS | `252B_BackupClose.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 253B CRALN | `253B_NewFileVersion.c` | stub | TSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 254B GERDV | `254B_GetErrorDevice.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 255B PIOCM | `255B_PIOCFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 256B DEABF | `256B_FullFileName.c` | validated | TAT, 30H | SINTRAN root and user, `access`; makes the directory name `PACK-ONE` up | yes | runs; `PACK-ONE` and version `;1` are ndmonlib's own |
| 257B FOPEN | `257B_OpenFileInfo.c` | in progress | TTSSS, 50H | the table of open files; reads count + address with the raw callbacks | yes | runs. Finding D10: it clears the error flag and then sets K |
| 262B CPUST | `262B_GetSystemInfo.c` | validated | SSSSSS, 20H | nothing: 24 fixed bytes (an ND-5800, SINTRAN L, 1990) | yes | runs; fixed values of an emulated machine |
| 263B GDEVT | `263B_GetDeviceType.c` | in progress | SSSSSS, 40H | nothing but the device classes; writes a 64-bit value low word first (`mon_write_param_dword`) | yes | runs. Finding D11 |
| 267B TMOUT | `267B_TimeOut.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 270B RDPAG | `270B_ReadDiskPage.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 271B WDPAG | `271B_WriteDiskPage.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 272B DELPG | `272B_DeletePage.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 273B MGFIL | `273B_GetFileName.c` | stub | SSSAS, E0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 274B FOBJN | `274B_GetFileIndexes.c` | stub | TTSSSS, 60H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 275B STRFI | `275B_SetTerminalName.c` | stub | T, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 276B ELOFU | `276B_EnableLocal.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 277B DLOFU | `277B_DisableLocal.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 300B EUSEL | `300B_SetEscapeHandling.c` | in progress | SSSSSS, 70H | terminal settings | yes | never reached from PLANC: #MON_P gives error 76B itself |
| 301B DUSEL | `301B_StopEscapeHandling.c` | in progress | SSSSSS, 70H | terminal settings | yes | never reached from PLANC: #MON_P gives error 76B itself |
| 302B ELON | `302B_OnEscLocalFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 303B ELOFF | `303B_OffEscLocalFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 306B GTMOD | `306B_GetTerminalMode.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 307B TNOWAI | `307B_TerminalNoWait.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 310B TBIN8 | `310B_In8AndFlag.c` | stub | SSA, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 311B WDIEN | `311B_WriteDirEntry.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 312B MOINF | `312B_CheckMonCall.c` | validated | SSSSSS, 20H | nothing: a table of 256 addresses of one real SINTRAN L monitor | yes | runs; the answer says what SINTRAN L had, not what this runtime has |
| 313B IBRISZ | `313B_InBufferState.c` | in progress | SSSSSS, A8H | the queue of the test console (`mon_get_console_input_remaining`), not the console in use | no: with a real console the answer is always 0 | REFUSED: parameter form not settled (section 6) |
| 314B SRUSI | `314B_DefaultRemoteSystem.c` | stub | TTTT, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 315B MLAMU | `315B_LAMUFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 316B SRLMO | `316B_SetRemoteAccess.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 317B UECOM | `317B_ExecuteCommand.c` | validated | T, 10H | a callback into the emulator's shell (`mon_set_execute_command`), `ctx->cpu`, `ctx->machine`; environment variable `ND500X_UECOM_DUMP` | no: no command processor | REFUSED: cannot be given |
| 320B UELOG | `320B_UELogin.c` | validated | SSSSSS, 70H | nothing: does nothing and says it went well | yes | never reached from PLANC: #MON_P gives error 76B itself |
| 321B UEADM | `321B_UEAdministrator.c` | validated | SSSSSS, 70H | nothing: sets W1 to 0 | yes | never reached from PLANC: #MON_P gives error 76B itself |
| 322B GSGNO | `322B_GetSegmentNo.c` | stub | TS, 18H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 323B SPLRE | `323B_SegmentOverlay.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 324B OCTIO | `324B_OctobusFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 325B MBECH | `325B_BatchModeEcho.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 326B MLOGI | `326B_LogInStart.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 327B FSMTY | `327B_FileSystemFunction.c` | validated | SSAS, C0H | the table of open files | yes | REFUSED: parameter form not settled for function 3 (section 6) |
| 330B TERST | `330B_TerminalStatus.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 332B TREPP | `332B_TerminalLineInfo.c` | stub | SSSSSS, 28H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 333B UDMA | `333B_DMAFunction.c` | stub | SSSSSS, B0H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 334B GETXM | `334B_GetErrorMessage.c` | stub | SA, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 335B EXABS | `335B_TransferData.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 336B IOMTY | `336B_Terminal.c` | in progress | SSSSSS, 40H | terminal settings; reads and writes words byte by byte, high byte first | yes | runs; only function 12B is there |
| 337B SPCHG | `337B_ChangeSegment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 340B RSREC | `340B_ReadSystemRecord.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 341B SGMTY | `341B_SegmentFunction.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 400B MACROE | `400B_ErrorReturn.c` | stub | SSSSSS, 00H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 401B DISASS | `401B_DisAssemble.c` | stub | SAS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 402B RFLAG | `402B_GetInputFlags.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 403B WFLAG | `403B_SetOutputFlags.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 404B IOFIX | `404B_FixIOArea.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 405B USTRK | `405B_SwitchUserBreak.c` | in progress | SSSSSS, 20H | terminal settings (the address is stored, never used) | yes | runs; a break key never reaches the program |
| 406B RWRTC | `406B_AccessRTCommon.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 410B FIXMEM | `410B_FixInMemory.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 411B UNFIXM | `411B_MemoryUnfix.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 412B FSCNT | `412B_FileAsSegment.c` | validated | SSSSSS, 40H | the callback `connect_file_as_segment`, `ctx->machine` | no: no segments | REFUSED: cannot be given |
| 413B FSCDNT | `413B_FileNotAsSegment.c` | validated | SSSSSS, 20H | the callbacks `writeback_file_segment`, `release_file_segment` | no: no segments | REFUSED: cannot be given |
| 414B BCNAF | `414B_BCNAFCAMAC.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 415B BCNAF1 | `415B_BCNAF1CAMAC.c` | stub | SSSSSS, 40H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 416B WSEGN | `416B_SaveND500Segment.c` | validated | SSSSSS, 30H | the table of open files (flushes files mapped as segments) | no: no segments | REFUSED: cannot be given |
| 417B MXPISG | `417B_MaxPagesInMemory.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 420B GRBLK | `420B_GetUserRegisters.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 421B GASGM | `421B_GetActiveSegment.c` | in progress | SSSSSS, 10H | the running domain the front end names (`mon_config_set_domain`); writes the 2048-byte buffer | no: the host runtime names no domain | STOP: the program is stopped by name (no running domain set) |
| 422B GSWSP | `422B_GetScratchSegment.c` | validated | SSSSSS, 30H | the callback `allocate_segment`, `ctx->machine` | no: no segments | REFUSED: cannot be given |
| 423B CAPCOP | `423B_CopyCapability.c` | stub | SSSSSS, 60H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 424B CAPCLE | `424B_ClearCapability.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 425B SPRNAM | `425B_SetProcessName.c` | stub | T, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 426B GPRNAM | `426B_GetProcessNo.c` | stub | TS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 427B GPRNME | `427B_GetOwnProcessInfo.c` | stub | AS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 430B ADR100 | `430B_TranslateAddress.c` | stub | SSSSSS, 20H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 431B MWAITF | `431B_AwaitTransfer.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 435B PRT | `435B_ForceTrap.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 436B 5PASET | `436B_SetND500Param.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 437B 5PAGET | `437B_GetND500Param.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 440B AT5SGM | `440B_Attach500Segment.c` | stub | SSSSSS, 70H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | #MON_P gives error 76B itself |
| 500B STARTP | `500B_StartProcess.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 501B STOPPR | `501B_StopProcess.c` | stub | SSSSSS, 00H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 502B SWITCHP | `502B_SwitchProcess.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 503B DVINST | `503B_InputString.c` | validated | as they are, 70H | the console, the command buffer, C `FILE`, terminal settings; 2048 bytes on the host stack; environment variable `ND500X_DVINST_DUMP` | yes | runs; end of input stops the program with a message |
| 504B DVOUTS | `504B_OutputString.c` | validated | SSSSSS, 30H | the console or a C `FILE`; 2048 bytes on the host stack | yes | runs |
| 505B GERRCOD | `505B_GetTrapReason.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 507B SPRIO | `507B_SetProcessPriority.c` | stub | SSSSSS, 10H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |
| 511B DVIO | `511B_DeviceInputOutput.c` | in progress | SSSSSS, 70H | as 503B and 504B; environment variable `ND500X_DVIO_DUMP` | yes | never reached from PLANC: #MON_P gives error 76B itself |
| 514B 5TMOUT | `514B_ND500TimeOut.c` | stub | SSSSSS, 30H | nothing (a stub: sets error -1; the dispatcher never calls it) | - | STOP: only a stub |

## 5. #MON_P - the routine between PLANC and the monitor

The task said to hand the operands of `MONITOR_CALL` on to ndmonlib. That is not what the real
program does. `MONITOR_CALL` is a call of `#MON_P`, a routine of ND's Monitor Call Package
(`MON-CALL-LIB-A00:NRF`), and that routine does real work before and after the monitor call.
A binding that left it out would be a second, made-up `#MON_P`. So it was read.

### 5.1 How

The domain of probe BE29 as the real ND Linker made it (with `MON-CALL-LIB-A00` and
`PLANC-LIB`) was run under nd500x with an instruction trace (3459 instructions), and the
program segment from 3C1H to BD9H was disassembled with `nd500-dis`. The two tables were dumped
from the data segment of the same domain (57CH and 73CH, 333 bytes each) and are in
`src/planc/runtime/planc_mon_ndmon.c` byte for byte. Every instruction of the routine was read; the trace
shows four calls (0, 2B, 11B, 32B) going through it.

### 5.2 What it does

- `ENTS 10CH`. Six slots of 12 bytes in the frame (60H ... 9CH), one for each parameter of the
  monitor call.
- A table byte for the call number (data 57CH) chooses one of 28 shapes: which operands are a
  single value (S), a text (T) or an array (A). A text and an array are three operands each -
  the address for index 0, the lowest and the highest index - as the compiler passes them.
  - S: the slot's word 0 is the operand address.
  - T: room for highest - lowest + 3 bytes, put up to a whole word, is taken from the stack
    behind the frame (no room: return with K set); every byte from the lowest to the highest
    index is copied; blanks at the end are cut; an apostrophe (47B) is put behind; the slot
    holds the length with the apostrophe and the address of the copy; word 0 is the address of
    those two words.
  - A: the slot holds the number of elements and the address of the lowest element (the index
    is added as a byte count); word 0 is the address of those two words.
  - Seven shapes do more: cut the count of an array to another parameter (15), take a text
    only if a parameter is not 0 (17, 23, 24, 25), hand on the address of the data itself (22),
    or call the monitor at once with the operands as they are (20: 251B with 7, 21: 503B
    with 14).
- An inner routine (`ENTS 54H`) gets the six slot addresses. A number above 514B: error 76B. The
  second table (data 73CH) chooses one of 15 ways of making the `CALLG`: 0 to 6 parameters in
  order (ways 0-6), no call at all and error 76B (7), or a special order (8-14; 12 treats 327B
  and 152B on their own, 14 treats 217B on its own).
- After the monitor call: K set - the content of W1 is the error code. K clear and bit 08H of
  the table byte set - W1 is stored into the parameter behind the ones that were passed.
- Back in `#MON_P`: error code 0 - `RET`, which clears K (ND5 8154), with W1 = 0. Else W1 = the
  code and `RETK`.

Two things in it that look like faults of the real routine, and are kept:

- It reads its first table without testing the number. For a number above 514B the byte comes
  from what lies behind the table. The host runtime stops the program there (not worked out).
- Shapes 20 and 21 test a word of the frame (`B.14B`) that this path only wrote after an error.

Not written in the host runtime, refused with a message if ever reached: the part that unpacks
an RT name (152B, program segment 8AFH) and the part that moves one bit between two
parameters (217B). Both calls are stubs in ndmonlib today.

### 5.3 Calls 0, 2B and 11B: the removed code, ndmonlib, and the manual

The host runtime had code of its own for these three. It is gone
(`src/planc/runtime/planc_lib.c`). What changed, and which side is right:

| Call | Removed code | Through `#MON_P` and ndmonlib | Who is right |
|---|---|---|---|
| 0B | flush, `exit(0)` | handler closes all files; the binding flushes and ends with `exit(0)` | the same for a program without files. With files ndmonlib is right: MC "Background programs close all files" |
| 2B, a count of operands other than 2 | stopped the program | `#MON_P` passes two parameters whatever the count; a missing one is whatever address lies in the frame | the new one is what the real routine does (trace). The stop was an invention |
| 2B, device not 1 | stopped the program | devices 0-77B and terminal numbers go to the console; 100B-177B to an open file; others: error 30B with K set | the stop was an invention. ndmonlib is right for files and for error returns, and not right in sending every device 2B-77B to the terminal (D5) |
| 2B, after the call | K = 0, W1 as it was | K = 0, **W1 = 0** | the new one (trace of BE29: `W1 := B.14B` before `RET`) |
| 2B, the byte | low 8 bits, byte 0 not shown | the same (`planc_outbt` still writes it) | same |
| 11B, the value | whole seconds since the start times 50 (steps of 50) | 1/50 seconds since the start, in steps of 1 | the new one: MC "50 basic time units in a second". The steps of 50 were a defect of the removed code |
| 11B, where it goes | stored into parameter 1 | the monitor is called with **no** parameter and gives W1; `#MON_P` stores W1 into parameter 1 | the new one: trace, and MC `CALLG GetBasicTime, 0` / `W1 =: BasicTime` |
| 11B, time 0 | the start of the program | the start of the program | **neither**: MC "set to 0 each time SINTRAN III is started". A native program has no system start. Written down in `docs/host/design.md` |
| 11B, a count of operands other than 1 | stopped the program | no stop; W1 is stored through whatever the first operand address is | the new one is the real routine |

Proved by: the unit tests of the binding (W1, K, the low byte, the time stored into the
parameter, the error codes), probe BE29 through the gate, and every other probe of the gate,
which all end with monitor call 0.

One thing about nd500x that the trace showed: the adapter never sets the callback
`get_instruction_count`, so under nd500x call 11B always gives 0. BE29's `.out` cannot tell
anything about the value of the time; the probe only tests that it is not negative.

### 5.4 Call 32B (probe BE29)

`MONITOR_CALL('OutMessage', msg)`, `BYTES : msg(0:9)` holding `HIJ` and seven zero bytes. In the
trace `#MON_P` copies all ten bytes, finds no blank at the end, puts the apostrophe behind them
and calls the monitor with one parameter: the address of the two words (11, address of the
copy). ndmonlib's handler reads exactly that form (`mon_read_descriptor_string`) and stops at
the first of: a zero byte, an apostrophe, a byte 377B, the length. It prints `HIJ`.

MC (32B) says "The string to be written", "maximum string length is 512 characters", and shows
`CALLG OutMessage, 1, Message` with `Message` a `STRINGDATA`. It does not say where the text
ends. The apostrophe as the end is how `#MON_P` hands every text over. That a zero byte or a
byte 377B ends it is ndmonlib's own rule; nothing read here backs it. On the terminal there is
no difference: a zero byte shows nothing.

## 6. Parameter form not settled: seven calls are refused

**2026-11-30:** settled under SINTRAN III (lane 2) and corrected in ndmonlib; with ndmonlib
de96316 the host runtime makes 22B, 24B, 162B and 327B, each held to the SINTRAN answer in
`tests/host/test_mon_binding.c`. 122B and 214B stay refused for what ndmonlib still answers
differently (ndmonlib BUGS.md M2, M3), 313B and 66B because ndmonlib counts its own queue,
not the program's terminal (M7). `BUGS.md` H1 has the state. The table below is as it was
read on 2026-10-12.
With ndmonlib e6c1877 (2026-11-30, its BUGS.md M2 and M8;
`docs/measurements/moncalls-m8-2026-11-30.md`) the host runtime makes 122B too (from the device
lists SINTRAN III gave; stopped by name outside them), 143B gives the user index of
USERS.JSON in the SINTRAN root (stopped by name for a user not listed; until ndmonlib ac53292 the text file USER-INDEXES.TXT), 100B gives 1013B,
144B and 327B stop by name for the functions not measured, and 320B is registered not
implemented. With ndmonlib 1cb5aec (`docs/measurements/moncalls-m9-2026-11-30.md`) 144B
function 0 reads an open file as SINTRAN III does (a byte count, DeviceParam2 an output, the
measured errors) and 320B gives 153B for one parameter holding 36 (validated). The rows of
section 3 for these calls are as read on 2026-10-12.

For these, what `#MON_P` hands the monitor and what ndmonlib's handler reads do not fit. One of
the two is wrong for each call (or the handler was written for callers that do not go through
`#MON_P`); the manual pages for these calls were not read, and only real SINTRAN can settle it.
Until then the host runtime stops the program with a message that says which mismatch it is.
A result that is known to be wrong is not handed to a program.

| Call | `#MON_P` hands over | The handler does |
|---|---|---|
| 22B OutUpTo8Bytes, 24B Out8Bytes | (device, address of [count, address of the bytes]) | reads 8 bytes at the address it is given: it would print the count and the address |
| 122B ReserveResource | 3 parameters, then stores W1 into parameter 4 (the status) | writes the status into parameter 4 only when it gets 4, and never into W1: parameter 4 would get what W1 held before the call |
| 162B OutString | (device, address of [count, address]), then stores W1 into parameter 4 | reads the two words correctly, but leaves W1 alone on success: the status would be the address of the call, F8000072H |
| 214B GetUserName | parameter 1 as address of [count, address of the array] | writes 16 bytes of name at the address it is given: over the two words and the next slot |
| 313B InBufferState | (device, parameter 3), then stores W1 into parameter 2 | writes its first result where it sees parameter 2 - which is the program's parameter 3 |
| 327B FileSystemFunction, function 3 | the name array as address of [count, address] | `mon_write_string` writes the name at the address it is given |

## 7. Differences from the real machine

**For the four calls of BE29: none found.** The real program printed
`ABCDEFFGHIJKLM       0`; the native program through `#MON_P` and ndmonlib prints the same
bytes. BE29 passes in the host gate.

What follows was found by reading, or by the sanitizer of the gate's build. None of it was
measured on real SINTRAN.

- **D5.** 1B, 2B, 22B, 24B, 35B, 41B, 263B, 503B, 504B treat every logical device from 0 to 77B
  as the one console (`is_character_device`: `dev <= 63`). MC (OutByte): "Logical device
  number. See appendix B. Use 1 for your own terminal" - other numbers are other devices.
  Appendix B was not read.
- **D6.** 1B at the end of a file gives the byte 0 and no error. `mon_errors.h` has error 3,
  "End of file", quoted from MC appendix A; the handler does not use it for a file.
- **D7.** 13B ClearInBuffer checks its parameter count and says it went well. Nothing is
  cleared.
- **D8.** `mon_file_table.c` 1720, `unix_to_nd_date`: `((year - 1950) & 0x3F) << 26` shifts an
  `int`; for a year offset of 32 or more the result does not fit (undefined in C). The
  sanitizer reports "left shift of 56 by 26 places cannot be represented in type 'int'" when a
  file is opened (unit test, year 2026 folded to 2006). The value that comes out is the wanted
  one on the machines tried.
- **D9.** 54B DeleteFile builds its path with `mon_build_host_path`: the current directory, the
  name with `:` turned into `.`, and `.dat` added when there is no type. Every other file call
  uses the SINTRAN root and the user. A file made with 50B or 221B cannot be deleted by 54B
  unless the root is `.` and the program names it by its host name.
- **D10.** 257B OpenFileInfo calls `mon_set_success` (error flag 0, K clear) and then sets K
  through the callback. K and `ctx->error_flag` disagree after it. The dispatcher does the
  opposite for a stub: K set, error flag untouched. The binding follows the adapter: K is what
  the callback last said.
- **D11.** A 64-bit parameter is read and written low word first (section 3).
- **D12.** 0B closes scratch files without deleting them; the `atexit` path deletes them.
  Which one runs first decides whether a scratch file is left on the disk.
- **D13.** Fixed answers: 16B gives terminal type 6 when none was set, 67B always 2048, 143B
  four constants, 262B the data of one ND-5800, 312B the entry addresses of one SINTRAN L
  monitor, 256B the directory name `PACK-ONE`. A program gets them as if they were facts about
  the system it runs on.
- **D14.** 11B takes the time from an instruction count divided by 40000 (N1).
- **D15.** `mon_init` a second time zeroes the table of open files without closing them and
  loses the storage of the first table of handlers.

## 8. Needed in ndmonlib

Nothing in `external/ndmonlib` was changed. These are for its owner.

- **N1. A clock callback for 11B.** `mon_11B_GetBasicTime.c` computes
  `get_instruction_count(cpu) / 40000`. Change: add to `MonContext`
  `uint32_t (*get_basic_time)(void* cpu);` (basic time units since the system was started) and
  use it when it is not NULL; keep the instruction count as the fall-back for an emulator
  that has no better clock. Reason: a native program has no instruction count, and the 40000
  is one emulator's speed. Until then the binding hands the handler ndmonlib's own clock
  (`mon_clock_tused_basic_units`) times 40000, which the handler divides back - time dressed
  up as a count. Also: nd500x does not set the callback at all and so always gets 0.
- **N2. One start function.** Today a user of the library has to know nine functions and their
  order (section 2.1). Proposal:

  ```c
  typedef struct MonStartup {
      const char*        sintran_root;      /* was mon_config_set_sintran_root; NULL: "."        */
      const char*        user;              /* was mon_config_set_current_user; NULL: "GUEST"    */
      const char*        command_line;      /* was mon_set_command_buffer; NULL: ""              */
      int                open_scratch_100;  /* was mon_config_set_auto_scratch_64                */
      const ConsoleIO*   console;           /* was mon_file_table_set_console and
                                               mon_install_stdio_console; NULL: no terminal     */
      int                clock_fixed;       /* was the environment variable ND500X_PIN_CLOCK ... */
      time_t             clock_epoch;       /* ... and mon_clock_set_deterministic               */
      MonUnimplBehavior  on_unimplemented;  /* was mon_set_unimpl_behavior                       */
      MonUnimplBehavior  on_in_progress;    /* was mon_set_inprogress_behavior                   */
      MonLogLevel        log_level;         /* was mon_log_enable + mon_log_set_level; OFF: none */
      MonLogCallback     log;               /* was mon_log_set_callback; NULL: standard error    */
      MonExecuteCommandFn execute_command;  /* was mon_set_execute_command; NULL: 317B fails     */
      int                at_exit;           /* 1: mon_startup registers mon_stop with atexit
                                               (was mon_file_table_register_cleanup)            */
  } MonStartup;

  /* Sets everything up from nothing, in the right order: configuration, log, table of
   * handlers, file tables, terminal settings, console, command buffer, clock, time 0.
   * Returns 0, or -1 when the library is already running (it must not drop open files). */
  int  mon_startup(const MonStartup* settings);

  /* The twin: deletes scratch files, applies lengths and closes every other file, clears
   * reservations, terminal settings, command buffer and console, frees the table of
   * handlers. A second call does nothing. */
  void mon_stop(void);

  /* 1 between mon_startup and mon_stop. mon_dispatch should answer a call outside that
   * time with an error of its own, not with "unimplemented". */
  int  mon_is_running(void);
  ```

  nd500x would call it where it calls `mon_init` today and keep `mon_set_command_buffer`,
  `mon_config_set_current_user` and `mon_file_table_set_console` for the changes its shell
  makes while running. libplanc's `planc_mon_start` and `planc_mon_stop` would shrink to
  filling the record. A later nd100x would start the same way.
- **N3. `mon_terminal_state_init` inside start-up.** `mon_init` leaves the terminal settings of
  the run before. Harmless for one run per process; wrong for a second start.
- **N4. One way to delete scratch files at the end.** `mon_file_table_close_all_for_exit`
  should delete them as `mon_close_all_scratch_files` does (D12).
- **N5. Names of environment variables.** `ND500X_PIN_CLOCK`, `ND500X_KEEP_SCRATCH`,
  `ND500X_TERMINAL_TYPE` and the four `ND500X_..._DUMP` are an emulator's names inside a shared
  library. They belong in the start-up record (N2) or under a name of the library.
- **N6. Say what C it needs.** The README says "Portable C11, uses only libc". The sources use
  POSIX names (`strcasecmp`, `fileno`, `ftruncate`, `off_t`, `clock_gettime`, `unlink`, ...)
  without a feature macro, and `mon_dispatch.c` uses `strcasecmp` without `<strings.h>`. With
  `-std=c11` it does not compile (`off_t` undeclared, implicit declarations); it needs
  `-std=gnu11`. Change: define `_POSIX_C_SOURCE 200809L` (and `_DEFAULT_SOURCE` where needed)
  at the top of the files that use them, include `<strings.h>` in `mon_dispatch.c`, and say
  "C11 and POSIX" in the README. libplanc builds it with the compiler's extensions on.
- **N7. The seven calls of section 6**, each to be settled against real SINTRAN, and the
  handler or the note about `#MON_P` corrected.
- **N8. D5 to D15** of section 7, each a small change or a decision; D8 is one cast
  (`(uint32_t)((year - 1950) & 0x3F) << 26`).
- **N9. A result for "call made but not carried out".** The dispatcher tells a stub apart only
  through `break_requested` and a log line. The binding asks the registry before it calls.
  A result code of its own (`MON_NOT_IMPLEMENTED`) would do.
- **N10. What the chat client and server need** (measured 2026-10-12, `docs/chat/status.md`
  section 6 has the whole table and how it was made; states are those of
  `metadata/mon_status.json`, revision `f77cdbd`). In the order a run meets them:
  - **512B and 513B, the ND-500's calls into XMSG** (`XMSGCallA`, `XMSGCallB`): no handler
    file and no registration. 513B is the FIRST monitor call of both programs; under nd500x
    the real client stops there after 12 instructions and the real server after 174, and so
    do ours. The handler for the ND-100's XMSG call, 200B, is a stub. Nothing else of the
    chat programs can be tried under nd500x before this exists.
  - **Stubs the client's own code refers to:** 36B NoWaitSwitch (2 places), 66B
    InBufferSpace (5), 267B TimeOut (1), 307B TerminalNoWait (2). The server: 267B (1).
  - **A stub the VTM modules refer to:** 104B SuspendProgram.
  - **In progress, referred to:** 71B DisableEscape (client and PLANC-SCREEN-H), 72B
    EnableEscape (client), 144B DeviceFunction, 263B GetDeviceType and 511B
    DeviceInputOutput (VTM), 214B GetUserName (client; also one of the seven of section 6).
  - **Validated, but never run under a program that has VTM from `COBOL-85-LIB` linked
    in:** 1B, 3B, 4B, 13B, 16B, 17B, 43B, 50B, 74B, 143B, 262B, 503B, 504B. The status file
    itself notes that the source of 503B says PLACEHOLDER.
  The list is what is LINKED INTO the two domains, not a record of calls made: no run got
  past 513B. On real SINTRAN both programs run (section 5 of that document), so the real
  answers of every call above can be measured there.
- **N10, what the host runtime does about it, 2026-10-12.** The chat client and server run on
  the host (`docs/host/chat-on-host.md`). For the calls of N10 that ndmonlib has only a stub for,
  the host runtime has HOST HANDLERS of its own in `src/planc/runtime/planc_monx.c`, put into ndmonlib's
  table with `mon_register_ex` and linked only into programs that ask for them. That departs from
  the decision "ndmonlib is the one implementation" (owner question Q19). When ndmonlib has these
  calls the file is deleted. What each handler does, from the manual SINTRAN III Monitor Calls
  ND-860228.2, so that ndmonlib's owner can take it over:
  - **66B InBufferSpace** (device, number of bytes): the bytes that can be read now. `#MON_P`
    hands ONE parameter and stores W1 into the second operand, so the handler gives the number in
    W1 and, when it was handed two parameters, also writes the second.
  - **267B TimeOut** (units, unit type, restart cause): units 1/50 s, seconds, minutes, hours;
    cause 0 the time ran out, 1 a key came (no-wait input is on), -1 the program was "restarted"
    (here: a message arrived at a watched port, the XMSG doorbell). The manual says an ND-500
    program should use 514B ND500TimeOut instead; the chat uses 267B, and 514B is not registered.
  - **307B TerminalNoWait** and **36B NoWaitSwitch** (device, input or output, flag): the flag is
    kept. `#MON_P` hands three parameters; the chat gives a fourth (the status) that never
    reaches the monitor.
  - **214B GetUserName**: `#MON_P` hands a string as the address of two words (count, address of
    the bytes). The handler writes the name where the second word points, upper case, a
    terminal apostrophe when shorter than 16. The real client on real SINTRAN printed the right
    name (docs/chat/status.md 5.5), so the real monitor does the same; ndmonlib's handler writes
    over the two words (section 6).
- **N11. 1B InByte with no-wait on.** The manual (TerminalNoWait): "In No Wait, the program does
  not wait for input ... Monitor calls like InByte return the error code 3 instead." ndmonlib's 1B
  waits (`wait_requested`, or here the console's read). Needs: a flag per device and direction in
  `mon_terminal_state`, set by 307B and 36B, tested by 1B (and 2B for output).

## 9. ndmonlib's own compiler warnings

It is built with its own flags (`-Wall -Wextra -Wno-unused-parameter`, C11 with extensions),
not with ours. Warnings seen, none changed:

| Compiler | Warning |
|---|---|
| GCC 11 (WSL), no optimisation; GCC 16 (w64devkit), `-O2` | `mon_file_table.c` 430 and 439: `snprintf` output may be truncated (`-Wformat-truncation`) |
| GCC 16 only | `mon_file_table.c` 859: `strncpy` output may be truncated (`-Wstringop-truncation`) |
| GCC 16 only | `mon_41B_ReadObjectEntry.c` 88: `snprintf` output may be truncated |

With our own flags (`-Wpedantic -Werror`, `-std=c11` without extensions) it does not compile at
all (N6); what `-Wpedantic` alone would say was not looked at.

## 10. Not verified

- Nothing here was run on real SINTRAN. The authority for a monitor call is real SINTRAN and
  MC; BE29's `.out` is evidence for calls 0, 2B, 11B and 32B only, and came from nd500x with
  ndmonlib as its monitor - the same handlers. What it does prove is `#MON_P`, which is ND's
  own code.
- Of MC only the pages of 0B, 2B, 11B and 32B were read. No other handler was held against
  its page.
- Of `#MON_P` only shapes 0 and 27 and ways 0, 1 and 2 were seen running (the trace). The rest
  is from the disassembly alone; `nd500-dis` was trusted for it, checked against the trace
  where the two overlap.
- Input from the terminal (1B, 503B): tested with a hook that feeds bytes, never with a real
  terminal, a pipe or a real PLANC program.
- Windows (w64devkit, GCC 16.2.0): `libplanc.a`, the runtime's unit tests (160 checks) and the
  binding's (72 checks) were built and run and pass. No probe was built there: the compiler
  itself does not build with that GCC (`src/planc/be-nd500/emit.c` 1356, 1357, `-Wformat-truncation`
  as an error), which is not part of this work.
- macOS, ARM, a big-endian host, a 32-bit host: not built, not run.
