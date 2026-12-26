# Why our npl reports errors on 23 of ND's 45 NPL units (2026-12-26)

Follows `../nd-source-all-units-2026-12-26.md`: ND's own NPL source (NDInsight `SINTRAN/NPL-SOURCE/NPL`, version L)
with kernel-match's generated prelude, compiled by our npl, gives 68 % of the L07 words, and our npl reports errors
on 23 units. Question: what causes each error, and is it (a) a name the prelude declares as the wrong kind, (b) a name
no build file we have defines, (c) a fault in our npl, or (d) something else?

## Answer

- **613 error records** in the 23 units. **No group is caused by our npl refusing what the real NPL-1896D accepts,
  except two small ones** (c, below): every other refusal was compiled as a small example by the real compiler and
  the real compiler refused it the same way, byte for byte the same message.
- **The prelude is the main cause.** Wrong kind (a): 180 records, up to **3,381 words** after them. The biggest three:
  a quoted name `X."P"` / `=:"P"` declared SYMBOL, INTEGER or MAC-only where it must be a DISP INTEGER POINTER
  (1,699 words); a value stored into a name of the wrong width (705); a name after a period declared a global INTEGER
  where it must be a DISP field (661).
- **(c) faults in our npl**, both shown on the real NPL-1896D:
  1. `A + "NP" =:X` with NP a DISP INTEGER POINTER: real accepts (`ADD ,B NP`), ours `ILL. OPERATION -A-`. U40, 3
     records, 35 words.
  2. **`DISP v` with v outside -128..127**: real refuses it (`ERROR, ILL. DISP`), ours accepts it. Measured:
     177600 (-128) accepted; 177577 (-129), 377, 400, 170376 refused. The generated preludes of the 23 units hold
     **110** such DISP declarations (106 in U30, one each in U21 U31 U33 U38; names in the 170000 area: CSAVX, XIOBU, CBUF ...). Our words for them
     exist only because our npl lets them through; the real compiler would have refused the prelude. Words not
     counted (not separable). Measured since on the real compiler (probes EDA0..EDS377 in tests/npl/probes): only
     a 16-bit word of -128..127 is taken, 200 and 376 are refused too; our npl now refuses the same values.
     Fault 1 (`A + "NDPRO"`) is fixed in the same change (probes EQA01..EQA18).
  3. (small) after a stray `@ICR;` line, ours reports the closing `*"` line as a second `ERROR IN EXPR.`; real gives
     one error. The MAC text is the same. U38, part of 4 records, 0 words.
- **(b) names no list has**: 9XMA, BLSTX, RDCR, OSTLREG: 6 records, up to 149 words.
- **(d)**: U01 is MAC text, not NPL (380 records, unit not placed); source damage in the NDInsight files (11 records,
  345 words); every unit cut without its end (17 records, 0 words); one prelude line our tool made too long (96 words).

## How it ran

1. `../nd-source-all-units-2026-12-26/all_units.py` run again on the 23 units (our npl and mac at commit 64dae1a67
   plus the working tree, Debug build in a new build folder): equal/compared per unit the same as the published table
   (e.g. U30 1874/4780, U06 661/2354).
2. `errs.py` (this folder; it loads all_units.py, place.py and kernel-match.py and calls their functions, it copies
   none): every unit.npl compiled again with `npl --messages=json` (the same records as unit.diag, with the line);
   per record the source line, the prelude declaration of the named element, its L07 value, and **the words after
   it**: every different word of the last round is counted for the last error at or before its NPL line in the same
   label group (a group is placed by itself, so a shift ends at the next group). This is an upper bound: other causes
   in the same stretch are counted too. Also the 3 image words where the refused statement's code sits (after our
   last word before it). Output `errs.json`.
3. `groups.py` sorts the records by text rules only (message, element, source line, declaration), first match wins;
   a follow-on record (ILL. ELSE/FI/OD, ERROR IN ELSE/FI, NO FI/OD) goes with the record that broke the nesting.
   Output `groups.txt` (one line per group, then every record with its group).
4. 29 small examples in `probes/`, each compiled with our npl and with the real NPL-1896D
   (`tools/oracle/npl-oracle.sh --batch`, nd100x, its own copy of the oracle pack, two boots). Real console text and
   MAC in `probes/real/`. Unless said, real and ours gave the same messages and byte-equal MAC.

## Table

Records = error records (follow-ons included); Words = different words counted after them (upper bound, step 2).

| Group | Kind | Records | Words | Units | Evidence (real = NPL-1896D) |
|---|---|---|---|---|---|
| `X."P"`, `A."P"`, `=:"P"`, `"P"+2=:"P"`: P declared SYMBOL (TRNSF U07, MNNAP, DODMA, MNIDF), MAC-only `*P=v` (TRNSF U06, CLINK U30), global INTEGER (CINDA) or nothing (CLINK U31) | **a** | 29 | 1699 | U06 U07 U26 U30 U31 | real refuses each wrong kind: EA03 SYMBOL `A."TR"` ERROR IN EXPR; EA05 INTEGER `=:"CI"` ILL. OPERATION; K08 (golden) SYMBOL `=:"LRSA"`; GF05 (golden) undeclared. Real accepts with `DISP v; INTEGER POINTER P; PSID` (EA04; golden QK04: `=:"LRSA"` is `STT ,B LRSA`, `X."LRSA"` is `LDA ,X LRSA`). Image: U06 line 279 image `046366` = LDA -12,X (TRNSF 177766); U30 line 1060 image `004750` = STA 350,B (CLINK 170350), line 1901 `004743` = STA 343,B (CINDA 170343). Pilot 2 decided DODMA as DISP 13 INTEGER POINTER from its image word |
| value stored into a name of another width: `AD SHZ 1=:SUIDP`, `X.ABPA2=:CHADD`, `RBSIR=:SCNIH`, `X.SUSDP=:SCCDP`, `DPAD=:MEMAD`, `X.DS0=:D5FHPR`, `AD SH 12=:5TDADDRESS` ... | **a** | 27 | 705 | U08 U09 U10 U12 U13 U21 U23 U30 | real refuses: EA06 `DD=:I` and EA07 `AD SHZ 1=:I` (I INTEGER) ILL. OPERATION -,I-; EA09 INTEGER field `=:` DOUBLE ILL. OPERATION; EA08 accepts with `DOUBLE`. Image: U10 l.250 `020701` = STD -77,B (SCNIH 177701: DOUBLE, prelude INTEGER global); U09 l.1496 `020401` = STD 1,B (SUIDP: DOUBLE, prelude INTEGER); U12 l.246 `020406` = STD 6,B (CHADD: DOUBLE); U10 l.524 `026007` = LDD 7,X (the source name SUSDP is DOUBLE, prelude INTEGER: the wrong one is the other operand); U30 l.1111 `020415` = STD 15,B (MEMAD DOUBLE, prelude INTEGER); U21 l.2225 `021074` = STD I, P-relative (D5FHP a global DOUBLE; the cell it goes through not read). 5TDAD/5TDEN (no image there), SWPCO, DSREB, TADRG/CTADR: image words not aligned, kind GUESS, NOT VALIDATED |
| name after a period (`X.NHDLC`, `CSVXX.LPSELECTION`, `LDTA.SWDDRIVER` ...), prelude `INTEGER NAME` global, list value 0..14 | **a** | 106 | 661 | U30 | real refuses: EA01 `X.NH` with NH global INTEGER ERROR IN EXPR -NH-; EA02 accepts with `DISP 2; INTEGER NH; PSID`. Image: l.2837 `046002` = LDA 2,X and `046004` = LDA 4,X (NHDLC 2, SYNHDLC 4); l.1285 `046000` = LDA 0,X (LPSEL 0) |
| prelude writes the name for MAC only (`*TSEGA=4423`), NPL does not know it: `NSEGA=:TSEGA`, `IF X=TSEGA` | a | 6 | 200 | U13 | the prelude line itself; image at l.1158 `045135 005135 045135` (LDA I / STA I, P-relative) next to ours `045045`: suggests a global INTEGER, cell not read: GUESS, NOT VALIDATED |
| bit number a variable: `5TSTATUS BONE 5RWRAP`, prelude `INTEGER 5RWRA` (value 17) | **a** | 3 | 75 | U23 | real refuses EA23 (INTEGER) ILL. OPERATION -RW-, accepts EA16 (`SYMBOL RW=17`). Image l.1643 `174375`: that its bit field holds 17 is GUESS, NOT VALIDATED (BSET layout not checked) |
| `X:=CSAVX+TBLVERSATEC`, prelude `INTEGER TBLVE` (value 7) | a | 2 | 29 | U30 | real EA14 (INTEGER TB) ILL. OPERATION -TB-; EA15 (`SYMBOL TB=7`) no error on the statement. Both also `ILL. DISP` for `DISP 170376` (CSAVX): see (c) 2 |
| `CALL TRNSF`, prelude `DISP 177766; INTEGER TRNSF` | a | 1 | 3 | U08 | real EA19 ILL. OPERATION; EA20 accepts INTEGER POINTER |
| a name the prelude does not declare though L07 has it: `INTEGER TTINF=NBPROGS` (5 names, DISP 0 block), `AD:=USIOXTAB(X)` | a | 6 | 9 | U31 | real EA22 ERROR IN DECL -NBPRO- like ours. Kind for NBPRO..CBPRT: a DISP variable (kernel-match `decl_context`, measured 2026-12-20). USIOX: INTEGER ARRAY is GUESS, NOT VALIDATED |
| `T+"RDCR-WDCR"`: RDCR in no L07 list | **b** | 3 | 95 | U19 | real EA10 (RD missing) ILL. OPERATION -WD- like ours; EA11 (both SYMBOL) accepted. Image `173377` before ours: AAT -1 would make RDCR = WDCR - 1 = 16 (decode GUESS, NOT VALIDATED) |
| `X.MEMAD=:9XMA`, `DBLST(X)=:BLSTX`: in no list, not in the unit | b | 2 | 54 | U12 U13 | the six L07 symbol lists |
| `A:=L=:"OSTLREG"` (U20): in no list; the unit has `GO OSTLREG` later | b | 1 | 0 | U20 | real EA17: a label defined later is refused too (ILL. OPERATION -LB-), so it is not this unit's label |
| `A + "NDPRO" =:X`, NDPRO `DISP 22; INTEGER POINTER` | **c** | 3 | 35 | U40 | real EA13: 0 errors, `ADD ,B NP` / `COPY DX SA`; ours ILL. OPERATION -A- |
| `DISP v`, v outside -128..127, accepted by ours | **c** | 0 | not counted | 110 prelude lines (U21 U30 U31 U33 U38) | real EC177577, EC377, EC400, EA14: `ERROR, ILL. DISP`; EC177600 accepted |
| `@ICR;` then `*"8DIMI` ... `*"` (U38) | c (count only) + d | 4 | 0 | U38 | real EB01: 1 error (L1+2 ERROR IN EXPR.), ours 2, MAC equal; EB02 without `@ICR;`: 0 errors both. `@ICR;` is a line of the listing file, not NPL (NDInsight RP-P2-MSYSU.NPL line 31) |
| U38 records after that: `DISP SYWA=SYUWA` ERROR IN DECL -NWORD-, `X:=U` ILL. OPERATION -U-, BUFFER FULL | d | 11 | 18 | U38 | real EA18 (the same DISP block alone) 0 errors in both: the errors come from the state the refused lines left. Not cut smaller: GUESS, NOT VALIDATED which line |
| U01 `0.SIN-GEN`: MAC text (`STGPA=*`, `"cond`, `175777/NAME`) | d | 380 | 0 (not placed) | U01 | real EA21 (its first lines): the same 3 errors as ours |
| source damage in the NDInsight file | d | 11 | 345 | U20 U31 U33 | MP-P2-N500.NPL line 1749 `INTEGER POINTER O INCREMENT -` (address 141004 among 137xxx: a line out of place; breaks the IF nesting, 340 words to NO FI/OD at RBUS); PH-P2-RESTART.NPL lines 240-243 `""032511` (listing marks kept); RP-P2-1.NPL line 402 `07340LSE` (address glued to ELSE; the prelude then declares `INTEGER 07340`) |
| unit ends with no end statement (`ILL. ELEM -EOF-`, `ILL. STATEMENT`, `END OF FILE`) | d | 17 | 0 | 9 units | the files end at `@DEV 1`; real U15 gives the same `ILL. STATEMENT` (`../nd-source-all-units-2026-12-26/real-npl-U15.log`) |
| `***** TOO LONG INPUT LINE` on a prelude line (133 characters) | d (our prelude tool) | 1 | 96 | U09 | `kernel-match.apply_decls` puts a longer declaration in place of a part with no length check (`_add_line` checks `PRELUDE_LINE_MAX` = 120, the replacement does not) |
| **All** | | **613** | **4024** | 23 | |

By kind: (a) 180 records, up to 3,381 words; (b) 6 records, 149 words; (c) 7 records, 35 words (+ the 110 DISP
lines); (d) 420 records, 459 words.

## General rules for the (a) groups (none keyed on a name or an address)

Each decides one outside name from the source form and the image word at the place of the refused statement (the
words after our last word before it, which is how errs.py finds them; it needs the code before it to be in step).

1. **Quoted name after a period, or as a store target** (`R."P"`, `V."P"`, `=:"P"`): the name is a DISP INTEGER
   POINTER. Image confirms: a `,X` load with displacement = the value's low 8 bits (after a period), or a direct `,B`
   store with that displacement (`=:"P"`). Declaration `DISP v; INTEGER POINTER P; PSID`, **only when v is in
   -128..127** (real refuses other DISP values); the 106 U30 names in the 170000 area need another form, which is not
   known: GUESS, NOT VALIDATED (the image displacement 343 for CINDA 170343 fits a base register 170400).
2. **Name after a period unquoted** (`R.N`, `V.N`): a DISP field. Image: `,X` (or `,B`) memory reference with
   displacement = value low 8 bits; its operation gives the width (LDA/STA INTEGER, LDD/STD DOUBLE, LDF/STF REAL:
   kernel-match `MRI_WIDE`).
3. **Store width** (`... =:N` refused as ILL. OPERATION): the image word at that place is the store; STD means DOUBLE,
   STF REAL, STA/STT/STX INTEGER, and its mode (`,B` with displacement = value low 8 bits, or `I` P-relative through a
   cell holding the value) gives DISP or global, as `image_kind` does today. The same for a load (`LDD ...,X` for
   SUSDP): the name whose image operation has another width than its declaration is the one to change, which may be
   the other operand of the statement.
4. **Bit number or added constant** (`BONE N`, `NBIT N`, `R+N` refused): the name is a SYMBOL with its list value.
   (Image check for the bit operation not done.)
5. **MAC-only line `*N=v` for a name the NPL text uses**: the prelude must declare it in NPL; the kind comes from
   rules 1-4 at its uses.
6. **`CALL N` / `GO N` refused with N a DISP INTEGER**: a DISP INTEGER POINTER (image `JPL I v,B`, the existing
   `pointer` rule of `image_kind`).

Why kernel-match did not find these: `image_kind` needs our word for the same statement (it compares our mode with the
image's mode). A refused statement writes no word, so there is nothing to compare; and `,X` image words are excluded
on purpose. Rules 1-3 use the source form instead of our word.

## Files

- `errs.py`, `groups.py` - the measurement (reuse all_units.py, place.py, kernel-match.py).
- `errs.json` - every record; `groups.txt` - the group table and every record with its group.
- `probes/*.npl` - the 29 examples; `probes/real/<name>.log` and `<name>.MAC` - the real NPL-1896D console text and MAC.

## Not done (stop rule: measurement only)

- No prelude or npl change. The two (c) faults have no BUGS.md entry yet (this folder only).
- The words column is an upper bound; how many words each fix gives back is not measured.
- Kinds marked GUESS above (TSEGA, CTADR, 5TDAD, USIOX, the 170000-area names, the bit field) need their image cells
  read.
