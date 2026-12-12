# Monitor calls from an ND-100 program: the skip direction, 2B, 22B, 162B (2026-11-30)

Run by the nd-lang session. SINTRAN III VSX/500 L on the nd100x emulator (lane 2; no real ND hardware), on a
private copy of `~/repos/nd100x/ND5000.IMG`. This is the first lane-2 run of an **ND-100** program:
every earlier lane-2 probe ran PLANC-500 programs on the emulated ND-5000, which is the ND-500 call
form. Plan step M5 (`src/docs/plan-monitor-calls.md` in the sintranx repository), design `src/docs/design-nd100-monitor-frontend.md` in the sintranx repository.

## 1. The runner

`tools/image/lane2-nd100.sh OUT-DIR PROBE.MAC...` copies the pack, puts each probe on user SYSTEM
as `NAME:MAC`, boots, logs in as SYSTEM and runs, for each probe:

    FMAC-1408D                              (answers IMAGE-FILE : with "M5MACIMG:DATA")
    )9ASSM NAME:MAC,,"NAME:BRF"
    )9TSS
    BRF-LINKER-C01 / PROGRAM-FILE "PNAME" / LOAD NAME / EXIT
    PNAME

Found while making it:

- ND5000.IMG has no dumped MAC subsystem: `MAC` answers `NO SUCH FILE NAME`. The pack has
  `FMAC-1408D:PROG`, which asks `IMAGE-FILE :` first. `MACM-AREA` gave `NO SUCH FILE NAME`,
  `(SYSTEM)MACM-AREA:DATA` was taken, and a new file `"M5MACIMG:DATA"` works.
- The source must end with `)LINE` after `)9END` and `)9EOF`. Without it FMAC read past the end of
  the file and stopped with `**** ERROR AT: 000370 **** I/O-ERROR` / `NO SUCH PAGE`.
- BRF-LINKER C01 says `Brl message: No main entry` for a MAC unit with no main entry; the program
  runs from its first word all the same.

The probe is `tools/image/nd100-probes/MONP1.MAC`. After each MON the next instruction is
`JPL I (SVN` (reached when the call returns to P+1, "no skip") and the one after it `JPL I (SVS`
(reached at P+2, "skip"). Both save A, D, T and X as SINTRAN gave them back. One line is printed
per test: the test digit, `N` or `S`, then A, D, T, X in octal; after an `N` the program gives A to
64B WarningMessage, so SINTRAN prints its own text for the code.

## 2. What it printed

Second run (the first run's test blocks had an instruction straight after a `MON 2`, which the
skip jumped over; that is how the direction first showed, see section 3):

    PMONP1

    0N 000000 000001 000001 000000



    A
    1S 000101 000001 000001 000000
    2N 000123 000001 000777 000000

    NOT OPEN FOR SEQUENTIAL WRITE

    3N 000123 000001 000100 000000

    NOT OPEN FOR SEQUENTIAL WRITE

    ABCDEFGH
    4S 040502 041504 000001 043510
    5N 000240 041504 000777 043510

    ILLEGAL DEVICE TYPE

    KLMNO
    6N 000000 041504 000001 043510




    7N 140002 041504 000001 043510




    8N 140002 041504 000001 043510



    XY
    9S 054131 000132 000001 052524

    @

| Test | Call and input | Printed | Return | Registers after |
|---|---|---|---|---|
| 0 | 143B ExecutionInfo | - | P+1 (the call has no error return) | A 0 (interactive), T 1 (input), D 1 (output), X 0 (user index of SYSTEM) |
| 1 | 2B, T 1, A 101B | `A` | **skip** | A, T unchanged |
| 2 | 2B, T 777B, A 102B | nothing | **no skip** | A 123B, "NOT OPEN FOR SEQUENTIAL WRITE" |
| 3 | 2B, T 100B, A 103B | nothing | no skip | A 123B, same text |
| 4 | 22B, T 1, A D L X = 'ABCDEFGH' | `ABCDEFGH` | **skip** | A, D, T, X unchanged |
| 5 | 22B, T 777B | nothing | no skip | A 240B, "ILLEGAL DEVICE TYPE" |
| 6 | 162B, A = address of (DEVNO 1, TEXT 'KLMNOPQ', COUNT 5) | `KLMNO` | no skip | A 0 |
| 7 | 162B, DEVNO 777B | nothing | no skip | A 140002B; 64B prints no text for it |
| 8 | 162B, DEVNO 100B | nothing | no skip | A 140002B |
| 9 | 22B, T 1, bytes `XY`, 0, `ZWVUT` | `XY` | skip | A, D, T, X unchanged |

The blank lines after `0N` and after `7N`/`8N` are 64B called with A = 0 and A = 140002B: SINTRAN
printed only line ends.

## 3. U1, the skip direction: settled

**Success skips the instruction after MON (P+2); an error comes back to the instruction right
after MON (P+1) with the code in A.** Tests 1 and 4 (skip, output printed) against 2, 3 and 5
(no skip, code in A, SINTRAN's text for it). The manual's MAC examples (`MON n` / `JMP ERROR`) are
right; its sentence on page 24 ("Error codes different from 0 cause skip return") is wrong for
2B and 22B.

The first run showed it the hard way: every `SAA 12` written straight after a `MON 2` (CR then LF)
was skipped, so the program printed CR twice and no LF, and at the end the `MON 0` after a
`MON 2` was skipped too: the program ran into its data and SINTRAN stopped it with
`- STACK OVERFLOW AT 000370B`.

The skip is a property of each call, not of the instruction: 143B (test 0) and 162B (tests 6 to 8)
come back to P+1 whether they worked or not. 162B gives its status in A: 0 when it printed, 140002B
for device 777B and 100B. What 140002B means is not known.

## 4. 2B, 22B and 162B on the ND-100

- **2B**: T = device, A = the byte. The byte is the right half of A (inference: A = 101B printed
  `A`; a value with a left half was not tried).
- **22B**: T = device; the 8 bytes are A, D, L, X, left byte of each first (`LDD BYTES`, `LDX BYTES+2`,
  `COPY SX DL`, `LDX BYTES+3`, as the manual's example). A 0 byte ends the output (test 9).
- **162B**: A holds the address of a list of three ADDRESSES: the device number, the text, the
  count (the manual's example `PAR, DEVNO / TEXT / COUNT`). The count is honoured (5 of 'KLMNOPQ').
  Device 1 is accepted, against the manual's parameter text ("You cannot use 1"); the ND-500 form
  accepted it too (`power-and-moncalls-2026-11-29.md` section 4, MC22).
- The device number of the program's terminal from 143B is 1 (test 0, D).

## 5. Against ndmonlib

The success paths are what ndmonlib's shared work part does, through the new generated ND-100
fetch and return (ndmonlib dd66d52, `test/unit/test_calling.c`, 30 checks). The error answers are
not, and are written in ndmonlib `docs/BUGS.md` M10, not changed:

| Call, device | SINTRAN III | ndmonlib |
|---|---|---|
| 2B, 777B | 123B | 030B |
| 2B, 100B (no file open) | 123B | 132B |
| 22B, 777B | 240B | 030B |
| 162B, 777B | nothing printed, 140002B in A | prints, status 0 |
| 162B, 100B | nothing printed, 140002B in A | error 174B, status 52 |

Whether an ND-500 program gets the same codes for these devices was not measured (the next
lane-2 probe: a PLANC-500 program with ON ROUTINEERROR reading ErrCode).

## 6. The ND-500 path is unchanged

ndmonlib dd66d52 moves 2B, 22B and 162B to the generated fetch, the shared work part and the
generated return; the ND-500 answers are the same as before:

- ndmonlib's own tests, before (95d6756) and after (dd66d52): test_dispatcher 34, test_params 33,
  test_file_table 17, test_mon_handlers 151 checks, all passed both times; the test_mon_handlers
  output is byte for byte the same. ctest 4/4 before, 5/5 after (the new test_calling).
- nd500x (external/ndmonlib at d947a73, and built once with dd66d52 in a build folder of its own,
  the submodule put back afterwards): ctest 62/62 both times, the same 101 compiler warnings.
- Console probes through `tools/oracle/planc500-oracle.sh` with each nd500x: BE29 (2B in sixteen
  forms) and a probe M5P5 with 2B, 22B and 162B (text below). Output, `:DOM` and instruction count
  the same (BE29 `ABCDEFFGHIJKLM       0`, 2282 instructions; M5P5 `A` / `ABCDEFGH` / `KLMNO` /
  `       0`, 1445 instructions); run.log differs only in the name of the private root folder.

M5P5:

    MODULE m5p5
    INTEGER ARRAY : stack(0:300)
    INTEGER : dev, st, n
    BYTES : txt(0:7), b8(0:7)
    PROGRAM : main
    INISTACK stack
    1 =: dev
    'KLMNOPQR' =: txt
    'ABCDEFGH' =: b8
    MONITOR_CALL(2B, dev, 65)
    MONITOR_CALL(2B, 1, 10)
    MONITOR_CALL(22B, dev, b8)
    MONITOR_CALL(2B, 1, 10)
    5 =: n
    MONITOR_CALL(162B, dev, txt, n, st)
    MONITOR_CALL(2B, 1, 10)
    OUTPUT(1,'I8',st)
    MONITOR_CALL(0B)
    ENDROUTINE
    ENDMODULE

## 7. The generated ND-500 fetch against what the handlers read

Compared by reading `mon_calling_gen.h` against the handlers as they were at d947a73:

- **Same:** the CALLG argument count check (157B below 2), the 32-bit words read at the argument
  addresses, 22B's descriptor `[count:4][address:4]` and min(count, 8), 162B's choice between the
  descriptor (2 arguments) and the text with NoOfBytes (3 or more), the 2048 cap, the stop at the
  apostrophe, the status to a fourth argument, W1 = 0 on success.
- **Different, reads only:** the fetch reads the bytes before the work part checks the device, so
  for a refused device (22B or 162B to a file number) the program's bytes are now read where they
  were not before. Nothing is written and no answer changes.
- **Different, logging only:** the `MON_LOG_IN_WORD` lines of 2B and 22B and 162B's debugging dump
  under `ND500X_OUTST_DUMP` are gone (the work part has no CALLG addresses to print).
- 2B and 22B used `mon_read_param_word`, which gives 0 when no `read_word` is set; the generated
  fetch calls `read_word` directly. Every front end sets it (nd500x, the nd-lang host binding, the
  tests).
