# Cross-compiler gaps, measured 2026-12-17 (plan-cross-compilers.md step 1)

Measurement only: no compiler code changed. Our compiler: a fresh Debug build of the working tree at HEAD
a3f76d8fe (other sessions' uncommitted changes in it). Real compilers: PLANC-500 G under nd500x
(`tools/oracle/planc500-oracle.sh`, one run per probe) and PLANC-100 F under nd100x
(`tools/oracle/planc100-oracle.sh --batch`, shell lane, `ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`).
Both machines are complete; what is still open is under "Not reached".

## Which names were measured

- **ND-500**: every `tests/oracle` probe whose `.diag` says `0 DIAGNOSTICS`, minus the names on `tests/bytes/MATCH`,
  `tests/bytes/OPEN` and the `programs` list of `e2e_nd500.c`: **450**, the same count as `work-left-2026-12-14.md`.
- **ND-100**: every `tests/oracle100` probe whose `.diag` says `0 DIAGNOSTICS`, minus every list of `e2e_nd100.c`
  (`must`, `must_object`, `object_only`, `ndchat_object`, both `open` lists) and minus the names in
  `tests/oracle100-fe/MANIFEST`: **611**, not the 550 of the work-left page. The script that made 550 was not saved,
  so the difference is not explained (2129 sources compile clean today against 2125 then; the lists have changed
  since). Plus the **212** programs of `tests/tutorial/MANIFEST`.

## Comparison rules

- ND-500: the `bytes_nd500` rule, by a copy of `tests/bytes/bytes_nd500.c` built in the scratch folder with its
  lists and real objects pointed at the new real results (the repository's lists and goldens untouched).
- ND-100: `tools/oracle/nd100-diff/cmp.sh` (our object through `imgcmp.py` against the real BRF: the checked-in
  `tests/nd100-golden/NAME.BRF` where there is one - 85 of the 611 - else the one F made in this run).

## ND-500 (450 probes)

| Group | Count |
|---|---|
| equal to the real object, byte for byte | 306 |
| differs from the real object | 22 |
| ours refuses what G compiles | 103 |
| ours compiles, but nd500-as fails on our text | 4 |
| the real object could not be loaded by our loader (ndlink), so no comparison | 2 |
| G's clean compile not reproduced in this run (the oracle run lacked the probe's set-up) | 9 |
| real object made, but left out of the comparison by a fault of this run's harness | 4 |
| G refuses too | 0 |
| **total** | **450** |

Notes on the groups:
- "not reproduced": seven of the nine have a `$INCLUDE` the run did not put on the machine (read in the source;
  PRE09's compile log says `ILLEGAL MODULE TERMINATION`): LKN20, PRE09, PRE10, PRE11, QO16, QP08, QP09. QP11 is
  compiled after another file (`$CONSTANT` from QP11A, read in its source comment), which the run did not do;
  QP12 GUESS, NOT VALIDATED: the same cause. All in `pre/`.
- "real object not loadable": pre/CMD05, pre/CMD24 (`bytes_nd500` says "the real object could not be loaded").
- "left out": dcl/K4P122, dcl/K4P217, exp/QE01, pre/CMD12 - their real runs finished (summary: compile ok) but
  their line was lost from the run's list of finished probes, so they were not put on the comparison list.
- exp/QF25 differs only in `$DATE`: the real data bytes read "DECEMBER 17," (the day of this run). Not a gap.
- nd500-as fails: dcl/EXS05, dcl/QR01, exp/QH13 (assembler crash, status 139, no message); exp/QP01 (status 256).

### ND-500 lists

**Ours refuses what G takes, by refusal text:**

- 10 - error[F1004]: not compiled yet: this standard routine: dcl/QR11, dcl/QR14, dcl/STJ29, dcl/STK29, dcl/STL18, dcl/STL29, exp/QL06, exp/QM23, exp/QO13, exp/QP24
- 8 - error[F1004]: not compiled yet: this kind of data-element in an expression: dcl/K4P162, dcl/K4P347, dcl/K4P350, dcl/K4P351, dcl/K4P352, dcl/K4P353, exp/QG19, exp/QG26
- 7 - error[F1004]: not compiled yet: $OPTION ARRAY-INDEX-CHECK (it changes the code the real compiler makes): dcl/K4P193, dcl/K4P197, dcl/K4P227, dcl/K4P228, pre/LKN13, pre/OPT1, pre/QG12
- 6 - error[F1004]: not compiled yet: a store into this kind of data-element: dcl/ADP09, dcl/K4P268, dcl/STH12, exp/QE38, exp/QE56, exp/QF09
- 6 - error[F1004]: not compiled yet: nested modules: dcl/K4P210, dcl/MOD08, dcl/QL20, dcl/QL21, dcl/QM18, dcl/QO11
- 4 - error[F1004]: not compiled yet: INISTACK that is not the first statement of its routine: dcl/INI08, dcl/STI10, dcl/STM03, dcl/STM10
- 4 - error[F1004]: not compiled yet: a store of a part of an array that is not BYTES, or of a BYTES parameter: dcl/K4P402, dcl/QD42, exp/QE50, gen/GEN21
- 4 - error[F1004]: not compiled yet: this kind of start value: dcl/QF36, dcl/QF37, dcl/QF42, dcl/QF43
- 4 - error[F1004]: not compiled yet: $LIBRARY-MODE ON (library marks in the object): pre/CMD06, pre/CMD11, pre/CMD28, pre/QG13
- 4 - error[F1004]: not compiled yet: $OPTION SQUEEZE (it changes the code the real compiler makes): pre/OPT2, pre/OPT6, pre/OPT8, pre/QG11
- 3 - error[F1004]: not compiled yet: EXPORT with ALIAS: dcl/EXS04, exp/QH01, exp/QH02
- 3 - error[F1004]: not compiled yet: a routine with this kind of heading: dcl/K4P128, exp/QG17, exp/QG18
- 3 - error[C010]: 'RTN' has a type that does not fit here: dcl/QR24, exp/QE30, exp/QF05
- 3 - error[F1004]: not compiled yet: ERRETURN in the main program, in a routine inside a routine or inside FOR over a list: exp/QF20, exp/QM15, exp/QO05
- 3 - error[F1004]: not compiled yet: $OPTION BOOLEAN2-ENUMERATION2 (it changes the code the real compiler makes): exp/QF27, pre/LKN15, pre/OPT9
- 2 - error[F1004]: not compiled yet: this kind of array or this number of indexes: dcl/K4P165, dcl/QL14
- 2 - error[F1004]: not compiled yet: a part of something that is not an array data-element: dcl/K4P411, dcl/K4P412
- 2 - error[F1004]: not compiled yet: SIZE of this: dcl/MD06, dcl/PKD01
- 2 - error[F1004]: not compiled yet: a packed data-element whose layout is not measured for this machine (the limits are named in src/planc/fe/la: dcl/PKW02, dcl/PKW01
- 2 - error[F1004]: not compiled yet: ERRCODE outside ON ... ENDON: exp/QF19, exp/QJ11
- 2 - error[F1004]: not compiled yet: an INLINE routine with another word in its heading (not measured): exp/QH05, exp/QH06
- 2 - error[F1004]: not compiled yet: IMPORT (SYSTEM) and IMPORT (COMMON): exp/QJ05, exp/QK17
- 2 - (no text): exp/QK16, gen/GEN28
- 2 - error[F1004]: not compiled yet: $MODULE-LIBRARY-MODE ON (every routine a library module): pre/CMD07, pre/QG15
- 1 - error[F1004]: not compiled yet: this use of a component of some bits in a RECORD PACKED - only a read and a plain store are built (BUGS.md A2): be/PKU03
- 1 - error[F1004]: not compiled yet: an equivalence of another type or size than the data-element it lies on (not measured): be/PKU11
- 1 - error[F1004]: not compiled yet: IMPORT of this kind of data-element: dcl/EXS06
- 1 - error[F1004]: not compiled yet: a REAL in this place (line 14): dcl/K4P323
- 1 - error[F1004]: not compiled yet: an INCASE range with an end that is not known at compile time (PLANC-500 G 0800D190 takes the word +18 of th: dcl/K4P397
- 1 - error[F1004]: not compiled yet: this kind of array as a parameter: dcl/PKR04
- 1 - error[F1004]: not compiled yet: a packed data-element whose layout is not measured for this machine (the limits are named in src/planc/fe/lay: dcl/PKR02
- 1 - error[C003]: expected ')' here, found ':=:': exp/QE19
- 1 - error[F1004]: not compiled yet: a part of an array (lo:hi): exp/QE31
- 1 - error[F1004]: not compiled yet: an index on this kind of data-element: exp/QF10
- 1 - error[F1004]: not compiled yet: ALIAS on a routine predeclaration: exp/QJ10
- 1 - error[C002]: ')' cannot stand here: pre/QK42

**Our assembly text makes nd500-as fail:** dcl/EXS05, dcl/QR01, exp/QH13, exp/QP01

**Differs (first differing place as bytes_nd500 reports it):**

| Probe | Where | Source line |
|---|---|---|
| be/IL06 | program area offset 5B (5): real: byte 34; ours: byte 4C | source line 17: ENDROUTINE |
| dcl/FWD07 | program area offset 46B (38): real: byte CF; ours: byte 80 | source line 17: xa.pb.vb + 1 =: n |
| dcl/IND03 | program area offset 76B (62): real: byte CF; ours: byte 80 | source line 21: IND(r.pc).v =: x |
| dcl/K4P257 | program area offset 15B (13): real: byte 4D; ours: byte 0C | source line 8: 1 =: q |
| dcl/K4P401 | program area offset 27B (23): real: byte 46; ours: byte 48 | source line 8: s(1:3) =: t(1:3) |
| dcl/NIC03 | data area offset 2274B (1212): real: the area is 1268 bytes long; ours: 1212 byt | source line 18: ENDROUTINE |
| dcl/QD23 | data area offset 2264B (1204): real: the area is 1208 bytes long; ours: 1204 byt | source line 3: VOID : v1 |
| dcl/QD25 | data area offset 2265B (1205): real: the area is 1208 bytes long; ours: 1205 byt | source line 3: INTEGER RANGE (5:1) : r1 |
| dcl/QD34 | data area offset 2264B (1204): real: the area is 1208 bytes long; ours: 1204 byt | source line 7: LABEL READ : l1 |
| dcl/QF02 | data area offset 2265B (1205): real: byte 00; ours: byte 49 | source line 3: INTEGER RANGE (5:1) : y |
| dcl/QG04 | data area offset 2264B (1204): real: the area is 1208 bytes long; ours: 1204 byt | source line 3: VOID READ : v |
| dcl/QM11 | data area offset 2314B (1228): real: byte 00; ours: byte 49 | source line 14: var1 : v |
| exp/QE21 | program area offset 63B (51): real: byte 0C; ours: byte 23 | source line 8: 2 =: b =: c(b) |
| exp/QE45 | program area offset 55B (45): real: byte 07; ours: byte 1F | source line 7: FOR i IN s DO |
| exp/QF25 | data area offset 2264B (1204): real: byte 44; ours: byte 4A | source line 3: BYTES READ : d := $DATE |
| exp/QH09 | program area offset 102B (66): real: byte 1A; ours: byte 0D | source line 11: SIZE n + 1 =: k |
| exp/QH16 | program area offset 40B (32): real: byte 0C; ours: byte C3 | source line 9: DISPOSE q |
| exp/QJ12 | program area offset 62B (50): real: byte 0C; ours: byte 0D | source line 15: out : OUTPUT(1,'I4',v1.f) |
| exp/QK18 |     QK18, names: the real object defines #XS (D 2264B); ours does not       real defines #XS = D 2264B       o | |
| exp/QM19 |     QM19, names: the real object defines FOUR (D 10B); ours does not       real defines TWO = D 0B       real  | |
| exp/QN10 | program area offset 304B (196): real: byte 4A; ours: byte 21 | source line 15: 0 =: c(1) =: c(2) |
| gen/GEN23 | program area offset 53B (43): real: byte C4; ours: byte 81 | source line 18: np.next.val =: x |


The "differs" rows are listed by first difference, not grouped by cause: no cause was read in this step.
GUESS, NOT VALIDATED, from the place only: QD23, QD25, QD34, QG04 (data area 4 bytes short, a VOID / RANGE / LABEL
data-element) and NIC03 may share one data-layout cause.

## ND-100 (611 probes + 212 tutorial programs)

Real PLANC-100 F was run on all of them (first run stopped at the cap; the rest on 2026-12-17 in batches of 40,
shell lane, `ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`). "F refuses" = F's compile gave an ERROR or did not finish.

| Group | Probes | Tutorial |
|---|---|---|
| equal to the real object | 359 | 100 (2 of them F gave warnings only) |
| differs from the real object | 8 | 14 (3 with F warnings only) |
| ours refuses what F compiles | 244 (1 with F warnings only) | 47 (1 with F warnings only) |
| F refuses too | 0 | 51 |
| **total** | **611** | **212** |

The largest group by far: 166 probes refused with "an inline assembly instruction of a form that was not measured"
(BUGS.md A1), and 28 more with "an inline assembly instruction with ,B behind a name" - 196 of the 244 probe
refusals are inline assembly. In the tutorial the largest refusal groups are start values (9) and more than one
module in a source file (5).

GUESS, NOT VALIDATED, from the first differing word only: SY01-SY03 and T1509 may differ by the compile date,
as exp/QF25 does on the ND-500 (cmp.sh compiles ours with the 1988 date of the old oracle pack; F ran today).
**Differs (first differing word, imgcmp.py):**

| Program | F | First difference |
|---|---|---|
| DBV2 | ok | word 461 (1-based 462): ours P 135034, real P 135033   612 words, real 611   entries differ:    ours [('MAIN', 346, 'MAIN')]     real [('MAIN', 345, ' |
| PKM9 | ok | word 702 (1-based 703): ours P 170417, real P 170401   1120 words, real 1115 |
| SY01 | ok | word 503 (1-based 504): ours P 005034, real P 004060 |
| SY02 | ok | word 535 (1-based 536): ours P 005041, real P 004010   634 words, real 616 |
| SY03 | ok | word 501 (1-based 502): ours P 004606, real P 004060 |
| TRAP2 | ok | word 453 (1-based 454): ours P 135164, real P 135165   722 words, real 723 |
| TRAP3 | ok | word 353 (1-based 354): ours P 170777, real P 044136   561 words, real 562 |
| TY02 | ok | word 514 (1-based 515): ours P 135016, real P 135015   542 words, real 541 |
| T0204 | warnings | word 520 (1-based 521): ours R 000457, real R 000456 |
| T0211 | warnings | word 520 (1-based 521): ours R 000457, real R 000456 |
| T0307 | ok | word 477 (1-based 500): ours P 170777, real P 044170 |
| T0411 | ok | word 466 (1-based 467): ours P 135110, real P 135107   663 words, real 662 |
| T0512 | ok | word 612 (1-based 613): ours P 055010, real P 045010 |
| T0602 | warnings | word 557 (1-based 560): ours P 135177, real P 135175   1050 words, real 1046 |
| T0712 | ok | word 576 (1-based 577): ours P 055042, real P 045042 |
| T0713 | ok | word 533 (1-based 534): ours P 146055, real P 061106 |
| T1107 | ok | word 521 (1-based 522): ours P 170777, real P 044124   736 words, real 737 |
| T1201 | ok | word 525 (1-based 526): ours P 006000, real P 055145   1007 words, real 1010 |
| T1509 | ok | word 455 (1-based 456): ours P 045125, real P 042105   550 words, real 553   entries differ:    ours [('MAIN', 315, 'MAIN')]     real [('MAIN', 318, ' |
| T1708 | ok | word 473 (1-based 474): ours P 171400, real P 000000   1140 words, real 1131   entries differ:    ours [('MAIN', 315, 'MAIN')]     real [('MAIN', 316, |
| T1903 | ok | word 721 (1-based 722): ours R 001346, real R 001350   1514 words, real 1516 |
| T2104 | ok | word 536 (1-based 537): ours P 135175, real P 135176   1003 words, real 1004 |

**F refuses too:** T0104 (failed (the compiler did not come back in 120 s, see compile.log)), T0207 (2 diagnostics), T0208 (1 diagnostics), T0209 (5 diagnostics), T0304 (4 diagnostics), T0310 (2 diagnostics), T0312 (3 diagnostics), T0408 (1 diagnostics), T0503 (14 diagnostics), T0504 (6 diagnostics), T0505 (4 diagnostics), T0508 (failed (no summary line from PLANC-100)), T0509 (4 diagnostics), T0607 (6 diagnostics), T0610 (3 diagnostics), T0707 (2 diagnostics), T0709 (9 diagnostics), T0803 (7 diagnostics), T0901 (2 diagnostics), T0904 (18 diagnostics), T0905 (3 diagnostics), T0907 (4 diagnostics), T0908 (2 diagnostics), T1004 (8 diagnostics), T1008 (2 diagnostics), T1010 (3 diagnostics), T1013 (1 diagnostics), T1205 (4 diagnostics), T1211 (2 diagnostics), T1212 (2 diagnostics), T1304 (8 diagnostics), T1403 (6 diagnostics), T1501 (failed (the compiler did not come back in 120 s, see compile.log)), T1502 (failed (the compiler did not come back in 120 s, see compile.log)), T1503 (1 diagnostics), T1505 (10 diagnostics), T1508 (4 diagnostics), T1511 (2 diagnostics), T1602 (4 diagnostics), T1605 (1 diagnostics), T1802 (6 diagnostics), T2001 (4 diagnostics), T2002 (8 diagnostics), T2003 (7 diagnostics), T2004 (3 diagnostics), T2005 (6 diagnostics), T2006 (4 diagnostics), T2007 (2 diagnostics), T2015 (1 diagnostics), T2105 (3 diagnostics), T2106 (8 diagnostics)

**Ours refuses what F compiles (probes), by refusal text:**

- 166 - error[F1004]: not compiled yet: an inline assembly instruction of a form that was not measured (BUGS.md A1): ID04, IE10, IM020, IM021, IM022, IM023, IM024, IM025, IM026, IM027, IM028, IM037, IM038, IM039, IM040, IM041, IM042, IM043, IM044, IM045, IM046, IM047, IM048, IM050, IM051, IM052, IM053, IM054, IM056, IM058, IM059, IM060, IM061, IM062, IM063, IM064, IM065, IM066, IM072, IM077, IM078, IM080, IM081, IM082, IM083, IM089, IM090, IM095, IM100, IM101, IM127, IM128, IM138, IN23, IN24, IN25, IN26, IN30, IO01, IO02, IO04, IO05, IO06, IO49, IQ020, IQ021, IQ022, IQ023, IQ024, IQ025, IQ026, IQ027, IQ028, IQ037, IQ038, IQ039, IQ040, IQ041, IQ042, IQ043, IQ044, IQ045, IQ046, IQ047, IQ048, IQ049, IQ050, IQ051, IQ052, IQ053, IQ054, IQ056, IQ058, IQ059, IQ060, IQ061, IQ062, IQ063, IQ064, IQ065, IQ066, IQ068, IQ069, IQ072, IQ073, IQ074, IQ075, IQ076, IQ077, IQ078, IQ080, IQ081, IQ082, IQ083, IQ089, IQ090, IQ095, IQ100, IQ101, IQ127, IQ128, IQ138, IR01, IS02, IS03, IS05, IT05, IT06, IT07, IT08, IT09, IT10, IT15, IT22, IT23, IT24, IT25, IT31, IT32, IT33, IT35, IT36, IT37, IT38, IT39, IT40, IT41, IT42, IT43, IT44, IT49, IT50, IT51, IT52, IT54, IT55, IT56, IT57, IT60, IW11, IW12, IW13, IW21, IW22, IW23, IW24
- 28 - the ND-100 back end does not compile this yet: an inline assembly instruction with ,B behind a name (nd100-as cannot write the word the real compiler : IO25, IO27, IO38, IO39, IO40, IX03, IZ01, IZ02, IZ03, IZ04, IZ05, IZ06, IZ07, IZ08, IZ09, IZ10, IZ11, IZ12, IZ13, IZ14, IZ15, IZ16, IZ17, IZ18, IZ19, IZ20, IZ21, IZ22
- 5 - the ND-100 back end does not compile this yet: a store or a call inside an arithmetic expression (the order the real compiler works the operands out i: NQ8, NP4, NP7, XI09, XI23
- 4 - the ND-100 back end does not compile this yet: ++ or -- of an element, a component or a 32-bit place as a value (the real compiler describes the addre: BE10, XI12, XI17, XI19
- 3 - the ND-100 back end does not compile this yet: an inline assembly instruction with I, ,X or * in front of or behind a local or a parameter (not measur: IX01, IX02, IX04
- 3 - the ND-100 back end does not compile this yet: the value of a call through a routine pointer (PLANC-100 F writes wrong code for it, BUGS.md nd100 D44): NP2, NP5, NP6
- 2 - error[F1004]: not compiled yet: CONVERT between this type and REAL (only INTEGER from and to a REAL): CI41, CI42
- 2 - the ND-100 back end does not compile this yet: arithmetic on 32-bit values (INTEGER4, a wide RANGE): DBP1, XI11
- 2 - error[F1004]: not compiled yet: an operand of an inline assembly line that is not an INTEGER data-element (BUGS.md A1): IE08, IE09
- 2 - error[F1004]: not compiled yet: a REAL literal near the ends of the range on the ND-100 (BUGS.md nd100 D45): RK03, RK04
- 2 - error[F1004]: not compiled yet: ++ and -- on a REAL on the ND-100: RP02, RP07
- 2 - the ND-100 back end does not compile this yet: an inline assembly JPL behind a PLANC name (the list of address words writes the word twice, the real c: IZ23, JA25
- 2 - the ND-100 back end does not compile this yet: OUTPUT of a REAL literal outside the range derived (BUGS.md nd100 D45): RM11, RM44
- 2 - the ND-100 back end does not compile this yet: ++ or -- as a value in this place (only the shapes of tests/oracle100 XI01 to XI23 that were measured a: XI10, XI13
- 2 - the ND-100 back end does not compile this yet: a statement that is not a store or a call: XI18, XI20
- 1 - error[F1004]: not compiled yet: this use of a component of some bits in a RECORD PACKED - only a read and a plain store are built (BUGS.md A2): BE11
- 1 - error[F1004]: not compiled yet: a routine with this kind of heading: DBP2
- 1 - the ND-100 back end does not compile this yet: an element of an array of records with an index that is worked out, as the right operand of an operator: DRB3
- 1 - the ND-100 back end does not compile this yet: a value that has to wait in a word of the stack element inside a handler (BUGS.md nd100 D32): HN7
- 1 - error[C010]: 'IND' has a type that does not fit here: NQA
- 1 - error[F1004]: not compiled yet: a routine, a constant or a label as the operand of an inline assembly instruction (BUGS.md A1): IO24
- 1 - error[F1004]: not compiled yet: this kind of array as a parameter: PKL1
- 1 - the ND-100 back end does not compile this yet: OUTPUT of this kind of BOOLEAN (with a call or a store in it): PKN1
- 1 - error[F1004]: not compiled yet: a packed data-element whose layout is not measured for this machine (the limits are named in src/planc/fe/layout.inc):: PKN4
- 1 - error[F1004]: not compiled yet: arithmetic on two REAL literals outside what is measured (BUGS.md nd100 D45): RM42
- 1 - error[F1004]: not compiled yet: SIZE of this: RMD5
- 1 - error[F1004]: not compiled yet: this kind of start value: SVC
- 1 - error[F1004]: not compiled yet: a store of a BOOLEAN into BYTES, or of a value into a BYTES parameter: TM24
- 1 - error[F1004]: not compiled yet: a store of a whole array or of text: TM25
- 1 - the ND-100 back end does not compile this yet: a store or a call inside a relation: XI07
- 1 - error[C021]: the array is indexed with more indexes than it has dimensions: XN36
- 1 - error[F1004]: not compiled yet: a WRITE parameter that is not a plain data-element of the parameter's size: XW16

**Ours refuses what F compiles (tutorials), by refusal text:**

- 9 - error[F1004]: not compiled yet: this kind of start value: T0902, T1301, T1302, T1306, T1307, T1308, T1309, T1310, T1311
- 5 - the ND-100 back end does not compile this yet: more than one module in a source file: T1401, T1402, T1405, T1406, T1407 (built 2026-12-23, B44: four equal, T1402 at D15)
- 3 - the ND-100 back end does not compile this yet: a store or a call inside an arithmetic expression (the order the real compiler works the operands out i: T0301, T0308, T0313
- 3 - the ND-100 back end does not compile this yet: OUTPUT of this kind of BOOLEAN (with a call or a store in it): T0501, T0903, T1007
- 3 - the ND-100 back end does not compile this yet: arithmetic on 32-bit values (INTEGER4, a wide RANGE): T1202, T1207, T1210
- 2 - the ND-100 back end does not compile this yet: an expression the ND-100 back end does not make code for yet: T0311, T1011
- 2 - error[F1004]: not compiled yet: this form of FOR over a linked list: T1203, T1209
- 2 - error[F1004]: not compiled yet: this kind of linked list: T1208, T1213
- 1 - the ND-100 back end does not compile this yet: a statement that is not a store or a call: T0302
- 1 - warning[C007]: the value of this expression is not stored anywhere: T0309
- 1 - the ND-100 back end does not compile this yet: an OUTPUT format that is empty or longer than 128 characters: T0403
- 1 - error[F1004]: not compiled yet: the value of OUTPUT or INPUT that is not the first thing its statement works out, or on the ND-100 (not measured): T0405
- 1 - the ND-100 back end does not compile this yet: a store or a call inside a relation: T0510
- 1 - the ND-100 back end does not compile this yet: a call or a store among the operands of AND or OR, as a value: T0511
- 1 - error[F1004]: not compiled yet: FOR ... IN REVERSE over a list: T0603
- 1 - error[F1004]: not compiled yet: this standard routine: T0708
- 1 - error[F1004]: not compiled yet: CONVERT or FORCE to or from this type: T0711
- 1 - error[F1004]: not compiled yet: a store of a whole array or of text: T0805
- 1 - error[F1004]: not compiled yet: a store of a single value into a whole array that is not BYTES: T0806
- 1 - error[F1004]: not compiled yet: this kind of data-element in an expression: T0809
- 1 - error[F1004]: not compiled yet: a row of an array of BYTES of this kind, or on the ND-100 (not measured): T0810
- 1 - the ND-100 back end does not compile this yet: the value of a call through a routine pointer (PLANC-100 F writes wrong code for it, BUGS.md nd100 D44): T1204
- 1 - error[F1004]: not compiled yet: FOR with a pointer as its control variable over this (only over an array data-element, not IN REVERSE, is built): T1206
- 1 - the ND-100 back end does not compile this yet: this kind of condition (XOR, a store, a part of a data-element): T1303
- 1 - the ND-100 back end does not compile this yet: an operator on 32-bit values the ND-100 back end does not make code for (++ and --: not measured): T1305
- 1 - the ND-100 back end does not compile this yet: the value of OUTPUT on the ND-100 (not measured): T1705

## ND-100, measured again 2026-12-23 (plan-cross-compilers.md step 3)

Same method as above: the names by the rule of "Which names were measured" (the lists of `e2e_nd100.c` and
`tests/oracle100-fe/MANIFEST` as they are today), real PLANC-100 F on all of them in one batch (`--batch`, shell lane,
`ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`; 568 sources, 931 s, 1 fell back to SINTRAN), ours a fresh Release build of the
working tree compared by the rule of cmp.sh (imgcmp.py against `tests/nd100-golden/NAME.BRF`, else F's object of this
run). The probe list is **356**, not 611: the names built since 2026-12-17 are on the e2e lists now (the inline
assembly round 99fd078fa and the others) and so leave the list. Ours was measured AFTER the set round below, so the
four set tutorials it built count as equal here.

| Group | Probes | Tutorial |
|---|---|---|
| equal to the real object | 302 | 104 (+2 where F gave diagnostics) |
| differs from the real object | 8 | 10 (+3 where F gave diagnostics) |
| ours refuses what F compiles | 46 | 42 |
| F gave diagnostics or did not finish, ours refuses | 0 | 51 |
| **total** | **356** | **212** |

"F gave diagnostics" is the count F printed; whether they were errors or warnings was not read for this table. The
differs rows are the same programs as on 2026-12-17 except T0712 (equal now). Refusals of ours where F compiles, by
text, the largest first:

| Count | Refusal (short) | Names |
|---|---|---|
| 5+3 | a store or a call inside an arithmetic expression | NP4 NP7 NQ8 XI09 XI23; T0301 T0308 T0313 |
| 0+6 | sets on the ND-100, the forms not built yet (a set constant, NOT, AND, OR, XOR; a member that is worked out; FOR over a set) | T1302 T1303 T1310 T1311; T1305; T1306 |
| 0+5 | more than one module in a source file (built 2026-12-23, B44; T1402 now at D15) | T1401 T1402 T1405 T1406 T1407 |
| 2+3 | arithmetic on 32-bit values | DBP1 XI11; T1202 T1207 T1210 |
| 3+1 | the value of a call through a routine pointer (F writes wrong code, BUGS.md nd100 D44) | NP2 NP5 NP6; T1204 |
| 4 | ++ or -- of an element, a component or a 32-bit place as a value | BE10 XI12 XI17 XI19 |
| 1+3 | OUTPUT of a BOOLEAN with a call or a store in it | PKN1; T0501 T0903 T1007 |
| 3+1 | inline assembly of a form not measured (BUGS.md B42) | IM138 IN30 IQ138; IO24 (an operand that is a routine, a constant or a label) |
| 2+1 | a statement that is not a store or a call | XI18 XI20; T0302 |
| 1+1 | a start value of a record with a record in it | SVC; T0902 |
| 1+1 | a store or a call inside a relation | XI07; T0510 |
| 2 each | ++ or -- as a value in this place; OUTPUT of a REAL literal outside the range, a REAL literal near the ends (D45); CONVERT between this type and REAL; ++ and -- on a REAL | XI10 XI13; RM11 RM44; RK03 RK04; CI41 CI42; RP02 RP07 |
| 2 each (tutorial) | an expression the back end does not make code for; this kind of linked list; FOR over a linked list | T0311 T1011; T1208 T1213; T1203 T1209 |
| 1 each | probes: DRB3, HN7, BE11, RM42, TM25, TM24, DBP2, PKN4, XW16, PKL1, RMD5, XN36 (C021), NQA (C010); tutorials: T1705, T0403, T0511, T0708, T0809, T0405, T0805, T0806, T0810, T1206, T0603, T0711 | |

### Built in this round: sets on the ND-100 (the largest group before the round: 8 tutorials stopped at "this kind of start value", T1301 T1302 T1306-T1311)

Measured on PLANC-100 F with new probes tests/oracle100 SU01-SU06 (real BRF objects in tests/nd100-golden; SU01-SU04
and SU06 equal word for word after the round and on the e2e_nd100 list, each seen differing or refused first; SU05
equal except IN REVERSE, B43):

- SU01, start values: the bit image of the ND-100 size, member n bit n MOD 16 from the top of word n / 16 (seven days
  one word, 0:20 two, 0:99 eight): `(mon:fri)` 174000B, `(0, 15, 16, 20)` 100001B 104000B.
- SU02, a store of a whole set: the copy of a record of as many words (LDA I / STA I; LDD I / STD I; the loop SAX 7 ...
  JPC).
- SU03, IN as a condition: one or two words `AND * 15 (31) ; ADD * (SAD 0) ; COPY SA DT ; LDA I (LDD I) set ; EXR ST ;
  SHA ZIN SHR 17`, eight words `LDX * ; SAT 17 ; RAND SA DT ; SHA ZIN SHR 4 ; RADD SA DX ; LDA * (SHA 0) ; RADD SA DT ;
  LDA ,X 0 ; EXR ST ; SHA ZIN SHR 17`; then the jump as for a BOOLEAN in A. A constant member is loaded like any value.
- SU04, INSERT and REMOVE: a constant member `LDX * ; LDA ,X k/16 ; BSET ONE/ZRO (15 - k MOD 16) DA ; STA ,X k/16`; a
  member in a data-element, every size: `LDX * ; SAD ZIN SHR 4 ; RADD SA DX ; SHD ZIN SHR 14 ; SHD 3 ; LDT * (BSET
  ONE/ZRO 170 DA) ; RSUB SD DT ; LDA ,X 0 ; EXR ST ; STA ,X 0`.
- SU05, FOR over an enumeration with a constant limit (T1301 needed it): counted in place and compared without sign
  (`LDA I d ; AAA 1 ; STA I d ; SAT 6 ; SKP DT MLST SA ; JMP`), not the INTEGER loop - built. IN REVERSE down to the
  first value F writes `SKP DA MLST ; JMP`, which never ends by itself (real-compiler-faults.md 1.10a); built in
  the next round below (BUGS.md B43).
- SU06, ABS of a set: the bits of the ND-100 size (16 for 0:10 where the ND-500 rule gave 32; 32, 128, 256; 7 for seven
  days), loaded, then COPY SA DA.

Result: T1301, T1307, T1308, T1309 equal to F word for word. Not built, refused by name: a set constant, NOT, AND, OR,
XOR, a set that is a local or a parameter, a member that is worked out (an element, an expression), IN on a set of four
or sixteen words, FOR over a set - the 6 tutorials of the table.


### Built in the next round (2026-12-23, after the table above): the refusal groups of the table

Each name below was compared alone after the round, ours against F's object of the batch above or of a new F run
(cmp.sh rule), and is equal word for word; the new probes tests/oracle100 SX01-SX09 have their real BRF objects in
tests/nd100-golden and stand on the e2e_nd100 list with XI09, XI11, XI12, XI17, XI19, XI23, PKN1 and SU05. The table
above was NOT measured again as a batch; the counts below are the table moved by these single comparisons.

- **A store or ++ beside a simple operand** (XI09, XI23, T0301, T0308, T0313; probes SX01-SX04): a store on the left
  with a simple right operand is the normal code; a store on the right of + or * with a simple left operand is the
  operands swapped; `k - ++i` goes through the stack temporary; `k / (i =: j)` stores first, then divides by the place
  stored to (emit100.c binary_early, incr_site).
- **++ and -- of an element** (XI12, XI17, XI19, SX05): a word element of a module array, the index a constant
  0..127 (`LDX *` base ; `AAX k`, none for 0) or a 16-bit data-element (`LDT I i ; LDX * ; RADD ST DX`), then
  `LDA ,X 0 ; AAA ±1 ; STA ,X 0` (emit100.c incr_elem). 32-bit, constant index (XI11): `LDX * ; AAX 2k ; LDD ,X 0 ;
  RINC DD ; RADD ADC DA ; STD ,X 0` (emit100_long.inc).
- **OUTPUT of a BOOLEAN with a call or a packed bit in it** (PKN1, T0903, T1007) and **XOR of two BOOLEAN
  data-elements** (T0501, SX06: the same place on both sides is `COPY SA DT`, not a second load) (emit100_data.inc).
- **Sets** (T1302, T1303, T1305, T1306, T1310, T1311; probes SX07-SX09): AND, OR, XOR and NOT of one-word sets
  (NOT turns all 16 bits; the relations shift the bits behind the last member out), the same on two words with the
  32-bit operators, a set constant stored (copied from a text behind the routine), a member worked out, IN on 16
  words (the 8-word form), IN of a set worked out, the six relations of two one-word sets (`SHA ZIN SHR`/`SHT` of the
  unused bits, then SKP and RAND), FOR over a one-word set (lower.c set_word100_*, set_relation, for_set_members;
  emit100_set.inc set_cond_jump).
- **FOR over an enumeration IN REVERSE** down to its first value (SU05, BUGS.md B43 fixed): F's
  `SKP DA MLST ; JMP top`, from a mark on the IR relation (ir.h enum_loop_end), never JAP.

Left of the groups, and why:

- NP4, NP7, NQ8 now stop at the value of a call through a routine pointer (F writes wrong code, BUGS.md nd100 D44):
  that row is 6+1 now.
- BE10 now stops at `ia(1) :=: ia(5)`, "a statement that is not a store or a call": that row is 3+1.
- DBP1, T1202, T1207, T1210 are pointers to arrays and records (ADDR, NIL, NEW, descriptors stored with STF), not
  32-bit arithmetic; not built.
- More than one module (T1401, T1402, T1405, T1406, T1407): built 2026-12-23 (BUGS.md B44 closed). F writes one
  BRF file with one BEG..END unit per module and one EOF; ours writes one nd100-as object per module and aout2brf
  writes them as the units of one file. F's AFR and AFL groups are not needed: AFR adds to a word already loaded and
  AFL leaves zero words (ND-60.066.04 lines 1311, 1336, 1339), so F's units and ours load the same words, and the
  word of BUMP that "differs" is F's `0` with `AFR 1,5` behind it, 1 when loaded, the same as ours. T1401, T1405,
  T1406, T1407 are equal to F, object and program file (on the e2e_nd100 list). T1402 stops at a record stored
  into a record (BUGS.md nd100 D15).

| Group (moved by the comparisons above) | Probes | Tutorial |
|---|---|---|
| equal to the real object | 309 (+SU05, counted under "differs" or not: not read) | 116 |
| ours refuses what F compiles | 39 | 30 |
### Built in the round after (2026-12-23): records into records, NEW and DISPOSE, `:=:`

Measured on PLANC-100 F (shell lane) with new probes tests/oracle100 SW01, SW02, SW04, SW05, SW06 and the
tutorials T1202, T1207, T1402 (copied into tests/oracle100); the real objects and program files are in
tests/nd100-golden. Each name was seen refused or differing first; SW01, SW02, SW04, SW05, BE10, T1202,
T1207 and T1402 are now equal, object and program file, and are on the e2e_nd100 list. The table above was
NOT measured again as a batch.

- **A record stored into a record** (T1402, SW01; BUGS.md nd100 D15): a whole record into or out of an
  element whose index is worked out (index times record words into a word of the stack element, the source
  loaded, `LDX ,B t ; STD ,X I base`; one, three and four words have their own forms) and an IMPORTed record
  as the source, through its REF word (emit100_rec.inc rec_copy_velem).
- **NEW ... IN an array and DISPOSE** (T1202, T1207, SW04, SW05; BUGS.md nd100 D55): the array's descriptor
  at X + 6, the bytes in A, `JPL I (5NEW`, one word of the stack element taken; behind 5NEW `JPL I (5ERET`
  also under a handler (real-compiler-faults.md 2.48); DISPOSE is the pointer in A (from X when X holds it)
  and `JPL I (5DISPOS` (emit100.c new_value, dispose_statement). These were in the row "arithmetic on 32-bit
  values": the value of NEW is four bytes in the IR.
- **`:=:`** (BE10, SW02; D55): not an exchange - the value is stored and the whole is the old content. For a
  data-element place `LDA I old ; LDT value ; STT I place` (also as a value); for a word-element place the
  old content waits in a word of the stack element around the plain store (emit100.c change_statement).

Left, and why:

- DBP1: pointers to an INTEGER array and to BYTES. On the ND-100 such a pointer is a descriptor of three
  one-word words (`ADDR ia =: ap` is `SAA 4 ; COPY SA DD ; SAA 1 ; LDT * ia ; STF I ap`, `NIL =: an` is
  `STZ I an`, `IND(ap)(2)` is `LDX I ap ; AAX 2 ; LDA ,X 0`; measured again with probe SW03, real object in
  tests/nd100-golden). The front end lays the descriptor out in 4-byte words (lower.c desc_word), so it
  needs a layout change for the ND-100 first: not built.
- T1210: NEW without IN (5DEMAND). The code is `SAA 4 ; JPL I (5DEMAND ; JPL I (5ERET`, but the count word
  behind 5ENTR is then 4 for a record of 4 bytes; one program does not give that rule. Refused by name.
- `j + 1 :=: ia(4)` (SW06, measured, real object kept; not on the list): refused by name (D55).

| Group (moved by the comparisons above) | Probes | Tutorial |
|---|---|---|
| equal to the real object | +1 on the table above (BE10) | +3 (T1202, T1207, T1402) |
| ours refuses what F compiles | -1 | -3 |

(Differences, not totals: whether the table above already counts the four tutorials of B44 was not read.)

### Built in the second round (2026-12-23): pointers to arrays, NEW without IN, `:=:` of a worked-out value

The three items left above are built. Measured on PLANC-100 F (shell lane), real objects and program files in
tests/nd100-golden; new probes tests/oracle100 SW07 to SW10, and DBP1 and the tutorial T1210 given real objects
(T1210 copied into tests/oracle100). SW03, DBP1, SW06, SW07, SW08, SW09, SW10 and T1210 are equal to the real
object and program file and are on the e2e_nd100 list. SW03 and DBP1 were seen refused before the change, and
SW09 was seen to differ (count word 7, real 6) before its rule was put right. The others were refused by name in
the code before. The table above was NOT measured again as a batch.

- **Pointers to arrays and BYTES** (SW03, DBP1; BUGS.md nd100 D55): the descriptor follows the target. lower.c
  desc_word takes the word size as a third of the target's descriptor (4 bytes on the ND-500, 2 on the
  ND-100), so the ND-500 layout is unchanged. Rules and real code: BUGS.md D55. `NIL =: ap` clears the first word only
  (real-compiler-faults.md 2.49).
- **NEW without IN** (SW07 to SW10, T1210): `SAA bytes ; JPL I (5DEMAND ; JPL I (5ERET`. It takes one word of the
  stack element, given back at once. The count word is one more than without it for 2, 4 and 6 bytes, and still
  only one more for two NEWs (SW09).
- **`j + 1 :=: ia(4)`** (SW06): value into a word of the stack element, old content into a second one, the
  store through the X that still holds the index, old content into A.

| Group (moved by this round) | Probes | Tutorial |
|---|---|---|
| equal to the real object | +7 (SW03, DBP1, SW06 to SW10; SW07 to SW10 are new probes) | +1 (T1210) |
| ours refuses what F compiles | -3 (SW03, DBP1, SW06) | -1 |

Inline assembly left on the ND-100: 3+1 in the table measured 2026-12-23 above (BUGS.md B42: IM138, IN30,
IQ138; IO24). The 166 of the 2026-12-17 table are no longer refused (plan-cross-compilers.md, 2026-12-18 row, and
commit 99fd078fa).

## ND-100, measured again 2026-12-23, second time (after dae201d7e)

Same method as "ND-100, measured again 2026-12-23": the names by the rule of "Which names were measured" (the lists of
`e2e_nd100.c` and `tests/oracle100-fe/MANIFEST` as they were at dae201d7e), real PLANC-100 F on all of them
(`planc100-oracle.sh --batch`, shell lane, `ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`, three batches over the one list; all
559 sources have a result), ours a fresh Release build of the working tree compared by the rule of cmp.sh. **347
probes** (356 before: the names built in the rounds since are on the e2e lists now) and the **212** tutorial
programs. Ours was measured before and after the round below; both are given. T1401, T1402, T1405, T1406 and T1407
(more than one module) are counted equal by e2e_nd100, where they are on the list: cmp.sh compares only the first
module (it reports T1401, T1402, T1405 as differing and fails on T1406, T1407).

| Group | Probes, before | Probes, after | Tutorial, before | Tutorial, after |
|---|---|---|---|---|
| equal to the real object | 302 | 311 | 124 (+2 where F gave diagnostics) | 126 (+2) |
| differs from the real object | 8 | 8 | 10 (+3 where F gave diagnostics) | 10 (+3) |
| ours refuses what F compiles | 37 | 28 | 21 | 19 |
| F gave diagnostics, ours refuses | 0 | 0 | 52 | 52 |
| **total** | **347** | **347** | **212** | **212** |

Differs, the same names as before: DBV2, PKM9, SY01, SY02, SY03, TRAP2, TRAP3, TY02; tutorials T0307, T0411, T0512,
T0713, T1107, T1201, T1509, T1708, T1903, T2104 (F with diagnostics: T0204, T0211, T0602).

**Counts that disagree with the sections above** (the sections were moved by single comparisons): the tutorial
refusals were 26 after B44, then -3 and -1, so 22 by those moves; measured: 21. "F gave diagnostics, ours refuses"
was 51, measured: 52 (F gave diagnostics for 57 tutorials in all, 56 before). Which one tutorial moved between the
groups was not read: the earlier per-name lists were not saved.

Refusals of ours where F compiles, by text, after the round (28 probes + 19 tutorials):

| Count | Refusal (short) | Names |
|---|---|---|
| 3 | an inline assembly instruction of a form that was not measured (BUGS.md A1, B42) | IM138 IN30 IQ138 |
| 1 | a routine, a constant or a label as the operand of an inline assembly instruction (A1) | IO24 |
| 2 | ++ or -- as a value in this place | XI10 (`ia(++ i) =: k`), XI13 (`-- a4 + ++ b4 =: c4`) |
| 2 | ++ and -- on a REAL | RP02 RP07 |
| 2 | CONVERT between this type and REAL | CI41 CI42 |
| 2 | OUTPUT of a REAL literal outside the range derived (D45) | RM11 RM44 |
| 2 | a REAL literal near the ends of the range (D45) | RK03 RK04 |
| 1 | arithmetic on two REAL literals outside what is measured (D45) | RM42 |
| 1+1 | this kind of start value | SVC; T0902 |
| 1+1 | a store of a whole array or of text | TM25; T0805 |
| 0+2 | this kind of linked list | T1208 T1213 |
| 0+2 | this form of FOR over a linked list | T1203 T1209 |
| 1 each (probes) | a component of some bits in a RECORD PACKED (A2) BE11; an element of an array of records worked out as a right operand DRB3; a waiting value inside a handler (D32) HN7; a store of a BOOLEAN into BYTES TM24; a routine with this kind of heading DBP2; a packed layout not measured (A2) PKN4; a WRITE parameter not of the parameter's size XW16; a BYTES component as an array parameter PKL1; SIZE of this RMD5; front-end errors XN36 (C021) and NQA (C010) | |
| 1 each (tutorial) | this standard routine T0708; this kind of data-element in an expression T0809; the value of OUTPUT or INPUT T0405, T1705; an OUTPUT format empty or over 128 characters T0403; a store or a call inside a relation T0510; a single value into a whole array T0806; a row of an array of BYTES T0810; a call or a store among the operands of AND or OR T0511; FOR with a pointer over this T1206; FOR IN REVERSE over a list T0603; CONVERT or FORCE T0711; `:=:` used as a value with locals T1011 | |

### Built in this round (2026-12-23): the largest groups of the table

Each name was seen refused first (the "before" column), measured on F with listings (`planc100-oracle.sh --batch`,
lists on, the program run), and is equal to F's object by cmp.sh after the round; the real objects and program files
are in tests/nd100-golden, the names on the `must` list of e2e_nd100.

- **The value of a call through a routine pointer** (7: NP2 NP4 NP5 NP6 NP7 NQ8; T1204; BUGS.md nd100 D44). New
  probes tests/oracle100 NV01 to NV08. F's wrong code copied (real-compiler-faults.md 1.21): in `IND(fp)(arg) =:
  place` and `IND(fp)(arg) op x =: place` the store is worked out with the argument in place of the call, constants
  folded (`IND(fp)(3) * 5` is `SAA 17`), then `LDX ,B -176 ; STA ,X 6 ; LDX ptr ; JPL ,X 0 ; JPL I (5ERET` with what A
  holds (lower.c `ptr_value_store100`, ir.h `arg_in_a`): NP2, NP4, NP5, NP7, NQ8, NV01, NV02, NV08. As the whole
  argument of a call or the number of OUTPUT F is right and ours writes the ordinary call (`call_prelim`,
  `ptr_arg`): NP6, NV04, NV05, T1204. Left: NV07 (two parameters, right in F; one probe), NV03 and NV06 (F gives a
  diagnostic).
- **++ and -- of an element of a 32-bit array as a statement** (XI18, XI20): `LDX * ; AAX 2k` or `LDA I i ; SHA 1 ;
  LDX * ; RADD SA DX`, `LDD ,X 0`, ++ `RINC DD ; RADD ADC DA`, -- `SAT -1 ; COPY CM1 DL ; RADD ST DD ; RADD ADC SL
  DA`, `STD ,X 0` (emit100_long.inc `long_incr_elem_statement`).
- **++ in a relation** (XI07): `IF ++ i > 3` is `LDA I i ; AAA 1 ; STA I i ; SAT 3 ; SKP DT LST SA ; JMP`, the ++ as a
  value beside a constant (emit100.c `cond_jump`).
- **`a :=: b :=: c`** (tutorial T0302, copied into tests/oracle100): the inner change, its old content in a word of
  the stack element, then `LDA I c ; LDT ,B t ; STT I c` (emit100.c `change_data`).

Not built in this round, measured with listings (real code read, objects not kept): XI10 `ia(++ i) =: k` is `LDX I i ;
AAX 1 ; STX I i ; LDA ,X I ia ; STA I k`; XI13 `-- a4 + ++ b4 =: c4` keeps the first pair in `,B -172`, then `COPY SD
DT ; COPY SA DL ; LDD ,B -172 ; RADD ST DD ; RADD ADC SL DA`; T0510 `(5 =: c) > 3` inside OR is `SAA 5 ; STA I c ; SAT
3 ; SKP DT LST SA`. Each is one probe.

### Moves of the round after (2026-12-23): linked lists, ++ as an index and in 32-bit pairs, NV07

Each name was seen refused by ours first, measured on PLANC-100 F (`planc100-oracle.sh --batch`, listings on, the
program run), and is equal to F's object by cmp.sh after the round; real objects and program files in
tests/nd100-golden, the names on the `must` list of e2e_nd100. New probes: tests/oracle100 LP01 to LP06, XP01 to XP06,
XP11 to XP14, NV09 to NV11; the tutorials T1203, T1208, T1213 copied there.

| Group | Rule (where) | Evidence (F) | Built | Left |
|---|---|---|---|---|
| FOR over a linked list | the front end's form (cur := head, test, body, cur := cur.link, test) with a pointer of ONE word on the ND-100 (lower.c `for_linked_list`) | `LDA I head ; STA I cur ; JAZ past ; body ; LDX I cur ; LDA ,X 1 ; STA I cur ; JAF top` (LP01, LP06: no LDX when the body left X on cur; LP02: `NIL =: head` before it gives `STZ I cur`) | LP01 LP02 LP06, T1203 | - |
| INSERT, APPEND, REMOVE | the pointer into A (COPY SX DA when X holds it), `LDX *` the address of the head; INSERT in line `LDT ,X 0 ; STA ,X 0 ; COPY SA DX ; STT ,X k`; APPEND and REMOVE `SAT k ; JPL I (5APPD` / `(5REMV`, no error exit word (emit100.c `list_statement`) | LP03, LP04, LP05; T1203, T1208, T1213 | LP03 LP04 LP05, T1203 T1208 T1213 | T1209 now DIFFERS (BUGS.md nd100 D56): `last.link =: q.link ; q =: last.link` takes q from X (`COPY SX DA`) where ours loads it - an ordinary store, not a list statement; a head that is not a data-element of the module is refused by name |
| `++ i` / `-- i` as the index of a word element | `LDX I i ; AAX 1 (-1) ; STX I i`, A kept; for a store into the element the index first (emit100_data.inc `index_to_x`, `index_form`) | XI10, XP01 (--), XP02 (`+ 5` behind), XP04 (`99 =: ia(++ i)`), XP05 | XI10 XP01 XP02 XP04 XP05 | XP03 (index of a 32-bit array: `LDA I i ; AAA 1 ; STA I i ; SHA 1 ; COPY SA DX`, one probe), XP06 (two such indexes, each saved with `STX ,B t`, one probe): refused by name |
| two 32-bit ++ / -- as the operands of + or - | the left one's pair waits in the stack element (`STD ,B -172`), saved right in front of the right one's LDD (behind its `SAT -1 ; COPY CM1 DL`); `b4 - -- a4` the general minus (emit100_long.inc `long_incr_left`, `long_incr`; emit100.c `incr_site` counts the ++) | XI13, XP11, XP12, XP13, XP14 | XI13 XP11 XP12 XP13 XP14 | `++ a4 + b4` (a ++ on the left with a plain place on the right) not measured, refused |
| a pointer call with two parameters, stored | the ordinary call, value in A (emit100.c `ptr_two`, `call_prelim`); F's wrong code of D44 is for ONE parameter only | NV07 (`IND(fq)(3, 4) =: g` prints 7), NV09 (`(h, 4)`), NV10 (`+ 1`: AAA 1 behind the call), NV11 (`(ia(2), h)`) | NV07 NV09 NV10 NV11 | two parameters in an IF or as an argument: not measured, refused |

Not built in this round:
- **Start values SVC, T0902** (`book : b1 := ('PLANC manual', (1986, 5, 17), 310)`): the start value is not the
  problem. F lays the record out in another way than ours (the INTEGER2 at byte 14, each INTEGER1 a word of its own,
  BUGS.md T5; this comes from the comment in lower.c `init_nested` and was not measured again in this round), so
  every use of such a record would be wrong too. That is a layout job and was not started; it stays refused by name.
- T1208 on F prints "this line is never printed": `q REMOVE head:link` of a record that is not in the list did not
  stop the program on the shell lane (measured; why was not read). Ours calls the same 5REMV.
- **The REAL rows (D45)**: not reached in this round.
- **Single names** of the table above: not reached.

### Moves of 2026-12-24: a pointer X holds (D56), ++ in 32-bit and two-element indexes, the record layout (T5)

Each name was seen refused or differing in ours first, measured on PLANC-100 F (`planc100-oracle.sh --batch`, shell
lane, listings on, the program run, 0 diagnostics each), and is on the `must` list of e2e_nd100; real objects and
program files in tests/nd100-golden. New probes in tests/oracle100: QL01 to QL08, XP07 to XP10, XP15 to XP18, RLY1 to
RLY11; T1209 copied there.

| Group | Rule (where) | Evidence (F) | Built | Left |
|---|---|---|---|---|
| a pointer that X holds as the value of a store (D56) | when X holds the value of a one-word pointer data-element of the module (`rec_ptr_in_x`: X was loaded with it for a component, by a store or a load), `q =: place` takes it with COPY SX DA (emit100.c `statement_eval`) | `p.link =: q.link ; q =: p.link` LDX I q ; STA ,X 1 ; COPY SX DA ; LDX I p ; STA ,X 1 (QL01, T1209); a store into q.num before (QL02, QL03, QL08), a load `q.num =: i` (QL04), a store of another pointer (QL05, QL06); the target a plain pointer (QL02, QL06, QL08) or a component (QL01, QL03 to QL05); another pointer is LDA I r (QL07) | QL01-QL08, T1209 | other reads of such a pointer (a relation, an argument, OUTPUT): not measured, the general way |
| `++ i` / `-- i` as the index of a 32-bit element | the ++ as a value, then as any worked-out index: LDA I i ; AAA +-1 ; STA I i ; SHA 1 ; COPY SA DX for a value, the index waiting in STA ,B t for a store into the element (emit100_long.inc) | XP03, XP07 (--), XP08 (j), XP16 (`+ b4` behind); stores XP09 (`c4 =: la(++ i)` ... SHA 1 ; STA ,B -172 ; LDD I c4 ; LDX ,B -172 ; STD ,X I la), XP17 (--), XP18 (a sum stored: the sum first in STD ,B -172, then the index in STA ,B -170, as for a plain index) | XP03 XP07 XP08 XP09 XP16 XP17 XP18 | any other store or call inside such an index: refused by name |
| two word elements with ++ / -- indexes, + or - | each index LDX I x ; AAX +-1 ; STX I x and saved (STX ,B -172, STX ,B -171), the left first; then LDX ,B -172 ; LDA ,X I ia ; LDX ,B -171 ; ADD / SUB ,X I ia (emit100_data.inc `incr_index_pair`) | XP06, XP15 (the order of the source, j first), XP10 (`-` and `--`) | XP06 XP10 XP15 | one such element beside another operand: not measured, refused |
| the record layout (BUGS.md T5) and start values | a record component starts on a word on the ND-100 (layout.inc, TY_RECORD); a start value fills BYTES of one dimension with lowest index 0 or 1 from their first used byte, and records inside (lower.c `init_nested`) | see the layout measurement below | SVC, RLY1, RLY3, RLY6 | RLY9, RLY10 differ: a component of the inner record is LDX * ; AAX 2 ; LDA ,X 0 in F (BUGS.md D57, open); T0902 now stops at OUTPUT of a BYTES component of an array of records; RLY2, RLY4, RLY5, RLY7, RLY8, RLY11 stop at OUTPUT of BYTES whose lowest index is 1 (both refused by name; probes kept, not on the list) |

**The record layout, measured (F's data words of the start values, octal).** Every component starts on a word;
INTEGER1 and INTEGER2 are a word each, INTEGER4 two, high word first (RLY1 `(1, 2, 3)` is 1 2 3; RLY6 INTEGER1,
INTEGER2, INTEGER1 is 1 3702 2; RLY8 INTEGER1, BYTES (1:2), INTEGER4 is 4 000141 061000 1 103240). BYTES lie from the
start of their word with index 0 in the high byte: lowest index 1 leaves the high byte of the first word unused
(RLY2 t(1:12) 000141 061143 ... 066000, seven words; RLY4 t(1:5) three; RLY5 t(1:4) between two INTEGERs 000141
061143 062000), lowest index 0 does not (RLY3 t(0:11) six words 060542 ...). The component behind BYTES that end in
a high byte starts on the next word (RLY5: 062000 then the INTEGER 11; RLY7 t(1:3), which end in a low byte, then
INTEGER1: 000141 061143 4). A record as a component starts on
a word as well: BYTES t(0:2) then a record of INTEGER2 and INTEGER1 is 060542 061400 3702 5 (RLY9), t(0:4) then
INTEGER and BOOLEAN 060542 061544 062400 454 1 (RLY10), t(1:2) 000141 061000 3702 5 (RLY11), and SVC's
`('PLANC manual', (1986, 5, 17), 310)` 000120 ... 066000 3702 5 21 466. Ours laid a record component at the next
byte (SVC's date at byte 13, RLY9's at byte 3, refused as "not a whole word"); now at the word. Not measured: BYTES
with a lowest index other than 0 or 1 as a component with a start value, an array other than BYTES as a component
with a start value (both refused by name).

Not reached in this round: the REAL rows (D45), the not-measured forms named above, the single names.

### Moves of 2026-12-24, second round: phase-R constructs 1 and 2, inline assembly routine names, D57 one level

Each name was seen refused or differing in ours first, measured on PLANC-100 F (`planc100-oracle.sh --batch`, shell
lane, listings on; the phase-R programs on booted SINTRAN with a copy of the pack that has a TCP-IP user added with
`ndtool --useradd`, as `phase-r-programs-2026-12-24.md` describes), and is equal to F's object by cmp.sh after the
round; real objects (and program files where loaded) in tests/nd100-golden. New probes in tests/oracle100: NS71 to
NS75, PB01 to PB06, AU01 to AU16 (each with its diagnostics), RLZ1 to RLZ4.

| Group | Rule (where) | Evidence (F) | Built | Left |
|---|---|---|---|---|
| two imported names alike in their first 7 characters | two imported ROUTINES are taken: a word each in the list, both with the REF of the seven characters, shared by the calls of each name; an unused import writes no word (emit100_mod.inc `mod_two_imported_routines`, emit100_routines.inc `routine_word`) | NS71 (REF SLEEPER twice), NS74 (SLsleep, SLsleepShort, SLsleep: two words REF SLSLEEP, first and third call to the first), NS72, NS75 (unused: no word) | NS71 NS72 NS74 NS75, ECHOUD | NS73: two imported INTEGERs, also two words REF COUNTER, refused (the register memory knows an import by its text); an exported name beside an imported one not measured |
| the frame words of a part of BYTES passed as an argument | lowest index worked out and highest worked out: the lowest index waits in the first free word P, the three words at P + 1; highest a constant: the three words first (emit100_part.inc) | PB01 ,B -172 / -171, PB02 -170 / -167, PB03 and TESTUI -164 / -163, PB04 -165 / -164, PB06 -167 / -166; PB05 and SA1 (constant highest) the other order | PB01-PB06, TESTUI | a highest index that is a data-element beside a waiting lowest: not measured, the constant's order |
| a routine name in `$*` behind LDA, STA, ADD, JPL (B42) | JMP I (JPL I behind JPL) to the word of the list with the entry address, the word the calls use (asm100.inc `a1_mem`, format 103; emit100_asm.inc; emit100_regs.inc `asm_call`) | IO24 LDA main, AU03 LDA dbl, AU04 STA main, AU10 ADD dbl: 125020B; AU08 one word with a call; AU11 two lines one word; AU09 JPL dbl 135020B | IO24 AU03 AU04 AU08 AU09 AU10 AU11 | other words, flags or numbers with the name: refused |
| a PLANC word or "," as an outside name in `$*` (B42) | measured, not built: a PLANC word alone is a word with REF of it (RETURN, `RETURN 5`, THEN, ENDIF), behind LDA a JMP I to such a word; "," behind a number JMP I to REF "," | IM138, AU07, IQ138, AU15, AU12, AU13, AU14; IN30, AU16; ILL. REFERENCE(S) for FOO (AU01, AU05) and `SAA 5,6` (AU02) | - | IM138, IQ138, IN30 refused by name: the IR has no field for such a name, nd100-as cannot write REF "," |
| a component of a record inside a record of the module (D57) | rec_nested on the component (lower.c `field_place`); LDX * ; AAX i (none at word 0) ; op ,X k, X loaded again for every use, a word or a 32-bit pair (emit100_rec.inc RC_NESTED) | RLY9, RLY10 (inner at word 2), RLZ3 (word 3, a sum and stores), RLZ1 (word 0: no AAX, LDX again for r1.c behind), ECHOUD line 93 `0 =: myaddr.sin_addr.in_l1` LDD * ; LDX * ; AAX 2 ; STD ,X 0 | RLY9 RLY10 RLZ1 RLZ3, ECHOUD | RLZ2 (deeper: AAX 2 ; AAX 1, one AAX per level) and RLZ4 (behind a pointer: LDX I rp ; AAX 1) refused by name |

The phase-R programs: TESTUI and ECHOUD are F's objects (object list of e2e_nd100). ECHOPL and FINGER now stop at
"the address of an array element whose index is not a constant" (BUGS.md nd100 D15, lines 848 and 1573), ECHOSH at
"a STANDARD routine with INISTACK or an in-value" (D2): construct 1 is no longer what stops them.

Not reached in this round: the REAL rows (D45), the single names.

### Moves of 2026-12-24, third round: the REAL rows (D45), OUTPUT of BYTES (1:n) in a record, T0902 measured

Each name was refused in ours first and was then measured on PLANC-100 F (`planc100-oracle.sh --batch`, shell lane,
0 diagnostics each). After the round each is equal to F's object (cmp.sh) and on the `must` list of e2e_nd100. The
real objects and program files are in tests/nd100-golden. New probes in tests/oracle100: RK06 to RK09 (REAL start
values at the ends of the range) and RW01 to RW07 (OUTPUT of 112 REAL literals: powers of ten 1E24 to 1E75 and 1E-24
to 1E-75, digits of 2^55 and more, values from 2^255 up).

| Group | Rule (where) | Evidence (F) | Built | Left |
|---|---|---|---|---|
| a REAL literal, the ends of the range included (D45) | worked out in the four-word form step by step: each of the 17 digits is times 10 (the measured multiply), plus the digit (the add that loses shifted-out bits); then times 10 once per step of a net exponent above 0, or one division by 10^k made by k times 10; a net exponent below -76 is zero; the 9-bit exponent field wraps from 2^255 up (field 0: T = 0, no leading 1); a times-10 step whose exponents add to 256 and is normalised to 255 leaves bit 15 set; the minus turns bit 15 when word 0 is not 0; the three words are the cut of the four (realnum100.c `lit_wide`, `nd100_real_lit_cut`; lower.c) | 112 OUTPUT literals (RW01-RW07, every one found in F's list of words), RM11 (2^55 + 1, 3, 5, 7: cut), RM44, RM42; start values RK03, RK04, RK06 (1E-76 is 037404 134504 070223, 1.5E-76 zero), RK07 (4.0E76 140377 ..., 6.0E76 000000 002246 145752, 20.0E76 037401 ...). RK08 and RK09 (26 values) were predicted from the rule before F was run, and all matched | RK03 RK04 RK06-RK09 RW01-RW07 RM11 RM42 RM44 | a fold, a REAL8 start value or REAL8 use of a literal from 2^255 up: not measured, refused; a written exponent beyond 76: F says EXPONENT IS TOO LARGE, ours refuses |
| OUTPUT of a BYTES (1:n) component of a record of the module | as a module BYTES with lowest index 1: SAA n ; COPY SA DD ; SAA 1 ; LDT * (the record) ; AAT w (the component's word, none at word 0) ; STF ,X 12 ; JPL I (5UTBY (emit100.c `statement_output_text`) | RLY2, RLY4, RLY7, RLY11 (word 0), RLY5, RLY8 (AAT 1) | RLY2 RLY4 RLY5 RLY7 RLY8 RLY11 | a lowest index other than 0 or 1 inside a record: not measured, refused |

**T0902, measured and not built.** On F it prints the four lines of T0902.out. Ours refuses three constructs in it. F's code
for each, from its listing:
- `1986 + i =: shelf(i).bought.year` (a component of a record inside an element of an array of records): `... LDT ,B -172`
  (i times the element size) `; LDX * shelf ; RADD ST DX ; AAX 7 ; STA ,X 0`. The inner record is at word 7, the year at
  its word 0.
- `OUTPUT(1,'A',shelf(i).title)` (a BYTES (1:12) component of such an element): `LDA I i ; MPY * size ; STA ,B -172 ; SAA 14
  ; COPY SA DD ; SAA 1 ; LDT * shelf ; LDX ,B -172 ; RADD SX DT ; LDX ,B -176 ; STF ,X 12`.
- `OUTPUT(1,'I6',shelf(i).bought.year)`: `LDA I i ; MPY * size ; STA ,B -172 ; LDT ,B -172 ; LDX * shelf ; RADD ST DX ; AAX 7 ;
  LDA ,X 0 ; SAD SHR 20`.
These shapes come from one program, so they are not yet a rule seen on several probes. The next step is probes for each
shape (other element sizes, other component words, a lowest index of 0).

Not reached in this round: the single names.

## Emulator / monitor-call faults

- **ND-100 shell lane, MON 1B (INBT):** three tutorial compiles stop in shell mode, every time at the same place,
  and give a result only on a booted SINTRAN (shell-fallback.tsv): T0104, T1501, T1502. nd100x printed:
  `[STOP] MON 1B: the program waits for input on device 1B and the input has ended / at P=166141: A=000001
  D=000047 ...`. The compiler itself (PLANC-100 F) reads from device 1B during the compile; in the shell its
  input has ended, on SINTRAN it does not. Why the compiler reads there for these three sources was not looked at.
  A batch with fallbacks costs one SINTRAN boot more (77 s and 140 s for the two batches here). No other item fell
  back: 3 of the 521 compiles of the second run, none of the 247 of the first. Shell results were not compared with booted results for the items
  that did not fall back.
- **Why the first F run was slow (about 250 sources in 70 minutes).** Not reproduced. Measured today, shell lane:
  1 source 3 s; 40 sources 27-50 s; 200 sources in one batch 123 s (0.6 s each); 12 sources written to the
  Windows disk 11 s, the same as to the Linux disk. So neither the size of the batch nor the output folder on the
  Windows disk explains it. GUESS, NOT VALIDATED: during the first run every nd100x run of the shell lane waited on
  the machine-wide lock (`/tmp/nd100-lane.lock`, taken per nd100x run by `shell100.py`) while other sessions held
  it, and/or shared the processor with the four parallel ND-500 runs and the build started at the same time. The
  wait on that lock is not written to any log, so it cannot be checked afterwards.
- **ND-500 runs of the real programs** (nd500x, compiled and linked by the real G and ND Linker). Not analysed;
  whether these programs ran on an earlier lane was not checked, so it is not known whether these are emulator
  faults:
  - run trapped "[MMU] TRAP: indirect program capability on a plain fetch": CMD07, EXS01, EXS04, K4P184, K4P186,
    K4P193, K4P194, K4P197, K4P210, K4P217, K4P223, K4P227, K4P228, K4P358, K4P360, K4P364, QG15
  - run trapped "[MMU] TRAP: No data capability": QF20, QH05, QH06, QH16, QM10
  - run stopped "Invalid instruction 0x00 at PC=0x00000000": CMD19, QR24
  - link failed: CMD11, EXS08, QH14

## Not reached

- ND-100: the source line of each difference; booted-SINTRAN comparison of the shell results that did not fall
  back; the causes of the 22 differences (8 probes, 14 tutorial programs).
- ND-500: 13 probes (the 9 not reproduced, 4 left out); causes of the 22 differences.

New real results made by this run (not added to the repository): real PLANC-500 G objects and listings for the
446 ND-500 probes, and real PLANC-100 F objects and listings for 526 ND-100 probes and the 212 tutorial
programs, kept in the session scratch folder.

## ND-500 refusals against the manuals (2026-12-18)

The five largest ND-500 refusal groups, read against the manuals: RM = ND-60.117.5 PLANC Reference Manual,
UG = ND-860117-6 PLANC User Guide and Reference Manual (page numbers are the printed ones in the Markdown copies
in NDInsight). "Ours" is what the code at the refusal (`src/planc/fe/lower.c`) assumes. The real objects
are G's from the 2026-12-17 run.

| Group (probes) | What the manuals say | What ours assumed | Misunderstanding? |
|---|---|---|---|
| this standard routine (10): MONITOR_CALL used as a value or with no parameters (QL06, QM23, QO13, QP24, STJ29, STK29, STL29), BIT read (QR11, QR14), BIT_SIZE of a data-element (STL18) | RM p.200: `MONITOR_CALL(param1, ...)`, number and types of parameters vary, the first must be an INTEGER or a BYTES name. RM p.198: BIT reads or stores one bit, `BIT(int,3)` is bit 3 of `int`. RM p.198: BIT_SIZE takes a RECORD component or a simple data type; UG p.151 (line 663): "BIT_SIZE ... gives the size of variables in bits" | MONITOR_CALL is built as a statement only (`lower_monitor_call`); its value and the bare name fall to the generic refusal. BIT is not built as a value. BIT_SIZE of a data-element not built | No. The constructs are as the manuals say; ours only lacks them. Two differences of the real compiler from RM p.200, read in G's listings: a bare `monitor_call` (STJ29) is `CALL #MON_P,0B` - no number at all, count 0; `1 =: monitor_call` (STH12) is the same call and the store is dropped. RM p.198 and UG differ on BIT_SIZE: G takes a data-element (STL18: `W MOVE 40B` = 32) |
| this kind of data-element in an expression (8): IN with an array (K4P162), IN with a pointer-implied range `h:next` (K4P347, K4P350-353, QG19), FORCE of a record (QG26) | RM p.124 and p.149: the second operand of IN is a list that may hold identifiers, expressions or implied ranges; a pointer implied range runs until NIL (RM section 4.6). FORCE moves a value regardless of type (RM p.198, section 5.5) | `lower_name_value` finds no place for an array name or a record used as a value and refuses | No. Not built |
| $OPTION ARRAY-INDEX-CHECK (7) | RM p.262: "each access to an array element will be checked at either compile time or during execution"; UG p.150: after a bad index an `ON RANGEERROR` handler can run | Refused because the option changes G's code (directives.inc) and the check code is not measured | No |
| a store into this kind of data-element (6) | BIT as a store target: RM p.198. ERRCODE (QE56 `5 =: ERRCODE`): RM p.146 calls it a system variable set by ERRETURN; no text found that allows or forbids a store. ADP09, K4P268, QF09 are broken sources (an unclosed bracket, `ADDR(stack)` as a statement, `ADDR (a + 1)`) G compiles anyway; STH12 is the store into `monitor_call` above | Stores built only into data-elements with a place | No for BIT. The rest are error-recovery forms (owner 2026-12-14: no error-parity hunt) |
| nested modules (6) | RM p.220 (section 8.5): modules may nest to any level; an inner module reaches outer data only through EXPORT/IMPORT, "exactly the same as if the inner module was removed and compiled as a separate module"; TYPE and CONSTANT by IMPORT alone | One module per unit; any inner MODULE refused | No |

No group rests on a misreading of the manuals: every one is a construct that is simply not built yet.
For the IN group, `docs/real-compiler-faults.md` already records (2026-12-13) that G and F give TRUE for a
pointer implied range for every pointer tried.

Built on 2026-12-18; the object is equal to G's byte for byte (measured with bytes_nd500): QL06, QM23, QO13, QP24, STJ29,
STK29, STL29 (MONITOR_CALL as a value and the bare name) and STL18 (BIT_SIZE of an INTEGER). Still refused from
the first group: QR11, QR14 (BIT read: G writes `W STZ temp; W1 GETBI word,bit; IF = GO; W SET1 temp`), built later
the same day (rows 1 and 2 of the list below).

## ND-500: one list of constructs not built (2026-12-18)

Made from each probe's first refusal (our compiler, fresh build) and G's listing lines for the same source line
(`orc500/NAME/NAME.LIST` of the 2026-12-17 run). "Needed" is the work, not a measured design. The 8 probes built
on 2026-12-18 (above) are left out. The "differs" rows are listed by their first difference only: the cause of
each was not read yet.

| # | Construct | Probes | What G emits (from its listing) | Needed |
|---|---|---|---|---|
| 1 | BIT as a value | QR11, QR14 | `W STZ tmp; Wn GETBI i,bit; IF = GO +4; W SET1 tmp; W MOVE tmp,b` (bit a constant, or a data-element as BY1 operand) | BUILT 2026-12-18: QR11, QR14 equal G's objects. Shapes: a constant bit, `W STZ B.24B; W1 GETBI i,3B; IF = GO; W SET1 B.24B; W MOVE B.24B,b` (QR14); a bit in an INTEGER data-element, loaded as a word and given as the byte register, `W STZ B.24B; W1 := n; W2 GETBI i,BY1; IF = GO; W SET1 B.24B` (QR11). Bit 0 is the lowest (QR14: 8, bit 3, prints 1; RM p.198 "the fourth bit from the right"). Refused by name (not measured): a bit number that is an operation, BIT of anything but an INTEGER data-element; ND-100 and host refuse (real-compiler-faults.md) |
| 2 | BIT as a store target | QE38 | `W1 := 1B; W1 PUTBI i,3B` | BUILT 2026-12-18: QE38 equal G's object; the only shape measured is TRUE into a constant bit of an INTEGER data-element, the code of a one-bit component. Refused by name (not measured): any other value (FALSE too), a bit number that is not a constant; ND-100 and host refuse |
| 3 | IN with an array | K4P162 | `W TEST i; IF < GO; W COMP2 i,2B; IF > GO ...` (index range test, then the element) | BUILT 2026-12-19: K4P162 equals G's object. An array is its index set, as in FOR i IN array (CP 6.5); RM p.149 does not name it (real-compiler-faults.md). ND-100 refuses by name; the host builds it as the same range test |
| 4 | IN with a pointer implied range | K4P347, K4P350-K4P353, QG19 | `W2 := ADDR h (or W2 LADDR h); W1 := p; W3 := 4B (link offset); CLRK; CALL #NIP,0B; IF K RET; W TEST W1; IF = GO` (table under the list) | BUILT 2026-12-18, the 6 objects equal G's |
| 5 | IN with an element of an array of arrays | K4P165 | descriptor of `m(1)` built in the frame, then a loop with W COMP2 | BUILT 2026-12-19: K4P165 equals G's object. The descriptor of the row is built twice in the frame, once per bound, and each bound loaded into a register (real-compiler-faults.md). Refused by name: a row of a frame or parameter array, a row of non-words, a row index that is not a constant; ND-100 and host refuse |
| 6 | FORCE of a record to INTEGER | QG26 | `W MOVE p,i` (the record's first word) | BUILT 2026-12-19: QG26 equals G's object (real NRF/LIST in tests/bytes/golden, not on MATCH). Shape, G's listing line 10 (QG26.LIST): `p FORCE INTEGER =: i` with `pair : p` a record of the module holding one INTEGER is ONE instruction, `W MOVE p,i` (bytes at 15B-27B: LDI 2, then the two data addresses) - the record's word as stored, no load through a register; RM ND-60.117.5 p.198: FORCE moves the value regardless of type. Refused by name (not measured): any other record (another size or component, packed, a variant), a record of the frame or behind a pointer, FORCE of a record to another type; the ND-100 refuses, the host back end refuses the module |
| 7 | $OPTION ARRAY-INDEX-CHECK | K4P193, K4P197, K4P227, K4P228, LKN13, OPT1, QG12 | a test in front of the statement (table under the list) | BUILT 2026-12-18, the 7 objects equal G's |
| 8 | $OPTION SQUEEZE | OPT2, OPT6, OPT8, QG11 | NO difference: G's objects for OPT2 (`SQUEEZE ON`), OPT6 (`SQ ON`) and OPT8 (the name alone) are byte for byte the object of OPT4 (the same program without the option), the listings line for line the same; QG11 (`SQUEEZE ON`, a program with only INISTACK) is the object ours makes for it without the option. In G the $OPTION cases are entries 30-34 of the command jump table 080084E0; entry 08002AE7 jumps to the end of the command and stores nothing, beside 08002AE9 (ARRAY-INDEX-CHECK, bit 5 of 0800710C) and 08002AF5 (bit 11 of 0800710C). That 08002AE7 is SQUEEZE is taken from the order of G's name table (file offset 2F170), not read from the code that matches the name. G also holds the text SQUEEZE OPTION GENERATES INCORRECT CODE FOR THIS ROUTINE (0800B83C, used at 08013EF6); when it is given is not read. RM p.258-259 (ND-60.117.5, OCR lines 11017-11025): "optimization of memory requirements and execution speed will be attempted", initial OFF; the index lists it as "for code optimization on ND-100" (real-compiler-faults.md) | BUILT 2026-12-18: the option is taken on the ND-500 and changes nothing; OPT2, OPT6, OPT8, QG11 equal G's objects (real NRF/LIST in tests/bytes/golden, not on MATCH). The host and the ND-100 refuse it by name (not measured there) |
| 9 | $OPTION BOOLEAN2-ENUMERATION2 | QF27, LKN15, OPT9 | OPT9 (`$OPTION BOOLEAN2-ENUMERATION2 ON` before MODULE) and LKN15 (`$OPTION B ON`, the name cut to one letter): neither program has a BOOLEAN or an enumeration, and G's objects are the objects of the same programs without the option (our compiler writes nothing for the option and its objects equal G's). QF27 (the option behind MODULE, then `BOOLEAN : b` of the module, `OUTPUT(1,'I8',SIZE b)`): b is `(REP,1 2B)` at 2264B and the next data at 2266B - two bytes, not four - and SIZE b is the constant `W MOVE 2B,R.44B` (prints 2). RM ND-60.117.5 p.263: the option "forces the compilers for ND-500 and MC68000 to allocate two bytes for BOOLEAN and ENUMERATION variables, thus synchronizing data size with the ND-100"; User Guide ND-860117-6 (%BOOLEAN2-ENUMERATION2) gives ON, OFF, ++ and -- | BUILT 2026-12-19: QF27, LKN15, OPT9 equal G's objects (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH with domains made with the pinned clock, ndlink_oracle counts 317). The option taken on the ND-500 before the first data-element; from there a BOOLEAN is 2 bytes. Refused by name (not measured): the option after a data-element, OFF after ON, any BOOLEAN or enumeration but a BOOLEAN data-element of the outer module (routine data, parameters, arrays, records, pointers, enumeration types), and every BOOLEAN or enumeration value (comparisons, TRUE/FALSE, reading or storing a BOOLEAN) - their code for a 2-byte BOOLEAN is not measured. The ND-100 and the host refuse the option by name |
| 10 | Nested modules | K4P210, MOD08, QL20, QL21, QM18, QO11 | ONE module in the object (table below row 4) | BUILT 2026-12-18, the 6 objects equal G's |
| 11 | INISTACK not first in its routine | INI08, STI10, STM03, STM10 | all four are a second INISTACK straight after the first in the main program: ONE INIT with the array of the last one, the first leaves no code; `INISTACK (stack)` is `INISTACK stack`; INIT's size operand the shortest constant (STM10, 40 bytes: CD 28) (real-compiler-faults.md) | BUILT 2026-12-18, the 4 objects equal G's; INISTACK after another statement, a second one outside the main program, -g with a second one and a stack of 31 bytes or less refused by name (not measured) |
| 12 | Store of a part of an array (not BYTES) | K4P402, QD42, QE50, GEN21 | descriptor of each part into the frame: `Wi := lowest; W LADDR a(Wi); =: B.d+4; Wk := highest; Wk + (1-lowest)` (no add for lowest 1) `=: B.d`, twelve bytes per side and eight more per side never used (frame 74B); `IF < GO` behind the target; `W1 CLR; W2 CLR; W SMOVE` (real-compiler-faults.md) | BUILT 2026-12-18: K4P402, QD42, QE50 equal G's objects; GEN21 stays unequal for its line 39, a row of an INTEGER ARRAY ARRAY `m(1) =: m(2)`, refused by name (BUGS.md B33); a part and a whole array that is not BYTES refused (not measured) |
| 13 | Part of a part | K4P411, K4P412 | inner part's descriptor in twelve bytes, highest first: `W MOVE 3B,B.34B; W MOVE 1B,B.30B; W1 := address for index 0; W1 =: B.24B`; then the outer part `W2 := 1B; W3 LADDR IND(B.24B)(W2)` (BY3 for BYTES) into B.40B, no test of the outer bounds; `W SMOVE` / `BY SMOVE` to the whole target | BUILT 2026-12-18: K4P411, K4P412 equal G's objects; a part of a part as the target refused (not measured) |
| 14 | A part as a store target with a value | QE31 | `W1 := 2B; W2 LADDR a(W1); W2 =: B.40B; W3 := 3B; W3 + -1B; W3 =: B.34B; IF < GO; W2 CLR; W4 := 11B; W4 SFILL B.34B` (twelve bytes, no eight) | BUILT 2026-12-18: QE31 equal G's object; a part of BYTES, of a parameter, or a value that is no constant refused (not measured) |
| 15 | Start values of arrays of arrays and BYTES arrays | QF36, QF37, QF42, QF43 | the data words in order, short rows filled with 0 | BUILT 2026-12-18: no bounds given, so two dimensions from 0 - as many rows as the list, each as long as the FIRST inner list or text, a shorter row filled with zeros behind its values. QF36 `((1,2),(3,4))`: words 1 2 3 4, MAXINDEX 1 in both dimensions, `a(1,1)` is `W2 := 3B` (the fourth word); QF37 `('ab','cd')`: bytes abcd, MAXINDEX(ba,1) 1; QF42 `((1,2,3),(4,5))`: words 1 2 3 4 5 0; QF43 `('abc','de')`: bytes abcde and a 0 byte. All four equal G's objects; the ND-100 refuses the form by name (PLANC-100 F not measured) |
| 16 | $LIBRARY-MODE / $MODULE-LIBRARY-MODE | CMD06, CMD11, CMD28, QG13; CMD07, QG15 | no mark for a module that exports nothing; `LIB name` per exported name; a data module + one LIB module per routine (table below row 33) | BUILT 2026-12-18 for a module that exports nothing: CMD06, CMD28, QG13 equal G's; CMD11, CMD07, QG15 refused by name (BUGS.md B32) |
| 17 | EXPORT with ALIAS; ALIAS on a predeclaration | EXS04, QH01, QH02; QJ10 | read in the NRF records (ndlink --dump-nrf): `EXPORT first ALIAS 'ABCDEFG1'` on an INTEGER is `DDF ABCDEFG1` at the data-element (EXS04); `EXPORT r1 ALIAS 'XR1', r2 ALIAS 'XR2'` is `DEF XR1` / `DEF XR2` at each routine and `REF XR1` / `REF XR2` at each call in the module (QH02); `EXPORT r1 ALIAS 'XR1' OR 'YR1'` with no ALIAS on the routine is `DEF R1` and `REF R1`, the plain name, no text of the list (QH01); `r1? ALIAS 'XR1'` on a routine that is not exported puts no name in the object, the call `CALL #PCLC+offset` (APA), main first, r1 after it (QJ10). RM ND-60.117.5 p.260: the OR list belongs to $LIBRARY-MODE, with an ALIAS also on each routine declaration (real-compiler-faults.md) | BUILT 2026-12-18: EXS04, QH01, QH02, QJ10 equal G's objects (real NRF/LIST in tests/bytes/golden, not on MATCH). Refused by name (not measured): an ALIAS in both EXPORT and the declaration; an ALIAS on a predeclaration of an exported routine, a main program or a list of names. ND-100 and host refuse all four forms by name |
| 18 | Routine headings DOMAIN, STANDARD REFERENCE | K4P128, QG17, QG18 | DOMAIN VOID,VOID with INISTACK: an ordinary routine with its own stack, `ENTM stack,...`, out through `R := B.0B; R := ALT(R.10B); TOS := ALT(R.0B); RET`, called `CALL r,0B` with no IF K RET (K4P128 prints 1). STANDARD REFERENCE = REFERENCE STANDARD: the REFERENCE routine `ENTS; W1 := IND(B.24B)`, called `W MOVE 4B,B.24B; CALL f,1B,B.24B` with no IF K RET (QG17, QG18 print 5). Manuals: DOMAIN "for ND internal use" (User Guide ND-860117-6 p.178), the pair not described | BUILT 2026-12-19: K4P128, QG17, QG18 equal G's objects (real-compiler-faults.md); other forms, calls outside the main program or under a handler, the ND-100 and the host refused by name |
| 19 | A routine variable as a store target (`a =: rtn`, `i =: rtn =: j`) | QR24, QE30, QF05 | `W1 := a; CALL rtn-routine,0B; IF K RET` - the store CALLS the routine with the value | BUILT 2026-12-19 (QR24, QE30, QF05 equal G's objects; real NRF/LIST in tests/bytes/golden, not on MATCH). Shapes measured: `a =: rtn` as a statement is `W1 := a; CALL rtn,0B; IF K RET`, the out-value dropped (QR24); `i =: rtn =: j` is the same call, then `W2 := i; W2 =: j` - i read again from storage after the call, and j gets i, not the out-value (QE30 prints 4 where rtn gives 5; QF05 prints 77 from inside rtn, then 3). Not a fault: RM ND-60.117.5 section 7.3 (p.183) says "the value of i will be the value stored in j, not the out-value of the routine invocation". Built for: a plain INTEGER of the module stored into a routine INTEGER,INTEGER of the module without parameters, on the ND-500. Any other value or routine (parameters, other types, a value in the frame), `:=:`, the ND-100 and the host stay refused by name; a routine with a VOID in-value keeps ILLEGAL DATA TYPE as G gives it (STO02, STO09) |
| 20 | ERRETURN in the main program / nested / FOR over a list | QF20, QM15, QO05 | QF20: `W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK`; QM15, QO05: `W1 := 5B; SETK; JUMPG B.24B` | BUILT 2026-12-19 (QF20, QM15, QO05 equal G's objects; real NRF/LIST in tests/bytes/golden, not on MATCH). Shapes measured: in the main program after INISTACK `W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK`, the code behind it written as usual (QF20, prints 1; docs/real-compiler-faults.md); in a routine one level inside a routine `W1 := 5B; SETK; JUMPG B.24B`, through its own return word (QM15, QO05). QO05 also needs ON ROUTINEERROR in a routine inside a routine: the handler's word the next free one behind the routine's return word (B.34B behind B.30B), ERRCODE the frame's B.14B, after a call there `IF -K GO 10B; CALL handler,0B` (the handler wins over the way out), a failed call in the handler `IF -K GO 4B; JUMPG B.30B`, and the handler is in force in that inner routine only - the routine around it ends a call in its own handler with `IF K RET` (QO05 prints 25 2 3 4: the CALLER's handler runs, not the enclosing routine's). RM ND-60.117.5 p.146-147 (ERRETURN, ON ... ENDON). Still refused by name: a main program without INISTACK, two or more levels deep, a FOR-list body, other ON conditions inside a routine inside a routine, the ND-100 main program, and on the host a main program or a routine inside a routine |
| 21 | ERRCODE outside ON...ENDON; a store into ERRCODE | QF19, QJ11; QE56 | `W MOVE B.14B,R.44B` (read the frame word); `W MOVE 5B,B.14B` | BUILT 2026-12-18 (QF19, QJ11, QE56 equal G's objects; commit "ND-500 (plan-cross-compilers step 3): MONITOR_CALL as a value ...") |
| 22 | SIZE of a type name / record | MD06, PKD01 | SIZE is a constant (`W MOVE 2B,R.44B`; 1 is `W SET1`); what is not built is the RECORD PACKED size. MD06: `INTEGER1 : c; INTEGER2 : a MOD 4` is 2. Probes MDP1, MDP2 (2026-12-19, run through tools/oracle/planc500-oracle.sh, not kept in the corpus; sizes printed, places from the stores): MOD 4 on a component of whole bytes that fits the pack word in use puts it at the START of that word, over what is there (c, a MOD 4: 2, a at 0; c, a MOD 4, INTEGER1 e: 3, e at 2; INTEGER2 c, a MOD 4: 2; BOOLEAN b, INTEGER1 c MOD 4: 1; INTEGER2 a MOD 4 alone: 2; INTEGER1 c1..c5, a MOD 4: 6, a at 4 over c5; INTEGER1 c, INTEGER1 d MOD 4: 1); one that does not fit goes to the next multiple of 4 behind the bits used (INTEGER1 c, INTEGER a MOD 4: 8, a at 4; INTEGER c, INTEGER2 a MOD 4: 6; INTEGER1 c1..c3, INTEGER2 a MOD 4: 6). Other values: after one INTEGER1, INTEGER2 MOD 1, 2, 3, 8, 16 at 1, 2, 3, 8, 16 (sizes 3, 4, 5, 10, 18); INTEGER1 MOD 2 at 2; INTEGER1 ARRAY (0:1) MOD 4 at 4. PKD01: r1..r8 already compiled (6 1 2 1 5 1 3 5); r9 holds `INTEGER RANGE (-1:1)`, G gives it ONE bit (SIZE 1) - BUGS.md A19, the owner's open choice. RM ND-60.117.5: SIZE gives the bytes of a type or data-element; MOD a multiple of the value, nothing on packed records (real-compiler-faults.md) | BUILT 2026-12-19 for MD06 (equal to G's object; real NRF/LIST in tests/bytes/golden, not on MATCH): MOD 4 on a component of 8, 16 or 32 plain bits on the ND-500. PKD01 BUILT 2026-12-19 (r9 gets G's one bit, BUGS.md A19 decided; equal to G's object, real NRF/LIST in tests/bytes/golden, not on MATCH); every other MOD in a packed record and the ND-100 stay refused by name |
| 23 | Packed layouts not measured | PKW01, PKW02, PKR02; PKR04 (packed array parameter); PKU03 (ADDR of a bit component); PKU11 (equivalence of another size) | data words / `BY2 LADDR R.1B` | Ranges part BUILT 2026-12-19 on the ND-500: PKW01, PKW02, PKR02 equal G's objects (G's width with a warning, BUGS.md A19; real NRF/LIST in tests/bytes/golden, not on MATCH); ND-100 and host refuse those ranges by name. PKR04, PKU03, PKU11: BUGS.md A2 layout work |
| 24 | IMPORT (SYSTEM)/(COMMON); IMPORT of a REAL | QJ05, QK17; EXS06 | QJ05 `IMPORT (COMMON) INTEGER : cc`, QK17 `IMPORT (SYSTEM) INTEGER : ss`, neither used: nothing in the object - no REF, DRF or common record, the object of the program without the line. EXS06 `IMPORT (REAL : shared)`, read in OUTPUT: `F MOVE (DRF SHARED),R.44B`, the 4 bytes through the DRF as for an INTEGER, but with F; the other module of the file exports `INTEGER : shared := 5` and G does not check the type, the program prints 0.0000 (the bits of 5 as a REAL). RM ND-60.117.5 section 8.3 p.212: the option is SYSTEM or COMMON, COMMON links to a FORTRAN named COMMON block; the IMPORT declaration "is the same as the declaration of the data-element in the module containing the original declaration" (real-compiler-faults.md) | BUILT 2026-12-19 on the ND-500: QJ05, QK17, EXS06 equal G's objects (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH, domains made with the pinned clock). Refused by name (not measured): an IMPORT (SYSTEM)/(COMMON) whose data-element is used, or of a routine; IMPORT of a REAL8; on the ND-100 and the host both forms |
| 25 | INLINE routine with another heading word | QH05, QH06 | `W MOVE 4B,B.24B; W1 := IND(B.24B); W1 + 1B; GO 2B; W1 =: n` | BUILT 2026-12-19 on the ND-500: QH05 (`ROUTINE INLINE STANDARD VOID,INTEGER (INTEGER) : f(x)`, body `x + 1 RETURN`, `f(4) =: n`) and QH06 (`STANDARD INLINE`, the same) give the same object byte for byte, and ours equals both (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH, domains made with the pinned clock). Shape: the body expanded at the call; the constant stored as a VALUE into a new frame slot (`B.24B`) and the formal read through that slot as an ADDRESS, `IND(B.24B)` (STANDARD: by reference, RM ND-60.117.5 appendix on STANDARD routines, "the corresponding word contains the address of the data-element"), so under nd500x the program stops with a protection violation at data address 4 (real-compiler-faults.md); the value of RETURN kept in W1, `GO 2B` behind it; G's INIT still counts a frame word for the out-value (frame 34B bytes). Refused by name (not measured): any other INLINE STANDARD heading, body, actual or use; the ND-100; the host |
| 26 | Index on an indexed array (`t(2)(3)`); two indexes (`c(2,1)`) | QF10; QL14 | QF10 line 9 `t(2) (3)` with `t(1:3,1:4)` of the module: `W MOVE 4B,B.34B; W MOVE 1B,B.30B; W3 := 10B; W2 LADDR t(W3); W2 =: B.24B; W1 := 3B; W4 := IND(B.24B)(W1)` - the row's descriptor built in the frame (as for `i IN m(1)`, row 5), the value register given out before the element index. QL14 `c(1:2,1:2,1:3)`: `c(2,1) =: v` builds the row's descriptor and moves it with `W SUB3; MULAD 4B; W INCR; W ADD3; W SMOVE` (the word-row move of BUGS.md B33); `c(2) =: w` builds a descriptor of two dimensions and calls `#MOVF` with `W1 := +1000002B`. RM ND-60.117.5 p.108: a subarray is implied by leaving out the last indexes; `twod(10) (2)` names an element of it, and `twod(10,2)` "gives much faster access at runtime" | BUILT 2026-12-19 on the ND-500 for QF10: equal to G's object (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH, domain made with the pinned clock). Refused by name (not measured): a row of a frame or parameter array, of non-words or REAL, a row index that is not a constant; the ND-100 and the host. QL14 stays refused by name, BUGS.md B34 |
| 27 | INCASE range with an end not known at compile time | K4P397 | `BY COMP2 r,limit; IF >> GO end; BY1 := r; JUMPG table(W1)`, limit word 0, one table entry (the end); the group `W SET1 b; GO 2B` behind it, never reached. G's member walk sets no member for `1 : x` (0800D190 reached, 0800D1AF not), 0 diagnostics, no REQUIRE ELSE. RM ND-60.117.5 p.111: a value-list is literal values (real-compiler-faults.md) | BUILT 2026-12-19 on the ND-500: K4P397 equal to G's object (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH, domain made with the pinned clock). Refused by name (not measured): such a range beside other values or with an ELSE group, a first end that is not a constant, an end that is not a plain name, a selector that gets no table; the ND-100 (front end) and the host |
| 28 | REAL in this place | K4P323 | K4P323 line 14 `ma(x) =: n`, `ma(1:3)` an INTEGER ARRAY and `x` a REAL of the module (K4P323.LIST, 15B-37B): `F WCONV x,W1; W MOVE ma(W1),n` - the REAL index converted to a word with the instruction of `x CONVERT INTEGER` (fraction dropped) and used as the index, no other code, 0 diagnostics. RM ND-60.117.5 p.100 (OCR page marker): an index value comes "from a continuous integer range or from a range of values of an enumeration set"; a REAL index is not described (real-compiler-faults.md) | BUILT 2026-12-19 on the ND-500: K4P323 equal to G's object. Refused by name (not measured): a REAL index on any other array (two dimensions, a frame or parameter array, a descriptor), an index that is not a plain REAL of the module, REAL8; the ND-100 and the host |
| 29 | Inline assembly word with operands | ASP139, ASP140 | opcode then operands: `RPHS n` FF F5 C4 addr, `RPHS 5` FF F5 05, `RPHS 70000` FF F5 CF 00 01 11 70, `ENTD` 9C; CALL, ENTF, ENTFN take their first operand with no operand byte, four bytes (`CALL n,m` C3 addr C4 addr, `ENTF 5` DD 00 00 00 05). ND-05.009.4: CALL 0C3H, ENTF 0DDH, ENTFN 0DEH followed by the address in four bytes. G marks CALL lines UNREASONABLE NO. OF OPERANDS in the listing with 0 diagnostics (real-compiler-faults.md) | BUILT 2026-12-19 on the ND-500: ASP139 and ASP140 equal G's objects (real NRF/LIST in tests/bytes/golden, on tests/bytes/MATCH, domains made with the pinned clock). Refused by name (not measured): CALL with three operands, LCNTXT INIT ENTM PADD PMPY PADDR PSUB PSUBR PMPYR, an operand that is not an INTEGER data-element of the module or a number; the ND-100 and the host (BUGS.md A1) |
| 30 | Error-recovery forms G compiles | ADP09 (`ADDR ia(2`), K4P268 (`ADDR(stack)`), QF09 (`ADDR (a + 1)`: value into a frame word, its address), STH12 (`1 =: monitor_call`), QE19 (`a:=:b=:a` in OUTPUT), QK42 (`)` alone) | QF09: `W1 := a; W1 + 1B; W1 =: B.24B; W2 LADDR B.24B; W2 =: p` | BUILT 2026-12-19: QF09 equal to G byte for byte. ADP09, K4P268, STH12, QE19, QK42 left out by owner decision 2026-12-14 (no error-parity hunt): not built, refused as before |
| 31 | Our back end stops | QK16 (jump-length table has no form for `+!:`), GEN28 (two BYTES compared whole, BUGS.md T8) | (not read) | back end |
| 32 | nd500-as fails on our text | EXS05, QR01, QH13 (crash 139), QP01 (status 256) | QH13: two routines `ff`, both written, the call goes to the second; QP01: `(DEF,0 5STCO=#PCLC)` | PART BUILT 2026-12-19: QH13 (the second `ff` gets its own label) and QP01 (a name that starts with a digit is written `ndnum_5STCO`, ndlink takes the prefix off) equal to G byte for byte, on MATCH. EXS05 (two modules export SHARED) and QR01 (two PROGRAMs) open: G's object holds both definitions, the real linker keeps the first with a warning, one nd500-as object cannot hold two; nd500-as also crashes writing "redefined" (BUGS.md B35) |
| 33 | Differs (22) | IL06, FWD07, IND03, K4P257, K4P401, NIC03, QD23, QD25, QD34, QF02, QG04, QM11, QE21, QE45, QF25 ($DATE, not a gap), QH09, QH16, QJ12, QK18, QM19, QN10, GEN23 | first difference in the table above | read each |

Row 21 built on 2026-12-18 (ERRCODE as the frame word B.14B outside a handler, read and stored): QF19, QJ11, QE56
have objects equal to G's. Rows 1 to 20 and 22 to 33 are still open.

Row 30 built on 2026-12-19 (ADDR of a worked-out INTEGER sum: the value into the first free word of the
frame, ADDR is that word's address; docs/real-compiler-faults.md, QF09): QF09 has an object equal to G's and
is on tests/bytes/MATCH. The error forms of the row - ADP09 (`ADDR ia(2`), K4P268 (`ADDR(stack)`), STH12
(`1 =: monitor_call`), QE19 (`a:=:b=:a` in OUTPUT), QK42 (`)` alone) - are left out by owner decision
2026-12-14 (no error-parity hunt): not built, refused as before.

Row 16, read in G's objects group by group (2026-12-18; RM ND-60.117.5 p.259-260):

| Source | What G writes |
|---|---|
| `$LIBRARY-MODE ON` (or the bare word) before MODULE or inside it, module exports nothing (CMD06, CMD28, QG13) | no mark: the object is the one without the command |
| `$LIBRARY-MODE ON`, module `lib` with `EXPORT shared` (CMD11) | `BEG, DMO, LIB SHARED, DDF SHARED, LDI 5, END`; the next module (no export) has no mark. ND Linker B01 skips `lib` (nothing wants SHARED when it is read): "1 undefined entries" |
| `$MODULE-LIBRARY-MODE ON` before MODULE or inside it (CMD07, QG15) | module 1: `BEG, DMO, DDF STACK@CMD, REP, ..., DDF N@CMD, ..., END` (the data only); module 2: `BEG, DMO, LIB MAIN, PMO, DEF MAIN@CMD, MSA`, code with `DRF STACK@CMD`, `DRF N@CMD`, `REF #UTI4@CMD`, `REF #UTBY@CMD`, its own constants in its data from 0B; the linker loads no program ("Program 4B") |

Our object (nd500-as a.out) holds one module and no LIB group, so the last two stay refused (BUGS.md B32).

Row 7, read in G's OPT1 listing (2026-12-18): a constant index has no check (`7 =: b(1)`: `W1 := 1B; W MOVE 7B,b(W1)`).
For a data-element index (`9 =: a(n)`, a(1:3)), the check comes first:
`W COMP2 n,1B; IF < GO +13B; W COMP2 n,3B; IF <= GO +6B; W1 LIND W1,1B,0B; W2 := n; W MOVE 11B,a(W2)`.
The data area is also 2 bytes longer (`DATA 0B` at 2322B); why was not read. Not built.

Row 7, all seven listings read (2026-12-18). Manual: RM ND-60.117.5 p.262 (each access "checked at either
compile time or during execution"), UG p.150 (`ON RANGEERROR`). The shapes G writes, the test in front of
the statement, the element then reached as without the option (the same registers as OPT4):

| Shape | Probe | G's code |
|---|---|---|
| constant index inside its bounds | K4P193 `a(2)`, OPT1 `b(1)` | no test |
| one index, a data-element, lowest bound 0 | K4P197 `a(n) =: n`, a(0:3) | `W TEST n; IF < GO T; W COMP2 n,3B; IF <= GO ok; T: W1 LIND W1,1B,0B; ok:` |
| one index, lowest bound not 0 | OPT1 `9 =: a(n)`, a(1:3) | `W COMP2 n,1B; IF < GO T; W COMP2 n,3B; IF <= GO ok; T: ...` |
| two dimensions, bad constant first | K4P227 `a(5,n)`, a(0:2,0:3) | `GO T`, then the test of n as above |
| two dimensions, bad constant last | K4P228 `a(n,5)` | `W TEST n; IF < GO T; W COMP2 n,2B; IF > GO T; T: W1 LIND ...` (no ok label) |
| no index in the program | LKN13, QG12 | object as without the option |

The 2 extra data bytes in OPT1 are the padding of the format text 'I4' (OPT4 has them too); not from the
option. Built 2026-12-18 (`src/planc/fe/lower.c`, index_check_statement; IR `IRS_INDEX_TRAP`): all seven
objects equal G's byte for byte, real NRF/LIST in `tests/bytes/golden`, not on MATCH (header byte question
below). Refused by name, not measured: more than one element with a test in a statement, a tested element
inside a longer expression, an array that is a parameter/local/component, an index that is an expression or a
local, two indexes that are no constants. ND-100 and host: refused.

Row 4, all six listings read (2026-12-18). Manual: RM ND-60.117.5 section 3.8 (a pointer implied range
`first:link` is a linked list that ends at NIL) and section 5.4 (the second operand of IN may be an implied
range). G calls the library routine `#NIP`, with the address of the head in W2, the pointer in W1 and the
offset of the link component in W3; the answer is W1. The shapes, h the head and p the pointer (both module
data-elements), line `IF p IN (h:nxt) THEN ...` or `IF q IN head:link THEN ... ELSE ...` (QG19, no brackets):

| Shape | Probe | G's code in front of the CALL |
|---|---|---|
| a register holds h (W1, from `ADDR n1 =: h`), p in no register | K4P347, K4P351, K4P352 | `W2 LADDR h; W1 := p` |
| as above, p in W4 / W3 from the statement before | K4P350, QG19 | `W2 LADDR h; W1 := W4` / `W1 := W3`, then `W3 := 4B` |
| W1 holds p after `h =: p` (W1 =: p) | K4P353 | `W2 := ADDR h` (the number); `W1 := p` loaded again from memory |

Every shape then: `W3 := 4B; CLRK; CALL #NIP,0B; IF K RET; W TEST W1; IF = GO else`. The rule that fits all
six: W2, W1 and W3 are each emptied just before each is loaded, in that order (K4P353 reloads p from memory
though W1 holds it; QG19 copies q from W3 before W3 is emptied); the same reload is in front of `#APPD` in
BE41 line 33. The routine of G that writes this call was not read. The real programs print TRUE for every
pointer (real-compiler-faults.md, the 2026-12-13 entry); ours are the same bytes.
Built 2026-12-18 (`src/planc/fe/lower.c`, in_pointer_range; IR `IRX_LIST_IN`; `src/planc/be-nd500/regs.inc`,
val_list_in): all six objects equal G's byte for byte, real NRF/LIST in `tests/bytes/golden`, not on MATCH.
Refused by name, not measured: a pointer range beside other items in the list, a head that is not a module
data-element, a pointer that is not a module data-element, IN under ON ROUTINEERROR, the IN as a value (not a
condition). ND-100 and host: refused by name.

Row 10, all six listings and objects read (2026-12-18). Manual: RM ND-60.117.5 section 8.5, p.220-221
(modules may be nested to any depth; a nested module reaches the outer one's data only by EXPORT/IMPORT, and
TYPE/CONSTANT names by IMPORT name; "routines and executable code may only be within the innermost module"),
p.216 (in a nest the ALIAS names "would not be necessary"). What G writes, from the NRF records (ndlink
--dump-nrf) and the listings:

| Shape | Probe | G's object |
|---|---|---|
| order of modules | all six | ONE module: one BEG (`BEG,2 0B 2B`) at the outer MODULE line, one END at the last ENDMODULE; no record at a nested MODULE or ENDMODULE |
| data | MOD08 | one data area, source order across the nest: nested `q` at 0B, outer `stack` at 4B, outer `n` at 2270B |
| routines | QL20, QL21 | one program area, source order: m1's `r1` at 0B, m2's `r2` / `main` after it; each routine's format constants follow it in the data area as in a single module (QL20: r1's 'I4' at data 0B, `stack` at 20B) |
| EXPORT in a nested module | QL20, QL21 | no DEF record for the routine or its ALIAS (`XRONE`, `XSAME`) |
| IMPORT of a routine of a sibling nested module | QL20, QL21 | `CALL #PCLC+offset` (APA to the program area), no REF |
| two routines with one ALIAS in two nested modules | QL21 | no message; each called by its offset |
| IMPORT of data the outer module imports, nothing used | K4P210 | BEG, DMO, END only: no REF |
| IMPORT name of an outer TYPE / CONSTANT | QM18, QO11 | nothing in the object; the code as if the name were the nested module's own |
| PROGRAM in the outer module after a nested module | MOD08 | compiled, 0 diagnostics (against RM p.221) |

Built 2026-12-18 (`src/planc/fe/lower.c`, flatten_module, resolve_inner_data_imports,
resolve_inner_routine_imports): the nest is lowered as one module, the nested EXPORTs left out, a nested
IMPORT bound to the thing of the same name in the object. All six objects equal G's byte for byte, real
NRF/LIST in `tests/bytes/golden`, not on MATCH. Refused by name, not measured: a nested IMPORT of data the
outer module does not import, a nested IMPORT of a routine no module of the object has (also one the outer
module imports), IMPORT (SYSTEM)/(COMMON) in a nested module, a nested module with its own REAL precision.
ND-100 and host: refused by name (ir.h, `nested_modules`). Odd G behaviour: real-compiler-faults.md, the
2026-12-18 nested-modules entry.

The 11 built probes (23 with rows 4 and 10) are NOT on `tests/bytes/MATCH` yet: every probe there must also have its real domain file
in `tests/ndlink/whole`, and the domain files of the 2026-12-17 run differ from the ones kept so far in byte 1
of the file header (03 there, 01 in a new oracle run of QF19 the same day, 00 in the kept files), while our
linker writes 00. What sets that byte was not read. The real objects are in `tests/bytes/golden`.

## ND-500: the mode group after jump patches at one place (2026-12-24)

Found in TESTUI (phase-R construct 3, `docs/measurements/phase-r-programs-2026-12-24.md`): at ENDFOR
straight before ENDIF our NRF was one PMO short; the loaded bytes were the same.

Measured on PLANC-500 G with new probes (`tests/oracle/be`, real NRF and LIST in `tests/bytes/golden`, all
compile with 0 diagnostics and print 24). The bodies are 23 statements long, so the jumps take the two-byte
form that G patches; with short bodies G writes no patch at these places.

| Probe | What lands at one place | G writes |
|---|---|---|
| BE45 | DO WHILE ... ENDDO, then ENDIF: two labels | PMO FMO ADI PMO, PMO FMO ADI PMO |
| BE46 | ENDIF, then ENDIF: two labels | the same |
| BE48 | ENDFOR, ENDIF, ENDIF: two patches | the same |
| BE49 | FOR with a WHILE exit, then ENDIF: two labels | the same |
| TESTUI | the loop's exit and the IF's jump: two labels | the same |
| BE50 | IF / ELSIF / ELSIF / ELSE: three jumps to ONE ENDIF | PMO FMO ADI, PMO FMO ADI, PMO FMO ADI PMO |
| GEN18 (kept golden) | three address patches to one address, twice | PMO FMO ADI three times, then PMO |
| BE44, BE47 | ENDFOR then ENDIF; nested FORs | one forward patch or none; kept as G's answer |

The rule: each patch is PMO, FMO back to the field, ADI; the mode is set again after the patches of each
LABEL. Jumps to one label share the last mode group; a second label at the same address gets its own.
Ours set the mode once for the place, which is right for one label only.

Built: the jump mark of the ND-500 back end is now `planc_jmpN_lL_t`, L the number of the label the jump
goes to (`src/planc/be-nd500/jumps.c`); `src/ndtools/ndlink/aorder.c` reads it (the older `planc_jmpN_t`
is still read, with no label), and `flush_pending` in `src/ndtools/ndlink/emitnrf.c` writes the mode group
between the patches of two labels. Unit test: ndlink_unit "one mode restore per label at one address"
(`tests/ndlink/BE45.o` against `tests/bytes/golden/BE45.NRF`); it failed before the change. BE45, BE46,
BE48, BE49, BE50 and TESTUI are on `tests/ndlink/REALNRF` and `tests/bytes/MATCH`, with their real domain
files in `tests/ndlink/whole` (made by `tools/oracle/pack-domain.py` from G's link on 2026-12-24).
Not measured: a jump patch and an address patch at the same place.
