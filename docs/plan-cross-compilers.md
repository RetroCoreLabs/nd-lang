# Plan: finish the cross compilers

## The plan at a glance

The goal: compilers on the PC that give, for an ND source, exactly what the real ND tools give - the same object
file byte for byte, and the same program file after linking. The real compilers running under the nd500x and nd100x
emulators decide what is right. The work goes in eight steps; the ND-500 and the ND-100 come first, the PC later.

```mermaid
flowchart LR
    S1["1 Measure the real<br/>compilers"] --> S2["2 Commit the ND-100<br/>nested start values"]
    S2 --> S3["3 Build the missing<br/>constructs, row by row"]
    S3 --> S4["4 Larger real<br/>programs"]
    S4 --> S5["5 Linker for<br/>ND-100 programs"]
    S5 --> S6["6 All checks green,<br/>four tests measured"]
    S6 --> S7["7 Later: PLANC<br/>for the PC"]
    S7 --> S8["8 Later: language<br/>chapters, disk I/O"]
    classDef done fill:#2e7d32,color:#fff,stroke:#1b5e20
    classDef part fill:#f9a825,color:#000,stroke:#f57f17
    classDef open fill:#eceff1,color:#000,stroke:#90a4ae
    class S1,S2 done
    class S3 part
    class S4,S5,S6,S7,S8 open
```

Green is done, yellow is under way, grey is not started.

Each construct in step 3 goes the same way:

```mermaid
flowchart LR
    A["Read the real compiler's<br/>listing and object"] --> B["Write the shapes<br/>on the gap page"]
    B --> C["A unit test that<br/>fails first"]
    C --> D["Build it"]
    D --> E{"Equal to the real<br/>object, byte for byte?"}
    E -- yes --> F["Golden files and the<br/>automatic tests; commit"]
    E -- no --> G["Refused by name,<br/>with a BUGS.md entry"]
```

Step 3 on the ND-500, by rows of section 5:

```mermaid
pie showData
    title ND-500 rows (33)
    "Done" : 27
    "Part done" : 6
    "Open" : 0
```

**Next:** step 3 - what is left of row 31 (QK16: nd500-as takes no name like "+!"); then what is left of the part-done rows 16 and 23. The small rows are all done (owner 2026-12-19: small rows first).

**Where it stands (2026-12-22), ND-500 list of 33 rows:** 30 done, 3 part done, 0 open.

| State | Rows | What is left in them |
|---|---|---|
| Done [X] | 1-15, 17-30, 32, 33 | nothing |
| Part done [_] | 16, 31 | CMD11, CMD07, QG15 (B32); row 31: QK16 |
| Open [ ] | - | - |

Also open after the ND-500 list: the ND-100 rows, ND-100 inline assembly (4 left, all refused by name: BUGS.md B42), then steps 4 to 8.

**Related documents:**

| Document | What it holds |
|---|---|
| `docs/TODO.md` | The order of all work in this repository; points here for the compilers |
| `docs/PLAN.md` | The older PLANC plan; its open rows feed step 3 here |
| `docs/measurements/cross-compiler-gaps-2026-12-17.md` | The gap list: every construct not built, with its probes and the shapes measured |
| `docs/real-compiler-faults.md` | Every odd thing the real compilers do; each row adds to it |
| `docs/BUGS.md` | Defects by number; B32 holds what is left of row 16 |
| `docs/plan-npl-mac-editor.md` | NPL, MAC and the editor |
| `docs/plan-nd-dev-extension.md` | One VS Code extension for every ND language |
| `docs/how-it-builds.md` | Diagrams of every build path, source to program file |
| `docs/setup-new-machine.md` | The emulators and ND files each check needs; without them a check reports NOT RUN |

How to read this page (owner 2026-12-19): steps and rows stay in place and are marked **[X]** done, **[_]** part
done, **[ ]** open. New work is a new row. "New" below lists what was finished, latest first.

## New (latest first)

| Date | What was finished |
|---|---|
| 2026-12-24 | ND-100, the REAL rows (D45) and OUTPUT of BYTES (1:n) in a record. A REAL literal is now worked out as F does it, step by step in the four-word form, the ends of the range included (RK03, RK04, RM11, RM42, RM44 and the new probes RK06-RK09, RW01-RW07). OUTPUT of a BYTES (1:n) record component: SAA n ; COPY SA DD ; SAA 1 ; LDT ; AAT w (RLY2, RLY4, RLY5, RLY7, RLY8, RLY11). All are on the e2e_nd100 lists. T0902 is measured, not built |
| 2026-12-24 | ND-100, phase-R constructs 1 and 2, B42 IO24, D57 one level: two imported routines alike in 7 characters keep a word each with one REF (NS71, NS72, NS74, NS75); the lowest index of a part waits in front of the three words when the highest is worked out (PB01-PB04, PB06, TESTUI); a routine name behind LDA, STA, ADD is JMP I to the routine's call word, behind JPL a call (IO24, AU03, AU04, AU08-AU11); `o.i.x` is LDX * ; AAX i ; op ,X k (RLY9, RLY10, RLZ1, RLZ3, ECHOUD). TESTUI and ECHOUD equal F's objects; all on the e2e_nd100 lists |
| 2026-12-22 | ND-500, rows 12 and 26: a row of an array of arrays of halfwords or words as a side of a store (`m(1) =: m(2)`, `c(2,1) =: v`; the twelve bytes of every side first, then the eights, a row's address with MULAD), and a store between arrays of two dimensions (`c(2) =: w`, `x =: w`; both descriptors into the parameter block, `CALL #MOVF`). GEN21 and QL14 equal G's objects, with the new probes QV10 to QV14; all on tests/bytes/MATCH (BUGS.md B33, B34 closed) |
| 2026-12-22 | ND-500, row 33 round two: 10 more of the 22 equal G (19 now). Rules, each read on G's objects: a statement that is one operand (q, a(r), ADDR(q)) makes no code (K4P257, QV04); a READ data-element and a LABEL READ of a routine lie in the module's data area (QD34, QV01, QV05); VOID in a routine is one frame word (QV01); the twelve bytes of every part of a BYTES in a text move are taken before any eight (K4P401); a data-element's own ALIAS names only its uses, the definition keeps the plain name (QM19, QV06); EXPORT (SYSTEM) x is defined as #X (QK18); DISPOSE loads W1 even when W1 holds the pointer (QH16, QV07); SIZE is worked out with the constants beside it (QH09); FOR over a set of numbers runs to its members rounded up to a power of two, less one (QE45); a CASE table goes up to the highest INCASE value also above the selector's range (NIC03); R is loaded again for np.next.val (GEN23) |
| 2026-12-22 | ND-500, row 33: 9 of the 22 equal G's objects. Five rules: a variant record keeps its base record's layout and its own components come after it (QM11, both machines); an empty INTEGER RANGE such as (5:1) and a VOID data-element take one word of 4 bytes (QD23, QG04, QD25, QF02, QV02); R is loaded again for a pointer that is a component of a record of the module (FWD07, IND03); in `0 =: a(i) =: a(j)` the second store is W STZ (QN10, QV03); in `2 =: b =: c(b)` the index b is read from memory again, not taken from the register just stored into b (QE21, QV03). Each one has a test that failed first; real NRF/LIST in tests/bytes/golden, on MATCH |
| 2026-12-20 | ND-500: one object per module (owner decision): each module its own assembly text and object, given to ndlink in module order; a second PROGRAM of a module is a second start name; ndlink prints the ND Linker's own warnings and keeps the first (SHARED in EXS05, the main start address in QR01); the oracle scripts get one NRF file holding every module, as the real compiler writes it. EXS05, QR01 equal G's objects, on tests/bytes/MATCH - row 32 done. Learnings from the Unix linkers in docs/ndlink-design.md section 11 |
| 2026-12-20 | ND-500: a routine name used twice in one module gets its own label (`p_FF_2`), and a link name that starts with a digit (`5STCO`) goes through nd500-as as `ndnum_5STCO`, ndlink takes the prefix off; QH13, QP01 equal G's objects, on tests/bytes/MATCH - row 32 part; EXS05, QR01 open (BUGS.md B35) |
| 2026-12-19 | ND-500: ADDR of an INTEGER sum, `ADDR (a + 1)` (the value into the first free frame word, ADDR its address); QF09 equals G's object, on tests/bytes/MATCH; ADP09, K4P268, STH12, QE19, QK42 are error-recovery forms, left out (owner 2026-12-14) - row 30 |
| 2026-12-19 | Windows: inline assembly numbers read as long long (long is 32 bits there and refused every positive number); GitHub green on every platform again |
| 2026-12-19 | ND-500: $OPTION BOOLEAN2-ENUMERATION2 before the first data-element (a BOOLEAN of the module is 2 bytes, SIZE 2); QF27, LKN15, OPT9 equal G's objects, on tests/bytes/MATCH - row 9 |
| 2026-12-19 | ND-500: inline assembly words of one name with operands (an INTEGER of the module, a number; CALL, ENTF, ENTFN take four bytes); ASP139 and the new probe ASP140 equal G's objects, on tests/bytes/MATCH - row 29 |
| 2026-12-19 | ND-500: a REAL as an array index, `ma(x)` (G cuts it with `F WCONV x,W1` and indexes with the word); K4P323 equals G's object, on tests/bytes/MATCH - row 28 |
| 2026-12-19 | ND-500: an INCASE range with an end not known at compile time, `INCASE 1 : x` (G sets no member: a table of one entry to the end, limit 0, the group never reached); K4P397 equals G's object, on tests/bytes/MATCH - row 27 |
| 2026-12-19 | ND-500: an index on one row of an array of arrays, `t(2) (3)` (the row's descriptor built in the frame, the element read through it); QF10 equals G's object, on tests/bytes/MATCH - row 26. QL14 (rows and planes of a three-dimension array as a side of a store) stays refused, BUGS.md B34 |
| 2026-12-19 | ND-500: ROUTINE INLINE STANDARD and STANDARD INLINE (the constant stored as a value, read through its slot as an address, the value kept in W1 with `GO 2B`); QH05, QH06 equal G's objects, on tests/bytes/MATCH - row 25 |
| 2026-12-19 | ND-500: IMPORT (SYSTEM) and IMPORT (COMMON) of a data-element that is not used (nothing in the object), and IMPORT of a REAL (`F MOVE` through its DRF); QJ05, QK17, EXS06 equal G's objects - row 24 |
| 2026-12-19 | ND-500: ROUTINE DOMAIN (own stack, out through ALT, no IF K RET after its call) and ROUTINE STANDARD REFERENCE (the REFERENCE routine, no IF K RET after its call); K4P128, QG17, QG18 equal G's objects - row 18 |
| 2026-12-19 | ND-500: ERRETURN in the main program after INISTACK and in a routine inside a routine, and ON ROUTINEERROR in a routine inside a routine; QF20, QM15, QO05 equal G's objects - row 20 |
| 2026-12-19 | ND-500: a routine as the target of a store, `a =: rtn` and `i =: rtn =: j` (the call, then `W2 := i; W2 =: j` - the value going on is i, RM p.183); QR24, QE30, QF05 equal G's objects - row 19 |
| 2026-12-19 | ND-500: FORCE of a record of one INTEGER to INTEGER (`W MOVE p,i`); QG26 equals G's object - row 6 |
| 2026-12-19 | ND-500: a range with a negative bound in a RECORD PACKED gets G's width with a warning (BUGS.md A19); PKW01, PKW02, PKR02, PKD01 equal G's objects - row 22, ranges part of row 23 |
| 2026-12-19 | ND-500: IN with an array and with a row of an array of arrays (K4P162, K4P165) - rows 3, 5 |
| 2026-12-19 | 52 new real goldens on tests/bytes/MATCH; the domain header byte explained (the linker's link lock from the clock, docs/measurements/domain-header-byte-2026-12-19.md) |
| 2026-12-19 | BUGS.md A19 re-analysed from G's bytes: G really gives (-1:1) one bit (docs/measurements/a19-packed-range-width-2026-12-19.md); owner: copy G's width |
| 2026-12-19 | Shell lane: a fresh root per item; e2e_nd100 back from 60-110 min to 16 min |
| 2026-12-19 | ND-500: SIZE of a packed record with MOD 4 (MD06) - row 22 (PKD01 waits for A19) |
| 2026-12-18 | ND-500: EXPORT with ALIAS (EXS04, QH01, QH02, QJ10) - row 17 |
| 2026-12-18 | ND-500: $OPTION SQUEEZE (OPT2, OPT6, OPT8, QG11) - row 8 |
| 2026-12-18 | ND-500: BIT read and store (QR11, QR14, QE38) - rows 1, 2 |
| 2026-12-18 | ND-500: start values of arrays of arrays and BYTES arrays (QF36, QF37, QF42, QF43) - row 15 |
| 2026-12-18 | ND-500: array parts (rows 12-14), INISTACK (row 11), $LIBRARY-MODE (row 16), nested modules (row 10), IN over a pointer range (row 4), ARRAY-INDEX-CHECK (row 7), MONITOR_CALL as a value, BIT_SIZE, ERRCODE outside a handler (row 21) |
| 2026-12-18 | ND-100: ,B after a module name (27 probes); inline assembly (159 probes, 186 of 196) |
| 2026-12-17 | Step 1 measurement; step 2 (E20 nested start values) committed |


A cross compiler here: a program on the PC that takes an ND source and gives what the real ND tool chain gives -
the same object, byte for byte, and the same program file after linking. The real compilers under nd500x and
nd100x are the reference. Numbers below are from `docs/measurements/work-left-2026-12-14.md` and
`docs/measurements/real-programs-2026-12-14.md` unless a row says otherwise.

## 1. The compilers and where each stands (numbers from 2026-12-14)

| Compiler | In | Out | Where it stands | What is left to call it finished |
|---|---|---|---|---|
| PLANC for the ND-500 | PLANC | ND-500 object (NRF), then a `:DOM` with ndlink | 993 of 993 probe objects equal; 996 domains equal; all 12 chat sources equal | inline assembly still refused (row D4, 23 places); REAL leftovers (B3-B6); 450 of 1443 real-compiled probes compared by neither bytes nor output |
| PLANC for the ND-100 | PLANC | ND-100 object (BRF), then `:PROG` | 789 of 789 probes equal; all 12 chat sources equal | set operations not built (8 tutorial programs); record layout after BYTES (E22); REAL8 (B3, B6); 282 refusal places in the ND-100 back end; 63 tutorial programs refused, 550 of 2125 probes not compared |
| PLANC for the PC | PLANC | C, built with libplanc on ndmonlib | 463 of 463 probes print the same as the ND-500; tutorial passes | 49 refusal places; REAL on the host (B4); 1007 of 1443 probes not on the host list |
| NPL | NPL | MAC text, the same as NPL-1896D | 1475 probes equal; 622 of 622 objects equal; the SINTRAN units equal | nothing open in the compiler itself (`docs/plan-npl-mac-editor.md`) |
| MAC | ND-100 assembly | BRF, the same as the real MAC | BRF equal on its tests | nothing open in the assembler itself |
| ndlink | NRF / BRF and the real ND libraries | `:DOM`, later `:PROG` | 996 ND-500 domains equal | the ND-100 BRF reader and `:PROG` writer, common blocks, debug information (row F7) |
| SIMULA | - | - | only the real TPH SIMULA 4.135 runs (compile listings and errors); no compiler of ours | a decision (section 4) |

## 2. Owner decisions (2026-12-17)

- **Scope: PLANC, NPL and MAC only.** No cross compiler for the other ND languages (SIMULA, FORTRAN, Pascal, COBOL
  and the rest). ND C is not compared or aligned: there is already a C cross compiler for the ND-100 and the ND-500.
- **"Finished" means all four, measured:** (1) nothing refused that the real compiler takes; (2) every saved real
  result compared, or a BUGS.md entry naming why not; (3) ndchat, the tutorial and larger real programs give the
  real object; (4) the gates green on GitHub, all platforms.
- **The ND-500 and the ND-100 first.** PLANC for the PC is finished afterwards, in a focused round of its own.
- **The ND-100 rule:** PLANC-100 F and PLANC-500 G may not take the same language. What decides is the real
  PLANC-100 F: if it compiles a program and the program runs, ours must do the same. What F refuses is not a gap.
- **Later, low priority, after the compilers:** chapters in NDInsight for every ND language (getting started,
  compile and run, example programs); and a research chapter on disk input and output in SINTRAN III - which
  monitor calls create a data file and an index file, read and write at random places, and make a file longer -
  as the base for a database server.

## 3. Why the order starts with a measurement

Today the ND-100 gap list is a guess in one direction: the 63 refused tutorial programs were counted against what
PLANC-500 G takes, and real PLANC-100 F was run on only 15 tutorial programs. 550 of the 2125 ND-100 probes were
compiled by F and never compared. So nobody knows yet:

- which of the 63 F takes at all (those it refuses are not work);
- which of the 550 already equal ours (no work) and which differ (work);
- which groups are largest, which decides the order.

Running real F on everything first costs emulator time and no compiler code, and turns the guess into a list. The
same holds on the ND-500 for its 450 uncompared probes. So step 1 below is the measurement, and the order of the
building steps after it comes from its counts, largest group first.

**Shell mode first (owner 2026-12-17).** The real compilers are run in the emulators' shell mode where it works
(no SINTRAN boot; `tools/oracle/planc100-oracle.sh` already does this by default, about 0.5 s a compile, and falls
back to a booted SINTRAN, writing each fallback to `shell-fallback.tsv`). Every fallback, and every result that
differs between shell mode and booted SINTRAN, is a fault of the emulator or of the monitor-call emulation: it is
written down with the program and the monitor call and sent to the sintranx session, which owns the monitor calls
(ndmonlib). The booted SINTRAN result is the reference until such a fault is fixed.

## 4. Order of work

| Step | What | Done when |
|---|---|---|
| [X] 1 | Measure: real PLANC-100 F on all 212 tutorial programs and the 550 uncompared ND-100 probes; the 450 uncompared ND-500 probes onto the byte lists. Every result sorted into: equal / differs / ours refuses what F takes / F refuses too | a table of groups with counts, in docs/measurements |
| [X] 2 | Commit the half-done ND-100 nested start values (E20) after `e2e_nd100` | E20 committed, gate green |
| [_] 3 | Build group by group, largest first, from the step 1 table, on both machines (candidates already known: ND-100 set operations E21, record layout E22, REAL and REAL8 B3-B6, ND-500 inline assembly D4, the ND-100 refusal places) | each group's programs equal the real object  ND-100 left (2026-12-24): T0902 (a component of a record in an element of an array of records, measured on the gap page), the single names |
| [ ] 4 | Larger real programs (phase R), on both machines | table rows equal |
| [ ] 5 | ndlink for the ND-100 (`:PROG`) (F7) | our `:PROG` equals the real one for the tutorial. Built: `ndlink --prog`, one-bank; `ndlink_prog_tutorial` 15 of 15 equal up to the last word, zero behind it as the real linker writes for the first link of a session (BUGS.md F7d, measured); left: two-bank and COMMON groups (F7a), undefined names (F7b) |
| [ ] 6 | Gates green on GitHub; the four tests of section 2 measured and written down | the ND-500 and ND-100 compilers called finished |
| [ ] 7 | Later: PLANC for the PC, in a focused round | the same four tests on the PC |
| [ ] 8 | Later, low priority: the NDInsight language chapters and the SINTRAN disk input and output research | chapters written |

Step 4 input: `docs/measurements/phase-r-programs-2026-12-24.md` (the eight non-chat corpus programs on both machines: ND-500 6 equal, 1 differs; ND-100 2 equal, 1 differs, 4 refused; the constructs, largest first).
Each step: one agent at a time, a progress line every 20 minutes, stopped when silent, checked and committed by the
coordinating session; a running cost note in each report.

## 5. Step 3 on the ND-500: the list of constructs not built

The rows of `docs/measurements/cross-compiler-gaps-2026-12-17.md` section "ND-500: one list of constructs not built",
where each row has G's code and the shapes found. One agent per row (owner 2026-12-18).

| Row | Construct | Programs |
|---|---|---|
| [X] 1 | BIT as a value | QR11, QR14 |
| [X] 2 | BIT as a store target | QE38 |
| [X] 3 | IN with an array | K4P162 |
| [X] 4 | IN with a pointer implied range | K4P347, K4P350-K4P353, QG19 |
| [X] 5 | IN with an element of an array of arrays | K4P165 |
| [X] 6 | FORCE of a record to INTEGER | QG26 |
| [X] 7 | $OPTION ARRAY-INDEX-CHECK | K4P193, K4P197, K4P227, K4P228, LKN13, OPT1, QG12 |
| [X] 8 | $OPTION SQUEEZE | OPT2, OPT6, OPT8, QG11 |
| [X] 9 | $OPTION BOOLEAN2-ENUMERATION2 | QF27, LKN15, OPT9 |
| [X] 10 | Nested modules | K4P210, MOD08, QL20, QL21, QM18, QO11 |
| [X] 11 | INISTACK not first in its routine | INI08, STI10, STM03, STM10 |
| [X] 12 | Store of a part of an array (not BYTES) | K4P402, QD42, QE50, GEN21; rows of arrays of arrays QV10, QV11, QV12, QV13 |
| [X] 13 | Part of a part | K4P411, K4P412 |
| [X] 14 | A part as a store target with a value | QE31 |
| [X] 15 | Start values of arrays of arrays and BYTES arrays | QF36, QF37, QF42, QF43 |
| [_] 16 | $LIBRARY-MODE / $MODULE-LIBRARY-MODE | CMD06, CMD11, CMD28, QG13; CMD07, QG15 (CMD11, CMD07, QG15 refused, BUGS.md B32: the nd500-as object has no record for a LIB group or a second module - an object-format limit, measured again 2026-12-22 with probes QW01-QW04; the IR carries the mark). 2026-12-23: the one NRF library `src/ndtools/nrf` writes LIB groups as G does (measured again: BEG, DMO, LIB per EXPORT name in list order; `nrf_out_beg_library`); open: the a.out from nd500-as cannot carry them to it, and the loader stops at LIB |
| [X] 17 | EXPORT with ALIAS; ALIAS on a predeclaration | EXS04, QH01, QH02; QJ10 |
| [X] 18 | Routine headings DOMAIN, STANDARD REFERENCE | K4P128, QG17, QG18 |
| [X] 19 | A routine variable as a store target (`a =: rtn`, `i =: rtn =: j`) | QR24, QE30, QF05 |
| [X] 20 | ERRETURN in the main program / nested / FOR over a list | QF20, QM15, QO05 |
| [X] 21 | ERRCODE outside ON...ENDON; a store into ERRCODE | QF19, QJ11; QE56 |
| [X] 22 | SIZE of a type name / record | MD06, PKD01 |
| [X] 23 | Packed layouts not measured | PKW01, PKW02, PKR02 (built 2026-12-19). Done 2026-12-22, equal to G and on MATCH: PKR04 (a BYTES component of a record as an array parameter: the descriptor of the text move, also lowest index 1, behind a pointer, a record parameter, a record of the frame - PKR12), PKU03 (ADDR of a bit component: G's byte copied, the first whole byte at or behind the top bit, as the component's own type - PKU26, PKU27; real-compiler-faults 1.15), and two register rules PKR04 needed: TRUE or FALSE a register holds is the source of the next PUTBI of it once (PKR13, PKR14: kept over other stores, forgotten at a call and a label), and a narrow packed component as the right operand of + is loaded, the add stamping its register. Done 2026-12-22, equal to G, on MATCH and in the e2e_nd500 and e2e_host run lists: PKU10 (it was built and equal already; now also in e2e_host) with new probes PKU32 (row with lowest index 1) and PKU33 (record of the frame, behind a pointer: built, the LADDR from the record's own place; a bit store through a pointer forgets nothing, one into a frame record only the row's bytes); PKU11 (a BYTES equivalence of any length over a row of one or two dimensions: no place of its own, past the row the next bytes of the data area - real-compiler-faults 1.15a) with PKU28 to PKU31. No program left out of a run list. BUGS.md A2 |
| [X] 24 | IMPORT (SYSTEM)/(COMMON); IMPORT of a REAL | QJ05, QK17; EXS06 |
| [X] 25 | INLINE routine with another heading word | QH05, QH06 |
| [X] 26 | Index on an indexed array (`t(2)(3)`); two indexes (`c(2,1)`) | QF10; QL14; QV13, QV14 (planes through #MOVF) |
| [X] 27 | INCASE range with an end not known at compile time | K4P397 |
| [X] 28 | REAL in this place | K4P323 |
| [X] 29 | Inline assembly word with operands | ASP139 |
| [X] 30 | Error-recovery forms G compiles | ADP09 (`ADDR ia(2`), K4P268 (`ADDR(stack)`), QF09 (`ADDR (a + 1)`: value into a frame w... |
| [_] 31 | Our back end stops | GEN28 done 2026-12-22 (equal to G, on MATCH): BYTES compared as a whole in an IF, measured on G (W1 CLR; W2 CLR; BY SCOPA; IF >< GO), built for = with the jump on false, the other forms refused by name. Open: QK16 - G writes the exported routines under their own names "+!" and "*!" (DEF and REF), and nd500-as takes no such name (`.globl +!` is a syntax error), so the root is the assembler (BUGS.md QK16). A name change in our text that ndlink turned back was built and taken out again: it hid the name from every other reader of our object. 2026-12-23: measured again on G (DEF +!, DEF *!, REF +!, REF *!); the NRF library writes any name, so the writer is ready; the assembler is still the root |
| [X] 32 | nd500-as fails on our text | QH13, QP01 done 2026-12-20; EXS05, QR01 done 2026-12-20: one object per module (owner decision), a further PROGRAM of a module is its own start name, ndlink keeps the first with the real linker's text. The nd500-as "redefined" crash itself stays open (BUGS.md B35) |
| [X] 33 | Differs (22) | Done 2026-12-22: all 22 equal G (on tests/bytes/MATCH). Rounds one to three: FWD07, IND03, QD23, QD25, QF02, QG04, QM11, QE21, QN10, K4P257, K4P401, QD34, NIC03, QE45, QH09, QH16, QK18, QM19, GEN23, QJ12, with QV01 to QV09. IL06 with IL07-IL15 (THE WORDS OF AN INLINE INVOCATION, lower.c). IL14 (RETURN BEFORE THE END OF AN INLINE BODY, lower.c; BUGS.md B40 closed): measured on G with IL16 to IL21 - every RETURN before the end puts its value into W1 and jumps to the instruction behind the GO 2B of the last RETURN (no value: the jump alone, behind the body); new IR form IRS_INLINE_RETURN and ir_expr.inline_end (docs/ir.md section 4); IL14, IL16-IL20 equal G, domain files from the real linker with the clock pinned; IL21 (OUTPUT in an INLINE body in the main program, its error exit as IL03) in MANIFEST only. The ND-100 refuses it by name (PLANC-100 F not measured). QF25 ($DATE as a start value): G run with the clock pinned to the day the bytes tests compile ours (2026-01-02) gives "JANUARY 2, 2026", the same bytes as ours: no code change, golden and domain from that run, .out remade (14) |

Also open in step 3: the ND-100 rows of the measurement page (measured again 2026-12-23, its section "ND-100, measured
again"; after the round of its section "Built in the next round": 39 probes and 30 tutorials refused (26 after B44 was built, 2026-12-23), largest left the
value of a call through a routine pointer (7, F writes wrong code, D44: built 2026-12-23, see the page's section
"ND-100, measured again 2026-12-23, second time", which is the fresh table: 28 probes and 19 tutorials refused after
that round, largest left the inline assembly forms (3+1, B42), then ++ as a value (XI10, XI13) and the REAL rows
(D45)); after the round of its section "Built in the round after" (2026-12-23: T1402, T1202, T1207, BE10 built) those three are built in its section "Built in the second round" (2026-12-23: pointers to arrays and BYTES with the descriptor laid out per target, SW03 and DBP1; NEW without IN, SW07 to SW10 and T1210; `:=:` of a worked-out value, SW06; BUGS.md D55), largest left the inline assembly forms not measured (166 probes, A1)); ND-100 inline assembly, 4 left (IM138,
IQ138, IN30, IO24; BUGS.md B42). Built 2026-12-23 (the page's section "Moves of the round after"): linked lists with a
one-word pointer (T1203, T1208, T1213; LP01-LP06), `++ i` as a word index (XI10), two 32-bit ++ in + or - (XI13), a
pointer call with two parameters (NV07). Built 2026-12-24 (the page's section "Moves of 2026-12-24"): T1209 (D56, a
pointer X holds as the value of a store; QL01-QL08), XP03 and XP06 with more probes (++ in a 32-bit index, two
elements with ++ indexes), the record layout measured (RLY1-RLY11; a record component starts on a word) and SVC's
start value (BUGS.md T5). Built 2026-12-24 later (the page's section "Moves of 2026-12-24, second round"): two
imported routines alike in seven characters (phase-R construct 1; NS71-NS75), the frame words of a BYTES part with
both bounds worked out (phase-R construct 2, TESTUI now F's object; PB01-PB06), a routine name behind LDA, STA, ADD,
JPL in inline assembly (IO24; AU03-AU11), a component of a record inside a record, one level (D57: RLY9, RLY10,
RLZ1, RLZ3; ECHOUD now F's object). Left on the ND-100: inline assembly IM138, IQ138, IN30 (a PLANC word or "," as
an outside name, measured, B42), D57 deeper and behind a pointer (RLZ2, RLZ4), two imported data-elements alike
(NS73), ECHOPL, ECHOSH, FINGER (now stopped by other constructs: D15, D2), the REAL rows (D45), T0902 (OUTPUT of a
BYTES component of an array of records), OUTPUT of BYTES whose lowest index is 1, the not-measured forms named on the
page, then the single names of the table.
