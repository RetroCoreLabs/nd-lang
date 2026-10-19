# E12 and E13: the front-end refusals for the ND-100, and the corners of the lists of address words

Measured 2026-10-19 on the real PLANC-100 F, BRF-LINKER and PLANC-1BANK (`tools/oracle/run-probes100.sh`; object read with
`LIST-BRF-CODE`), the message rule of section 3 also on the real PLANC-500 G (`tools/oracle/run-probes.sh`). Probes
`tests/oracle100/*.PLNC` with `.diag` and `.out`; message probes in `tests/oracle100-fe`; real objects and program files in
`tests/nd100-golden`. Closes PLAN.md E12 (BUGS.md D17, D18, D19) and works through E13 (D38 edge, D9, D3, D44).

## 1. A component or ADDR of an imported record (D17; MR1 with MR2)

`IMPORT (rt : rec1)`, `7 =: rec1.cb`, `rec1.cb + 1 =: rec1.cc`, `ADDR(rec1) =: ptr`, `ptr.cb =: k`, `ADDR(xv) =: ip` for an imported INTEGER
compile in PLANC-100 F with the code of a record of the module and a REF group at the word of the list. The front end passed the
program already; the back end refused the imported variable in `rec_comp` and `rec_addr_eval` (`emit100_rec.inc`). Both refusals
are gone: MR1 with the exporting module MR2 is the real object word for word and the real program file, and prints `8 7 4` as the real
program does (`must` list, the program `MR1+MR2`). Not measured and still refused: a whole imported record as a source or target of a
record store, an imported array of records, an imported BYTES inside a record.

## 2. `IMPORT` of an array without bounds (D18; BE34, SPLITB)

`IMPORT (BYTES : xtxt)` and `IMPORT (INTEGER ARRAY : xia)` are `ARRAY BOUNDS MISSING "XTXT"` and `"XIA"` in PLANC-100 F (BE34, measured
before). New: the corpus program SPLITB (`tests/corpus/ndinsight`), written for PLANC-100, was run through the real PLANC-100 F as it is
(`ORACLE_INCLUDE` for its `$INCLUDE` files): `26 *** ERROR - ARRAY BOUNDS MISSING "SHRTXT"`, `61 LINES COMPILED. 1 DIAGNOSTICS.` - the same
message as PLANC-500 G gives. So the front end gives the message for every target now (the exception for the ND-100 in `parse_declaration`
is removed), BE34 is on the F message list (`tests/oracle100-fe/MANIFEST`) and `tests/unit/test_corpus.c` expects exactly that one message
on line 26 of SPLITB for the ND-100.

## 3. A text or BYTES moved into and out of a BYTES parameter, and a whole INTEGER array into another (D19)

| Source | Result | Probes |
|---|---|---|
| `'xy' =: p` (`p` BYTES WRITE), `q =: g4`, `q =: p` (`q` BYTES) | the three words of the parameter go into the new stack element with `LDF ,B d ; STF ,X k`, then `5MOVE` with the pair (1, 1); the real object | TM2 |
| `q =: p` with two WRITE parameters, a text longer than the parameter, `g4 =: p`, `p =: g6`, a lowest index of 1, a local BYTES as source, both ways in one routine | the real object | TM11 to TM17 |
| `ia =: p` and `p =: ib` with `INTEGER ARRAY WRITE` parameters, `ia =: ib` of the module (TM3) | the same call with the pair (2, 1) | TM3, TM18, TM19 |
| `'xy' =: p`, `g4 =: p`, `66 =: p`, `q =: p` with `p` a BYTES parameter that is not WRITE | `ILLEGAL DATA TYPE "P"` on PLANC-100 F and on PLANC-500 G | TM10, TM20, TM22, TM23, XB03 (`"S"`) |
| `ia =: p` with `p` an INTEGER ARRAY parameter that is not WRITE | the same message on PLANC-100 F (not measured on PLANC-500 G, so not given there) | TM21 |
| `66 =: p` (`p` BYTES WRITE) | compiles and fills the array (`BBBBBB`): ours refuses by name | TM24 |
| `g4 =: p(1:2)` (`p` BYTES WRITE) | compiles (`a12def`): ours refuses by name | TM25 |

Built in `lower.c` (`wide100`: the move gets the size 2) and `emit100_move.inc` (`text_move`: the pair), and in `check_store`
(`parse.c`) for the message. The ND-500 still refuses a BYTES parameter as a move source or target.

## 4. The corners of E13

**D38 (d): a pair or a word stored through X beside a control variable, and T behind the end of a loop (EQ01 to EQ12).**
Twelve loops: `a4 =: la(i)`, `la(i) + 1 =: la(i)`, `ia(i) + i =: ib(i)`, a nested loop and a store through X, a division, a relation, XOR and
MOD with an element behind the loop (the element goes through T), `la(i) =: la(i - 1)`, an element stored into BYTES. All are the real object
and print what the real programs print (`must` list). The 32-bit control variable of the same entry is built (XF01 to XF29, XG01 to XG14).

**D38 (a): a third jump to one label whose oldest word is out of reach (EP00 to EP19).** A CASE whose groups 0, 1 and 2 jump to the end;
group 1 is 100 words, group 2 is T = 120 to 139 words. All 20 are the real object (`object_only` list). Not shown: that the edge of the
reach lies inside this range for this shape - the range was chosen so that the distance from the first word to the third jump crosses
the 222 to 241 of EA.

**D38 (b): the far jump back of a handler call counted in the first or the written addresses (EM00 to EM11).** The shape of EK with two
comparisons with 0 (each takes one word out of the written count) between the two calls, T = 236 to 258 in steps of 2 (the edge of EK is
T = 240 to 242). All 12 are the real object (`object_only` list): the rule of `emit100_regs.inc` holds. The same remark as for (a).

**D38 (c): a plain loop jump back that is too long when an earlier far jump back to the same label exists.** No source construct makes
both (a loop has one label and one jump back); no probe was made. Named, not measured.

**D9: two corners.** (1) A word left out of a list still counts when a later instruction measures 127 words back: that is D11, closed
(DB3 on the `must` list), and the jump form is D43 item 1 (EA, EB). (2) The address of one BYTES data-element used by two OUTPUT
statements: EJ1 and EJ2, measured earlier, are the real object. Nothing left open in D9 itself; its four "fits N probes, mechanism not
found" rules stay as they are.

**D3: the eight zero words in front of the main program.** Not explained. What was done: the loaded `:PROG` of HELLO (golden file) was
disassembled with `nd100-dis`. The eight words are at 463B to 472B, MAIN at 473B: `SAX 0 ; JPL I 24B` reaches `5INIT` at 1476B through the word
at 520B; the three words behind the call (stack address, 1, the count 455B) are `5INIT`'s parameters, read from the return address.
`5INIT`'s first branch (X = 0, taken from MAIN) calls monitor calls 34B, 312B, 33B, 50B, 65B, 76B, 7B, 117B, 43B (page tables and a file
read). In the lines read (1476B to 1640B, skimmed, not traced instruction by instruction) no displacement from L reaches the eight words. The
rest of `5INIT`, its second branch and the other library routines were not read. Not verified: that nothing reads or writes them. Left open
in BUGS.md D3.

**D44: the value of a call through a routine pointer (NP2, NP4, NP5, NP7).** The real compiler writes wrong code (the statement is worked out
with the ARGUMENT in place of the call and the call is made behind it with whatever A holds, its value thrown away). Not built: the shape
needs a rewrite of the whole statement (the call moves behind it, its argument is whatever the statement left in A), and only four
statements were measured; a call in a condition, in an index or with an in-value has no probe. Stays refused by name in `call_routine`.
