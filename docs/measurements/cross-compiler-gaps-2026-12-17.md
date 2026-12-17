# Cross-compiler gaps, measured 2026-12-17 (plan-cross-compilers.md step 1)

Measurement only: no compiler code changed. Our compiler: a fresh Debug build of the working tree at HEAD
a3f76d8fe (other sessions' uncommitted changes in it). Real compilers: PLANC-500 G under nd500x
(`tools/oracle/planc500-oracle.sh`, one run per probe) and PLANC-100 F under nd100x
(`tools/oracle/planc100-oracle.sh --batch`, shell lane, `ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`).
The run was stopped at the 90-minute cap: the ND-500 part is complete, the ND-100 part is not (see "Not reached").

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
- 1 - error[F1004]: not compiled yet: an inline assembly word of one name with operands (RPHS, CALL, ENTD ...): the bytes are measured, not built (: pre/ASP139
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

| Group | Probes | Tutorial |
|---|---|---|
| equal to the real object | 282 | 0 |
| differs from the real object | 1 | 0 |
| ours refuses what F compiles | 19 | 0 |
| F refuses too | 0 | 0 |
| not reached (no real F result before the cap) | 309 | 212 |
| **total** | **611** | **212** |

The 85 probes that already had a golden are in the first three rows (F compiled them earlier). The other
217 reached probes were compiled by F in this run, all on the shell lane.

**Differs:** DBV2 - first differing word 461 (octal, 1-based 462): ours P 135034, real P 135033; ours 612 words,
real 611; the main entry one word later. The source line was not looked up.

**Ours refuses what F takes, by refusal text:**

- 3 - error[F1004]: not compiled yet: an inline assembly instruction of a form that was not measured (BUGS.md A1): ID04, IE10, IM020
- 2 - error[F1004]: not compiled yet: CONVERT between this type and REAL (only INTEGER from and to a REAL): CI41, CI42
- 2 - error[F1004]: not compiled yet: an operand of an inline assembly line that is not an INTEGER data-element (BUGS.md A1): IE08, IE09
- 2 - error[F1004]: not compiled yet: a REAL literal near the ends of the range on the ND-100 (BUGS.md nd100 D45): RK03, RK04
- 2 - error[F1004]: not compiled yet: ++ and -- on a REAL on the ND-100: RP02, RP07
- 1 - the ND-100 back end does not compile this yet: ++ or -- of an element, a component or a 32-bit place as a value (the real compiler describes the address of an e: BE10
- 1 - error[F1004]: not compiled yet: this use of a component of some bits in a RECORD PACKED - only a read and a plain store are built (BUGS.md A2): BE11
- 1 - the ND-100 back end does not compile this yet: arithmetic on 32-bit values (INTEGER4, a wide RANGE) (source line 24): DBP1
- 1 - error[F1004]: not compiled yet: a routine with this kind of heading: DBP2
- 1 - the ND-100 back end does not compile this yet: an element of an array of records with an index that is worked out, as the right operand of an operator with a le: DRB3
- 1 - the ND-100 back end does not compile this yet: a value that has to wait in a word of the stack element inside a handler (BUGS.md nd100 D32) (source line 19): HN7
- 1 - the ND-100 back end does not compile this yet: a store or a call inside an arithmetic expression (the order the real compiler works the operands out in is not m: NQ8
- 1 - error[C010]: 'IND' has a type that does not fit here: NQA

**Not reached (real F result not made before the cap):** probes IM021, IM022, IM023, IM024, IM025, IM026, IM027, IM028, IM029, IM030, IM031, IM032, IM033, IM034, IM035, IM036, IM037, IM038, IM039, IM040, IM041, IM042, IM043, IM044, IM045, IM046, IM047, IM048, IM049, IM050, IM051, IM052, IM053, IM054, IM056, IM058, IM059, IM060, IM061, IM062, IM063, IM064, IM065, IM066, IM068, IM069, IM072, IM073, IM074, IM075, IM076, IM077, IM078, IM080, IM081, IM082, IM083, IM089, IM090, IM095, IM096, IM097, IM098, IM099, IM100, IM101, IM127, IM128, IM138, IN23, IN24, IN25, IN26, IN30, IO01, IO02, IO04, IO05, IO06, IO24, IO25, IO27, IO38, IO39, IO40, IO49, IQ001, IQ002, IQ003, IQ004, IQ005, IQ006, IQ007, IQ008, IQ009, IQ010, IQ011, IQ012, IQ013, IQ014, IQ015, IQ016, IQ017, IQ018, IQ019, IQ020, IQ021, IQ022, IQ023, IQ024, IQ025, IQ026, IQ027, IQ028, IQ029, IQ030, IQ031, IQ032, IQ033, IQ034, IQ035, IQ036, IQ037, IQ038, IQ039, IQ040, IQ041, IQ042, IQ043, IQ044, IQ045, IQ046, IQ047, IQ048, IQ049, IQ050, IQ051, IQ052, IQ053, IQ054, IQ056, IQ058, IQ059, IQ060, IQ061, IQ062, IQ063, IQ064, IQ065, IQ066, IQ068, IQ069, IQ072, IQ073, IQ074, IQ075, IQ076, IQ077, IQ078, IQ080, IQ081, IQ082, IQ083, IQ089, IQ090, IQ095, IQ096, IQ097, IQ098, IQ099, IQ100, IQ101, IQ127, IQ128, IQ138, IR01, IS02, IS03, IS05, IT05, IT06, IT07, IT08, IT09, IT10, IT15, IT22, IT23, IT24, IT25, IT31, IT32, IT33, IT35, IT36, IT37, IT38, IT39, IT40, IT41, IT42, IT43, IT44, IT49, IT50, IT51, IT52, IT54, IT55, IT56, IT57, IT60, IW11, IW12, IW13, IW21, IW22, IW23, IW24, IX01, IX02, IX03, IX04, IZ01, IZ02, IZ03, IZ04, IZ05, IZ06, IZ07, IZ08, IZ09, IZ10, IZ11, IZ12, IZ13, IZ14, IZ15, IZ16, IZ17, IZ18, IZ19, IZ20, IZ21, IZ22, IZ23, JA25, NP2, NP4, NP5, NP6, NP7, PKL1, PKM9, PKN1, PKN4, PKQD, RM10, RM11, RM21, RM22, RM23, RM30, RM31, RM32, RM33, RM34, RM41, RM42, RM44, RM51, RM52, RM53, RMD5, SVC, SY01, SY02, SY03, TM24, TM25, TRAP1, TRAP2, TRAP3, TY00, TY01, TY02, TY03, TY04, TY05, TY06, TY10, TY11, TY12, TY13, XI07, XI09, XI10, XI11, XI12, XI13, XI14, XI17, XI18, XI19, XI20, XI23, XN21, XN36, XW16

Tutorial: all 212 programs not reached.

## Emulator / monitor-call faults

- **ND-100 shell lane:** all 247 PLANC-100 F compiles reached ran in shell mode (`lane: shell` in each
  summary); none fell back to a booted SINTRAN. The batch was stopped before its end, so its
  `shell-fallback.tsv` was never written, and no shell-mode result was compared with a booted-SINTRAN one. Nothing
  to report from this run; the check is not done.
- **ND-500 runs of the real programs** (nd500x, compiled and linked by the real G and ND Linker). Not analysed;
  whether these programs ran on an earlier lane was not checked, so it is not known whether these are emulator
  faults:
  - run trapped "[MMU] TRAP: indirect program capability on a plain fetch": CMD07, EXS01, EXS04, K4P184, K4P186,
    K4P193, K4P194, K4P197, K4P210, K4P217, K4P223, K4P227, K4P228, K4P358, K4P360, K4P364, QG15
  - run trapped "[MMU] TRAP: No data capability": QF20, QH05, QH06, QH16, QM10
  - run stopped "Invalid instruction 0x00 at PC=0x00000000": CMD19, QR24
  - link failed: CMD11, EXS08, QH14

## Not reached

- ND-100: 309 of the 611 probes and all 212 tutorial programs have no real F result yet (the F batch did about 250
  sources in 70 minutes; why it was this slow was not checked).
- ND-100: the source line of the one difference (DBV2); booted-SINTRAN comparison of shell-mode results.
- ND-500: 13 probes (the 9 not reproduced, 4 left out); causes of the 22 differences.

New real results made by this run (not added to the repository): real PLANC-500 G objects and listings for the
446 ND-500 probes, and real PLANC-100 F objects for 217 ND-100 probes, kept in the session scratch folder.
