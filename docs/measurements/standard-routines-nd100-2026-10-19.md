# STANDARD routines on the ND-100: what the real PLANC-100 F does (E9)

Measured 2026-10-19 on the real PLANC-100 F, the real BRF-LINKER and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`; the probes are made by `tools/oracle/probes100/genp15.py` and, for NS1 to NS3,
`genp14.py`). Each probe has `NAME.PLNC`, `NAME.diag` and `NAME.out` in `tests/oracle100`; the real object and program
file are `tests/nd100-golden/NAME.BRF` and `.PROG`. All 33 compile with 0 diagnostics and run on nd100x.

| Probe | What it has | Ours |
|---|---|---|
| NS1, NS2, NS3 | a constant and a data-element; an out-value; no parameters | the real object |
| NS4, NS5 | locals; a parameter and a WRITE parameter of the calling routine | the real object |
| NS6, NSG | two worked-out arguments; a data-element first | the real object |
| NS7, NSH, NSU | a call (ordinary, STANDARD, STANDARD inside STANDARD) in the first argument | the real object |
| NSX, NSY | a STANDARD call in a later argument of an ordinary call and of a STANDARD call | the real object |
| NS8, NSR, NSZ | an element of an array of the module: constant index, a data-element, `i + 1`, a local index | the real object |
| NS9, NSO | a STANDARD routine passes its parameters, and its array, on | the real object |
| NSA, NSK, NSM, NSN | a whole INTEGER array and a BYTES, alone, first and last | the real object |
| NSB, NSI, NSJ, NSW | INTEGER4, INTEGER2, BOOLEAN, an INTEGER4 WRITE parameter | the real object |
| NSC, NSL, NSQ | a component of a record; a whole record, alone and before an INTEGER | the real object |
| NSD, NSE, NSF, NSS, NST | no parameters with an out-value; a local and READ WRITE in the callee; two calls in a row; a condition; two constants in two statements | the real object |

The rules are in `docs/be-nd100/routine-patterns.md` section 13. What the page found:

1. The callee starts `COPY SL DX`, the caller writes no `JPL I (5ERET` word behind the call, and the call is
   `LDA ,B -176 ; AAA 6 ; SAT n ; LDX * (routine) ; JPL I * (5CALL)` with n the number of parameters (an array is one).
2. Every argument is an address. A constant or a worked-out value goes into a word of the frame first. The words of a
   value that waits are not given back until the whole call is done (NSH: `st(sf(3), g)` has the 3 in -172 and the
   value of `sf(3)` in -171; NST: two statements with a constant each both use -172).
3. A whole array is written as the three words of its descriptor (`STF ,X k`), the callee has ONE word for it, and the
   next argument is stored over the second word (`real-compiler-faults.md` 2.26). The front end of ours already gave a
   STANDARD array one word; it took only 4-byte elements, which is the ND-500 size of an INTEGER, so for the ND-100 the
   test is 2 bytes (`lay_out_signature` in `src/fe/lower.c`). A record is one word, its address, as in any routine; for
   the ND-100 only.
4. A STANDARD call in a later argument moves FREES the way any call does, and its value waits in a word of the frame
   that is then the argument itself, without a load (NSY).
5. An index worked out in an argument (`ar(i)`, `ar(i + 1)`) is the same code as the address of an element for ADDR,
   with `ADD` for a plain index and `RADD SX DA` for `i + c`.

Built in: `call_standard` and the head of `emit_routine` (`src/be-nd100/emit100_routines.inc`), the index forms in
`rec_addr_eval` (`emit100_rec.inc`), two places in `src/fe/lower.c` (the array element size and the record parameter, both
for the ND-100 only; the measurements NSA and NSL showed the front end refused the heading).

Not measured, so refused by name: an in-value on a STANDARD routine, a handler in force (`ON ROUTINEERROR`) at the call,
a STANDARD routine or call inside a routine inside a routine, a call through a routine pointer to a STANDARD routine,
INISTACK in a STANDARD routine, a part of an array as an argument, an index of another form (`ar(i + j)`,
`ar(ar(i))`, an index with a call in it), an element of a BYTES array, an array of records, a local array as an argument,
a STANDARD call in a later argument whose value is INTEGER4. BUGS.md D2.
