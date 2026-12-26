# ILLEGAL MONITOR CALL from a background program: the check in SINTRAN III's code - carve, 2026-12-26

MON lane high. All numbers octal. Tags: **[V]** read in the L07 bytes, **[S]** a name from SYMBOL-1-LIST L07,
**[I]** inferred, **[OPEN]** not read.

## The question

ndmonlib ends a background program with `ERROR 00 AT <the word after the MON>; ILLEGAL MONITOR CALL` and the
call number for 100B, 105B, 124B, 125B, 133B and 142B. Each rests on lane-2 probes (105B: RTSA, MOTHU, MSR1;
125B: MFRA, MFRB, MFRC; 142B: MONWG, MONOU). Round 66's five such rows (COS-FSART-E02, XMSG-XROUT-L03,
COS-COSP-VSX-E02 at 142B; TCPP-D02 at 125B; UE-PSERVER-C03 at 105B) are SAME as lane 2 with the same addresses
(nd100-instruction-diffs-2026-12-23.md sections 17-19). The 105B handler's comment said the check in SINTRAN's
code "has not been read". Where is it?

## Not in the worker: ABORT and RTCHE (025-S3IRPIT, base 032000) [V]

105B runs on level 1 in page table 10, so in 025-S3IRPIT (NDInsight `SINTRAN/OS/35-MON-CALL-LEVEL-AND-PAGE-TABLE.md`
row 105). `MCTAB[105B]` = ABORT 036721.

| Address | Word | What it does |
|---|---|---|
| 036721 | `JPL I 104` | through 037025 = 000372 **GET1** [S]: the one parameter |
| 036722 | `JPL I 104` | through 037026 = 032150 **RTCHE** [S]: check the RT program address |
| 032150-032153 | `LDA ,B 20`; not 0 -> 032154; else `LDA I 22` (032174 = 004007 **RTREF**), `STA ,B 20` | address 0 means the caller's own RT description |
| 032154-032157 | X := A; `LDT I 20` (032175 = 004323 **RTEND**); `SKP IF DA MLST ST`; `JMP 12` | at or above RTEND -> 032171 |
| 032160-032161 | `SUB I 16` (032176 = 004020 **RTSTA**); `JAN 10` | below RTSTART -> 032171 |
| 032162-032170 | divide by 26; remainder 0 -> `EXIT` | not on a 26-word step -> 032171 |
| 032171-032173 | `JPL I 6` (032177 = 012201 **9ERRA**) with the word 030061 after it, then `JPL I 5` (032200 = 010325 **RETXI**) | the refusal of a bad address |

So ABORT's own check lets 0 and every real RT description through. Lane 2 refused both (RTSA: 0; MSR1:
14671B, an RT description). The refusal is therefore made before ABORT runs.

## In the class routine: BMCAL (026-S3IMPIT, base 032000) [V]

The MON dispatch runs a class routine before the worker (CALLP -> `TYPET[2*class + BACKG]`; NDInsight
`SINTRAN/CARVING-HANDOFF.md` section 3a). The call table page gives class 1 and the background routine
**BMCAL** for 100B, 105B, 124B, 125B, 133B and 142B, and only for these among the ILLEGAL MONITOR CALL
handlers in ndmonlib (rows 100, 105, 124, 125, 133, 142 of that page). BMCAL = 032247, BBCAL = 032253,
ILMER = 032214 [S].

| Address | Word | What it does |
|---|---|---|
| 032247 | 055045 `LDX I 45` | X := word 032314 = 004007 **RTREF**: the caller's own RT description |
| 032250 | 046017 `LDA ,X 17` | A := RT description word 17, ACTPRI: the PCR SINTRAN loads for the program (XSETU's `STA ,X 17` ... `TRR PCR`, ESCBL-WRITERS carve; NPL CC-P2-COMMON 020046 `A=:CURPROG.ACTPRI; *TRR PCR`) |
| 032251 | 175215 `BSKP ONE 10 DA` | bit 1 set -> skip the next word |
| 032252 | 125036 `JMP I 36` | bit 1 clear: through 032310 = 032214 **ILMER** |
| 032253 | (BBCAL) | bit 1 set: on as an ordinary background call |

PCR bits 0-1 are the ring. So **a background program on ring 0 or 1 gets ILMER for every class-1 call,
whatever its parameters; on ring 2 or 3 the call goes on to its worker** [V for the instructions; that bits
0-1 of ACTPRI are the ring is the ND-100 PCR layout, I].

## What this means for ndmonlib

- The refusal is one rule for all six calls: the ring of the caller, read before the worker. It does not
  depend on the address (105B), the device and flag (125B) or the numbers (142B).
- ndmonlib today refuses only the measured parameter cases and stops by name on the others (105B: other
  addresses; 125B: other devices and flags). By the code, those other cases are refused the same way **if
  the program runs on ring 0 or 1**. Every lane-2 measurement so far (SYSTEM and LANE2, terminals 1 and 47B)
  was refused, so those programs ran on ring 0 or 1 [I].
- What ring a background program gets (from its user, from LOAD-BINARY or from the :PROG file) is NOT
  VALIDATED. Widening ndmonlib's refusal to every parameter needs that first, or one more lane-2 case per
  call with an unmeasured parameter.
- That ILMER prints `ERROR 00 AT ...; ILLEGAL MONITOR CALL` and the number is measured on lane 2, not read
  in ILMER's bytes [OPEN].
