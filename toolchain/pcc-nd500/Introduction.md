# Inside the PCC-ND500 compiler

This document walks through the ND-500 C compiler in this repository: which program does
what, which source file holds which part, what passes between the passes, and what the
generated assembly looks like. Every file, function and value named here exists in the
source tree; paths are relative to the repository root.

For building and command-line use see [README.md](README.md); the debug flags of cc1
and cc2 are under "Compiler debug flags" there.

## The programs

`nd500-cc` (`src/compiler/driver/cc.c`) runs four programs for each `.c` file, then the
linker once:

| Step | Program | Source | Input | Output |
|---|---|---|---|---|
| 0 | `nd500-cpp` | `src/compiler/preprocessor/` | `prog.c` | preprocessed C (temporary file) |
| 1 | `nd500-cc1` | `src/compiler/cc1/` | preprocessed C | intermediate code (temporary file) |
| 2 | `nd500-cc2` | `src/compiler/cc2/` | intermediate code | ND-500 assembly (`prog.s` with `-S` or `-d`, otherwise temporary) |
| 3 | `nd500-as` | `src/nd500-as/` | assembly | `prog.o` |
| 4 | `nd500-ld` | `src/nd500-ld/` | object files | executable |

The temporary files are named `/tmp/c680a`, `/tmp/c681a`, ... (`cc.c`, after the option
loop; the last letter is stepped until the name is unused). `-d` keeps the intermediate code as `prog.i`; `-d1` stops
after pass 1.

```mermaid
graph LR
    C[prog.c] --> P[nd500-cpp]
    P --> F[nd500-cc1]
    F -->|intermediate code| B[nd500-cc2]
    B --> S[prog.s]
    S --> A[nd500-as]
    A --> O[prog.o]
    O --> L[nd500-ld]
    L --> X[executable]

    style C fill:#E3F2FD,stroke:#0D47A1,color:#000
    style P fill:#E0F7FA,stroke:#00838F,color:#000
    style F fill:#E0F7FA,stroke:#00838F,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style S fill:#FFF3E0,stroke:#E65100,color:#000
    style A fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style O fill:#FFF3E0,stroke:#E65100,color:#000
    style L fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style X fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Pass 0: preprocessor

| File | Role |
|---|---|
| `src/compiler/preprocessor/cpp.c` | Directive handling, macro expansion, option parsing |
| `src/compiler/preprocessor/cpy.y` | Yacc grammar for `#if` expressions |
| `src/compiler/preprocessor/yylex.c` | Lexer for `#if` expressions |

The driver passes on `-D`, `-U`, `-I`, `-C`, `-E`, `-P`, `-V` and anything given with
`-Wp,...`.

## Pass 1: front end

Pass 1 parses C, builds expression trees and writes intermediate code. The file
descriptions below come from the files' own header comments.

| File | Role | Functions worth knowing |
|---|---|---|
| `cgram.y` | Yacc grammar for C; turned into `cgram.c` at build time | |
| `scan.c` | Lexer and pass-1 option parsing | `mainp1()`, `yylex()`, `lxres()` (reserved words) |
| `pftn.c` | Declarations, symbol table, struct layout, initializers | `defid()`, `dclstruct()`, `tymerge()`, `lookup()` |
| `trees.c` | Tree building, type conversion, constant folding, tree output | `buildtree()`, `conval()`, `convert()`, `prtree()` |
| `optim.c` | Tree simplification | `optim()` |
| `code.c` | Intermediate-code output and assembler directives; `main()` | `iccode()`, `icnumcode()`, `bfcode()`, `efcode()`, `genswitch()` |
| `local.c` | ND-500 specific pass-1 code | `clocal()`, `ecode()`, `exname()` |
| `stab.c` | DBX `.stabs`/`.stabn` debug output, switched on by `-Xg` (`gdebug`) | |
| `xdefs.c` | Pass-1 global variables | |
| `temp.c` | Temporary file names | `maketemp()` |

All in `src/compiler/cc1/`. `V_pcc1.c` holds the version string (`pcc1 Version: 3.1`,
88/08/24).

## The intermediate code

Pass 1 writes plain text. The first character of each line tells pass 2 what follows
(`src/compiler/common/manifest.h:343-355`, dispatch in `src/compiler/cc2/reader.c`
`mainp2()`):

| First character | Meaning |
|---|---|
| `&` | An IC code: `&<number>` then tab-separated arguments (`code.c` `iccode()` and related). The numbers are in `src/compiler/common/iccode.h`, for example `ICTEXT` 2, `ICDATA` 3, `ICFBEG` 13, `ICFEND` 14, `ICGLOBL` 24, `ICSTABS` 56. Pass 2 handles them in `src/compiler/cc2/rdic.c`. |
| `.` | An expression: line number and file name, followed by the tree (`local.c` `ecode()`). |
| `[` | Start of a block: function number, auto offset, register count. |
| `]` | End of a block. |
| `)` | Copied to the output unchanged (pass 2 warns "use of assembler in source code"). |

An expression tree is written in prefix order, one node per line, by `prtree()` in
`src/compiler/cc1/trees.c`: the operator number, then for leaf nodes the constant value,
then the register/symbol field, then the type in octal, then the external name for
`NAME` and `ICON` nodes or the structure size and alignment for structure operators.

Operator and type numbers come from `src/compiler/common/manifest.h`, for example:

| Name | Value | | Name | Value |
|---|---|---|---|---|
| `NAME` | 2 | | `CHAR` | 2 |
| `ICON` | 4 | | `SHORT` | 3 |
| `PLUS` | 6 | | `INT` | 4 |
| `MINUS` | 8 | | `LONG` | 5 |
| `MUL` | 11 | | `FLOAT` | 6 |
| `ASSIGN` | 58 | | `DOUBLE` | 7 |
| `DIV` | 60 | | `STRTY` | 8 |
| `CALL` | 70 | | `UNIONTY` | 9 |
| `REG` | 94 | | `PTR` | 020 |
| `OREG` | 95 | | `FTN` | 040 |
| | | | `ARY` | 060 |

A type word holds a basic type in the low 4 bits (`BTMASK` 017) with pointer, function
and array modifiers stacked above it, 2 bits each (`TSHIFT` 2, `TMASK` 060).

## Pass 2: code generator

| File | Role | Functions worth knowing |
|---|---|---|
| `reader.c` | Main loop, options, reads trees, drives code generation | `mainp2()`, `p2init()`, `eread()`, `delay()`, `codgen()`, `order()`, `store()`, `cbranch()` |
| `rdic.c` | Reads and acts on `&` IC codes | `rdic()` |
| `match.c` | Matches subtrees against templates and expands them | `match()`, `expand()`, `tshape()`, `ttype()` |
| `table.c` | The ND-500 instruction templates | `table[]` |
| `order.c` | Machine-dependent code generation strategy, Sethi-Ullman numbers | `sucomp()`, `rallo()`, `setasg()`, `setbin()`, `offstar()` |
| `allo.c` | Register and temporary allocation | `allo()`, `reclaim()`, `rfree()`, `rbusy()` |
| `local2.c` | Pass-2 service routines, register names, template Z-codes | `zzzcode()`, `adrput()`, `rnames[]` |

All in `src/compiler/cc2/`. `V_pcc2.c` holds the version string (`pcc2 Version: 3.4`,
88/08/24).

### Registers

From `src/compiler/common/mac2defs.h` and `rnames[]` in `local2.c`:

| Compiler number | Name in mac2defs.h | Assembly name | Use |
|---|---|---|---|
| 0 | `R1` | `r1` | scratch |
| 1 | `R2` | `r2` | scratch |
| 2 | `R3` | `r3` | register variable (`NOREGVARS` is defined in `macdefs.h`) |
| 3 | `R4` | `r4` | register variable (`NOREGVARS` is defined in `macdefs.h`) |
| 4 | `FP` | `b` | frame pointer, also `STKREG` and `ARGREG` in `macdefs.h` |
| 5 | `RR` | `r` | record pointer |

In the output, a register used as a value is written with its operand type, for example
`w1` (register 1 as a 32-bit word) or `by1`; a register used as a base is written `r1.0`
or `b.20` (base plus byte offset).

### Sizes

From `src/compiler/common/macdefs.h`: `SZCHAR` 8, `SZSHORT` 16, `SZINT` 32, `SZLONG` 32,
`SZPOINT` 32, `SZFLOAT` 32, `SZDOUBLE` 64 bits. Every alignment (`ALINT`, `ALPOINT`,
`ALSTRUCT`, `ALSTACK` and so on) is 8 bits, so nothing is padded. `ARGINIT` is 160 bits:
the first argument is at byte 20 from `b` (the comment names the words before it: PREVB,
RA, SP, AUX, N). `NARGOFFS` is 16.

### Templates

Each entry of `table[]` in `src/compiler/cc2/table.c` has this layout (from the file's
header comment and `struct optab` in `src/compiler/common/mfile2.h`):

```
<node>, <cookie>,
    <left shape>,  <left type>,
    <right shape>, <right type>,
        <needs>, <reclaim>,
        <output string>
```

- node: the operator (`PLUS`, `ASG MINUS`, ...), or a group such as `OPSIMP`
  (`+ - & | ^`).
- cookie: what the caller wants, from `mfile2.h`: `FOREFF` 01 (side effect only),
  `INAREG` 02, `INTAREG` 04 (scratch register), `INBREG` 010, `INTBREG` 020, `FORCC` 040
  (condition codes), `INTEMP` 010000, `FORARG` 020000.
- shapes: `SAREG`, `STAREG`, `SNAME`, `SCON`, `SOREG`, `SONE` (the constant 1), and
  `AWD` = `SNAME | SOREG | SCON | STARNM | STARREG` (defined at the top of `table.c`).
- needs: registers to allocate, for example `NAREG`.
- reclaim: where the result is, for example `RLEFT`, `RESC1`, `RESCC`.
- output string: assembly text with expand codes. Capital letters are codes: `A` address
  of, `C` constant, `F` delete the line when only the side effect is wanted, `Z` a
  Z-code handled by `zzzcode()` in `local2.c`. The full list is in the header comment of
  `table.c`. The trailing `#p2`-style comment is the template's own tag and appears in
  the generated assembly.

A real template, `table.c` near line 785:

```c
ASG MINUS,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	ANYFIXED,
	SONE,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL decr AL\t#p2\n",
```

`ZL` prints the type of the left operand and `AL` its address. For `--j` with `j` an
`int` at offset 100 from `b`, this produces the line `w decr b.100	#p2` seen in the example
below.

## Example: `examples/04-c-math/math.c`

Source (first function):

```c
int add(a, b)
int a;
int b;
{
    return a + b;
}
```

Output, from `examples/04-c-math/math.s`:

```
# pcc2 : Version: 3.4
	.data
LL0:
	.text
_add:
	ents	$LFU1
	w move $8,b.16	#k1
	w1 := b.20	#q9
	w1 + b.24	#q9
	go	L12
L12:
	ret
	.set LFU1, 28
```

What can be read from it:

- External names get a leading underscore (`_add`).
- `ents $LFU1` enters the function; the frame size is set after the body with
  `.set LFU1, 28`.
- The parameters are at `b.20` and `b.24`, matching `ARGINIT` (20 bytes).
- `b.16` is the `NARGOFFS` offset. `_add` stores 8 there and `_main` in the same file
  stores 0 (`w stz b.16`); read as the byte count of the declared parameters, this is
  inferred, not checked against documentation.
- The return value is left in register 1 (`w1`); callers store it from `w1` after the
  call (`call _add,$0` then `w1 =: b.76` in `_main`).
- Arguments for a call are stored above the caller's frame
  (`w move $5,b.20+LFU3`) before `call`.
- Each instruction line ends with the tag of the template that produced it (`#k1`,
  `#q9`), so a line of output can be traced back to `table.c`.

The rest of `math.s` shows loops (`if <= go L21:h`), byte stores (`by move $48,r1.0`),
division (`div4`, `div2`) and address calculation (`w1 laddr b.36`).

## Where to look next

- ND-500 instructions: docs/reference/nd500/instructions.md (ND-500 Reference Manual ND-05.009; the transcription is not kept in this repository)
- Assembler syntax: [docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md](docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md)
- Rules for generated assembly: [docs/development/ASM-GEN-RULES.md](docs/development/ASM-GEN-RULES.md)
- C language support: [docs/language/C_LANGUAGE_SUPPORT.md](docs/language/C_LANGUAGE_SUPPORT.md)
