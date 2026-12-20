# NPL - the MAC text the real compiler writes

Every rule below was measured on the real compiler (NPL-1896D, banner `NORD PL NOVEMBER 1979`)
under the ND-100 oracle lane with `tools/oracle/run-probes-npl.sh`. The probe is named at each
rule: `tests/npl/probes/NAME.npl` is the source, `NAME.mac` the text the real compiler wrote,
`NAME.diag` the console text. `src/npl/compiler` must give the same bytes; `npl_unit_tests` checks it.

## 1. The frame

- The object text starts with an empty line, and ends with `%`, `)LINE`, `%` and a form feed
  (no line end after it). (Z01, D01)
- A unit that declares nothing and has no `RBUS` writes only the frame.
- `RBUS` writes `)FILL`, then the `)KILL` lines, then (if an error is found at that point) an
  empty line. (D01, X03)
- `)KILL` lists the names that die at `RBUS`: the local variables, symbols and labels. Eight
  names to a line, a blank between names. The order is the order of the compiler's symbol table
  walk: the chain number is `(second last character AND 7) * 8 + (last character AND 7)` of the
  name (5 characters at most, a one character name has 0 as second last), chains from 0 up,
  inside a chain in the order the names were entered. (D02, D10, D12, N32) The labels the
  compiler makes itself (`,0001`) are listed after the others, on their own lines. (C07, C20)
- A name used in `GO` that is never defined as a label is a label that is expected; at `RBUS`
  it is listed in `)KILL` and an empty line comes before the `)KILL` lines. (C21, C23)
- Entry names of `SUBR` and global declarations are not killed. (C24, D14, D18)

## 2. Columns

A line is a fixed image of characters; unused places are blanks and the line ends at its last
character (no trailing blanks).

| column | holds | example |
|---|---|---|
| 0 | mnemonic | `LDA`, `COPY`, `SHA`, `BSET` |
| 4 | `,X` for an indexed address | `LDA ,X I     (V` (R01) |
| 6 | ` I` (indirect), or the shift type, or `ONE`/`ZRO`, or the source register `S?` | `SHA   ROT     2` (H03) |
| 8 | `,B` for a base variable | `LDA     ,B    K1-B1` (D18) |
| 10 | destination register `D?`, `SHR` for a negative shift, or the one bit register text | `REXO  ST  DA` (A10) |
| 13 | `(` : a literal or the address of a name | `LDA          (1000` (L20) |
| 14 | the operand: a name, a number, a relation, a label | `LDA           V` (L02) |

Labels the compiler writes: 14 blanks, the name, `=*` (`              ,0001=*`, S03).

## 3. Numbers

Numbers in the output are always octal and unsigned 16 bit: `A:=-3` gives `SAA           177775`
(L21), `@DEC` input `10` gives `12` (M05). A constant from -128 to 127 (decimal) is an argument
instruction (`SAA`, `SAX`, `SAT`, `SAB`, `AAA`, `AAX`, `AAT`), a larger one a literal (`LDA          (1000`,
L20, L22). A bit number n is written as n*8 in octal: `BSET  ONE DA  30` for bit 3. (H08, N11, N12)

## 4. Declarations

| source | text | probe |
|---|---|---|
| `INTEGER V` | `V=*;0` | D01 |
| `DOUBLE V` / `TRIPLE V` / `REAL V` | `V=*;0;0` / `V=*;0;0;0` / `V=*;0;0;0` | D05 D06 D07 |
| `INTEGER V:=5` | `V=*` then `5` | D03 |
| `INTEGER W=V` | `W=V` | D04 |
| `INTEGER ARRAY V(12)` | `V=*` then `*12/` (words, octal) | D08, D13 |
| `INTEGER ARRAY V:=(1,2,3)` | `V=*` then one number a line | D09 |
| `INTEGER POINTER PT:=V` | `PT=*` then `V` | D10 |
| `DATA (44,5)` | `44` `5` | D11 |
| `SYMBOL S0,S1=S0+1,S2` | `S0=0` `S1=1` `S2=2` | D12 |
| outside a SUBR | same text; the access is `LDA    I     (G` | D14 |
| `BASE B1 ... ESAB` | `B1=*200`; access `LDA     ,B    K1-B1` | D18 |
| `DISP -10 ... PSID` | `D1=177770`; access `X.D1` is `LDA ,X        D1` | D19, R04 |

Names are cut to 5 characters (`LONGNAME` is `LONGN`, D17). A register name or a reserved word as
a declared name is `DOUBLE DEF`; a second declaration of a name is `IN DECL`. (X05, X09, N31)

## 5. Loads, stores, operations on the primary register

`:=` loads the register at the left; `=:` stores it. A statement that starts with a name or a
constant loads A (AD for a DOUBLE, TAD for a TRIPLE) first. `V:=5` is therefore `LDA V` then
`SAA 5` (N36), not a store.

| statement | text | probe |
|---|---|---|
| `A:=5` / `X:=5` / `B:=5` | `SAA           5` / `SAX` / `SAB` | L01 L04 L13 |
| `A:=V`, `T:=V` | `LDA           V`, `LDT           V` | L02 L05 |
| `A=:V` | `STA           V` | L03 |
| `A=:X` | `COPY  DX  SA` (destination in column 6) | L06 |
| `A:=:T` | `SWAP  ST  DA` | L08 |
| `0=:V` / `0=:T` | `STZ           V` / `COPY  DT` | L09 L10 |
| `A:=0` | `COPY      DA` | N09 |
| `K:=1` | `BSET  ONE SSK` | L14 |
| `A:="V"` | `LDA          (V` | L16 |
| `A:=A+1`, `X:=X+1`, `P:=P+1` | `COPY  SA  DA  AD1` | A01 A07 A15 |
| `T+1` | `AAT           1` | N10 |
| `A:=A-1` | `AAA           177777` | A13 |
| `A+V`, `A-V`, `A*V` | `ADD`, `SUB`, `MPY` with the variable | A02 A03 A06 |
| `A+T`, `A-T` | `RADD  ST  DA`, `RSUB  ST  DA` | A04 A05 |
| `/\`, `\/`, `XOR` with a register | `RAND`, `RORA`, `REXO  ST  DA` | A08 A09 A10 |
| `/\`, `\/` with a constant | `AND          (377`, `ORA          (17` | A12 E06 |
| `SHZ n`, `SH n`, `SHR n`, `SHL n` | `SHA   ZIN     4`, `SHA           4`, `SHA   ROT     2`, `SHA   LIN     2` | H01..H04 |
| negative count | `SHA   ZIN SHR 4` | H05 |
| `D`, `T`, `AD` | `SHD`, `SHT`, `SAD` | H06 H07 H13 |
| `BONE n` / `BZERO n` | `BSET  ONE DA  30` / `BSET  ZRO DA  30` | H08 H09 |
| `MIN V` | `MIN           V` | H11 |
| array element `V(3)` | `SAX           3` then `LDA ,X I     (V` | R01..R03, R09 |
| pointer `PT` / `"PT"` | `LDA    I      PT` / `LDA           PT` | R05 R07 |

## 6. Control statements

The compiler's labels are `,0001`, `,0002` ... in the order they are first needed.

| statement | text | probe |
|---|---|---|
| `IF A=0 THEN s FI` | `JAF           ,0001` s `,0001=*` | C01 |
| A against 0 | `=` JAF, `><` JAZ, `<` JAP, `>=` JAN (jump when false); `>` and `<=`: `SKP   SA      LST` / `GRE` | N15..N19 |
| other compares | `SAT 5` or `LDT V` first, then `SKP   ST  DA  EQL` and `JMP ,0001`; `>` is `SKP SA DT LST`, `<=` `SKP SA DT GRE` | C03..C14 |
| `>>` / `<<` | `SKP   SA  DT  MLST` / `SKP   ST  DA  MLST` | N22 N23 |
| `AND` | both jumps go to the same false label | C05 |
| `OR` | the first jumps to a THEN label on true (`UEQ`), the last to the false label | C06 |
| `ELSE` | `JMP ,0002`, the false label, ... the end label at `FI` | C02 C26 |
| `IF cond GO L` | the jump on true to `L`, then the false label at once | C07 |
| `IF K`, `A BIT 7`, `NBIT` | `BSKP  ONE SSK`, `BSKP  ONE DA  70`, `BSKP  ZRO ...` and `JMP` | C08..C10 |
| `DO ... OD` | start label; at `OD` `JMP start` and the end label | C16 |
| `FOR X:=0 TO 5 DO` | init, start label, `SAT 5`, `SKP   SX  DT  GRE`, `JMP end`; at `OD` `AAX 1` | C18 C19 |
| `FOR V:=0 TO 5 DO` | the increment is `LDA V`, `AAA 1`, `STA V` | C20 |
| `GO L`, `GO FAR X`, `GO PT` | `JMP           L`, `JMP    I     (X`, `JMP    I      PT` | C04 C21 C30 |
| `CALL X`, `CALL PT` | `JPL    I     (X`, `JPL    I      PT` | C22 C29 |
| `CALL X (V,"G",7)` | the call, then one line per parameter: a variable in column 14, a quoted name `(G`, a number | C28 N33 |
| `GOSW L1,L2` | `RADD  SA  DP` and one `JMP` a label | C25 |
| `EXIT`, `EXITA` | `EXIT`, `EXIT AD1` | S05 S06 |

## 7. Commands and other text

- `*text` writes `text` as it stands, without the star (M01, M02, N50); `@MAC` ... `@` copies the
  lines (M07). `%` starts a comment (M03). `;` ends a statement (M04).
- `@DEC`, `@OCT`, `@CLEAR`, `@ICR`/`@CR` write nothing (M05, M06, M09). **Under `@ICR` an
  `INTEGER V,` / `W` list is not closed by a following `@CR` line** (M08: the compile ends with `END OF FILE`, see
  the end of this section).
- `@LIB expr` ... `@ELIB`: the text in between is dropped when the flags of the expression
  are false; a name is true while it is in the symbol table undefined or set by `@STLIB`, false otherwise (M10, M11, LX01..LY16; full rules in `language.md` section 8).
- Label: 14 blanks, the name, `=*` (S03); a label can be used before it is defined (N34).

## 8. Errors

The console text of one error is `LINE IN SUBR ERROR ...`, an empty line after it; `LINE` is
the line after the one holding the statement (the reader is one line ahead), `LABEL+n` after a
label (n = lines since the label). The empty line before the first error that is found while a
statement is read is written too; an error found at `RBUS` has none. The object text gets an empty
line where the error was found. (X01..X09, N26, N27)

| text | cause | probe |
|---|---|---|
| `ERROR, ILL. STATEMENT` | executable statement outside a SUBR (no `IN`), or a stray operator | X07, E05 |
| `ERROR, ILL. OPERATION  -NAME-` | register cannot take the operand, or an undefined name | X01, X02, L15, L19 |
| `ERROR, ILL. ELSE/FI/OD` | `FI`, `ELSE` or `OD` without its opener | X04 |
| `ERROR, NO FI/OD` | `RBUS` with an open `IF` or `DO` | X03, X08 |
| `ERROR IN DECL  -V-` | declared twice | X05 |
| `ERROR, DOUBLE DEF` | a register name, a reserved word or a number as a declared name | N31, X09 |

After the last line: `- END OF COMPILATION` and `n ERRORS DETECTED`.

### The listing file (`NAME.LIST`, the second file of `@DEV`)

Measured 2026-10-15 on 117 real listings from the oracle runs (the probes Y600..Y720 and the units U44, U45), 113
equal with `npl --list=FILE`; the probes keep the real one as `NAME.list` and `tools/npl/compare.sh` checks it.

- Every source line is written as a line end and then the line, so the file starts with an empty line and its last
  line (`@EOF`, the line that ends the input) has no line end. Line ends are LF only, no CR.
- A message comes after the line the compiler had read when it found it (the line counter of the message, less one):
  a line end, `*****` and the message without its place (`***** ERROR IN DECL  -R-`), a line end. Every message after
  the first has one more empty line before it, so two messages from one line have two empty lines between them.
- At `RBUS` a label that is used and never defined (the names that start a `)KILL` line of their own) gets a line of
  its own after the `RBUS` line: `%****UNDEF: LBL` (67CC..67D5; Y651, Y652, Y653). The MAC text does not have it.
- When the compile ends at END OF FILE, the listing holds only the whole 512-byte blocks written out, like the MAC
  text: a short one is empty (Y623..Y627).
- Not known: a tab. The line reader turns a tab into one blank (5F37, 5F58), and `ndtool` puts the tab on the pack
  unchanged, but the real listing of `A:=<tab>1` shows four blanks (Y660). One sample does not give the rule, and no
  real source has a tab, so Y660 has no `.list`.
- A NUL character in a source line is left out of the listed line (Y605, 2026-10-31).
- A too long line is listed cut after 128 characters, and the rest is listed as the next line (BF01..BF06). The rest that
  the compiler reads again starts at the 129th character too (LF236, LF237).

## 9. Rules found with the prelude-wrapped SINTRAN units (U-numbers: `tools/npl/compare-units.py`)

Measured on the real compiler; the probes that hold a rule are named. Rules marked (units) were seen
in unit results only and still wait for a probe of their own.

- Every number the compiler prints is octal: the line number in `LINE IN SUBR ERROR` (761 is line 497),
  the `+n` after a label, the compiler's labels (`,0007` then `,0010`). (U01, U03, P13)
- Generated labels restart at `,0001` in every SUBR. (U03)
- A declared name that is also a MAC word is written with a comma (`,IOF=*;0`, `,KILL`, `,LINE`). The
  207 words are the compiler's table (`src/npl/compiler/macwords.inc`, made by `tools/npl/gen-macwords.py`).
  Only names of up to four characters are known to get the comma. (U01, U02)
- An inline `*` line loses its `%` comment and its trailing blanks. (U02)
- `INTEGER V(n)` and `INTEGER ARRAY V(n)` both write `V=*` and `*n/` (n times the words of the type,
  octal); `V(0)` gives `*0/`. In a `DISP`, `INTEGER X(3)` takes three displacements. A size that is a name
  not seen is `IN DECL -NAME-` and `*0/`. (Q06..Q08, U18, U22)
- `NAME=?` writes nothing; the later declaration of the name writes the text. (U02)
- `INTEGER W=V` writes `W=V` for a variable V; for a SYMBOL, or a name not seen, it is `IN DECL -V-` and W
  is declared all the same; in a `DISP` the other name must be a `DISP` name. (Q01..Q05, R09, U11, U12)
- After an error the rest of the statement is skipped, up to `;`, the end of the line, or a colon; a `FI`
  inside it goes with it. The SUBR name and the last label stay in the error lines after `RBUS`. The first
  error line has an empty line in front of it, not after an `RBUS`. (U02, U03, Q11, Q12, X12)
- `NAME.D1` chains: the thing before the first period goes into X first (`COPY ST DX` for T, `LDX V` for a
  variable, `LDX (NAME` for a quoted name), the names after periods are DISP names or SYMBOLs; any other
  name is `ERROR IN EXPR.  -NAME-`. A DISP name used alone is `LDA     ,B    D0`. (R01..R04, R11, U02)
- `GO` and `CALL` of a plain variable is `ILL. OPERATION` with no name; of an array `IN JUMP`;
  `IF cond GO VARIABLE` writes nothing and says `ILL. OPERATION  -GO-`. `GO name` in `IF cond GO name`:
  a SUBR entry is `JMP I (NAME`, a pointer variable `JMP I NAME`, `GO FAR name` is `JMP I (NAME`, any
  other name is a plain jump. (R14, R15, U07, U25, U26)
- Compare with zero: `JAF`, `JAZ`, `JAP`, `JAN`, `JXZ` are used for a jump to a label, seen already or not
  (`IF A=0 GO LAB` back to a defined label is `JAZ LAB`, probes Y89..Y91); a jump to an entry or through a pointer
  is `SKP` and `JMP`; after an `OR` label the last test is `SKP` and `JMP` too (Y82..Y85). (U13, U14, U17, U25, U42)
- `0=:V=:W` stores zero twice (`STZ`, `STZ`); `STZ I (G` is allowed for a global. (R06, Q09)
- `X+V` is `ILL. OPERATION -V-` (X has no add); `A BIT V` is `ILL. ELEM -V-`; `A BONE V`, `A SHZ V` are
  `ILL. OPERATION -V-`. A name not seen at the start of a statement is `ILL. ELEM`, as an operand
  `ILL. OPERATION`. (Q13..Q15, Q23, X02)
- `L+1`, `D+1`, `P+1` are `RADD      DL  AD1` (the zero register added, with the increment). `A:=Q+1` is one
  `COPY  SQ  DA  AD1`; `A SH 1+X+1=:L` makes `RADD  SX  DA  AD1`. `T+1` alone is `AAT 1`. (R12, A01, U03)
- A name followed by `-` before `=:` or the end is the two's complement `COPY  DA  SA  CM2`. (U02, units)
- `FOR V DO ... OD` has no compare: label, body, `MIN V`, `JMP`. A second definition of a label is
  `DOUBLE DEF  -L1-`. (Q18, R16)
- The compile can end with `END OF FILE` instead of `END OF COMPILATION`: the file ends inside something that
  is still open, so the appended `@EOF` line is lost in it. Two causes are measured: text skipped by a
  `@LIB` whose expression is false with no `@ELIB` after it (the SINTRAN units end this way: `@LIB OLD` and
  no `@ELIB`; probe E08), and an `@MAC` block with no closing `@` (the `@EOF` line is read as part of it,
  `ILL. ELEM  -EOF-` in a SUBR, `ILL. STATEMENT` outside; the line number is the line count plus 2; probe Q25).
  The real compiler does not hang: it prints `END OF FILE` and waits for a command. When `@EOF` is typed
  it says `END OF COMPILATION` and `n ERRORS DETECTED`, but its text file holds only the whole 512 byte
  blocks that were written out (size plus the number of lines, CR LF counted, is a multiple of 512 in all
  11 units that end this way), no frame. `src/npl/compiler` reproduces this ending, console text included as the
  oracle script produces it (`@EOF;` typed).
- A source line of 128 characters or more (CR and LF not counted) gives `***** TOO LONG INPUT LINE` in the
  place of an error line (an empty line after it, the empty line before it when it is the first message);
  the line is read up to 127 characters. It is reported also inside text skipped by a false `@LIB`.
  (units U02, U06; no probe yet)
- The count in `n ERRORS DETECTED` is printed in octal, like every other number: 15 messages give `17`, 16 give
  `20`, 17 give `21` (checked on the 44 real units; the earlier "extra errors" were this). The `***** TOO LONG
  INPUT LINE` message is not counted. (units; probes J01..J07, H01..H05, F01..F04 only had counts below 8, where
  octal and decimal are the same)
- Open: the empty line in front of the first message is missing in 7 of the 45 real unit logs (U02, U09, U21,
  U23, U26, U27, U34; the first error is at source line 633, 189, 886, 269, 301, 295, 83 of those files, so it is
  not a line number threshold); in all probes it is there when the statement is read, and not after an `RBUS`.
  Our compiler writes it as in the probes.
- `IF a OR b GO X`: the label of the OR (`,0015=*`) is written between the last `SKP` and the `JMP` to X, so both
  routes reach the same `JMP`. A `SKP` and a `JMP` are used when the target is an entry (`GO FAR X`) or a pointer, not
  `JXZ` or `JAZ`. (unit U07, no probe yet)
- A label named in `IF ... GO X` or in `GOSW` before it is defined is entered when it is named; this fixes its
  place in the `)KILL` order. (unit U07, no probe yet)
- From the units (no probe yet): `GO X` to a SUBR entry is `JMP I (X`; names declared by a `DISP` inside a SUBR die at
  `RBUS` (they are in `)KILL`); `A:=A+C` is `COPY  SA  DA  ADC`; `V(0)` loads the index with `SAX 0`; `A*76` is
  `MPY          (76`; `MIN "NAME"` of a variable that is not a pointer is `MIN          (NAME`; a quoted `"NAME-5"` is
  allowed, a quoted `"A-B"` with B a variable is `ILL. OPERATION -B-`; an alias is declared with its own type
  (`TRIPLE TADREG=TREG` is three words). (U06, U09, U18, U25, U27, U29, U30)
- More rules from the units, each with its probe (Y01..Y16 in `tests/npl/probes`): a name in a relation that is
  not known is `ILL. ELEM -NAME-` (`IF V>=NOTDEF`, Y01, Y02); `FOR X:=0 TO L DO` with a 16-bit register as the
  limit compares the register itself, `SKP  SX  DL  GRE`, no copy to T (Y03..Y05; U13); `IF K NBIT GO X` is
  `BSKP  ONE SSK` and `JMP I X` (Y06, Y07; U13); `A- *V` negates A first (`COPY  DA  SA  CM2`) and then multiplies
  (Y08); `L:=D+A-1+L` writes `RADD      DL  CM1` for the `-1` (Y09); a quoted name that is stored to is the
  element of the error, cut to 5 (`A=:"TRLREG"` is `ILL. OPERATION -TRLRE-`, Y13, Y14); a global ARRAY POINTER
  cannot be indexed (`ILL. OPERATION -PTR1-`, Y10, Y12) but a local one is, and then no `(` is written
  (`STA ,X I      P0BUF`, unit U19); a name given with `=?` and declared later keeps its first place in `)KILL`
  (Y11, U19); `GOSW` to a SUBR entry is `JMP I (X` (U27, U40); a DISP pointer is followed, `LDD    I,B    DP0`
  (U40); `MIN X.S0` is `ERROR IN EXPR. -S0-` like `X.S0` alone (U14, U20, U25); the last label stays for the
  `LABEL+n` of the next SUBR (`SCGLN+13 IN CTRSC`, U09).
- `GOSW` with its list on the next lines (`N1: A GOSW` then the list): `ERROR IN JUMP  -GOSW-` at the GOSW line and
  no jump lines. The first list line goes with the GOSW (its names are not entered anywhere), every later list line
  is a statement of its own and gets its own messages (a line that starts with `FAR` is `ILL. STATEMENT`, a name
  that is not known is `ILL. ELEM -NAME-`). (Y15, Y19, Y20, Y22..Y29.) Under `@ICR` the list over several lines
  is an ordinary list with its jumps and no error (Y30..Y33). The unit U20 gives `ILL. OPERATION  -GOSW-` for its
  `A GOSW` under `@ICR` and no jumps; the reason is not known (the unit has errors in front of it), so that case
  stays open.
- A name of the language (`OD`, `FI`, ...) as the target of `GO` is `ERROR IN JUMP` with no element (the line of
  text stays an empty line); in a `GOSW` list it is `ERROR IN JUMP  -GOSW-` after the jumps in front of it (Y36, Y38).
- `)KILL` with names that are never defined (taken from outside, e.g. `GO FAR OTHER`): all names stay in hash order,
  8 to a line, but a name never defined starts a line of its own; the first line is written even when it is empty
  (an empty line: one name that is never defined and nothing else gives an empty line and then `)KILL OTHER`). The
  earlier rule "one empty line for each name never defined" was wrong beyond one name (Y31..Y38).
- `SYMBOL W10=WND10*2+174000` with a name that has no value: `ERROR IN DATA EXPR   -WND10-` (three blanks in front of
  the element here), U44. A quoted `"WNDBF*2000"` with a name that has no value gives the same message (U43, no probe
  yet; not done in `src/npl/compiler`).
- More rules, each with a probe: `MIN AR(X)` is `COPY DX` and `MIN ,X I (AR` (Y73); a data expression that
  multiplies a name with no value is `ERROR IN DATA EXPR   -NAME-`, in a quoted operand (`"NOTDEF*2"`, Y74), in a
  pointer start value (Y75) and in `SYMBOL` (U44); with `+` the name stays an address (`LDA (NOTDE+2`, Y76) and a
  number times a number is folded (Y77). A relation with no left side is about A, after `AND` and `OR` (Y61..Y64).
  `IF`/`WHILE` with `NAME(` where NAME is no array: `ERROR IN IF -NAME-` after the name was loaded (U12, U21); an
  unknown name after a period is `ERROR IN EXPR.` (Y59). After a period the size of the last name picks the
  register: `LDF ,X P1` for a triple, `LDD` for a double (Y65..Y70). `T:=A+C` is `COPY SA DT ADC` (Y56, Y57).
  A bad `DISP` operand is `ERROR, ILL. DISP`; what the real compiler does with the line after it is not understood
  (Y71, Y72 stay in `OPEN`).
- `GO LABEL ELSE ...` with the ELSE on the same line as the GO: the jump over the ELSE part is not written, the
  label `,000n=*` stays (Y103..Y107); with the ELSE on a line of its own the jump is written (units U17, U27). A
  relation whose right side is an assignment (`IF T=X:=7 THEN`) loads the right side first, `SAX 7`, then compares
  the two registers (Y99, Y10-REL-RHS-LOAD). After the right side of a relation a shift or bit word works on T
  (`SHT ZIN SHR 10`, `BSET ZRO DT 170`, Y92..Y94); `IF V<T+3` adds to T first, `AAT 3` (Y98). `0 BZERO 3` is
  `BSET ZRO 30` with no destination register (Y97). `SYMBOL S1=NOTDEF` is `ERROR IN DECL -NOTDE-`, and with a
  product `ERROR IN DATA EXPR   -NAME-` (Y101, Y102). `MIN NOTDEF` is `ILL. OPERATION -NOTDE-`, `MIN X.D1` is
  `MIN ,X D1` (Y95, Y96).
- `FOR X:=-20 DO ... OD` (no `TO`): `SAX -20`, a label, the body, then `JNC` back to that label and the end label; only
  X may be the counter, another register is `ERROR IN FOR  -DO-` and the rest of the line is skipped (Y121..Y125).
  A loop on D, L or P is stepped with `RADD  Dr  AD1` (Y126, Y127). `FOR X:=A TO NOTDEF` writes `SKP SX DT GRE`
  and `JMP` to the end, reports `ILL. ELEM -NOTDE-`, and the loop is not open (its `OD` is `ILL. ELSE/FI/OD`, Y119).
  After an `OR` the last test on X is `SKP DX UEQ` and `JMP` (Y128). A plain variable followed by `(` in an
  arithmetic operand is written first, then `ERROR IN EXPR.` (Y120). `IF A<0 GO X` to a label not seen yet is
  `JAN X`, `IF A>=0 GO X` is `JAP X` (Y115, Y116).
- A pointer is one word, whatever it points to: `DOUBLE ARRAY POINTER DP1` is `DP1=*;0` (Y136..Y138, U39). A
  quoted `"V1-V2"` with variables is allowed, `A+"V1-V2"` is `ADD (V1-V2` (Y132); the earlier rule that a subtracted
  variable is an error was wrong. A failed test in an `IF` or `WHILE` with `OR` keeps no label of its own: the
  generated labels after it are numbered as if the failed test had not been there (Y134, Y135, U04, U14).
- `GOSW` with a declared variable in its list: `ILL. OPERATION -GOSW-`, the jumps in front of the variable stay and
  the rest of the statement is dropped (Y147, Y148; units U20, U26, U43). A backward label is fine (Y149).
  `IF A BIT 2 GO VARIABLE` is `ILL. OPERATION -BIT-` (`-NBIT-` for NBIT), a relation gives `-GO-` (Y141, Y142).
  `D:=1`, `L:=1`, `P:=1` are `COPY      DD  AD1` (the zero register with the increment), `D:="0"` is `COPY      DD`
  (Y143..Y146). `"2*NAME"` with a name that has no value is `ERROR IN DATA EXPR` (Y139); `X-,` followed by `/\`
  is the one's complement and then the AND (Y140).
- A source line of 128 characters or more (CR and LF not counted): the compiler reads 127 characters, then says
  `***** TOO LONG INPUT LINE` (an empty line after it; as the first message inside a SUBR it stands after 14
  blanks); no empty line goes into the text; the line counts as two lines for every later `LABEL+n`. A leftover of
  one character (128 characters in all) is harmless. A leftover of two or more characters (129 or more) is read
  together with the next line: `n IN SUBR ERROR IN ELEMENT` (n is the line after the long one) and that next
  line is lost. Probes Y163..Y169 (lengths 128 to 131, with a statement, an error statement or a comment); units
  U02, U06, U21. In text skipped by a false `@LIB` the same: the error is printed, a command line after the long one (`@ELIB`) is still taken (F05).
- `WHILE` with no `DO` open (Y78, Y171, Y172; U09, U37): the loads of the test are written but not its compare; a test
  in front of an `OR` is written in full, jumping to a label of its own (`SKP ST DD UEQ`, `JMP ,0001`); then
  `ILL. WHILE -NAME-` (the last name of the line; `-OR-`, `-AND-`) and, unless the line has an `AND`, the next line
  is lost. A line that starts with `THEN`, `AND` or `OR` goes on with the line before it (U20, U37). `IF A- >= X`
  negates A first (U37). `X:=NAME(` with a plain variable loads NAME first, then `ERROR IN EXPR.` (Y170, U21).

## Rules measured 2026-10-14 (probes Y181..Y289, units U08, U11, U13, U16, U20, U34, U38)

Code and conditions:

- `IF X<D+A THEN`: the register on the right is added to first, `RADD  SA  DD`, then `SKP   SD  DX  LST`;
  `-` gives `RSUB`; `X<T+A` gives `RADD  SA  DT` (Y203, Y204, Y206, Y207). `X<D+3` is `ILL. OPERATION -D-`
  (only T takes a number, `AAT`, Y98, Y205); `X<D+V` with a variable is `ILL. OPERATION -V-` (Y216, Y217).
- `X-, SHZ -16`: the one's complement (`COPY DA SA CM1`) comes before a shift word like the plain `X-` (U11).
- `FOR D TO 0 DO`: `SKP   SD      GRE` against the zero register, nothing loaded (Y274, U13).
  `FOR T:=4 TO A:=13 DO`: `SAA 13` inside the loop, then `SKP   ST  DA  GRE` (Y280, U34).
- `IF A><0 GO V` with V a variable: `SKP       DA  EQL` is written, then `ILL. OPERATION -GO-` (Y275, U20);
  `IF A=0 GO V` writes nothing when V is local (R15) and `SKP       DA  UEQ` when V is global (Y277).
  `GO FAR V`, `IF cond GO FAR V` with V a variable: the same `ILL. OPERATION` as without FAR, and the zero
  compare of `IF A=0` is a `SKP` (Y200..Y202).
- `GO V`, `CALL V`, `CALL V(#16)` with V a plain variable: `ILL. OPERATION` with no element (Y181..Y183).
- A `DOUBLE POINTER` inside a `DISP` takes one word (`MEMOP=11`, `BLOCP=12`, U20). An element of a `DISP`
  array is `LDA ,X  ,B    BACCO` after `SAX 0` (U34).
- `IF D0 THEN` with a variable and no relation: `LDA D0`, then `ERROR IN IF -THEN-` (Y276).
- `IF A-NAME ...` with a name not seen: `COPY DA SA CM2`, then `ERROR IN IF -NAME-`; with `+` or `*` it is
  `ILL. OPERATION -NAME-` (Y188..Y191).
- A condition goes on at the next line only when that line starts with `AND`, `OR` or `THEN` and the test before
  it had no error; after an error the next line is read as a statement, so `OR V=1 THEN` is `ILL. STATEMENT`
  (Y245..Y247, U20).
- `D:=0 V=:W` on one line (two statements, no `;`): `COPY DD`, then `ERROR IN EXPR. -V-` (Y281, Y282).
- Under `@ICR` a `*` at the start of a line is a MAC line only when the statement before it has ended with `;`;
  else it belongs to that statement: `GO OUT1` + line break + `*"8DIMI` is `JMP OUT1`, `ERROR IN EXPR.`, and the
  rest up to the `;` is lost (Y272, Y273, Y276, U38). A `*` MAC line ends at the line break even under `@ICR`.
- A command right after a `;` is a command: `;@CR;` and `A2=2; @CR;` end `@ICR` (Y269, Y270, U35).
- Under `@ICR` a command line with no `;` goes on over the next lines up to a `;`; those lines are its text and are not
  read as source: `@CR` + `RBUS` + the `@EOF` the oracle appends (it has no `;`) is END OF FILE with no error, and
  `@CR` + `A:=1;` writes no code (Y624, Y625, Y626, Y628, M08). So a source that ends with `@ICR` still on ends with
  END OF FILE: the appended `@EOF` waits for its `;` (Y623).
- Under `@ICR` a command where a declaration list (`INTEGER`, `DOUBLE`, `TRIPLE`, `REAL`) has not ended is lost: it has
  no effect, the name before it is entered (it is in `)KILL`) but not written, and ERROR IN DECL names that name. The
  message line is the line after the one where the command's text ends; when that text runs to the end of the source
  there is no message (Y623, Y628, Y631; M08, Y624).
- Two names with no comma in a declaration list (`INTEGER V,W X`): the first is entered but not written, ERROR IN DECL
  names the second, and the next statement is read (Y627, Y629, Y630, Y632, Y633).
- Under `@ICR` a comment and a line break inside a `SYMBOL` or `INTEGER` list are no problem (Y228..Y233, Y241..Y244,
  Y248); `SYMBOL A1=1 % C` + line break + `SYMBOL A2=2;` is `ERROR IN DECL -SYMBO-` (Y234).

Declarations and `)KILL`:

- `SYMBOL` with a name that is a variable or a symbol already: `ILL. ELEM -NAME-`, the rest of the list is lost
  (Y265, Y266, Y268; U08, U34, U35). With the name of a label: `ERROR IN DECL -NAME-` (Y267). A variable
  declared again: `ERROR IN DECL -NAME-`; an `ARRAY` declared again: `DOUBLE DEF` (U34).
- The name after `IF ... GO` is entered when the `IF` is read, so it keeps that place in `)KILL` when a test fails
  and it is defined later (Y260..Y263; U13, U20); never defined, it is not listed (Y46). The names of a `GOSW` list
  are entered in list order also after `ILL. OPERATION -GOSW-` (U20). A name in `DATA(...)` or in an array
  initializer is not entered (Y283, Y284).
- `"V*W"`: `ERROR IN DATA EXPR -W-`, the right side of the `*` when that is a name, else the left name
  (Y249..Y251, Y254, Y255, Y74); `"V+W+S1"` is fine, `LDA (V+W+3` (Y252, Y253).

What the compiler does after an error (owner decision 2026-10-14: no more work on this):

- The error reporter (5990 in the binary) skips elements to the end of the statement in the lexer's buffer. A
  construct that has looked one element past its `;` has pulled the next statement in, so that statement is lost:
  `D0; A:=B; A:=B` keeps one `COPY SB DA` (Y208), `GO; A:=B` loses `A:=B` (Y211), `GO` at the end of a line
  loses the next line (Y210, Y215), `D0;` + line break loses nothing (Y221).
- After `ILL. DISP` the compiler is inside the DISP: a declaration is read, `PSID` ends it, any other statement
  is `ILL. STATEMENT` and ends it (Y71, Y72, Y213, Y214, Y223..Y227; U16).
- A `FI` or `ELSE` on an open `DO` pops only the `DO` (Y237..Y240).
- Not understood, left open: the line numbers of messages under `@ICR` after MAC lines (Y276), `***** TOO LONG
  INPUT LINE` and `BUFFER FULL` in U06, the `*"..."` data lines of U31, the nesting after a failed `WHILE` in U23.
- The oracle once timed out with no text for `IF V=NOTDEF GO FAR SW` with `SW:` defined later (Y264, twice), for
  `CALL S; IF A=0 GO V` inside `SUBR S` (Y278, Y279), and once each for Y223, Y235, Y261, Y275, Y283. Run again on
  2026-10-15 with a 300 s limit, Y264, Y278 and Y279 finish (ILL. ELEM -NOTDE-, ILL. OPERATION -GO-) and are equal
  with ours: the compiler does not hang, the earlier runs failed in the oracle. They are in the probe set now.

## Measured 2026-10-14 (probes K01-K14, K25-K31, D01, Z01-Z05)

- `DISP NAME=value` is accepted: the value is the displacement, the name makes no MAC line (D01).
- A SYMBOL after the period in a chain (`X.XRSA`, `X.XRSA.D1`) is `ERROR IN EXPR. -NAME-`; only a DISP name is a field (K01, K11, K12, K14; DISP name K13). The earlier claim that a SYMBOL is accepted (unit U21) is wrong as measured here; the unit data was not at hand to re-check U21.
- `T:=L+1=:"LRSA"` with LRSA a SYMBOL: `ILL. OPERATION -LRSA-` (K08).
- **The source file name matters.** A global SYMBOL whose name is also a part of the source file name (the oracle names the file after the probe, for example `K24-SYM-XRSA-20` with `SYMBOL XRSA`) gives `ERROR IN DECL -NAME-` and no MAC line for the SYMBOL. The same text under a file name without that part compiles clean (K26-K31 against N5-ABCD, same source). Probe names must not contain a SYMBOL name. Cause not found; it is probably the file name entered into the symbol table.
- A SYMBOL as the head of a chain (`DFOPP.XRSA`) goes into X first, as a constant goes into X (`SAX` for -128..127,
  else `LDX` of a literal), then the names after the periods, which must be DISP names (K10, Y609..Y615).
- A quote whose text starts with `*` is ERROR IN DATA EXPR with the last name read: a name in the quote before an `=`
  first, else the last name of the statement; nothing after it is lost. A quote that is not closed stops at `=`:
  ILL. ELEM with the name before it, and the rest of the line is read (Z04, Y616..Y622).
- Open: see tests/npl/probes/OPEN.
