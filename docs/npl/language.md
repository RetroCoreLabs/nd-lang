# NPL (NORD PL) - the language, construct by construct

Written 2026-10-12 for the NPL compiler plan (`plan.md`). Every row names where it comes from:

- **M x.y** - the real manual, `ND-60.047.03 NORD PL User's Guide.md` in the NDInsight repository
  (`Reference-Manuals/`), section x.y. It describes the 1974 compiler for the NORD-1 and NORD-10.
- **S** - the real SINTRAN III sources in the NDInsight repository, `SINTRAN/NPL-SOURCE/NPL/`
  (45 files, 52 946 lines, the s3vs-4 generation listing, with an octal address column) and
  `SINTRAN/NPL-SOURCE-2/NPL-CLEAN/` (25 files, 23 973 lines, version J of 1985, column removed).
  A count "S n/m" is the number of lines that hold the word in the first set / the second set
  (`grep -c`, so a line with two uses counts once; a word inside a comment counts too).
- **B** - the real compiler binary `NPL-1896D.BPUN` (in the NDInsight repository under
  `SINTRAN/XMSG/`, md5 54bf7acd...), read in Ghidra on 2026-10-12: its banner is
  `NORD PL NOVEMBER 1979`, its message texts and its mnemonic table are listed in section 9.
- **R** - a run of that compiler on 2026-10-12 under nd100x on a private copy of the pack the
  ND-100 oracle boots (where NPL is dumped reentrant, segment 110B): `@NPL`, `@DEV 1,1,1`, a few
  statements. The whole transcript is in `plan.md` section 2.
- **G** - the NDInsight page `Developer/Languages/System/NPL-DEVELOPER-GUIDE.md` (3064 lines).
  It is NOT a primary source: see section 10 for what it says that the manual and the sources
  contradict.

Status words: **documented** (the manual gives the rule and an example; the manual's own examples and
its MAC text are not copied here, look them up by section), **partly** (the manual
names it but a rule is missing or the sources use it differently), **not documented** (seen in
the sources or in the binary only). "Probe" means: settle it with a probe on the real compiler
before building it.

## 1. Lexical elements

| Element | Rule | Status | Source |
|---|---|---|---|
| Identifier | Letters and digits; only the FIRST 5 characters count, the rest is comment; at least one of the first 5 must be a letter, not necessarily the first (`1A`, `5MONICO`, `3MONCO` are names) | documented | M 2.1.1; S: `5MONICO`, `9ERRA` |
| Reserved words | Appendix A.2 of the manual: registers `A X T B L D P AD TAD K Z Q O C M`; `INTEGER DOUBLE REAL TRIPLE ARRAY POINTER SYMBOL DATA BASE ESAB DISP PSID SUBR RBUS GO CALL IF THEN ELSE FI AND OR FOR STEP TO DO OD WHILE EXIT EXITA FAR XOR BONE BZERO SHZ SH SHR SHL GOSW MIN BIT NBIT` | documented | M A.2 |
| Zero register | A bare `0` is the zero register, not a constant: `0=:T` is `COPY ... DT`, `0=:VAR` is `STZ VAR`. The constant zero is written `"0"` | documented | M 3.2.2 |
| Numbers | Octal mode at start; `@DEC` makes digit strings decimal except after `&` (octal); `@OCT` back. Floating numbers as in MAC but `#` for the exponent and a leading digit | documented | M 2.1.2.1, 7.1 |
| Character constants | `##A` one character right adjusted; `#AB` two characters packed; MAC syntax | documented | M 2.1.2.2; S: `##'`, `#35`, `#DD` |
| Strings | `'ABCD'` as in MAC; the closing quote is PART of the string | documented | M 2.1.2.2 |
| Comment | `%` to end of line | documented | M 2.4 |
| Statement end | `;` or carriage return; `@ICR` makes the carriage return a blank (declarations over several lines), `@CR` restores it. The sources write `@ICR;` and `@CR;` with a semicolon | documented | M 2.4, 7.1; S 68/18 `@ICR` |
| Inline MAC line | A statement starting with `*`: the rest of the line goes to the object stream without the `*` and without any check. 2 813 such lines in the first source set, 850 in the second | documented | M 2.4, 7.3; S |
| Command | A statement starting with `@` (the manual prints a circled alpha) | documented | M 2.4, 7.1 |
| Quoted expression | `"..."` : reference one level less indirect (section 5) | documented | M 3.2.2 |
| X-chain | `.` between names: X-relative addressing (section 6) | documented | M 3.2.4 |
| `?` | Delayed allocation: `INTEGER ARRAY TABLE=?` now, `INTEGER ARRAY TABLE(1000)` later | documented | M 3.1.1; S 62 uses of `=?` in set two |

## 2. Data types and declarations (M 3.1.1)

| Construct | Form | Status |
|---|---|---|
| INTEGER | `INTEGER A, B:=3, C=A` | documented; **R: the 1979 compiler writes `VAR=*;0` for a local `INTEGER VAR`**, not `VAR,0` - probe every form |
| DOUBLE | 2 words | documented |
| TRIPLE | 3 words | documented |
| REAL | = TRIPLE with 48-bit floats, = DOUBLE with 32-bit (`@FLO32`, `@FLO48`) | documented; S uses REAL 5 times |
| `:=` in a declaration | initial value, a data expression or a list `(a, b, c)` or a string | documented |
| `=` in a declaration | same address as another variable (alias), any type | documented; S: `DOUBLE BD5TUSE=B5TU1` |
| ARRAY | `INTEGER ARRAY A(12)`; elements of DOUBLE/TRIPLE arrays are addressed by WORD index (`ARR(3)` is the second triple) | documented |
| ARRAY with a list | `INTEGER ARRAY PARLIST:=(LOGNO, AREA, "100", "15")` - a quoted element becomes a MAC literal `(100` | documented |
| ARRAY with `(0)` then DATA | `INTEGER ARRAY BCONST(0)` after `DATA(...)` names data already laid out | documented by example (M 3.3 exercises); S: `DATA(10000,1000,100,10,1); INTEGER ARRAY BCONST(0)` |
| POINTER | `INTEGER POINTER P:=VAR`; one word whatever it points at; `ARRAY POINTER` too; no pointer arrays | documented |
| DATA | `DATA (44, SY, 5)` - words without a name | documented; S 968 lines |
| SYMBOL | `SYMBOL S0, S1=S0+1, CHA=##A, CHB` - compile-time constants; the first without a value is 0, each later one is the previous plus 1; a value may be -200B..177B, a character, or a data expression | documented; S 582 lines |
| BASE / ESAB | `BASE BA ... ESAB`: static variables addressed B-relative; `BA` becomes `BA=*+200` and a variable `K` is `K-BA,B` | documented; S 40 BASE but 1 ESAB (!) - **probe: how BASE ends in the 1979 compiler** |
| DISP / PSID | `DISP -200 ... PSID` or `DISP DV=10 ... PSID`: names that are displacements only, no memory; PSID advances the field name; no initial values | documented; S 191/126 |
| Global / local / base / disp | Where a variable is declared decides its addressing: outside SUBR = indirect P-relative `LDA I (K`; inside SUBR = direct `LDA K`; in BASE/DISP = `,B`. A global pointer can only be loaded, not followed (no double indirect) | documented; the table M 3.1 (Table 3.1) is damaged in the OCR - take each cell from a probe |
| Label | `NAME: statement`; only inside SUBR; entry points are those named in SUBR, local labels die at RBUS | documented; **R: `SU1=*`** was written for an entry label (the manual shows `MUL,`) |
| SUBR / RBUS | `SUBR E1, E2 ... RBUS`; one level only; RBUS writes `)FILL` and `)KILL` of the locals | documented; **R: this run wrote `)FILL` and no `)KILL`** - probe when `)KILL` is written |
| Program structure | Executable statements only inside a SUBR; the first entry of the "main" SUBR is the start | documented |
| MODULE, ENDMODULE, EXPORT, IMPORT | Not in the manual, not in the sources, but the binary holds the messages `TOO DEEP MODULE NESTING`, `ILL. ENDMODULE`, `IMPORTED NOT EXPORTED`, `NOT EXPORTABLE`, `EXPORTED NOT DECLARED`, `NOT DEFINED` | B |

## 3. Data expressions (compile time, M 2.3)

Operands: constants, symbols, names (their ADDRESS). Operators `+ - *` and `\` (byte separation:
`1\1` is 401B). Strictly left to right, all the same priority; after a label or a variable only
`+` and `-`. Used in declarations, in CALL parameter lists, and inside `"..."` in statements.
No indexed names inside. Status: documented. S writes `"WNDBF+WNDBF+174000"`, `"ITB10"-"PITEX"`,
`"RSTA5-LCON5"`.

## 4. Executable statements (M 3.2)

The model: a statement is a chain of operations on ONE primary register, left to right, no
priority. One statement may chain loads, stores, a swap, arithmetic, shifts and bit operations on
the same register (M 2.4 has such a statement with its MAC text).

| Operator | Meaning | Restrictions the manual states | Status |
|---|---|---|---|
| `:=` | load | any register but 0; a one-bit register (K Z Q O C M) takes only 1, `"0"`, `"1"` or a symbol equal to 1; B takes -200B..177B | documented |
| `=:` | store | any register but the one-bit ones; register to register is `COPY` | documented |
| `:=:` | swap | 16-bit registers only, `SWAP` | documented |
| `+` `-` | add, subtract | integer and real; with D L P as primary the operand must be a register; with B T X the operand a register, constant or quoted expression in -200B..177B (`AAX`); A takes a variable (`ADD`/`SUB`), a constant (`AAA`) or a register (`RADD`/`RSUB`) | documented; **S writes `P+1; EXIT` (a constant with P) - contradicts the manual, probe** |
| `*` | multiply | constants, symbols, integer and real variables; `MPY`/`FMU`; not registers | documented |
| `/` | divide | reals only, `FDV` | documented |
| `SHZ SH SHR SHL` | shifts: zero fill, arithmetic, rotate, link | A D T AD; count a constant, symbol or quoted expression; negative = right | documented; S 594 SHZ, 312 SH, 51 SHR, 0 SHL |
| `/\` `\/` `XOR` | and, or, exclusive or | register with register `RAND RORA REXO`; A with a variable, constant or quoted expression `AND`/`ORA` | documented; S 2 XOR |
| `-,` `-` (unary) | one's / two's complement | the OCR prints both as a dash; the MAC text is `COPY DA SA CM1` / `CM2` | partly (the written form is unreadable in the OCR) - probe |
| `BONE n` `BZERO n` | set / clear bit n | any 16-bit register; `BSET ONE n0 DA` | documented; S 475/315 |
| `MIN var` | memory increment, skip if zero | integer variable | documented; S 953 |
| `GOSW L1, L2` | computed jump: `RADD SA DP` then one `JMP` per label; `FAR` before a label gives `JMP I (L` | documented; S 47 |
| A statement starting with a constant, symbol or variable | the primary is A, AD or TAD by the type; the first operation is a load (`IX+IY=:IZ`) | documented |
| A statement starting with a register | that register is the primary throughout | documented |
| A constant alone as a statement | `10;` loads A | documented by example; S: `10;   T:=HDEV+LCON5` |

## 5. Quoted names and expressions (M 3.2.2)

`"V"` for a variable is its address (`LDA (V`), `"P"` for a pointer is the pointer's own word
(`LDA P` where `P` alone is `LDA I P`), a quoted constant is the constant. A whole data
expression may stand inside: `"PNT1-V1+5"` is `LDA (PNT1-V1+5`. `"0"` is the constant 0.
Status: documented. The MAC literal marker `(` has no closing mark (MAC manual ND-60.096.01,
section ")FILL (and literals)"); where this manual's OCR shows `(M1)` the `)` is noise.

## 6. Arrays and X-relative chains (M 3.2.3, 3.2.4)

- `ARR(expr)`: the index goes to X, then `LDA ARR,X` (`LDA I (ARR,X` for a global). The index may
  be a register, an integer, a pointer, a symbol, a constant, or a quoted expression; no
  operators without quotes; no bounds check. The same through an ARRAY POINTER.
- `X.D1`, `A.NEXT.D3`, `START.EL1.VAL`: the thing before the first period is loaded into X,
  every name between periods is `LDX name,X`, the last one `LDA name,X`. Only BASE or DISP names
  after a period; integer pointers only before the first; a register only before the first; no
  indexed names in a chain; DOUBLE and REAL only last. S: `X.PSTAT/\5CLRUNSTATUS+5ACTIVE=:X.PSTAT`,
  `X:="N500DF".X500DF`, `L.ID=:B`.

Status: documented.

## 7. Control statements (M 3.2.5)

| Statement | Form and MAC text | Status |
|---|---|---|
| GO | `GO label` = `JMP label`; `GO pointer` = `JMP I pointer`; `GO FAR label` = `JMP I (label`; an undefined name is taken as an external entry (`JMP I (ENTX`) | documented; S 4 307 GO, 1 474 FAR |
| CALL | `CALL entry` = `JPL I (entry`; `CALL pointer` = `JPL I pointer`; `CALL S (p1, p2)` lays the parameter addresses out after the JPL; an undefined name is assumed to be a later entry | documented; S 4 313 |
| EXIT / EXITA | `EXIT` / `EXIT AD1` | documented; S 1 163 / 181 |
| IF | `IF cond [AND|OR cond]... THEN stmts [ELSE stmts] FI`; conditions left to right with short cuts; `IF cond GO label` is `IF cond THEN GO label FI` | documented; S 5 277 IF |
| Relation | `expr1 rel expr2`; expr1 goes to A (AD, TAD by type), expr2 to T; an empty side keeps the register (`IF VAR1=4 OR =6 OR =7`); `rel`: `> < = >= <= ><` and `>> << >>= <<=` (absolute, by subtraction and carry); a real may only be compared with 0 | documented; S 262 `>>`, 284 `<<` |
| Bit test | `IF K THEN`, `IF M NBIT THEN`, `IF T BIT 7 THEN`, `IF NBIT 1 THEN` (A) | documented; S 918 BIT, 332 NBIT |
| FOR | `FOR ctrl [STEP n] TO limit DO stmts OD`; the control is a register or an integer variable (then A is reloaded at the end of each round); the limit is evaluated before EVERY round into T; `FOR VAR DO...OD` = `MIN VAR; JMP` (test at the end); `FOR X:=-5 DO...OD` = `JNC` loop | documented; S 1 344 FOR, 32 STEP |
| DO ... OD | plain loop with `JMP` back; left by IF, GOSW or WHILE | documented |
| WHILE | `DO ... WHILE conds ... OD`, anywhere inside a DO; false = jump past the nearest OD | documented; S 509 |
| `UNTIL` | does not exist (the guide invents it; S has it only inside comments) | not a construct | G |

## 8. Commands (M 7.1 to 7.3) and conditional compiling

| Command | Meaning | Status | S (set 1 / set 2) |
|---|---|---|---|
| `@DEV in, list, obj` | devices or files; symbolic names; a missing field keeps the old one; `@DEV 1` returns to the terminal; new files in double quotes | documented | 74 / 26 |
| `@EOF` | end: writes `)LINE` to the object stream, prints the error count, leaves | documented, **R confirms** | 0 / 6 |
| `@ICR` `@CR` | carriage return is a blank / ends a statement | documented | 68+64 / 18+18 |
| `@OCT` `@DEC` | number base | documented | 3+3 / 1 |
| `@CLEAR` | clear the symbol table | documented | 2 / 0 |
| `@MODE i, o` | communication devices | documented | 0 |
| `@XREF` | line numbers and a cross-reference list on the listing | documented | 0 |
| `@FLO32` `@FLO48` | floating point format (the compiler sets it from the hardware) | documented | 0 |
| `@MAC` ... `@` | raw MAC text until a line with `@` | documented | 15 / 3 |
| `@LIB expr` ... `@ELIB` | compile the text up to the matching `@ELIB` only when the expression is true. Measured on NPL-1896D (`docs/measurements/npl-lib-blocks-2026-12-20.md`): a name is true while it is in the symbol table and not defined yet (`CALL ZZ`, `GO LL`, a name in the `SUBR` list), or after `@STLIB`; false when never met, after `@NSLIB`, and once it is defined (label, `INTEGER`), also after `@STLIB`. `-,` is NOT of the value so far; `/\` `\/` strictly left to right. A bare `-` or `,` (`XX-`, `XX,`, `XX,YY`), a leading minus, two names, or an operator with nothing after it is `ILL. CONDITION`: that `@LIB` opens no level and skips nothing, and when the fault is at the line end the next statement is lost. `@LIB` nests, inside true and inside skipped text alike; a new `@LIB` does NOT end the open one; `@ELIB` ends the innermost level; a surplus `@ELIB` does nothing; the end of the file inside skipped text is `END OF FILE`, inside true text nothing | measured |
| `@STLIB sym` `@NSLIB sym` | set / reset a flag by hand | documented | 0 |
| `@IF`, `@ELSE`, `@ENDIF`, `@REF` | do not exist (the guide invents them; 0 uses in the sources) | not a construct | G |

Real-time programs and BRF (M 4, 6, Appendix D): nothing of the language; the MAC commands
`)9BEG )9END )9ENT )9EXT )9RT )9EOF )9ASF )9ADS` are written as `*` lines, and `)9SLPL` to MAC
gives a source listing with addresses.

## 9. What the binary and the run show (B, R)

Messages the manual lists (M 8.5.1): `ill. base`, `buffer full`, `in command`, `in compiler`,
`ill. condition`, `in data expression`, `in decl.`, `ill. disp.`, `ill. elem.`, `in elem.`,
`in else/fi`, `ill. else/fi/od`, `in expr.`, `in for`, `in if`, `in I/O`, `no FI/OD`, `no (`,
`ill. operation`, `in output`, `in relation`, `Ill. statement`, `in subr.`, `table destroyed`,
`table full`, `too complex`, `undefined`.

Pieces found in the binary (ram:5914 to 592d): ` ERROR'`, `, '`, ` IN '`, `, ILL. '`, `, TABLE '`,
` IN COMPILER '`; subjects found: `STATEMENT`, `DOUBLE DEFINED`, `DOUBLE DEF`, `DECL`, `NO )`,
`DATA EXPR `, `ELEM`, `ELSE/FI/OD`, `WHILE`, `TOO COMPLEX`, `RELATION`, `COMMAND`,
`MISSING CONTROL TERMINATION`, and the MODULE family of section 2. End texts:
`- END OF COMPILATION`, ` ERRORS DETECTED`, `)LINE`. The measured format (R):

```
2 ERROR, ILL. STATEMENT                 before any label: the line count
SU1+0 ERROR, ILL. OPERATION  -VAR-      after a label: label, lines after it, the element
```

The mnemonic table at ram:6a28 (one code byte, then the text with a trailing blank): `LDA LDT
LDX STZ STA STT STX MIN ADD SUB AND ORA MPY JMP JPL JAP JAN JAZ JAF JXN JXZ JNC LDD FAD FSB FMU
FDV STD LDF STF FAD FSB FMU FDV`, `ONE ZRO` (three pairs), `K Z Q O C M`, `GRE EQL UEQ LST MGRE
MLST`, `SHA SHT SHD SAD`, `ZIN ROT LIN`, `COPY COPY SWAP RADD RSUB RAND RORA REXO`, `AD1 ADC
CM1 CM2`, and the text `BSET BCM 170 DT'BSET`. This is the whole vocabulary the compiler writes
by itself; everything else in an object file comes from `*` lines and `@MAC` blocks.

Measured text of the run (R), object and listing both on the terminal:

```
SU1: A:=VAR+3=:T   ->  "              SU1=*"  then  SU1+0 ERROR, ILL. OPERATION  -VAR-
INTEGER VAR        ->  "VAR=*;0"
EXIT               ->  "EXIT"
RBUS               ->  ")FILL"
@EOF               ->  "- END OF COMPILATION" "3 ERRORS DETECTED" ")LINE"
```

`A:=5` and `SUBR SU1` typed before any SUBR gave `ERROR, ILL. STATEMENT` (the second one is not
understood: a SUBR after an error, or a SUBR in terminal mode - probe).

Second run (R2, the same day; `SUBR S1` as the first line went through):

```
INTEGER V                ->  V=*;0
S1: IF A=0 THEN EXIT FI  ->  "              S1=*"  "JAF           ,0001"  "EXIT"  "              ,0001=*"
A SHR 2                  ->  "SHA   ROT     2"
MIN V                    ->  "MIN           V"
A XOR T                  ->  "REXO  ST  DA"
X:=5                     ->  "SAX           5"
A:=,IF                   ->  S1+4 IN S1 ERROR, ILL. OPERATION  -A-
EXIT                     ->  "EXIT"
RBUS                     ->  ")FILL"  ")KILL V"  ")KILL ,0001"
@EOF                     ->  "- END OF COMPILATION"  "1 ERRORS DETECTED"  ")LINE"
```

What this fixes: the compiler's own labels are `,0001`, `,0002`, ... (a comma and four digits -
a name no source can write, and MAC accepts it), and they are killed at RBUS; `)KILL` is
written ONCE PER NAME, not as one line with all names as the manual shows; the compare with
zero is one conditional jump (`JAF`) round the THEN part; a register shift is the `SHA` family
with the ND type word (`ROT`); the full error line is `LABEL+n IN SUBR ERROR, ...` once a SUBR
is open. Column layout as the terminal showed it: the operand field starts at column 15 for
memory and argument instructions; register operations have their pieces two blanks apart. The
binary explains the columns: each output line is built as a 64-word character image with the
pieces at fixed positions (mnemonic at 0, `,X` at 4, ` I` or the shift type at 6, the register
fields at 8, ` (` at 12, the operand at 14; `compiler-internals.md` section 5e), so the file
holds blanks, not tabs. Whether trailing blanks are written is the one thing the first
file-mode probe must still look at in the bytes of `NAME:MAC`.

The reserved words themselves were read out of the binary's predefined symbol table
(`compiler-internals.md` section 5): they are the manual's list with the five-character cut
(`INTEG`, `DOUBL`, `TRIPL`, `POINT`, `SYMBO`), registers and operators with their codes
(MIN among them, as `,MIN`), and no MODULE words. Names are kept as five 6-bit characters (`char AND 3FH`) in
two words, which IS the "first five characters" rule.

## 10. Where the guide (G) contradicts the manual and the sources

Do not take these from the guide:

| Guide says | Manual and sources say |
|---|---|
| `@ICR` = "Initialize Code Region", `@CR` = "Close Region" | ignore / honour carriage return (M 7.1) |
| `@IF sym` / `@ELSE` / `@ENDIF` | the conditional commands are `@LIB expr` / `@ELIB` / `@STLIB` / `@NSLIB` (M 7.2); 0 uses of `@IF` in 76 900 source lines |
| `@REF SUBR MONITOR @` declares externals | no such command; an undefined name in CALL or GO is an external entry (M 3.2.5.1, 3.2.5.2) |
| `FOR I:=0, I+1 UNTIL 10 DO` | `FOR I:=0 TO 10 DO` (M 3.2.5.5); UNTIL is not a word |
| `*MONITOR 43`, `@NPL HELLO:NPL`, "PASS 1 COMPLETE", "NPL COMPILER VERSION 3.5", `@MAC HELLO:MAC`, BINDER | invented; the real session is `@NPL`, banner `NORD PL NOVEMBER 1979`, then `@DEV in,list,obj` (M 8.2, R) |
| `DO WHILE X<<D` reads as "less than" | `<<` is ABSOLUTE less (M 3.2.5.4) |
| `A:=\`377` octal with a back tick | `&377` (M 2.1.2.1) |
| Chapter 14 "patterns" with `@LMCAL=*`, `*SAVEX`, `WAITING_BIT`, `DO I:=0 TO 10` | written in a mix of NPL and invention; identifiers with `_` do not exist in NPL (letters and digits only, M 2.1.1) |

The guide's chapters 2 to 9 follow the manual and are usable as a reading aid; its chapters 10,
12 and 14 are not.

## 11. Open points to settle by probes (each is a line of `plan.md` phase 1 or 2)

1. The exact text the 1979 compiler writes for every declaration form (`VAR=*;0` was seen; the
   manual's `VAR,0` was not).
2. When `)KILL` is written at RBUS, and with which names.
3. The number format in the written text (the manual's examples are octal; `@DEC` input).
4. `P+1` and other register-plus-constant forms the sources use against the manual's rule.
5. (settled 2026-12-20, see section 8 and `docs/measurements/npl-lib-blocks-2026-12-20.md`) The version J
   listings (2026-12-21, `docs/measurements/npl-j17-listing-build-2026-12-21.md`): the address column is MAC's
   `)9SLPL` location counter, from ONE NPL compile. That compile included every `@LIB` region: `CXCPU` and
   `CXCPU-,` both, and `@LIB FALSE` in s3vs-4. The 1985 build's symbol table holds labels from both kinds of
   region, and labels jump across the region borders inside one SUBR. Pasted-together compiles, a change of
   state, and a different source are all ruled out. Still open: which NPL version or setting ND used. Its
   `@LIB` rule is not NPL-1896D's; finding that version and probing it would settle it.
   Searched 2026-12-21 (same page, section "Other NPL versions"): the ND floppy archive and the disc images
   hold no NPL version but 1896D. The only separate binary, the 1986 `NPL-1896D:PROG` of a SINTRAN M pack,
   gives the same text and listing as the oracle's NPL on LX23, LX24 and JA01-JA04. So the version that
   compiled the J objects is not available to probe; this point stays open.
6. BASE without ESAB (40 BASE, 1 ESAB in set one).
7. MODULE / IMPORT / EXPORT: syntax unknown, messages exist.
8. The unary complement operators' written form (the OCR shows a dash for both).
9. Whether names longer than 5 characters are cut in the written MAC text (MAC itself keys on
   the LAST five characters, MAC manual 3.2.1.3: `K12345` and `L12345` are one symbol).
10. Which column the written text starts in (14 blanks were seen before `SU1=*`, none before
    `VAR=*;0` and `EXIT`), and whether that depends on the listing sharing the device.
