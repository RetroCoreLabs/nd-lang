# The 122B halt read live: device 3403B, not the number of calls (2026-11-30)

Root cause proved (SINTRAN III, not nd100x): `moncalls-122b-rootcause-2026-11-30.md`.

Follows `moncalls-m9-2026-11-30.md` section 4 and `moncalls-m10-2026-11-30.md` section 3, which left
open why BRELEASE (010610) is handed an address inside the RT descriptions after about 1792 122B calls.

## How it was measured

Lane 2: nd100x with the ND-5000, a private copy of `~/repos/nd100x/ND5000.IMG`,
`tools/image/lane2-probes.sh` with `LANE2_LINK_ALL=1`, nd100x started with `--debugger-no-pause`.
The probe (kept only for the run) is MC40 again: a loop over 0 to 2047 calling
`MONITOR_CALL(122B, n, 1, 1, st)` and `MONITOR_CALL(123B, n, 1)` in a routine with `ON ROUTINEERROR`.
After the link the nd100x debugger (DAP) was attached, an instruction breakpoint put at 010622 (the
`JPL I 102` to ERRFATAL in BRELEASE) and the instruction ring switched on. The run stopped there once,
after 173 177 625 instructions; no false stop before.

## What the registers and the ring show

At 010622, level 1 (PID 2): B = 014751, X = 023337, L = 037207 (BRELEASE was called from 037206).
X is the caller's own RT description, BAK01 = 023337 (L07 SYMBOL-2-LIST).

The last instructions before the halt, read from the ring (all level 1):

    037060  LDA ,B 20          A := 003403 = the device number of this call (1795)
    037066  JPL I 141   ->  010376, the logical-number lookup:
    010377..010401             D := 2 * (number AND 77B) = 6, A := number SHR 6 = 34B (the group)
    010402..010407             group > 37B is refused, group 32B goes another way; 34B goes on
    010427  LDX I ,X 15        X := table of groups [34B]; table at 004327 (via 010444)
    010433  LDT I 12           T := bank 1 (word at 006620, via 010445)
    010434  LDATX 1 / LDXTX 2  A, X := the two words at physical bank 1, X + 6 + 1 and + 2
    010437  EXIT               A = 030746 (not 0, so "a device"), D = 014751 (its datafield)
    037073  A := D = 014751, back to 037160
    037163..037166             word 0 of 014751 = 155675, word 1 = 023337 = this program: it is "reserved by me"
    037206  JPL I 37    ->  BRELEASE with B = 014751  ->  010622 ERRFATAL

## Where 014751 comes from

The table of groups at 004327 (level 1, data), word per group 0 to 37B:

    0: 136000  1: 147514  2: 136201  3: 136402 ... 33B: 144231   (each group 201B words after the last)
    34B: 144432  35B: 144433  36B: 144434  37B: 144435             (each ONE word after the last)

Groups 34B to 37B have no room for any entry: their starts are one word apart. The lookup does not
check the number against a group length, so a number 3400B to 3777B reads whatever words follow
physical 1:144432. Read there (the same words with the debugger's physical read and with the CPU's
LDATX/LDXTX, so the emulated loads read what is in memory):

| number | words read (entry) | what follows |
|---|---|---|
| 3400B | 000000 000000 | "no device" |
| 3401B | 000000 124003 | "no device" (first word 0) |
| 3402B | 043501 076151 | taken as a device, datafield 076151 (not in the RT area, so no halt) |
| 3403B | 030746 014751 | taken as a device, datafield 014751 = RTREC + 4 (RTREC 014745, an RT description) |

So 122B on 3403B takes the RT description RTREC as a datafield and writes "reserved by BAK01" into it
(word 014752); the 123B or the next 122B then hands 014751 to BRELEASE, whose range check (RTSTA 004020
to 031041) stops the machine. The halt follows the device number 3403B (1795), not the count of calls:
this run went through 3400B to 3402B and stopped on 3403B, MC28 halted at 1795 (= 3403B), and MC37
(1790, 1791) never reached 3400B. The counts in m9 (1790, 1792) were read from printed output and
were not checked again here. MC32 (output part) printed 1789 as its last number, which is below
3400B; that halt was not read live, so whether its printed text lagged behind or another number
there took an RT address is not known.

## Verdict

SINTRAN III's own behaviour on this system's tables: the lookup at 010376 has no length check for a
group, and the generated table gives groups 34B to 37B no entries. Nothing in the path depends on the
ND-5000 or on an nd100x instruction giving a wrong answer: the words the CPU loaded are the words in
memory. A real machine with the same SINTRAN III (L07 resident, this generation) would take the same
words. Not checked: a real machine, and whether another generation fills groups 34B to 37B (the table
is built at generation, the bytes were not traced back to the image file).

Also numbers 3402B and up may write "reserved" into other system words without a halt; a probe should
not call 122B or 123B above the measured device lists. ndmonlib already stops 122B by name there
(ndmonlib BUGS.md M2); nothing is changed in ndmonlib or in nd100x.
