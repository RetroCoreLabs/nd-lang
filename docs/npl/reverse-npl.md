# Reverse NPL - from a BPUN or :PROG back to NPL source

Idea (owner, 2026-10-12): a program that reads an ND-100 memory image (BPUN, :PROG, or a
carved SINTRAN segment) and a symbol list, and writes NPL source. The aim is the parts of
SINTRAN III whose NPL source is missing (file system, command processor, the rest of the
list in NDInsight `SINTRAN/NPL-SOURCE/NPL-COVERAGE-AND-GAPS.md`). This page says why it is
more realistic for NPL than for any high-level language, what it needs, and what it cannot
give back. The first part is built (section 6): `npl-rev` reads the MAC text of the compiler
back to NPL. The steps still to do are in `docs/plan-npl-mac-editor.md`, section "Reverse NPL".
Every claim here is marked with what would prove it.

## 1. Why NPL can be reversed where PLANC cannot

The forward compiler writes one MAC instruction per NPL operation and chooses nothing: the
programmer named every register, every load is written, there is no register memory and no
optimizer (`architecture.md` section 0, `compiler-internals.md` section 5b). So the mapping
is a dictionary, not a search:

| instruction | NPL |
|---|---|
| `LDA V` / `LDA I (V` / `LDA V,B` / `LDA V,X` | `A:=V` (local / global / base-or-disp / after a `.` chain) |
| `STA V` | `=:V` |
| `COPY SA DT` | `=:T` (register to register) |
| `SWAP SA DT` | `A:=:T` |
| `ADD V`, `AAA n`, `RADD ST DA` | `+V`, `+n`, `+T` |
| `SUB`, `AAA -n`, `RSUB` | `-` |
| `MPY V` | `*V` |
| `AND (377`, `ORA`, `RAND`, `RORA`, `REXO` | `/\ 377`, `\/`, `XOR` |
| `SHA ZIN n`, `SHA n`, `SHA ROT n`, `SHA LIN n` | `SHZ n`, `SH n`, `SHR n`, `SHL n` |
| `BSET ONE n0 DA` / `BSET ZRO` | `BONE n` / `BZERO n` |
| `COPY DA SA CM1` / `CM2` | the complement operators |
| `MIN V` | `MIN V` |
| `RADD SA DP; JMP L1; JMP L2` | `GOSW L1, L2` |
| `JPL I (S` [+ data words] | `CALL S` [`(p1, p2)`] |
| `JMP L`, `JMP I P`, `JMP I (L` | `GO L`, `GO P`, `GO FAR L` |
| `EXIT`, `EXIT AD1` | `EXIT`, `EXITA` |
| `SKP IF DA LST ST; JMP X` ... | `IF A < T THEN ... FI` (the compare and the jump round) |
| `JAF / JAN / JAZ / JAP / JXN / JXZ / JNC` | the compare-with-zero relations and the FOR forms |
| `LDX V; LDA ARR,X` | `ARR(V)` |
| `COPY SA DX; LDX N,X; LDT D,X` | `T:=A.N.D` |
| `V, 0` / `V=*;0` / `V=*, *+n/` / `V=A` / `V,'text'` | the declarations |
| `)FILL` `)KILL` | `RBUS`; `)LINE` at `@EOF` |

PLANC on the ND-100 has none of this: the register memory leaves loads out and the frame
layout hides the names, so a PLANC decompiler reconstructs; an NPL one transcribes.

## 2. What it needs

1. **The forward rules, measured.** Every row of the table above is the manual's claim until
   the forward probes of `plan.md` phase 1 have shown the exact text; the reverse program
   should be the forward compiler's tables read backwards, in the same repository, so one
   measurement serves both. This is the main reason to build the forward compiler first.
2. **Code and data told apart.** A carved segment or a BPUN holds data words between the
   routines (literals after `)FILL`, tables, strings). The forward compiler's layout rules say
   where: local variables in front of the entry label, literals after the subroutine. The
   NDInsight segment carver already does this for the L07 segments (`tools/sintran-segment-carver`
   there) and its `.asm` output is the natural input.
3. **Names.** The symbol lists (`SINTRAN/NPL-SOURCE/SYMBOLS/<version>/*.SYMB.TXT`, five
   characters, address = value) name the globals, the entries and the DISP/BASE fields. Local
   variables and local labels are killed by `)KILL` and have no name anywhere: the reverse
   program must invent them (`L1`, `V1`), and that is lost for good.
4. **Field layouts.** `LDA 5,B` is `A:=NAME` only when the DISP field whose B is current is
   known. The datafield layouts of SINTRAN are documented in NDInsight (`SINTRAN/OS/*`) and in
   the surviving NPL units (the `DISP` declarations are there, with the same names the symbol
   lists carry). A per-routine "which field is in B" annotation is needed, by hand or from the
   `"NAME"=:B` loads the code itself contains.
5. **The listing form as the check.** A reversed unit is right when the forward compiler, fed
   the reversed source, writes MAC text that assembles to the same words. That is the same
   byte comparison the rest of this repository lives by, and the surviving 70 NPL units are
   the first test: strip, forward-compile, reverse, forward-compile again, compare words.

## 3. What cannot come back

- Comments, blank lines, layout, the long names beyond five characters (the compiler drops
  them), `@ICR`/`@CR` grouping.
- `@LIB` / `@ELIB` conditional modules: the image holds one configuration; the other branches
  are gone. The version-J build log (`NPL-SOURCE-2/BOUT-6.SYMB`) names the marks chosen, so
  the reversed source can at least carry the right `@LIB` names for that configuration.
- Hand-written `*` lines and `@MAC` blocks are indistinguishable from compiler output when
  the instruction has an NPL form; where it has none (`IOX`, `TRR`, `MON`, `EXR`, the
  privileged instructions) the reverse program writes a `*` line, which is what the source
  had anyway.
- Which of `A:=V+1` and `V+1` the programmer wrote (both give the same words): the reverse
  program picks one form and says so.

## 4. A first experiment, cheap

Take `XC-P2-N500.NPL` (95 lines), forward-compile it with the real compiler on the oracle
lane and assemble it (phase 0 and 5 of `plan.md`), then reverse the words by hand with the
table above and compare with the source. That shows in an afternoon which rows of the table
are wrong and how much of a real unit comes back. It needs nothing built.

## 5. Where it would live

With the forward compiler (`src/npl/compiler/`), as `npl-rev` (or inside `plancc`'s tree as a mode):
it shares the mnemonic table, the addressing forms and the declaration rules. Its tests are
round trips over `tests/npl/` and over the surviving SINTRAN units. The segment carver and
the symbol lists stay in NDInsight; the program reads them, it does not copy them.

## 6. What is built (2026-12-19)

`src/npl/reverse` (library `nplrev`, program `npl-rev IN.mac [OUT.npl]`, test `npl_rev_unit`). Input is MAC text as
the compiler writes it; ND-100 words come later (plan step 3).

- **No second copy of the tables.** The forward compiler gives its tables through `npl.h`: `npl_mem_form_at` (MEM_MN,
  the memory instruction of a register and an operation), `npl_reg_words` (REG_WIDTH), `npl_rel_form_at` (REL_FORM) and
  `npl_jump_form_at` (JUMP_FORM). Forms written inline in the compiler (SAx, AAx, COPY, RADD and the declarations) are
  rules in `nplrev.c`, each naming the probe that measured it.
- **Every result is proved.** The NPL text is compiled again inside `npl_reverse`; if the MAC text is not the same, the
  text is refused with the first line that differs. Nothing that does not round trip is given out.
- **A line no rule reads** is a `*` line. A compiler label (`,0001`) that ends no IF or ELSE cannot be written in NPL,
  so such a text is refused by name, as is text outside the SUBR structure.
- **Facts learned while building it** (each proved by the round trip over the probes): the object text starts with one
  empty line for the whole text, not one per SUBR, and ends `%`, `)LINE`, `%` and a form feed with no line end; the
  compiler writes no `)KILL` for a name defined only in a `*` line, so a variable or array left as a `*` line breaks
  the round trip (the main refused kind today); `SAA 0` and `AAT 0` do not come back from `A:=0` and `T+0`.
- The routine's name is not in the MAC text; `npl-rev` names the routines `RV1`, `RV2`, ... (section 3).

Measured 2026-12-19 over the real compiler's MAC text of the 632 error-free probes: 189 all NPL, 153 with `*` lines,
290 refused; in the reversed texts 1634 MAC lines came back as NPL and 317 as `*` lines.

Added 2026-12-19 (plan step 2): `npl_reverse_ctx` takes what the MAC text cannot say - how many lines in front are
declarations outside every SUBR, and the routine's names. New rules: names that start with a digit (the lexer's
"hasalpha" rule), a MAC word as a name written `,NAME` (`npl_is_mac_word`), DO/WHILE/OD (`do_do`, `do_while_body`,
`do_od`: `,s=*` at DO, a jump on FALSE to `,s+1` for WHILE, `JMP ,s` and `,s+1=*` at OD), CALL NAME from `JPL I (NAME`, a
global variable through a literal (`LDA I (G`), and a register against zero (`SKP DT EQL`, rows not exchanged). Over the
632 probes: 210 all NPL, 160 with `*` lines, 262 refused. The SINTRAN units per routine:
`docs/measurements/npl-reverse-sintran-units-2026-12-19.md`.

Added 2026-12-20 (plan step 3): input from the WORDS of a carved routine. `tools/npl/disk-reverse.py` writes the words as
MAC text (our `mac`'s symbol table, proved over all 65536 words), `npl-rev --words` reads text without compiler marks
(`ctx.words` in `nplrev.h`), and the proof compares the assembled words with the image. Results:
`docs/measurements/npl-reverse-disk-2026-12-20.md`.
