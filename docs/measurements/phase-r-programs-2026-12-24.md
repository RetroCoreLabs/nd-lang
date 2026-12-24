# Phase R programs on both machines (2026-12-24)

Input for step 4 of `docs/plan-cross-compilers.md` ("Larger real programs (phase R), on both machines").

## Which programs

No document names the phase R programs. `docs/PLAN.md` R1 says only "larger real programs beyond ndchat and
the tutorial", and step 4 says no more. The real PLANC programs in this repository beyond ndchat and the tutorial
are the eight non-chat programs of `tests/corpus/ndinsight` (all eight are in `tests/corpus/MANIFEST`). This page
measures those eight. That choice is this round's, not a written decision.

| Program | What it is | Lines (real compiler's count) |
|---|---|---|
| ECHOPL | TCP echo server, SLIB sockets | 908 |
| ECHOSH | TCP echo server, short form | 859 |
| ECHOUD | UDP echo server | 826 |
| FINGER | finger server, MON 330B | 1691 |
| HELLOP | hello world | 11 |
| SPLITA | module of a two-module program (no main program) | 66 |
| SPLITB | main module of that program | 61 |
| TESTUI | screen library test program | 1379 |

## How it was measured

- Ours: `planc` from a fresh Release build of the working tree at e390c3a54 (the tree had other sessions'
  uncommitted changes in `src/planc`, built with them). `-I tests/corpus/include`, `SOURCE_DATE_EPOCH=581774400`.
  ND-500: `nd500-as -L`, then `ndlink --emit-nrf` (our NRF), compared with `cmp` to the real NRF; when they
  differ, `ndlink --dump-nrf` of both and a walk of the groups. ND-100: `nd100-as -u`, `aout2brf`, compared with
  `tools/oracle/nd100-diff/imgcmp.py` (the gate's rule: the unit as a loaded image) and `lst.py`.
- Real ND-500: `tools/oracle/planc500-oracle.sh` (PLANC-500 G, ND Linker B01, run) with
  `ORACLE_PERSISTENT_ROOT=1` on a SINTRAN root made for this round: SYSTEM linked to the usual one, a TCP-IP user
  added (in USERS.JSON and as a folder) holding `SLIB:IMPT`, because the ECHO programs and FINGER include
  `(TCP-IP)SLIB:IMPT` and the usual root has no TCP-IP user. `ORACLE_PUT`: `SLIBF00.DEFS` (ECHO*, FINGER),
  `SCREEN.SYMB` (TESTUI).
- Real ND-100: `tools/oracle/planc100-oracle.sh --batch` (PLANC-100 F, BRF-LINKER C01), `ORACLE_NO_RUN=1`,
  `ORACLE_INCLUDE=tests/corpus/include`, on a copy of the pack with a TCP-IP user added (`ndtool --useradd`).
  HELLOP ran in the shell lane, the other seven fell back to booted SINTRAN (the pack's SYSTEM has files named
  SPLITA, SPLITB, TESTUI; the TCP-IP include names another user). TESTUI's `SCREEN:SYMB` came from the pack's
  SYSTEM, ours from `tests/corpus/include` (whether those two files are the same was not checked).
- HELLOP.PLNC ends its lines with CR alone. Both oracle scripts remove CR, so the real compilers were given a copy
  with LF line ends (the same text). Fed as it is, PLANC-500 G saw one line and gave ILLEGAL SYNTAX "INISTACK".
- The evidence files (oracle output, our objects) were in the session's scratch folder and are not kept; the
  commands above make them again.

## The table

"Equal" on the ND-500 means the NRF file byte for byte; on the ND-100 the loaded image (the BRF files themselves
differ in their group layout on all three, as the gate allows).

| Program | Machine | Real compiler takes it | Ours takes it | Object equal | Link (real tool chain) |
|---|---|---|---|---|---|
| ECHOPL | ND-500 | yes, 0 messages | yes | yes, 2875 bytes | domain written, 11 undefined (SLIB routines) |
| ECHOSH | ND-500 | yes, 0 | yes | yes, 1252 bytes | domain written, 11 undefined (SLIB) |
| ECHOUD | ND-500 | yes, 0 | yes | yes, 2616 bytes | domain written, 6 undefined (SLIB) |
| FINGER | ND-500 | yes, 0 | yes | yes, 9765 bytes | domain written, 11 undefined (SLIB) |
| HELLOP | ND-500 | yes, 0 | yes | yes, 270 bytes | complete; ran, printed HELLO FROM PLANC! |
| SPLITA | ND-500 | yes, 0 | yes | yes, 151 bytes | complete; run traps (a module with no main program, linked alone) |
| SPLITB | ND-500 | no: line 26 ARRAY BOUNDS MISSING "SHRTXT" | no: the same line, "the array 'SHRTXT' has no bounds" | - (no object either side) | - |
| TESTUI | ND-500 | yes, 0 | yes | no: real 11350 bytes, ours 11349; same loads (dumps equal) | domain written, 52 undefined (screen library) |
| ECHOPL | ND-100 | yes, 0 | no (refusal 1 below) | - | load: 9 undefined (SLIB) |
| ECHOSH | ND-100 | yes, 0 | no (refusal 1) | - | load: 9 undefined (SLIB) |
| ECHOUD | ND-100 | yes, 0 | no (refusal 1); yes since 2026-12-24 | yes since 2026-12-24 | load: 6 undefined (SLIB) |
| FINGER | ND-100 | yes, 0 | no (refusal 1) | - | load: 10 undefined (SLIB, 5MON_P) |
| HELLOP | ND-100 | yes, 0 | yes | yes | load ok (not run, ORACLE_NO_RUN) |
| SPLITA | ND-100 | yes, 0 | yes | yes | linker: "No main entry" (module alone) |
| SPLITB | ND-100 | no: line 26 ARRAY BOUNDS MISSING "SHRTXT" | no: the same line | - | - |
| TESTUI | ND-100 | yes, 0 (summary says PARITY ERRORS, as with CHAT, PLAN.md R3) | yes | no: 4 words differ; yes since 2026-12-24 | load: 10 undefined (screen library) |

Counts. ND-500, 8 rows: 6 equal, 1 differs, 1 refused by both. ND-100, 8 rows: 2 equal, 1 differs, 4 refused by
ours only, 1 refused by both. 6+1+1 = 8 and 2+1+4+1 = 8. SPLITB is not a gap: both real compilers refuse it, on
the same line as ours (as `tests/corpus/README.md` already says).

Our link, ND-500: `ndlink --table-segment 2 --file-segment 3` with MON-CALL-LIB-A00 and PLANC-LIB gives for each
of the seven the same domain file from our object as from the real G object. Both differ from the ND Linker's own
file in the first four bytes (the link lock; the oracle script does not pin the clock,
`docs/measurements/domain-header-byte-2026-12-19.md`) and in one byte per link-information entry (030B against
010B, 4 to 76 bytes). That is ndlink against the ND Linker, not the compiler; the cause of the 10B bit was not read.
GUESS, NOT VALIDATED: it is the mark of an entry that is still undefined, since all these domains are incomplete.

## Refusals and differences, by construct (largest first)

| # | Construct | Machine | Programs | What the real compiler does |
|---|---|---|---|---|
| 1 | Two imported names that are the same in their first seven characters: `SLsleep` and `SLsleepShort` in the include `(TCP-IP)SLIB:IMPT`. Ours refuses: "the ND-100 back end does not compile this yet: two exported or imported names that are the same in their first seven characters" (`src/planc/be-nd100/emit100_mod.inc`, `mod_name`). It is the only such pair among the 48 names of the include | ND-100 | 4: ECHOPL, ECHOSH, ECHOUD, FINGER | PLANC-100 F compiles all four with 0 messages. None of the four calls either routine, and F's BRF holds no reference to SLSLEEP at all (brfdump of ECHOPL and FINGER): an import that is not used is not written. What F does when both ARE used was not measured |
| 2 | A part of a BYTES array as a BYTES parameter, `scrBuf(base + first : base + last)` in the call of `bytdis` (TESTUI lines 732-733, routine paintRun) | ND-100 | 1: TESTUI | The same instructions, other frame slots for the two temporaries: F keeps the sum `base + first` in `,B -164B` and the floating triple in `,B -163B`; ours uses `,B -161B` (113 decimal) and `,B -164B`. Words 6440, 6444, 6446, 6447 of the image |
| 3 | Two back-patches of forward jumps at one place: ENDFOR straight before ENDIF (TESTUI lines 1348-1349) | ND-500 | 1: TESTUI | G writes the groups PMO, FMO, ADI, PMO for the loop's jump, then PMO again before the FMO, ADI, PMO of the IF's jump (listing lines 1373-1374, program address 11403B). Ours leaves out that second PMO. The loads are the same, so `tests/bytes/MATCH` (which compares what is loaded) passes TESTUI; the NRF file is one byte shorter |

Total: 4 + 1 + 1 = 6 rows of the table that are not equal and not refused by both, as the counts above.

Constructs 1 and 2 built 2026-12-24 (`docs/measurements/cross-compiler-gaps-2026-12-17.md`, section "Moves of
2026-12-24, second round"). Construct 1: PLANC-100 F measured with both names used (tests/oracle100 NS71, NS74): each
name keeps a word of its own, both with REF SLSLEEP; ours does the same for two imported routines. ECHOUD is then
F's object (it also needed D57, a record inside a record: `myaddr.sin_addr.in_l1`); ECHOPL and FINGER now stop at
BUGS.md nd100 D15 (lines 848, 1573), ECHOSH at D2. Construct 2: the lowest index waits in the first free word and
the three words come behind it when the highest index is worked out (PB01-PB06); TESTUI is F's object. Measured
again for this: TESTUI and ECHOUD on booted SINTRAN with a pack copy holding a TCP-IP user, `ORACLE_INCLUDE` an
absolute path to tests/corpus/include (a relative one is not found once the script runs in the source folder).
ND-100 counts after this: 4 equal, 0 differ, 3 refused by ours only, 1 refused by both (4+0+3+1 = 8).

Construct 3 built 2026-12-24: the mode is set again after the patches of each label; TESTUI's NRF is now G's byte for byte (`docs/measurements/cross-compiler-gaps-2026-12-17.md`, section of 2026-12-24).

Also seen, not a construct: the fresh real G objects of SPLITA and TESTUI are byte-equal to
`tests/bytes/golden/SPLITA.NRF` and `TESTUI.NRF`.
