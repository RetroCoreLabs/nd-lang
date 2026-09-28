# ND-500 Assembly Generation Rules

Rules for writing or generating nd500-as source (hand-written tests, `nd500-gentest`).
Every rule below is taken from the assembler source (`src/nd500-as/lex.l`,
`src/nd500-as/parse.y`, `src/nd500-as/optable.c`, `src/nd500-as/instrs.c`) or from the
compiler's own output (`src/compiler/cc2/`). Encoding details are in
[../architecture/ND500_COMPLETE_REFERENCE.md](../architecture/ND500_COMPLETE_REFERENCE.md).

## 1. Lines, statements and comments

- `#` starts a comment that runs to the end of the line (`lex.l:93`).
- `/* ... */` comments are accepted and may span lines (`lex.l:71-91`).
- `;` is **not** a comment. It is a statement separator, like a newline
  (`lex.l:183` returns `SEMI`; `parse.y:172-174`, `_sep : _nl | SEMI`). Text after `;` is
  parsed as the next statement.
- A label is a name followed by `:` (`lex.l:616`).

## 2. Instruction forms

From `_instruction` in `src/nd500-as/parse.y:241-289`:

| Form | Example | Meaning |
|------|---------|---------|
| data type + register number + instruction | `w4 := ...`, `w1 + ...`, `w1 =: ...` | register instruction (the `R_N` variants) |
| data type + instruction | `w move ...` | data-typed instruction without register |
| instruction | `ret`, `call ...` | no data type |
| `if` condition `go` | `if >< go L68:h` | conditional jump |
| `if` condition `ret` | `if = ret` | conditional return |

Data types (`lex.l`, `literals.h:45-50`): `bi`, `by`, `h`, `w`, `f`, `d`. The data type is
written once, in front of the instruction. `w w1 := ...` has the data type twice and does
not match any of the forms above.

Conditions accepted after `if` (`lex.l:8`, `ACOND`, and the `if_sc` rules):
`=`, `><`, `>`, `<`, `>=`, `<=`, `>>`, `>>=`, `<<`, `<<=`, and `z`, `-z`, `s`, `-s`,
`c`, `-c`, `k`, `-k`, `st`, `-st`. There is no `<>`; "not equal" is `><`.

## 3. Operands

From `_operand` and `_not_dacr` in `src/nd500-as/parse.y:748-820`:

| Written | Operand type |
|---------|--------------|
| `$expr` | constant |
| `rN` (N = 1-4) | register |
| `b.expr` | local |
| `b.expr(rN)` | local post-indexed |
| `ind(b.expr)` | local indirect |
| `ind(b.expr)(rN)` | local indirect post-indexed |
| `r.expr` | record |
| `rN.expr` | pre-indexed |
| `expr` | absolute, or a direct operand if the instruction takes one |
| `expr(rN)` | absolute post-indexed |
| `desc(...)(rN)`, `alt(...)` | descriptor and alternative prefixes |

Any `expr` above may be followed by a size suffix `:s`, `:b`, `:h`, `:w`, `:f` or `:d`
(`_esize`, `parse.y:1008-1022`; tokens in `lex.l:622-645`). It forces the data part length
instead of letting the assembler choose the smallest one.

### Register operands

A register used as an operand is written `rN`, not `wN`:

| Source | Result |
|--------|--------|
| `w4 := r2` | assembles to `0F D1` |
| `w2 comp r3` | assembles to `35 D2` |
| `w4 := w2` | error: "Fatal: too few operands, should be 1" |

`wN` in operand position is read as a data type plus a number (`lex.l`, `"w"` followed by a
digit returns `DTS`), so no operand is found. This is a syntax error, not an assembler
crash.

Note: `src/nd500-gentest/nd500-gentest.c` writes register operands as `w%d`
(lines 124, 130, 139, 195), which this rule rejects.

### Mnemonics

Use the mnemonic names from the opcode table (`src/nd500-dis/nd500_instructions.h`, 241
names, listed in [ND500_COMPLETE_REFERENCE.md](../architecture/ND500_COMPLETE_REFERENCE.md#mnemonics)).
Logical operations are `and`, `or`, `xor`; `&`, `|` and `^` are expression operators
(`lex.l`: `AMPERSAND`, `VERTICAL`, `UP_ARROW`), not instructions.

### The `:h` suffix on jump targets

`:h` is the halfword size suffix described above. On a jump target it forces a two-byte
displacement. The compiler emits it itself, e.g. `if = go L%d:h` and `if > go L%d:h`
(`src/compiler/cc2/rdic.c:505,548,672,679`). Repository `.s` files use both
`if >< go X` and `... go X:h`.

### Calls

The compiler emits calls as `call name,$nargs` (`src/compiler/cc2/table.c:475`:
`"\tcall CL,$0\t#h1\n"`).

## 4. Data part length chosen by the assembler

`min_size()` in `src/nd500-as/optable.c:656-775`, when no size suffix is given:

| Operand | Short (`:s`) | Byte (`:b`) | Halfword (`:h`) | Word (`:w`) |
|---------|--------------|-------------|-----------------|-------------|
| Constant (signed) | -32..31 | -128..127 | -32768..32767 | otherwise |
| Displacement (unsigned) | 0..255 and a multiple of 4 | 0..255 | 0..65535 | otherwise |

Only LOCAL, RECORD and CONSTANT have a short form; ABSOLUTE is always a word
(`dpl[][]`, `optable.c:447-465`). A short displacement is stored divided by 4
(`optable.c:975-981`).

## 5. Encoding reference

### Address codes

`op_code[][]`, `src/nd500-as/optable.c:861-881`. Codes that take a register add `rn - 1`.

| Address code | Data part | Mode |
|--------------|-----------|------|
| 0x00-0x3F | none | constant short |
| 0x40-0x7F | none | local short (displacement / 4) |
| 0x80-0xBF | none | record short (displacement / 4) |
| 0xC1 / 0xC2 / 0xC3 | 1 / 2 / 4 | local |
| 0xC4 | 4 | absolute |
| 0xC5 / 0xC6 / 0xC7 | 1 / 2 / 4 | local indirect |
| 0xC8 | none | ALT prefix |
| 0xC9 / 0xCA / 0xCB | 1 / 2 / 4 | record |
| 0xCC | 8 | constant, double |
| 0xCD / 0xCE / 0xCF | 1 / 2 / 4 | constant |
| 0xD0-0xD3 | none | register R1-R4 |
| 0xD4-0xD7 / 0xD8-0xDB / 0xDC-0xDF | 1 / 2 / 4 | local post-indexed |
| 0xE0-0xE3 | 4 | absolute post-indexed |
| 0xE4-0xE7 / 0xE8-0xEB / 0xEC-0xEF | 1 / 2 / 4 | local indirect post-indexed |
| 0xF0-0xF3 | none | DESC prefix |
| 0xF4-0xF7 / 0xF8-0xFB / 0xFC-0xFF | 1 / 2 / 4 | pre-indexed |

### Byte order

Opcodes above 0xFF are two bytes, high byte first (`instr_out`, `src/nd500-as/instrs.c`);
the high byte is 0xFC-0xFF. Integer data parts are written big-endian
(`v_str_cvt`, `src/nd500-as/arithmetic.c:542`). nd500-dis reads them the same way
(`src/nd500-dis/nd500-dis.c:878-899`, `1236-1290`).

### Register number in the opcode

For `R_N` instructions the assembler adds `rn - 1` to the base opcode
(`src/nd500-as/instrs.c:134`): `w1 :=` is 0x0C, `w4 :=` is 0x0F
(`src/nd500-dis/nd500_instructions.h`).

### Worked example: `w1 := $1000`

Derived from the source, not assembled:

1. `w1 :=`: opcode 0x000C (row in `nd500_instructions.h`), one byte because it is
   <= 0xFF.
2. `$1000`: constant; 1000 is outside -128..127 and inside -32768..32767, so halfword;
   address code 0xCE.
3. Data part 1000 = 0x03E8, big-endian: `03 E8`.

Result: `0C CE 03 E8`.

### Direct operands

Some instructions take a direct operand (data part only, no address code). How nd500-dis
sizes them is described in
[../architecture/ND500_INSTRUCTION_DECODE.md](../architecture/ND500_INSTRUCTION_DECODE.md#direct-operands).
