# Reverse NPL over the surviving SINTRAN units, per routine - 2026-12-19

Step 2 of "Reverse NPL" in `docs/plan-npl-mac-editor.md`. The real SINTRAN NPL units are the test: each routine is compiled
by our compiler, its MAC text is reversed by `npl-rev`, the NPL that comes back is compiled again and must give the same MAC
text, byte for byte. A second measure says how much the NPL that comes back looks like the original source.

## How it is measured

Test program `tests/npl/test_nplrev_units.c`, ctest `npl_rev_units`. The units are outside the repository: WSL
`~/npl-work/units` (U01..U45, the s3vs-4 units, source version L) and `~/npl-work/junits` (J01..J25, version J); the
folder can be set with `NPL_UNITS_DIR`. Without them the test prints NOT RUN and exits 77 (ctest: skipped), never passed.
How the units were made: `npl-decompile-feasibility-2026-12-12.md` (stand-in `INTEGER` lines in front for every outside
name) and `npl-kernel-match-sample-2026-12-19.md`.

Per unit our compiler writes the MAC text. A routine is a `SUBR .. RBUS` body of the compiler's symbol records. Per routine:

1. A routine with a compile error in its own lines is not reversed: "source error" (no matching of what the compiler does
   after an error, owner 2026-10-14).
2. Otherwise a MAC text of its own is made: the unit's global variables declared by our compiler (`INTEGER`/`DOUBLE`/
   `TRIPLE` from the symbol records; a name that does not compile alone is left out), then the routine's MAC lines exactly
   as the unit's compile wrote them, its `)FILL` and `)KILL` lines and the end lines. The compiler's labels start again at
   every `RBUS` (`npl.c`, `c->nlab = 0`, measured on J17), so the routine's text stands alone unchanged.
3. `npl_reverse_ctx` reverses it, told how many lines are declarations outside the SUBR and the routine's names (from the
   entry records, five characters). `npl-rev` proves its own result; the test compiles the result again and compares
   once more. A difference is a FAILURE: none happened.
4. Equal MAC text is equal input to the assembler, so the words are equal. The words were NOT assembled in this test.
5. Closeness: the routine's original source lines and the generated lines, both with `%` comments, blank lines and
   repeated blanks dropped, and split into statements (at `;` outside quotes; a label `NAME:` on its own; from a `*` to
   the end of the line is one MAC line). The share of original statements that come back unchanged, in order (longest
   common subsequence).

## Result

| | Routines |
|---|---|
| routines found by our compiler in the 70 units | 734 |
| come back as all NPL, same MAC text | 18 |
| come back with some `*` lines, same MAC text | 37 |
| refused by name | 70 |
| not reversed: compile errors in the routine's own lines | 609 |
| failed (the NPL that came back gives other MAC text) | 0 |

Closeness: of the 566 original statements of the 55 routines that came back, 313 are unchanged (55.3 %). Of all 52,416
original statements of the 734 routines, 313 (0.6 %): the source errors and refusals give no text.

Most units stop being comparable long before their end: U01, U05, U15, U22, U24, U28, U32, U36, J01..J05, J10, J13, J15,
J18, J19 have no complete routine at all in our compile (an error stops the SUBR, or the text has no SUBR before it ends).

### The compile errors, by the first error in each routine

The 609 routines are blocked by the units' stand-in prelude, not by `npl-rev`. Kind of the first error in each:

| First error | Routines |
|---|---|
| NPL009 ERROR, ILL. OPERATION | 265 |
| NPL007 ERROR IN EXPR. | 212 |
| NPL002 ERROR, ILL. ELEM | 56 |
| NPL003 ERROR IN DECL | 29 |
| NPL001 ERROR, ILL. STATEMENT | 25 |
| NPL004 ERROR IN DATA EXPR | 15 |
| NPL013 ERROR, ILL. DISP | 3 |
| NPL019 ERROR IN IF | 3 |
| NPL020 ERROR IN WHILE | 1 |

Read in a sample only (U03, U13): the name in the message is a stand-in `INTEGER` used as something else - `TYPRI` is
declared `INTEGER` in the prelude and used as a field, `X.TYPRING` (U03 line 283), `DFOPP` the same (`X.DFOPP`, line 366).
That the other errors have the same cause is NOT CHECKED. The prelude work (the real declarations of each outside name)
is done in `tools/npl/kernel-match.py` by another session; this test is to be run again when it lands.

### Refused, by kind (70)

| Kind | Routines | What it is |
|---|---|---|
| compiler label, a jump not an IF or ELSE | 36 | mostly FOR loops and WHILE with OR (not read yet), EXIT out of a loop |
| round trip | 23 | the NPL text compiles to other MAC text; mostly `)KILL` lines (names the routine takes from other SUBRs of the unit), and SKP forms with exchanged sides |
| compiler label, a label that starts no DO | 6 | a label read as a DO that has no `JMP ,s` before its end |
| compiler label, an IF whose end label is missing | 4 | |
| no MAC lines | 1 | J07 CHDFP |

### Per unit

Statements: original statements of all the unit's routines; "same" counts the statements unchanged in the routines that
came back, "of" the original statements of those routines.

| Unit | Routines | All NPL | With `*` | Refused | Source error | Statements | Same | Of |
|---|---|---|---|---|---|---|---|---|
| U02 | 5 | 1 | 0 | 0 | 4 | 104 | 1 | 2 |
| U03 | 38 | 0 | 6 | 8 | 24 | 1045 | 62 | 118 |
| U04 | 26 | 2 | 3 | 3 | 18 | 705 | 24 | 44 |
| U06 | 5 | 0 | 0 | 0 | 5 | 868 | 0 | 0 |
| U07 | 2 | 0 | 0 | 0 | 2 | 281 | 0 | 0 |
| U08 | 11 | 0 | 0 | 0 | 11 | 725 | 0 | 0 |
| U09 | 8 | 1 | 0 | 0 | 7 | 1701 | 1 | 2 |
| U10 | 1 | 0 | 0 | 0 | 1 | 1056 | 0 | 0 |
| U11 | 1 | 0 | 0 | 0 | 1 | 544 | 0 | 0 |
| U12 | 1 | 0 | 0 | 0 | 1 | 358 | 0 | 0 |
| U13 | 24 | 0 | 1 | 0 | 23 | 1663 | 22 | 45 |
| U14 | 26 | 1 | 0 | 0 | 25 | 1322 | 1 | 2 |
| U16 | 21 | 0 | 1 | 1 | 19 | 1101 | 6 | 8 |
| U17 | 10 | 0 | 0 | 0 | 10 | 493 | 0 | 0 |
| U18 | 5 | 0 | 0 | 0 | 5 | 714 | 0 | 0 |
| U19 | 8 | 0 | 0 | 0 | 8 | 644 | 0 | 0 |
| U20 | 50 | 5 | 1 | 3 | 41 | 4201 | 9 | 18 |
| U21 | 40 | 1 | 0 | 3 | 36 | 2395 | 1 | 2 |
| U23 | 26 | 2 | 0 | 4 | 20 | 1682 | 6 | 6 |
| U25 | 21 | 0 | 2 | 5 | 14 | 1127 | 8 | 31 |
| U26 | 55 | 2 | 1 | 2 | 50 | 3705 | 7 | 8 |
| U27 | 21 | 0 | 0 | 3 | 18 | 1144 | 0 | 0 |
| U29 | 2 | 0 | 0 | 0 | 2 | 191 | 0 | 0 |
| U30 | 17 | 0 | 0 | 3 | 14 | 4578 | 0 | 0 |
| U31 | 5 | 0 | 0 | 0 | 5 | 1177 | 0 | 0 |
| U33 | 4 | 1 | 0 | 0 | 3 | 34 | 1 | 2 |
| U34 | 2 | 0 | 1 | 0 | 1 | 222 | 12 | 22 |
| U35 | 1 | 0 | 0 | 0 | 1 | 675 | 0 | 0 |
| U37 | 18 | 0 | 0 | 0 | 18 | 2019 | 0 | 0 |
| U38 | 11 | 0 | 0 | 0 | 11 | 657 | 0 | 0 |
| U39 | 10 | 0 | 0 | 0 | 10 | 1192 | 0 | 0 |
| U40 | 22 | 0 | 5 | 0 | 17 | 654 | 43 | 68 |
| U41 | 16 | 0 | 3 | 1 | 12 | 1106 | 21 | 45 |
| U42 | 48 | 0 | 1 | 14 | 33 | 1807 | 2 | 5 |
| U43 | 15 | 0 | 2 | 0 | 13 | 392 | 9 | 21 |
| U44 | 5 | 0 | 0 | 1 | 4 | 377 | 0 | 0 |
| U45 | 3 | 0 | 0 | 0 | 3 | 93 | 0 | 0 |
| J06 | 30 | 0 | 3 | 2 | 25 | 974 | 21 | 31 |
| J07 | 5 | 0 | 0 | 1 | 4 | 42 | 0 | 0 |
| J08 | 9 | 0 | 2 | 0 | 7 | 347 | 11 | 14 |
| J09 | 7 | 1 | 0 | 1 | 5 | 550 | 1 | 2 |
| J11 | 3 | 0 | 0 | 0 | 3 | 112 | 0 | 0 |
| J12 | 5 | 1 | 1 | 0 | 3 | 86 | 7 | 19 |
| J14 | 1 | 0 | 0 | 0 | 1 | 50 | 0 | 0 |
| J16 | 2 | 0 | 0 | 0 | 2 | 547 | 0 | 0 |
| J17 | 11 | 0 | 0 | 2 | 9 | 1722 | 0 | 0 |
| J20 | 47 | 0 | 0 | 12 | 35 | 2214 | 0 | 0 |
| J21 | 1 | 0 | 0 | 0 | 1 | 350 | 0 | 0 |
| J22 | 1 | 0 | 0 | 0 | 1 | 253 | 0 | 0 |
| J23 | 1 | 0 | 0 | 0 | 1 | 246 | 0 | 0 |
| J24 | 8 | 0 | 0 | 0 | 8 | 1307 | 0 | 0 |
| J25 | 19 | 0 | 4 | 1 | 14 | 864 | 37 | 51 |
| the 18 units with no complete routine | 0 | | | | | | | |

## Rules added, before and after

Each rule has a unit case in `tests/npl/test_nplrev.c` that was seen failing on the step 1 code first. "Probes" is the
632 error-free probes of `npl_rev_unit` (all NPL / with `*` lines / refused); "units" is this test (all NPL / with `*` /
refused; closeness of the routines that came back, line measure before the statement split, statement measure after).

| Rule | Source of the rule | Probes | Units |
|---|---|---|---|
| step 1 (commit 221eaed29) | | 189 / 153 / 290 | not run |
| names starting with a digit; a MAC word as a name is written `,NAME` | lexer "hasalpha"; `npl_is_mac_word` (U02 `9FLER`, `,IOF`) | 191 / 152 / 289 | needed for any unit |
| declarations outside the SUBRs, the routine's names (`npl_reverse_ctx`) | symbol records of the compile | same | 18 / 33 / 74 (lines 39.2 %) |
| DO, WHILE, OD | `do_do`, `do_while_body`, `do_od` | 200 / 163 / 269 | 18 / 36 / 71 |
| CALL NAME from `JPL I (NAME`; a global variable through a literal, `LDA I (G`; a register against zero, `SKP DT EQL` (sides not exchanged) | `do_go_call` image; MEM_MN; REL_FORM | 210 / 160 / 262 | 18 / 37 / 70 (lines 38.9 %; statements 55.3 %) |

Tried and taken out: `GO FAR NAME` for `JMP I (NAME`. It gives the same jump but lists NAME in `)KILL`; in the units NAME
is an entry of another SUBR (U40 `GO PIRET`), so 7 routines that came back with a `*` line were refused. `JMP I (NAME`
stays a `*` line.

## What the closeness shows

The ten least close routines that came back are below, original and generated, `-` an original statement not in the
generated text, `+` a generated one not in the original. What makes them differ, in the order of how often it shows:

- **Names are cut to five characters** (`CFOUND` comes back `CFOUN`, `EX113M` comes back `EX113`). The MAC text and the
  symbol lists keep five; the full name is only in the source.
- **One NPL expression comes back as several statements**: `-1=:CFOUND` comes back `A:=-1` and `A=:CFOUN`;
  `IF A+1=0` comes back `A+1` and `IF A=0`. Reading a chain of loads and stores as one expression is not built.
- **`*` lines where the original has NPL**: `X=:D:=DTSLPRTAB` writes `COPY DD SX` (no rule yet), a far `GO` stays
  `*JMP I (CALLI`, a pointer (`INTEGER POINTER HOME`) comes back as `INTEGER`.

## Next

1. A context of the unit's other entries, so `JMP I (NAME` comes back `GO NAME` and the `)KILL` round trips close (23).
2. FOR loops and WHILE with OR; EXIT out of a loop (36 + 6).
3. Expression chains (`A:=x; A=:y` as `x=:y` where the compiler writes that pair for it), COPY between registers in a
   chain, pointers.
4. Run again when the units' prelude has the real declarations; 609 routines wait on it.

## The ten least close routines

```
=== U03 FPITS: 41% of the original lines unchanged
--- original
- SUBR FPITSLPRTAB
- INTEGER CFOUND
- FPITSLPRTAB:
- -1=:CFOUND
- X=:D:=DTSLPRTAB
- T:=GLTMBANK
  DO
  *LDATX
- IF A=D THEN X=:CFOUND FI
- IF A+1=0 THEN
- IF CFOUND><-1 THEN A=:D
- L+1 FI
  EXIT
  FI
  X+2
  OD
  RBUS
--- generated
+ SUBR FPITS
+ INTEGER CFOUN
+ FPITS:
+ A:=-1
+ A=:CFOUN
+ *COPY DD SX
+ X:=DTSLP
+ T:=GLTMB
  DO
  *LDATX
+ IF A=D THEN
+ X=:CFOUN
+ FI
+ A+1
+ IF A=0 THEN
+ A:=CFOUN
+ T:=-1
+ IF A><T THEN
+ *COPY DD SA
+ *RADD DL AD1
+ FI
  EXIT
  FI
  X+2
  OD
  RBUS

=== U25 BDDUM: 22% of the original lines unchanged
--- original
- SUBR BDDUMM
- BDDUMM:
- T:=REMBYT-
  T-1
- TDBTPT+T=:TDBTPT
- REMSIZ-T=:REMSIZ
- 0=:REMBYT
- EXITA
  RBUS
--- generated
+ SUBR BDDUM
+ BDDUM:
+ T:=REMBY
+ *COPY DT ST CM2
  T-1
+ A:=TDBTP
+ A+T
+ A=:TDBTP
+ A:=REMSI
+ A-T
+ A=:REMSI
+ *STZ I (REMBY
+ *EXIT AD1
  RBUS

=== U42 CNVER: 40% of the original lines unchanged
--- original
- SUBR CNVERR
- CNVERR:
- A-\/XKXXX
  EXIT
  RBUS
--- generated
+ SUBR CNVER
+ CNVER:
+ *COPY DA SA CM2
+ A\/XKXXX
  EXIT
  RBUS

=== U20 N5FUD,STAPR,NSTOP,SWITP: 33% of the original lines unchanged
--- original
- SUBR N5FUD,STAPROC,NSTOPROC,SWITPROC,NINSTR,NOUTSTR,
- GERRC,5SIBMO,SPRIO,SWMC,DVIO,A5XMSG,B5XMSG,M5TMOUT,5MTRANS
  RBUS
--- generated
+ SUBR N5FUD,STAPR,NSTOP,SWITP,NINST,NOUTS
  RBUS

=== U20 P12DC: 43% of the original lines unchanged
--- original
- SUBR P12DCN
- P12DCN:
  T:=XFDCT
  * MON 2XMSG
- GO CALLID12
- GO CALLID12
  RBUS
--- generated
+ SUBR P12DC
+ P12DC:
  T:=XFDCT
  * MON 2XMSG
+ *JMP I (CALLI
+ *JMP I (CALLI
  RBUS

=== J12 PPAGE,P2PAG,PPWFA,PRESY: 35% of the original lines unchanged
--- original
- SUBR PPAGEFAULT,P2PAGE2FAULT,PPWFAIL,PRESYS,PCOLDSTART
- PPAGEFAULT:
  *POF
- GO PAGEFAULT
- P2PAGEFAULT:
  *POF
- GO PAGE2FAULT
- PPWFAIL:
  *PIOF
- GO PWFAIL
- PRESYS:
  *PIOF
- GO RESYS
- PCOLDSTART:
  *PIOF
- GO COLDSTART
  RBUS
--- generated
+ SUBR PPAGE,P2PAG,PPWFA,PRESY,PCOLD
+ PPAGE:
  *POF
+ *JMP I (PAGEF
+ P2PAG:
  *POF
+ *JMP I (PAGE2
+ PPWFA:
  *PIOF
+ *JMP I (PWFAI
+ PRESY:
  *PIOF
+ *JMP I (RESYS
+ PCOLD:
  *PIOF
+ *JMP I (COLDS
  RBUS

=== U43 PTFRE: 31% of the original lines unchanged
--- original
- SUBR PTFREE
- INTEGER POINTER SAVL
  INTEGER SAVB
- PTFREE:
- X:=L=:"SAVL"
- X:=:B=:SAVB:="QP100"=:B
  *AAX QPFRH
  CALL PUTIN
- MIN 5MQCU
- 0/\0
- X:=SAVB=:B
- GO SAVL
  RBUS
--- generated
+ SUBR PTFRE
+ INTEGER SAVL
  INTEGER SAVB
+ PTFRE:
+ X:=L
+ X=:SAVL
+ *SWAP SB DX
+ X=:SAVB
+ *LDX (QP100
+ *COPY DB SX
  *AAX QPFRH
  CALL PUTIN
+ *MIN I (5MQCU
+ *RAND
+ X:=SAVB
+ *COPY DB SX
+ *JMP I SAVL
  RBUS

=== U04 SPITM: 44% of the original lines unchanged
--- original
- SUBR SPITMQ
- INTEGER POINTER SPIRET
- SPITMQ:
- T:=L=:"SPIRET"
- A=:D
- IF A><-1 THEN A:=0 FI
- T:=5MBBANK
  *AAX 5ADP3; STDTX
  A:=4
  *AAX NUMPA-5ADP3; STATX
- A:=0=:D
  *AAX FUNCV-NUMPA; STDTX
  *AAX KFLIP-FUNCV; STZTX; AAX -KFLIP
- 3MONCO
  *MICFU@3 STATX
  CALL MCCO
- GO SPIRET
  RBUS
--- generated
+ SUBR SPITM
+ INTEGER SPIRE
+ SPITM:
+ T:=L
+ T=:SPIRE
+ *COPY DD SA
+ T:=-1
+ IF A><T THEN
+ *COPY DA
+ FI
+ T:=5MBBA
  *AAX 5ADP3; STDTX
  A:=4
  *AAX NUMPA-5ADP3; STATX
+ *COPY DA
+ *COPY DD SA
  *AAX FUNCV-NUMPA; STDTX
  *AAX KFLIP-FUNCV; STZTX; AAX -KFLIP
+ A:=3MONC
  *MICFU@3 STATX
  CALL MCCO
+ *JMP I SPIRE
  RBUS

=== U25 DRXAC: 27% of the original lines unchanged
--- original
- SUBR DRXACC
- INTEGER POINTER LREG
- INTEGER FUNC=?
- DRXACC:
- IF X=0 THEN A:=XEIBP
- EXITA
  FI
- X:=:L
- A=:D
  *1BANK; LDA ,X 0; 2BANK; IOF
- A=:FUNC
- X=:"LREG"
- L=:X
- D=:A
- CALL DRXMSG
  INTEGER FUNC
  GO RETU
- MIN "LREG"
  RETU:
- MIN "LREG"
- GO LREG
  RBUS
--- generated
+ SUBR DRXAC
+ INTEGER LREG
+ DRXAC:
+ IF X=0 THEN
+ A:=XEIBP
+ *EXIT AD1
  FI
+ *SWAP SL DX
+ *COPY DD SA
  *1BANK; LDA ,X 0; 2BANK; IOF
+ *STA FUNC
+ X=:LREG
+ *COPY DX SL
+ *COPY DA SD
+ CALL DRXMS
  INTEGER FUNC
  GO RETU
+ *MIN LREG
  RETU:
+ *MIN LREG
+ *JMP I LREG
  RBUS

=== U41 ATRNS: 36% of the original lines unchanged
--- original
- SUBR ATRNSEG
- INTEGER CT,CA,CD,CX,CB
- TRIPLE CTAD=CT
- INTEGER POINTER CLR
- ATRNSEG:
- TAD=:CTAD
- X=:CX:=L=:"CLR":=B=:CB
  LOOP:
  *IOF
- "XTRNSEG"
  *IRW SLEVB DP
- CT
  *IRW SLEVB DB
- CX
  *IRW SLEVB DX
- CD
  *IRW SLEVB DA
- CA
  *IRW SLEVB DD
- "SLEV+MLEV"
  *MST PID; MST PIE; ION
- TAD:=CTAD
- X:=CB=:B:=CX
- GO CLR
  RBUS
--- generated
+ SUBR ATRNS
+ INTEGER CT
+ INTEGER CA
+ INTEGER CD
+ INTEGER CX
+ INTEGER CB
+ INTEGER CTAD=CT
+ INTEGER CLR
+ ATRNS:
+ *STF CTAD
+ X=:CX
+ X:=L
+ X=:CLR
+ X:=B
+ X=:CB
  LOOP:
  *IOF
+ *LDA (XTRNS
  *IRW SLEVB DP
+ A:=CT
  *IRW SLEVB DB
+ A:=CX
  *IRW SLEVB DX
+ A:=CD
  *IRW SLEVB DA
+ A:=CA
  *IRW SLEVB DD
+ *LDA (SLEV+MLEV
  *MST PID; MST PIE; ION
+ *LDF CTAD
+ X:=CB
+ *COPY DB SX
+ X:=CX
+ *JMP I CLR
  RBUS

```

## Second round, 2026-12-20: the units with a version's prelude

The kernel matcher now writes a prelude per version (`npl-kernel-match-2026-12-19/prelude-<v>.json`, format on
`npl-kernel-match-sample-2026-12-19.md`): the unit's stand-in `INTEGER` lines replaced, one for one, by the declarations
the version's symbol list gives. The test reads it before it compiles a unit (`NPLREV_PRELUDE_U`, `NPLREV_PRELUDE_J`:
a file, or `none`; the default is the repository's `prelude-L07.json` for both). The step `NAME=*;0` to `NAME=octal`
(`rewrite_mac`) is not needed here: the routine's MAC text is taken from our own compile either way.

- **U units: L07.** Their listing is version L.
- **J units: L07 too.** Measured: the J units give the same counts under all three files - 150 routines, 3 all NPL, 21
  with `*` lines, 52 refused, 74 not compiled, 0 failed, 172 of 292 statements unchanged - under K05, L07 and M06 alike.
  No version decides it, so the same file as the U units is used.

### Result (all 70 units)

| | No prelude, first round's rules | L07 prelude, same rules | L07 prelude, the rules below |
|---|---|---|---|
| routines found by our compiler | 734 | 735 | 735 |
| all NPL, same MAC text | 18 | 20 | 20 |
| with some `*` lines, same MAC text | 37 | 110 | 118 |
| refused by name | 70 | 346 | 338 |
| not compiled (errors in the routine's own lines) | 609 | 259 | 259 |
| failed | 0 | 0 | 0 |
| statements of the routines that came back | 566 | 2131 | 2474 |
| unchanged of those | 313 (55.3 %) | 1005 (47.2 %) | 1176 (47.5 %) |

With the prelude 350 fewer routines stop on a compile error; 83 more come back (55 to 138), 268 more are refused (70 to 338). The share of unchanged statements
drops because the new routines are longer and hold more of the forms that have no rule yet.

Refused, by kind (338): a jump of the compiler that is not an IF, ELSE, loop or OR chain 160; the round trip gives other
MAC text 111 (59 of them at a `)KILL` line); a label read as the start of a DO that has no `JMP ,s` back 49; an IF whose
end label is missing 8; an OD inside an IF of its loop 6; no MAC lines 2; no `)FILL` 2.

### Rules added in this round

Each with a unit case in `tests/npl/test_nplrev.c` seen failing on the committed code first (5 checks failed there,
the entries case needs the new interface and was left out of that build).

| Rule | Source | Probes (all NPL / `*` / refused) | Units with L07 (all NPL / `*` / refused) |
|---|---|---|---|
| before | | 210 / 160 / 262 | 20 / 110 / 346 |
| other SUBRs' entries as context: `JMP I (NAME` comes back `GO NAME` | measured: a SUBR that only names entries writes one `)FILL` line, and GO to an entry is then `JMP I (NAME` | 211 / 159 / 262 | no change |
| `FOR V DO` (`MIN V` before `JMP ,s`) | `do_for`, `do_od` | same | no change |
| OR chains in IF and WHILE: tests jumping on TRUE to the body label; a small number folded into its test (`IF A=30 OR A=31`) | `do_while_body` (Y79), `cond_one`, REL_FORM `cc_true`, unit U06 TLPRI | 213 / 159 / 260 | no change |
| `IF cond GO NAME`: a TRUE test to a user label, then an unused compiler label | unit U06 TLPRI | 218 / 160 / 254 | 20 / 118 / 338 |

The first three change no unit count: a routine comes back whole or not at all, and the routines that hold these forms
all stop on another form first. They are in the text of the routines that came back only through the last rule.

### Per unit (L07 prelude, the rules above)

| Unit | Routines | All NPL | With `*` | Refused | Not compiled | Same | Statements | Of reversed |
|---|---|---|---|---|---|---|---|---|
| U02 | 5 | 1 | 1 | 2 | 1 | 5 | 104 | 16 |
| U03 | 38 | 0 | 17 | 13 | 8 | 138 | 1045 | 316 |
| U04 | 26 | 2 | 9 | 13 | 2 | 80 | 705 | 169 |
| U06 | 5 | 0 | 1 | 1 | 3 | 14 | 868 | 35 |
| U07 | 2 | 0 | 1 | 0 | 1 | 8 | 281 | 23 |
| U08 | 11 | 0 | 1 | 6 | 4 | 7 | 725 | 22 |
| U09 | 8 | 1 | 1 | 0 | 6 | 9 | 1701 | 19 |
| U10 | 1 | 0 | 0 | 0 | 1 | 0 | 1056 | 0 |
| U11 | 1 | 0 | 0 | 0 | 1 | 0 | 544 | 0 |
| U12 | 1 | 0 | 0 | 0 | 1 | 0 | 358 | 0 |
| U13 | 24 | 0 | 2 | 15 | 7 | 30 | 1663 | 63 |
| U14 | 26 | 1 | 2 | 16 | 7 | 16 | 1322 | 29 |
| U16 | 21 | 0 | 2 | 13 | 6 | 15 | 1101 | 28 |
| U17 | 10 | 0 | 1 | 5 | 4 | 9 | 493 | 33 |
| U18 | 5 | 0 | 0 | 5 | 0 | 0 | 714 | 0 |
| U19 | 8 | 0 | 3 | 2 | 3 | 66 | 644 | 142 |
| U20 | 50 | 5 | 6 | 32 | 7 | 26 | 4201 | 104 |
| U21 | 40 | 1 | 0 | 11 | 28 | 1 | 2395 | 2 |
| U23 | 26 | 2 | 1 | 9 | 14 | 33 | 1682 | 63 |
| U25 | 21 | 0 | 3 | 10 | 8 | 19 | 1127 | 50 |
| U26 | 55 | 2 | 8 | 28 | 17 | 70 | 3705 | 135 |
| U27 | 21 | 0 | 1 | 19 | 1 | 21 | 1144 | 27 |
| U29 | 2 | 0 | 0 | 2 | 0 | 0 | 191 | 0 |
| U30 | 17 | 0 | 0 | 7 | 10 | 0 | 4578 | 0 |
| U31 | 5 | 0 | 0 | 3 | 2 | 0 | 1177 | 0 |
| U33 | 4 | 1 | 0 | 3 | 0 | 1 | 34 | 2 |
| U34 | 2 | 0 | 1 | 0 | 1 | 12 | 222 | 22 |
| U35 | 1 | 0 | 0 | 0 | 1 | 0 | 675 | 0 |
| U37 | 18 | 0 | 1 | 8 | 9 | 14 | 2019 | 28 |
| U38 | 12 | 0 | 0 | 5 | 7 | 0 | 657 | 0 |
| U39 | 10 | 0 | 1 | 8 | 1 | 32 | 1192 | 82 |
| U40 | 22 | 1 | 12 | 7 | 2 | 126 | 654 | 204 |
| U41 | 16 | 0 | 4 | 4 | 8 | 26 | 1106 | 54 |
| U42 | 48 | 0 | 10 | 30 | 8 | 115 | 1807 | 284 |
| U43 | 15 | 0 | 4 | 8 | 3 | 32 | 392 | 67 |
| U44 | 5 | 0 | 0 | 2 | 3 | 0 | 377 | 0 |
| U45 | 3 | 0 | 2 | 1 | 0 | 24 | 93 | 61 |
| J06 | 30 | 0 | 5 | 9 | 16 | 28 | 974 | 57 |
| J07 | 5 | 0 | 1 | 4 | 0 | 9 | 42 | 14 |
| J08 | 9 | 0 | 3 | 3 | 3 | 15 | 347 | 20 |
| J09 | 7 | 1 | 0 | 1 | 5 | 1 | 550 | 2 |
| J11 | 3 | 0 | 0 | 1 | 2 | 0 | 112 | 0 |
| J12 | 5 | 1 | 3 | 0 | 1 | 21 | 86 | 44 |
| J14 | 1 | 0 | 0 | 0 | 1 | 0 | 50 | 0 |
| J16 | 2 | 0 | 0 | 0 | 2 | 0 | 547 | 0 |
| J17 | 11 | 0 | 0 | 6 | 5 | 0 | 1722 | 0 |
| J20 | 47 | 0 | 2 | 22 | 23 | 55 | 2214 | 102 |
| J21 | 1 | 0 | 0 | 0 | 1 | 0 | 338 | 0 |
| J22 | 1 | 0 | 0 | 0 | 1 | 0 | 253 | 0 |
| J23 | 1 | 0 | 0 | 0 | 1 | 0 | 246 | 0 |
| J24 | 8 | 0 | 0 | 0 | 8 | 0 | 1346 | 0 |
| J25 | 19 | 1 | 9 | 4 | 5 | 98 | 864 | 155 |

### The generated NPL for the kernel browser

`npl-reverse-sintran-units-2026-12-19/generated-L07.json` (238 KB), made by `tools/npl/reverse-units-json.py` from the
test's records (`NPLREV_UNITS_OUT=DIR` writes `DIR/routines.jsonl`). One entry per routine, `kind: generated`: unit,
names, unit lines, status, and for the 138 that came back the NPL text and its closeness (same, of, share); the others
carry their reason. 71 routines have an address: `linked` from `match-L07.json` (a routine of kind `source` with the
same unit and a shared name; every word equal; `segment` and `start` of the routine's label) or `placed` from
`npl-unit-map-2026-12-20/unit-map-L07.json` (a block with the same unit lines of class `words`; `images` with the start
of the SUBR block, several when segments share the code). 22 of the routines with NPL text have an address. A routine
neither linked nor placed has none.

### Next

1. The 160 stray compiler jumps and the 49 false DO starts: read them per form, as TLPRI was read.
2. The 59 `)KILL` round trips: names the routine takes from other routines (quote-only names carried over RBUS,
   stmt.inc `do_rbus`).
3. A routine that stops on one form is lost whole: a way to keep the rest of it is an open question for the owner
   (a `*` block cannot stand for compiler labels).
