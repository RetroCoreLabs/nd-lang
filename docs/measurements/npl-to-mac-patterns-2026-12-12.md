# NPL -> MAC patterns, read backwards (2026-12-12)

Part 2 of the feasibility study "can SINTRAN III ND-100 machine code be turned back into NPL that
rebuilds the same binary". Part 1 (where the sources, binaries and symbols are, a compile round trip)
is `npl-decomp-feasibility-2026-12-12.md`. Everything below was measured with OUR NPL compiler
(`src/npl`, the `npl` program, which is byte-equal to NPL-1896D on the probe set); nothing here was run
on the real compiler.

Tools made (prototype, Python 3, standard library):

- `tools/npl-decomp/npl-decomp.py` - MAC text in the form our compiler writes -> NPL text. A line that
  matches no pattern becomes an inline MAC line (`*` + the line), so the output always compiles.
- `tools/npl-decomp/roundtrip.py` - cuts every `SUBR ... RBUS` out of the real SINTRAN NPL sources,
  makes each compilable alone (`tools/npl/clean-unit.py`, `tools/npl/add-prelude.py`, `@EOF`),
  compiles, decompiles, compiles again, compares the two MAC texts.
- `tools/npl-decomp/dis2mac.py` - one routine of `nd100_disasm.py` output (NDInsight) -> MAC text in
  the compiler's form, for the raw-binary test in section 4.

## 1. The pattern table (each row seen in a probe compiled with our `npl`)

| NPL | MAC our compiler writes |
|---|---|
| `INTEGER V` / `DOUBLE` / `TRIPLE` (in a SUBR or outside) | `V=*;0` / `V=*;0;0` / `V=*;0;0;0` |
| `INTEGER ARRAY AR(5)` | `AR=*` then `*5/` |
| `INTEGER ARRAY AL:=(1,2,3)` | `AL=*` then `1` `2` `3` |
| `SYMBOL S2=7`, a DISP field | `S2=7` (the same text for both) |
| `A:=V` (local) / `A:=G` (global) / `A:="V"` / `A:=1000` | `LDA V` / `LDA I (G` / `LDA (V` / `LDA (1000` |
| `A:=5`, `A:=-5`, `A:=0` | `SAA 5`, `SAA 177773`, `COPY DA` |
| `V=:W`, `0=:V` | `STA W`, `STZ V` |
| `A+3`, `A-3`, `X+1` | `AAA 3`, `AAA 177775`, `AAX 1` |
| `A+V A-V A*V A/\377 A\/V` | `ADD V`, `SUB V`, `MPY V`, `AND (377`, `ORA V` |
| `T:=A` / `A=:T` | `COPY SA DT` / `COPY DT SA` (same machine word, different text) |
| `A:=:T` | `SWAP ST DA` |
| `A+T A-T A/\T A\/T A XOR T` | `RADD ST DA`, `RSUB`, `RAND`, `RORA`, `REXO` |
| `A SHZ 3`, `A SHZ -3`, `A SH -2`, `A SHR 1`, `A SHL 4`, `T SHZ 2`, `AD SHZ -1` | `SHA ZIN 3`, `SHA ZIN SHR 3`, `SHA SHR 2`, `SHA ROT 1`, `SHA LIN 4`, `SHT ZIN 2`, `SAD ZIN SHR 1` |
| `A BONE 3`, `A BZERO 4` | `BSET ONE DA 30`, `BSET ZRO DA 40` |
| `A-,` | `COPY DA SA CM1` |
| `MIN V`, `EXIT`, `EXITA` | `MIN V`, `EXIT`, `EXIT AD1` |
| `GO L` / `GO P` (pointer) / `GO FAR L` | `JMP L` / `JMP P` / `JMP I (L` |
| `CALL Q`, `CALL P` (pointer) | `JPL I (Q`, `JPL I (P` |
| `GOSW L2, L3` | `RADD SA DP` `JMP L2` `JMP L3` |
| `A:=X.VAL`, `X.NEXT` chain, `A=:X.VAL`, `T:=A.NEXT.VAL` | `LDA ,X VAL`, `LDX ,X NEXT`, `STA ,X VAL`, `COPY SA DX; LDX ,X NEXT; LDT ,X VAL` |
| `A:=AR(V)`, `A=:AR(3)` (local array) | `LDX V; LDA ,X I (AR`, `SAX 3; STA ,X I (AR` |
| BASE variable `A:=K1` | `LDA ,B K1-,BA` (`BASE BA` writes `,BA=*200`) |
| `*text` inline line | `text`, copied unchanged |
| label `L1:` | `L1=*` (indented 14 blanks) |
| `IF A=0 / A><0 / A<0 / A>=0 THEN ... FI` | `JAF / JAZ / JAP / JAN ,n` ... `,n=*` |
| `IF y rel x THEN ... FI` | `SKP Sx Dy rel` `JMP ,n` ... `,n=*`; rel LST `<`, GRE `>=`, EQL `=`, UEQ `><`, MLST `<<`; a missing S or D is 0 |
| `IF A BIT 3` / `NBIT` / `IF K` | `BSKP ONE DA 30` / `BSKP ZRO DA 30` / `BSKP ONE SSK`, then `JMP ,n` |
| `... ELSE ... FI` | `JMP ,m` `,n=*` ... `,m=*`; after a `GO` no `JMP ,m` is written, but `,m=*` still is |
| `IF c GO L` | the negated test then `JMP L` (or `JAx L`), then an unused label `,n=*` |
| `DO ... OD`, `WHILE c` | `,k=*` ... `JMP ,k` `,k+1=*`; WHILE is the IF test with target `,k+1` |
| `FOR X:=-5 DO` / `FOR V DO` / `FOR X:=0 [STEP 2] TO 10 DO` | `SAX 177773 ,k=* .. JNC ,k` / `,k=* .. MIN V JMP ,k` / `COPY DX ,k=* SAT 10 SKP SX DT GRE JMP ,k+1 .. AAX 1 JMP ,k` (not decompiled by the prototype) |
| `RBUS` | `)FILL`, then `)KILL` of named locals and labels, then `)KILL` of `,nnnn` labels (8 a line) |
| `@EOF` | `%` `)LINE` `%` and a form feed; the text always starts with an empty line |

Names that are MAC words get a comma in front (`DD` -> `,DD`, `IOF` -> `,IOF`); the decompiler takes it off.
All numbers are octal both ways. The `,nnnn` counter starts again at 1 in each SUBR.

**Two NPL forms, one MAC text** (the decompiler must pick one; any pick rebuilds the same text):

- `A:=V+W-3=:W` and `A:=V; A+W; A-3; A=:W` - statements chain freely; pick one statement per line.
- `A:=A+V` and `A+V` (`ADD V`); `V` alone and `A:=V` (`LDA V`).
- `IF A<10` and `T:=10; IF A<T` - both write `SAT 10; SKP ST DA LST`. The prototype writes the second;
  the round trip passes. A nicer decompiler folds `T:=n` into the test.
- `IF V>5` = `A:=V; T:=5; IF A>T`.
- `IF A=0 GO L` and `IF A=0 THEN GO L FI` are NOT the same (the second writes `JAF ,n; JMP L; ,n=*`).
- `SYMBOL` and `DISP` names write the same `NAME=value`; only the use (`,X NAME`) tells them apart.
- `GO P` (pointer) and `GO L` (label) are both `JMP NAME`; `CALL S` and `CALL P` both `JPL I (NAME`.

**Same NPL, MAC that depends on context:** a variable is `LDA V` inside its SUBR and `LDA I (V` when
global; arrays are always `,X I (AR`; the `,nnnn` numbers depend on every structure before them in the
SUBR; `)KILL` order follows a hash of the names and the order they were first met (an `IF ... GO L`
enters `L` when the IF is read); `GO L2` then `ELSE` on separate lines wrote an extra `JMP ,m` in one
probe, on one line it did not (seen once, cause NOT CHECKED).

## 2. Round trip on the real SINTRAN NPL routines

Input: the 45 NPL-SOURCE and 25 NPL-SOURCE-2 units of the NDInsight repository, every `SUBR ... RBUS`.

| | count |
|---|---|
| routines found | 1026 |
| compile alone (with the prelude) with 0 errors | 126 |
| MAC text identical after MAC -> NPL -> MAC | **92** (89 with IF/DO rebuilt, 3 only in the flat form) |
| not identical | 34 |
| lines in the 92: structured NPL / inline MAC | 1577 / 377 (81 % NPL) |

The other 900 routines use names from other units (DISP fields, symbols) that the prelude declares as
plain INTEGER, so they do not compile alone; they were not tested. Every one of the 34 differences
looked at (2) is the same cause: a local the prototype does not declare (a `SYMBOL`/DISP name
`NAME=value`, or an array declared after code) is kept as an inline line, the compiler then does not
know it and leaves it out of `)KILL`. The other 32 were not looked at one by one (NOT CHECKED).
`npl-decomp.py` got one small change (no `CALL` to a bare number) while the run was going.

What is not handled: FOR loops, AND/OR conditions, `GOSW`, `,B` (BASE) names, X chains, pointers,
`@MAC` blocks, data with values. All of these become inline MAC lines and still rebuild the same text.

## 3. What this shows and what it does not

Shown: for MAC text written by our compiler, the inverse table is small and exact; 92 of 92 tested
outputs compile, and the round trip is byte-identical where the declarations are understood. With
inline MAC lines as the fall back, "always rebuilds the same text" is cheap to keep.

Not shown: a real SINTRAN binary has no MAC text. To start from bytes needs, in this order:

1. **Disassembly in the compiler's MAC form**, not a disassembler's: P-relative operands into literals
   (`(NAME`), `COPY`/`EXIT` instead of the `RADD CLD`/`RADD AD1 CLD` word, `SKP` fields in the
   compiler's order, displacements in octal (section 4 had to do each of these).
2. **Code and data split**: literal pools after each routine, locals in front of the entry, tables.
3. **Routine bounds**: where a SUBR starts and ends (a `)FILL` pool marks the end).
4. **Labels**: every jump target becomes a label; the compiler's `,nnnn` labels must be told apart from
   the programmer's (only the order of structures gives them away); without that the structured
   IF/DO rebuild does not work (section 4: zero IF/DO came back).
5. **Names from symbols**: one value often has several names (RTEXT = PRTEX); constants and addresses
   look the same; locals and local labels have no symbol at all.
6. **Relocation and the global/local choice**: `LDA I (G` vs `LDA V` shows where a name was declared;
   a byte-equal rebuild also needs the same load address and the same literal pool order (NOT CHECKED).
7. **Byte compare**, not MAC text compare: needs MAC (src/mac) and the same link step (NOT CHECKED here).

## 4. Raw binary test: RTEXT / PRTEX at 032673 in segment 026 S3IMPIT (L-VSX-500)

Input: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/segments/026-S3IMPIT.bin` (load
032000), `tools/boot-floppy/tools/nd100_disasm.py`, symbols `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-1-LIST.SYMB.TXT`.

- Checked: `nd100_disasm.py --start` prints addresses as `base + k`, not `base + start + k`; run it
  with `--start 0o673 --base 0o32673` to get the right addresses.
- Checked: `RTEXT=032673` and `PRTEX=032673` in SYMBOL-1-LIST.
- Checked (by reading): code 032673-032747, last instruction `EXIT AD1` (146542); the words from 032750
  are a literal pool (the `I *` operands point there). 032750 is also the target of `JMP *2` at 032746:
  the end label and the first literal share the address, as the compiler lays it out.
- Checked: 032720 `STX *-41` and 032723 `LDX *-44` use 032647, a word before the entry: a local.
- Not found: the NPL source of RTEXT. It is in none of the 70 units (searched for `RTEXT:` and
  `PRTEXT:`); 12-EX-MRES-SINA has a similar `DO WHILE X.BRESLINK><X; A=:B; CALL BRELEASE OD` loop.
- NOT CHECKED: pool words 132571, 12425, 14773, 23337 have no symbol; whether they are addresses,
  constants or misread is not known. Bit numbers in `BSET ZRO 13` / `BSKP ONE 14` as printed by the
  disassembler (decimal or octal) are not checked against the compiler's `n0` form.
- NOT CHECKED: whether the NPL below compiles back to the same words (names undeclared, no oracle).

Prototype output (dis2mac.py, then npl-decomp.py: 22 NPL lines, 27 inline MAC lines):

```
SUBR PRTEX
PRTEX: *LDX    I     (RTREF
*LDT        (PRTEX
*JPL    I     (132571
CALL IFTRM
*STX    I     (ABPRO
*LDA ,X        1
*BSET   ZRO 13 DA
*STA ,X        1
L32703: *LDA ,X        20
*SKP   SX  DA  UEQ
GO L32711
B:=A
CALL BRELE
GO L32703
L32711: T:=1
*MON    -128
*LDT        (EILLF
*MON    -128
CALL IFTRM
GO L32720
GO L32724
L32720: *STX    *-41
*LDX        (12425
CALL RTENT
*LDX    *-44
L32724: CALL FREXQ
*LDA ,X        1
*BSKP   ONE 14 DA
GO L32731
CALL RTENT
L32731: *JMP    I     (PSTUP
*LDA    I     (FLRTT
*JAZ           L32747
*LDT        (14773
*SKP   ST  DX  MGRE
GO L32747
*LDT        (23337
*SKP   ST  DX  MLST
GO L32747
*LDT    I     (KBACT
*SKP   ST  DX  UEQ
GO L32747
EXIT
GO L32750
L32747: EXITA
L32750: *
RBUS
@EOF
```

By eye (NOT CHECKED by compiling) 032703-032710 is `DO WHILE X.<field 20>><X; A=:B; CALL BRELE OD`
and 032733-032750 is one `IF ... THEN EXIT ELSE EXITA FI` with three conditions; the prototype does not
rebuild them because the labels have addresses, not the compiler's `,nnnn` numbers (step 4 above).
