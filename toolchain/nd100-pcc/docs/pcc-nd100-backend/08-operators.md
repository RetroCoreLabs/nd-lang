# Operators, Node Types, and Shapes

---
[< Key Functions](07-functions.md) | [Index](index.md) | [Register Model >](09-registers.md)
---

## Operator Codes (node.h)

Every node in PCC's expression tree has an operator code (`n_op`).

| Code | Name | Description |
|------|------|-------------|
| 1 | FREE | freed node |
| 2 | NAME | symbol name |
| 4 | ICON | integer constant |
| 5 | FCON | float constant |
| 6 | REG | register |
| 7 | OREG | offset+register |
| 8 | TEMP | temporary |
| 9 | XARG | extended argument |
| 10 | PLUS | addition |
| 11 | MINUS | subtraction |
| 12 | DIV | division |
| 13 | MOD | modulo |
| 14 | MUL | multiplication |
| 15 | AND | bitwise AND |
| 16 | OR | bitwise OR |
| 17 | ER | bitwise XOR |
| 18 | LS | left shift |
| 19 | RS | right shift |
| 20 | COMPL | bitwise complement |
| 23 | UMUL | indirect load (dereference) |
| 24 | UMINUS | unary minus |
| 25 | EQ | equal |
| 26 | NE | not equal |
| 27 | LE | less or equal (signed) |
| 28 | LT | less than (signed) |
| 29 | GE | greater or equal (signed) |
| 30 | GT | greater than (signed) |
| 31 | ULE | less or equal (unsigned) |
| 32 | ULT | less than (unsigned) |
| 33 | UGE | greater or equal (unsigned) |
| 34 | UGT | greater than (unsigned) |
| 35 | CBRANCH | conditional branch |
| 36 | FLD | bit field |
| 37 | SCONV | type conversion |
| 38 | PCONV | pointer conversion |
| 39 | PMCONV | pointer multiply conv |
| 40 | PVCONV | pointer divide conv |
| 41 | CALL | function call |
| 42 | UCALL | function call (no args) |
| 43 | FORTCALL | Fortran call |
| 44 | UFORTCALL | Fortran call (no args) |
| 45 | STCALL | struct-returning call |
| 46 | USTCALL | struct-returning call (no args) |
| 47 | CCODES | condition codes |
| 48 | CM | comma (arg separator) |
| 49 | ASSIGN | assignment |
| 50 | STASG | struct assignment |
| 51 | STARG | struct argument |
| 52 | FORCE | force to register |
| 53 | XASM | inline assembly |
| 54 | GOTO | goto |
| 55 | RETURN | return |
| 56 | STCLR | struct clear |
| 57 | FUNARG | function argument push |
| 58 | ADDROF | address-of |

## Shapes (pass2.h)

Shapes describe where an operand currently lives or must be placed.

| Name | Value | Description |
|------|-------|-------------|
| SANY | 01 | Any shape |
| SAREG | 02 | CLASSA register (A, D, T, X) |
| SBREG | 04 | CLASSB pair (AD or TX) |
| SCREG | 010 | CLASSC triple (ADT) |
| SDREG | 020 | CLASSD register (unused on ND100) |
| SNAME | 0100 | Memory NAME node (global/static) |
| SCON | 0200 | Constant (ICON) |
| SFLD | 0400 | Bit field |
| SOREG | 01000 | Offset+register (B-relative) |
| SZERO | SPECIAL | Zero constant |
| SONE | SPECIAL|1 | Constant 1 |
| SMONE | SPECIAL|2 | Constant -1 |
| SCCON | SPECIAL|3 | Small constant (-256..255) |
| SSCON | SPECIAL|4 | Short constant (-32768..32767) |
| SSOREG | SPECIAL|5 | Non-indexed OREG |

## Types (pass2.h)

Type masks specify what C types a template operand can match.
Multiple types are OR'd together (e.g., `TINT|TUNSIGNED`).

| Name | Value | C Type |
|------|-------|--------|
| TCHAR | 01 | char |
| TSHORT | 02 | short |
| TINT | 04 | int |
| TLONG | 010 | long |
| TFLOAT | 020 | float |
| TDOUBLE | 040 | double |
| TPOINT | 0100 | pointer (word-sized) |
| TUCHAR | 0200 | unsigned char |
| TUSHORT | 0400 | unsigned short |
| TUNSIGNED | 01000 | unsigned int |
| TULONG | 02000 | unsigned long |
| TPTRTO | 04000 | pointer to (combined with base type) |
| TANY | 010000 | any type |
| TSTRUCT | 020000 | struct or union |
| TLDOUBLE | 0200000 | long double |

### Common Type Combinations (table.c)

| Macro | Expansion | Meaning |
|-------|-----------|--------|
| TWORD | TINT\|TUNSIGNED | Any word-sized integer |
| ANYSIGNED | TINT\|TLONG\|TSHORT\|TCHAR | Any signed type |
| ANYUSIGNED | TUNSIGNED\|TULONG\|TUSHORT\|TUCHAR | Any unsigned type |
| ANYFIXED | ANYSIGNED\|ANYUSIGNED | Any integer type |

## Result Cookies (pass2.h)

Cookies tell PCC where the result of an operation should end up.

| Name | Value | Description |
|------|-------|-------------|
| FOREFF | 01 | Compute for side effects only |
| INAREG | 02 | Result in CLASSA register |
| INBREG | 04 | Result in CLASSB pair |
| INCREG | 010 | Result in CLASSC triple |
| FORCC | 040 | Compute for condition codes |
| INTEMP | 010000 | Result in temporary (stack) |

## Rewrite Codes (pass2.h)

Rewrite codes tell PCC which operand holds the result after code emission.

| Name | Value | Description |
|------|-------|-------------|
| RNULL | 0 | Clobber result (no preservation) |
| RLEFT | 01 | Result in left operand register |
| RRIGHT | 02 | Result in right operand register |
| RESC1 | 04 | Result in escape register 1 |
| RESC2 | 010 | Result in escape register 2 |
| RESC3 | 020 | Result in escape register 3 |
| RDEST | 040 | Result at destination |
| RESCC | 04000 | Result sets condition codes |
| RNOP | 010000 | No-op (reuse input, may loop) |

## NODE Structure

The fundamental data structure in PCC (defined in `mip/node.h`):

| Field | Type | Description |
|-------|------|-------------|
| `n_op` | int | Operator code (see table above) |
| `n_type` | TWORD | Data type of this node |
| `n_qual` | TWORD | Type qualifiers |
| `n_reg` | int | Assigned register (pass 2) |
| `n_left` | NODE* | Left child |
| `n_right` | NODE* | Right child |
| `n_val` | CONSZ | Constant value (for ICON) |
| `n_rval` | int | Register number (for REG) |
| `n_name` | char* | Symbol name (for NAME/ICON) |

---
[< Key Functions](07-functions.md) | [Index](index.md) | [Register Model >](09-registers.md)
