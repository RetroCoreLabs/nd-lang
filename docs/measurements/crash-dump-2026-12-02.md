# Fault loops ended, and the dump of an ended program (2026-12-02)

Built in ndmonlib, nd500x and nd100x from `src/docs/plan-crash-dump.md` in the sintranx repository. Everything below was run on the host
emulators (nd500x and nd100x shells and run libraries, WSL Ubuntu); lane 2 only where it says so. No
real ND hardware. What the code does is described in ndmonlib `docs/dump-files.md` and in
`docs/RUN-PROGRAM-LIBRARY.md` of nd500x and nd100x.

## 1. A program that faults without end (nd500x 20b7edd)

LED-NEW (5624f7ef...) without its :VTM files, private SINTRAN root, `nd500x --monitor`:

| Binary | Result |
|---|---|
| d23efc9 (before) | still in its loop at 30 s, 5.25 MB of output |
| 20b7edd | ended at 1,653,655 instructions, 0.52 s; the last 8 traps are 44B at 1 377143B and 43B at 1 400404B in turn |

The computed count was 1,653,654 (`fault-loops-2026-12-02.md` section 1): the trapping instruction is counted here.

Sweep: 2,363 :DOM files (1,849 different by SHA-256) of the host's ND-500 user folders, each started once with no
input under the old and the new binary, 12 s limit. One ending differs: LED-NEW. 1,769 end plainly, 4 reach the time
limit under both, the others end with the same faults and stops as before.

Speed, a loop of 25,000,002 instructions in the shell, user seconds, 7 runs each, host load 3.5 to 4:

| | runs | mean |
|---|---|---|
| before | 6.15 6.04 6.25 5.92 5.76 7.25 7.05 | 6.35 |
| after | 5.30 8.04 7.03 6.10 6.15 6.32 5.94 | 6.41 |

The difference (1 percent) is smaller than the spread between two runs of one binary (up to 2.7 s).

With the rule switched off 9 of the 16 checks of `test_fault_loop` fail.

Found and fixed on the way: the record of the guard of 501 identical traps stayed from one program to the next;
it now starts empty for each program.

## 2. The dump of LED-NEW

Two runs gave LED-NEW-001:DUMP and LED-NEW-002:DUMP, 361,088 bytes each, host mode 0600, access word 37B (own
only), in 1.2 and 1.0 s with a build running beside it (the run itself was 0.52 s in an idle host). Memory: 335,512 bytes.
The report has the place (1 400404B, `rett`), registers, the last 16 monitor calls (143B and 504B in turn), the 100B
scratch file and the last lines of the terminal.

The call chain is one frame long: the B of that point (1000353230B) has no return address.
A small program's dump costs at most about 35 ms (a test that makes 13 of them, with everything else it does, took 0.46 s).

Since nd500x 77ccd78 a dump also has the index pages of the segments MAP names (space `T`): a dump of the test
program BIG has 5, all 5 there; without the change 3 first-level pages were asked for and none was there. The sizes above are
from before that change.

## 3. Endings (tests `run_dump` in nd500x, `run_end_tests` in nd100x)

| Ending | nd500x | nd100x |
|---|---|---|
| trap not handled; privileged or illegal instruction | dump | dump |
| faults without end | dump | not there (no handler to loop in) |
| monitor call stopped by name | dump | dump |
| instruction limit | dump | not an ending of the run library |
| ended by a host with the stop flag value for a dump | dump | dump |
| MON 0B; 65B; ended input; plain stop flag | none | none (65B not tried) |
| user not in USERS.JSON | none, with the reason | none, with the reason |
| host handler without its glue | none | none |

Both tests also run a dump through `mon_enter`: begin, each 256 KB and end are steps of their own, and another
session's monitor call is made before each (nd500x, half a megabyte; ndmonlib `test_dump`, a megabyte).

## 4. Files damaged on purpose (ndmonlib `test_dump`)

A dump of fixed input is the golden file `test/golden/ND500.DUMP`, byte for byte. Cut off at every length: always seen as
damaged. Every byte changed in two ways: 14,822 of 17,590 changes seen as damage, the rest are in the text of the
report, where a change is no damage to the form; 4,000 rounds of 8 random changes. No crash under AddressSanitizer and
UndefinedBehaviorSanitizer, each copy in a buffer of its own size.

In the nd100x shell a :PROG of MON 377B gave STOPS-001:DUMP, 9,253 bytes, host mode 0600; `SHELL-DUMPS` lists it and
`SHELL-DUMP STOPS-001` prints its report. In the nd500x shell `SHELL-DUMP NAME` first answered AMBIGUOUS COMMAND (also the
beginning of SHELL-DUMPS); a command typed whole is now that command, ctest `shell_dump`.

## 5. Tests and lane 2

| | before | after |
|---|---|---|
| ndmonlib ctest | 16 | 23 of 23 (terminal_types skipped, its files are not there) |
| nd500x ctest | 73 | 76 of 76 |
| nd100x ctest, plain and -Werror with AddressSanitizer and UndefinedBehaviorSanitizer | 118 | 118 of 118 both (the new checks are in run_end_tests) |

nd500x's sanitizer build: the new tests pass; what fails there is BUGS.md P23. ndmonlib's: `calling` fails on leaks of the
handler table (`mon_register_ex`), not of the dump code. Lane 2 (SINTRAN III VSX/500 L on the new nd100x with
its emulated ND-5000, private pack copy, `tools/image/lane2-probes.sh` with BE01): boot, swapper, PLANC-500
compile, link and run; diagnostics, NRF and output the same as lane 1.

## 6. A dump opened in the debugger, nd500x (a6e0c24)

Test `dap_dump`: a program that faults (protection violation) is stopped and asked by the debugger's requests, its dump is written, read
into a fresh machine and asked the same: registers, stack, disassembly and memory are equal; a page that is not in the dump cannot be
read. Refused: the dump of an ND-100 program, one that is cut off, a file that is no dump, a `MAP` of version 1. The live program is asked with PC
at the instruction that failed, as a dump's `P` has it (the CPU itself stands after it). Test `dump_dap` (TCP):
`nd500x --dump FILE --dap PORT`, the stop text, reading, and an answer to each refused request; a second client. Both need code that
was not there before, so they failed to build first. `MAP` is version 2: its `F` entry has the MMU switches.

Windows: `mon_file_create_private` gives the file an access list with the process's user alone (ndmonlib f9f3115). Run on Windows 11 with the
MinGW build: with the code before, the check failed (the folder's own list); now it passes (test `private_file`).

## 7. The same for nd100x, and a debugger on one of several ND-100 programs

Test `dap_dump` (nd100x): a program that reads a page it does not have (page fault at 001001B) is asked by the debugger's requests where
it stopped, its dump is read into a fresh machine with the other paging system set, and asked the same, once with MMS 1 and once with
MMS 2: the registers of all levels, flags, internal registers and page tables, the disassembly and the memory are equal. A page that is
not in the dump cannot be read. Refused by name: an ND-500 dump, one cut off, a file that is no dump, a `MAP` of version 1. The
dump had paging on or off, the extended addressing and the level in `STS`; what it did not have was which paging system the CPU has (it
decides whether a PCR can name 16 tables) and 12 registers and U0 to U7 of each level, which a debugger shows. `MAP` is version 2: its first entry is `F`, and `REGS` has
the rest. No change in ndmonlib. Test `dump_dap` (TCP): `nd100x --dump FILE --dap PORT`, every refused request, a second client.

Test `run_many_debugger` (a build with `ND100X_CPU_LOCAL` and the debugger): two programs run the same loop, the debugger is attached to one by its
number. Pause, stack, step and a breakpoint stop that one only; the other makes monitor calls all the time. Attach to the
other: the breakpoint is gone, the first stays stopped; back again it goes on. The end of one is told. A program in MON 104B (4 seconds) is paused and
read in 0.00 s and stands when the wait is over. ThreadSanitizer: no report, with and without the debugger.

Found on the way, both fixed: after a pause the first `stackTrace` let the program run on (with the fix taken out 5 checks of `run_many_debugger`
fail); the WebAssembly build with the debugger did not compile (`pthread.h` was left out there, the logpoint lock needs it).

nd100x 9539769 and 6c7e645 (ndmonlib 3d7c4d9, nd500x ae9f959): ctest 126 of 126, plain and with AddressSanitizer and
UndefinedBehaviorSanitizer; ThreadSanitizer: 122 of 122 without the two run_many and two link tests, no data race (its reports are the
`exit` inside the SIGINT handler, code from before); both WebAssembly builds; PLANC-100-F00 in the shell compiles AS1 to the same BRF as before;
lane 2 (private pack copy) boots and BE01 is the same as lane 1. Speed (`tools/speed-compare.sh`, 40,000,000 instructions of a boot):
first 3 to 7 percent slower than before, with equal code in every function on the path and host instruction counts within 0.001 percent (callgrind):
`cpu_run` had moved off a cache line. With `-falign-functions=64` for the CPU library: -0.3 percent, noise 5.0; the loop -4.0, noise 3.1.
