# The 122B halt: root cause (2026-11-30)

Question: is the ERRFATAL halt on 122B / 123B with device 3403B caused by SINTRAN III or by a fault
in the nd100x emulation? Follows `moncalls-m11-122b-halt-2026-11-30.md`.

**Verdict: SINTRAN III.** The table that sends 3403B into an RT description is the one Norsk Data's
own build of this SINTRAN (L07) produced, and every instruction on the path gives the result the
ND-100 instruction set defines. No nd100x change.

## 1. The group table comes from ND's generation, not from the emulator

The table of group starts at 004327 (`CNVRT`, L07 SYMBOL-1-LIST) is not in the image file as it is
used: the boot code builds it (NDInsight `SINTRAN/NPL-SOURCE/NPL/PH-P2-OPPSTART.NPL` lines 897-912,
an older revision of the same code). It takes the generated table `CCNVRT`
(`PH-P2-START-BASE.NPL` line 207: `DV000, 0, DV200 ... D3300, D3400, D3500, D3600, D3700`), gives
group 0 the new start, adds the same offset to every non-zero entry, and moves the logical-number
tables (`DV000` up to `EN999`) to that place with MOVNP. So the boot code keeps the distance between
groups exactly as generated.

Read live (below), compared with ND's own L07 symbol list
(NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-2-LIST.SYMB.TXT`), all 32 groups:

| group | symbol | L07 value | live CNVRT | difference |
|---|---|---|---|---|
| 0 | DV000 | 066000 | 136000 | 050000 |
| 2 to 31B | DV200 ... D3100 | 066201 ... 074030 | 136201 ... 144030 | 050000 each |
| 33B | D3300 | 074231 | 144231 | 050000 |
| 34B | D3400 | 074432 | 144432 | 050000 |
| 35B | D3500 | 074433 | 144433 | 050000 |
| 36B | D3600 | 074434 | 144434 | 050000 |
| 37B | D3700 | 074435 | 144435 | 050000 |
| | EN999 | 074436 | | |

(groups 1 and 32B are 0 in CCNVRT and not moved; every other group checked one by one.)

So groups 34B to 37B are one word apart in ND's build, not in the emulator. The generation listing
of the same tables (`SINTRAN/NPL-SOURCE/s3vs-4.symb` lines 25304-25326, same addresses as L07) shows
why: each group starts with a count word, `D3300, 100` for a full group, and

    074432  D3400, 0
    074433  D3500, 0
    074434  D3600, 0
    074435  D3700, 0
    074436  EN999=*          % END OF LOGICAL DEVICE NUMBER TABLES.

Groups 34B to 37B are generated empty (count 0). Live, physical bank 1 from 144432 holds
`000000 000000 000000 000000 124003 043501 076151 030746 014751`: the four zero counts, then the
words after EN999.

## 2. No check refuses 3403B

The 122B / 123B worker (`025-S3IRPIT` / `016-S3SRPIT` carve, the same words the CPU ran live),
level 1:

    037060 044420 LDA ,B 20        A := device number
    037061 070145 AND 145          A := number AND 177700   (word at 037226 = 177700)
    037062 171100 SAT 100
    037063 142065 SKP IF DA UEQ ST skip if A <> 100B
    037064 124137 JMP 137          -> 037223, error: numbers 100B-177B (files) are refused
    037065 044420 LDA ,B 20
    037066 135141 JPL I 141        -> 010376 LOGPH (word at 037227)
    037067 131004 JAZ 4            input datafield 0 -> take output (D)
    037070 050421 LDT ,B 21        IOFlag
    037071 142006 SKP IF DT UEQ 0
    037072 124002 JMP 2
    037073 146115 COPY SD DA       A := D (output part)
    037074 131127 JAZ 127          -> 037223, error if no datafield
    037075 125423 JMP I ,B 23      on to RESRV / RELES

LOGPH (010376-010445, SINTRAN-DATA_commoncode carve, L07 symbol LOGPH = 010376):

    010376 004377 STA -1
    010377 146101 COPY 0 DD        D := 0
    010400 156772 SAD ZIN SHR 6    A := number SHR 6 (group), D := low 6 bits at the top
    010401 156367 SHD ZIN SHR 11   D := 2 * (number AND 77B)
    010402 171037 SAT 37
    010403 141056 SKP IF DT GRE SA skip if 37B >= group
    010404 124034 JMP 34           -> 010440: A, D := 0 (no device)
    010405 171032 SAT 32           group 32B: handled as group 1
    010406..010426                 group 1 / 32B path
    010427 057015 LDX I ,X 15      X := CNVRT(group)  (pointer 010444 = 004327)
    010430 133010 JXZ 10           start 0 -> no device
    010431 146017 RADD SD DX       X := X + D
    010432 146161 COPY ST DD
    010433 051012 LDT I 12         T := bank (word at 006620)
    010434 143310 LDATX 1          A := phys(T, X+1)
    010435 143321 LDXTX 2          X := phys(T, X+2)
    010436 144017 SWAP SD DX
    010437 146142 EXIT

The only limits on the number are: not 100B-177B (037063), group not above 37B (010403), a non-zero
group start (010430) and a non-zero datafield (037074). Nothing reads the group's count word.
3403B passes every one: `3403 AND 177700 = 3400`, group 34B, start 144432.

The routine that copies LOGPH during start-up does check: `XLOGPH` in `NPL-SOURCE-2/NPL-CLEAN/12-EX-MRES-SINA.NPL`
line 1072-1077 tests the entry against `ENTAB` (the end of each group) and calls ERRFATAL. The
LOGPH that monitor calls use has no such test. That is how ND wrote it, not something nd100x left out.

Manual: Appendix B of ND-860228.2 (SINTRAN III Monitor Calls) lists logical device numbers up to the
range 3300-3377 and no range from 3400 up. So 3403B is not a device number the manual defines.

## 3. The two traces (live, nd100x lane 2, 2026-11-30)

Probe (temporary, not kept): `MONITOR_CALL(122B, n, 1, 1, st)`, and `123B` when st = 0, for
n = 7, 1737 (3311B), 1795 (3403B). nd100x with `--debugger-no-pause`, breakpoints at 037061 (A > 1),
037075 and 010622, CPU ring on. The ring shows PC, word and A for each instruction.

Good call, 3311B (group 33B, a real batch-queue device, `D3300+023/BQ10I; BQ10O % 3311` in the
listing): 037060 A = 003311, 037061 AND -> 003300, skip taken, LOGPH 010400 A = 33B, the skips at
010403 (taken), 010406 (not taken, JMP), 010414 (not taken, JMP to 010427), 010434 LDATX A = 075245,
010435 LDXTX, back at 037073 A = 075231 (output datafield), 037074 not zero, 037075. Status 0, no halt.
Device 7: the same path, datafields 054245 / 054260.

Failing call, 3403B: the same instructions, same skips; 010434 LDATX gives A = 030746 (phys 1:144441),
LDXTX X = 014751 (phys 1:144442), 037073 A = 014751, 037075. RESRV marks 014751 reserved (status 0).
Then the 123B on 3403B: same lookup to 014751, then

    037160 LDX I 52        X := 023337 (this program, BAK01)
    037163 LDA ,B 0        115552   (word 0 of 014751, not 0)
    037165 LDA ,B 1        023337   = X, reserved by me
    037166 SKP IF DA EQL SX         taken
    037206 JPL I 37        -> 010610 BRELEASE, B = 014751
    010614 LDT I 106       T := 004020 (RTSTA)
    010615 SKP IF DB MGRE ST        014751 >= 004020: taken
    010617 LDT 104         T := 031041
    010620 SKP IF DB MLST ST        014751 < 031041: not skipped
    010622 JPL I 102       -> ERRFATAL (stopped here)

Every skip, compare and shift above gives what the ND-100 instruction set defines for the values
shown, and the loaded words equal both the debugger's physical read and the generated table. An
emulator fault would have to give exactly the values ND's own L07 build gives.

## 4. What it means

On a real ND-100 with this generation, 122B on 3400B-3777B reads past the empty groups. 3402B and
3403B take words after EN999 as a datafield and write "reserved" into them; 3403B lands in RTREC + 4
and the release stops the machine. A program must not reserve numbers the generation does not
define. ndmonlib already refuses 122B there by name (ndmonlib BUGS.md M2). Not checked: a real
machine. The YAML `emulation:` block in NDInsight is not changed, since the verdict is the same as
in the m11 note.
