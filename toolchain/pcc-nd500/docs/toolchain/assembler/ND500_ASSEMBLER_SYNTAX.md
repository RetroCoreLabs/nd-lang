# ND-500 Assembler Syntax Reference

**Assembler**: nd500-as (NDIX-C Assembler, 1988)
**Architecture**: Norsk Data ND-500/ND-5000 (32-bit)
**Version**: Release 3 NDIX

This document describes the complete syntax accepted by the nd500-as assembler based on analysis of the lexer (`lex.l`) and parser (`parse.y`).

---

## Table of Contents

1. [Comments](#comments)
2. [Statement Format](#statement-format)
3. [Labels](#labels)
4. [Instructions](#instructions)
5. [Directives](#directives)
6. [Data Directives](#data-directives)
7. [Addressing Modes](#addressing-modes)
8. [Operand Syntax](#operand-syntax)
9. [Expressions](#expressions)
10. [Number Formats](#number-formats)
11. [String Syntax](#string-syntax)
12. [Special Symbols](#special-symbols)
13. [Common Mistakes](#common-mistakes)

---

## Comments

### Line Comments

Use `#` to start a line comment. Everything after `#` to the end of the line is ignored:

```asm
# This is a comment
.text           # Comment after directive
_start:         # Comment after label
    ret         # Comment after instruction
```

### Block Comments

Use C-style `/* */` for multi-line comments:

```asm
/*
 * Multi-line comment
 * describing the code below
 */
.text
_function:
    ret
```

### Important: Semicolon is NOT a Comment!

**Common Mistake**: Using `;` for comments will cause errors!

```asm
; THIS IS WRONG - semicolon is NOT a comment character!
```

The semicolon (`;`) is a **statement separator**, allowing multiple statements on one line:

```asm
.text; _start:; ret    # Three statements on one line (not recommended)
```

**Always use `#` for comments**, not `;`.

---

## Statement Format

### Basic Structure

```
[label:] [instruction] [operands] [separator]
```

### Separators

Statements are separated by:
- **Newline** (recommended, one statement per line)
- **Semicolon** (`;`) - allows multiple statements per line

### Examples

```asm
# One statement per line (recommended)
.text
_start:
    w move $42,r1
    ret

# Multiple statements with semicolon (not recommended)
.text; _start:; w move $42,r1; ret
```

---

## Labels

### Label Syntax

Labels must:
- Start with a letter or underscore (`_`)
- Contain only letters, digits, and underscores
- End with a colon (`:`)

```asm
_start:         # Valid
loop1:          # Valid
MyLabel:        # Valid (case-sensitive)
_internal_fn:   # Valid
```

### Label Placement

Labels can appear:
- On their own line
- Before an instruction
- Before a directive

```asm
_function:              # Standalone label
    w move $0,r1

_data: .long 42         # Label before directive

loop: w add $1,r1       # Label before instruction
```

### Case Sensitivity

Labels are **case-sensitive**:

```asm
_start:     # Different from
_Start:     # Different from
_START:     # All three are distinct labels
```

---

## Instructions

### Instruction Format

```
[data-type] [register-number] instruction [operands]
```

### Data Type Prefixes

Instructions can have optional data type prefixes:

| Prefix | Type | Description |
|--------|------|-------------|
| `bi` | Bit | Bit operations |
| `by` | Byte | 8-bit operations |
| `h` | Halfword | 16-bit operations |
| `w` | Word | 32-bit operations (default) |
| `f` | Float | 32-bit floating point |
| `d` | Double | 64-bit floating point |

**Prefix must be followed by a digit or space** to be recognized.

```asm
w move $42,r1       # Word move
h add $1,r2         # Halfword add
by sub $2,r3        # Byte subtract
```

### Register-Numbered Instructions

Some instructions take a register number (1-4) after the data type:

```asm
w1 := b.16          # Word register 1 load from b.16
h2 move $1,b.20     # Halfword register 2 operation
```

### Conditional Instructions

The `if` construct allows conditional execution:

```asm
if <condition> go   # Conditional jump
if <condition> ret  # Conditional return
```

**Conditions:**
- `z` or `=` - Zero/Equal
- `-z` or `><` - Not zero/Not equal
- `s` or `<` - Negative/Less than
- `-s` or `>=` - Not negative/Greater or equal
- `k` - Carry
- `-k` - No carry
- `st` - Stack test
- `-st` - Stack test negated
- `c` or `>>=` - Carry condition
- `-c` or `<<` - No carry condition

**Comparison conditions** (for use with comparison instructions):
- `=`, `><`, `>`, `<`, `>=`, `<=`
- `>>`, `>>=`, `<<`, `<<=`

```asm
if = go loop        # Jump if equal
if s ret            # Return if negative
if k go carry_set   # Jump if carry
```

### Load/Store Operators

Special assignment operators:

```asm
w1 := b.16          # Load: w1 = memory[b.16]
b.20 =: w1          # Store: memory[b.20] = w1
```

### Arithmetic Operators as Instructions

These can be instructions when they appear as the first token:

```asm
+                   # Add instruction
-                   # Subtract instruction
*                   # Multiply instruction
/                   # Divide instruction
```

---

## Directives

### Segment Directives

```asm
.text               # Switch to text (code) segment
.data               # Switch to data segment
.bss                # Switch to BSS (uninitialized data) segment
```

### Alignment and Positioning

```asm
.align <expr>               # Align to boundary
.align <expr>, <fill>       # Align and fill with value

.org <expr>                 # Set location counter
.org <expr>, <fill>         # Set location and fill gap

.space <expr>               # Reserve space (bytes)
.space <expr>, <value>      # Reserve and initialize
```

### Symbol Directives

```asm
.globl <symbol>             # Make symbol global (visible to linker)
.globl <sym1>, <sym2>       # Multiple global symbols

.comm <name>, <size>        # Common (external) symbol
.lcomm <name>, <size>       # Local common (BSS) symbol

.set <name>, <expr>         # Define symbolic constant
```

### File and Line Information

```asm
.file "filename.c"          # Source file name
.line <expr>                # Source line number
```

### Debug Directives

```asm
.stabs "string", <type>, <other>, <desc>, <value>
.stabn <type>, <other>, <desc>, <value>
.stabd <type>, <other>, <desc>
```

### Abort Assembly

```asm
.ABORT                      # Stop assembly with error
```

---

## Data Directives

### Integer Data

```asm
.byte <expr>[, <expr>...]   # 8-bit integers
.half <expr>[, <expr>...]   # 16-bit integers (halfword)
.long <expr>[, <expr>...]   # 32-bit integers (word)
.quad <expr>[, <expr>...]   # 64-bit integers (quadword)
```

**Examples:**

```asm
.byte 1, 2, 3, 4            # Four bytes
.half 0x1234, 0x5678        # Two halfwords
.long 42, 0xDEADBEEF        # Two words
.quad 0x123456789ABCDEF0    # One quadword (64-bit literal)
```

### Floating Point Data

```asm
.float <expr>[, <expr>...]  # 32-bit floating point
.double <expr>[, <expr>...] # 64-bit floating point
```

**Examples:**

```asm
.float 3.14159, 2.71828
.double 1.23456789e-10
```

### String Data

```asm
.ascii "string"[, "string"...]   # String without null terminator
.asciz "string"[, "string"...]   # String with null terminator
```

**Examples:**

```asm
.ascii "Hello"              # 5 bytes: 'H', 'e', 'l', 'l', 'o'
.asciz "World"              # 6 bytes: 'W', 'o', 'r', 'l', 'd', '\0'
.ascii "A", "B", "C"        # Multiple strings: "ABC"
```

### Fill Directive

```asm
.fill <repeat>, <size>, <value>
```

Repeat a value multiple times:

```asm
.fill 10, 4, 0              # 10 words of zeros (40 bytes)
.fill 100, 1, 0xFF          # 100 bytes of 0xFF
```

---

## Addressing Modes

The ND-500 supports 13 addressing modes. Here are the syntax forms:

### 1. Register Direct

```asm
r1, r2, r3, r4              # Registers 1-4
```

### 2. Constant/Immediate

```asm
$<value>                    # Dollar sign prefix
$42                         # Decimal constant
$0x2A                       # Hex constant
```

### 3. Absolute/Direct

```asm
<address>                   # Memory address
_variable                   # Symbol address
0x1000                      # Numeric address
```

### 4. Pre-Indexed

```asm
r<n>.<offset>               # Register n with offset
r1.16                       # r1 + 16
r2.$_variable               # r2 + address of _variable
```

### 5. Post-Indexed

```asm
<address>(r<n>)             # Address indexed by register
_array(r1)                  # _array + r1
100(r2)                     # 100 + r2
```

### 6. Local (B-relative)

```asm
b.<offset>                  # Base register + offset
b.16                        # Base + 16
b.$_local                   # Base + symbol offset
```

### 7. Local Post-Indexed

```asm
b.<offset>(r<n>)            # Base + offset, indexed
b.16(r1)                    # (Base + 16) + r1
```

### 8. Recursive (R-relative)

```asm
r.<offset>                  # Recursive base + offset
r.8                         # R + 8
```

### 9. Local Indirect

```asm
ind(b.<offset>)             # Indirect through base + offset
ind(b.16)                   # Memory[Base + 16]
```

### 10. Local Indirect Post-Indexed

```asm
ind(b.<offset>)(r<n>)       # Indirect + indexed
ind(b.16)(r1)               # Memory[Base + 16] + r1
```

### 11. Alternate (Stack)

```asm
alt(<mode>)                 # Alternate addressing
alt(b.16)                   # Stack-based addressing
alt(r1.8)                   # Alternate with register
```

### 12. Descriptor

```asm
desc(<mode>)(r<n>)          # Descriptor addressing
desc(b.16)(r1)              # Descriptor at base+16, indexed by r1
```

### 13. Address-of

```asm
addr <symbol>               # Address of symbol (not implemented in all contexts)
```

---

## Operand Syntax

### Size Specifiers

Operands can have explicit size suffixes:

| Suffix | Size | Type |
|--------|------|------|
| `:s` | Single | 1 byte |
| `:b` | Byte | 1 byte |
| `:h` | Halfword | 2 bytes |
| `:w` | Word | 4 bytes |
| `:f` | Float | 4 bytes |
| `:d` | Double | 8 bytes |

```asm
w move _value:w,r1          # 32-bit value
h add _count:h,r2           # 16-bit value
by sub _byte:b,r3           # 8-bit value
```

### Multiple Operands

Operands are separated by commas:

```asm
w move $42,r1               # Two operands
w add r1,r2,r3              # Three operands
```

Operands can span multiple lines after commas:

```asm
w move $42,
       r1                   # Line continuation
```

---

## Expressions

### Operators

**Arithmetic:**
```asm
+                           # Addition
-                           # Subtraction (binary and unary)
*                           # Multiplication
/                           # Division
%                           # Modulo/remainder
```

**Bitwise:**
```asm
&                           # Bitwise AND
|                           # Bitwise OR
^                           # Bitwise XOR
!                           # Bitwise OR-NOT
~                           # Bitwise NOT (unary)
```

**Shift:**
```asm
<<                          # Left shift
>>                          # Right shift
```

### Operator Precedence

From highest to lowest:

1. `( )` - Parentheses
2. `~` - Unary NOT
3. `*`, `/`, `%` - Multiply, divide, modulo
4. `+`, `-` - Add, subtract (unary minus has same precedence as multiply)
5. `&`, `|`, `^`, `!` - Bitwise operations
6. `<<`, `>>` - Shift operations
7. `=` - Assignment (not fully implemented)

### Expression Examples

```asm
.set SIZE, 100
.set TOTAL, SIZE * 4
.set MASK, 0xFF & ~0x0F

w move $(SIZE + 10),r1
.long (1 << 16) | 0x1234
```

### Current Location Counter

Use `.` to reference the current address:

```asm
loop:
    w jmp loop              # Jump to loop label
    .long . - loop          # Distance from loop to here
```

---

## Number Formats

### Decimal

Default number format:

```asm
42                          # Decimal 42
1000                        # Decimal 1000
```

### Octal

Prefix with `0`:

```asm
0755                        # Octal 755 (decimal 493)
0377                        # Octal 377 (decimal 255)
```

### Hexadecimal

Prefix with `0x` or `0X`:

```asm
0x2A                        # Hex 2A (decimal 42)
0xFF                        # Hex FF (decimal 255)
0xDEADBEEF                  # 32-bit hex value
```

### Character Constants

Single character in single quotes:

```asm
'A'                         # ASCII value of 'A' (65)
'\n'                        # Newline character (10)
```

### Floating Point

Decimal point or exponential notation:

```asm
3.14159                     # Floating point
2.5e-3                      # 0.0025 in exponential notation
1.23E10                     # Scientific notation
```

### 64-bit Literals

Large numbers are automatically detected:

```asm
.quad 0x123456789ABCDEF0    # 64-bit literal
```

**Note**: 64-bit values in expressions may cause errors. Use `.quad` directive.

---

## String Syntax

### String Format

Strings use double quotes:

```asm
"Hello, World!"
"String with\nnewline"
"String with\ttab"
```

### Escape Sequences

| Escape | Meaning |
|--------|---------|
| `\n` | Newline |
| `\t` | Tab |
| `\r` | Carriage return |
| `\\` | Backslash |
| `\"` | Double quote |
| `\0` | Null character |
| `\ooo` | Octal character code |

### Multi-line Strings

Escape the closing quote to continue string on next line:

```asm
.ascii "This is a long string \
that continues on the next line"
```

---

## Special Symbols

### Predefined Symbols

The assembler defines these special symbols:

| Symbol | Value | Description |
|--------|-------|-------------|
| `prevb` | 0 | Previous base (stack frame) |
| `reta` | 4 | Return address |
| `sp` | 8 | Stack pointer |
| `aux` | 12 | Auxiliary register |
| `narg` | 16 | Number of arguments |

**Usage:**

```asm
w move prevb,r1             # Get previous frame pointer
w jmp reta                  # Return via return address
w add $4,sp                 # Adjust stack pointer
```

### Reserved Words

Do not use these as label names (they are keywords):

```
if, go, ret, alt, desc, ind, addr, prevb, reta, sp, aux, narg
```

---

## Common Mistakes

### ❌ Using Semicolon for Comments

**Wrong:**
```asm
; This is NOT a comment
_start:; This causes problems
```

**Correct:**
```asm
# This is a comment
_start:    # This is fine
```

### ❌ Missing Colon on Labels

**Wrong:**
```asm
_start                      # Missing colon
    ret
```

**Correct:**
```asm
_start:                     # Colon required
    ret
```

### ❌ Case Mismatch

**Wrong:**
```asm
_Start:
    w jmp _start            # Error: _start != _Start
```

**Correct:**
```asm
_start:
    w jmp _start            # Case must match
```

### ❌ Missing Data Type Separator

**Wrong:**
```asm
w1move $0,r1                # No space/digit after 'w'
```

**Correct:**
```asm
w move $0,r1                # Space after data type
w1 := b.16                  # Or digit for register number
```

### ❌ Wrong Constant Prefix

**Wrong:**
```asm
w move #42,r1               # Wrong prefix (this is ARM syntax)
```

**Correct:**
```asm
w move $42,r1               # Use dollar sign
```

### ❌ Using Reserved Words as Labels

**Wrong:**
```asm
if:                         # 'if' is a keyword
    ret
```

**Correct:**
```asm
_if_block:                  # Add prefix/suffix
    ret
```

### ❌ Wrong Condition Operator (Not Equal)

**Wrong:**
```asm
if <> go _error:h           # CRASHES! <> is invalid
```

**Correct:**
```asm
if >< go _error:h           # Use >< for not-equal
```

**Valid condition operators:**
- `=` - Equal
- `><` - Not equal (NOT `<>` !)
- `<` - Less than
- `>` - Greater than
- `<=` - Less than or equal
- `>=` - Greater than or equal

---

## Known Assembler Bugs and Workarounds

This assembler (nd500-as, 1988) has several known bugs that cause segmentation faults. Here are the documented issues and workarounds:

### Bug #1: Register-to-Register Comparisons Crash

**Symptom**: Comparing two registers directly causes a segmentation fault.

**Invalid Code (CRASHES):**
```asm
w2 := $42
w3 := $42
w2 comp w3                  # SEGFAULT!
```

**Workaround**: Store one register to memory first:
```asm
w2 := $42
w3 := $42
w3 =: b.0                   # Store w3 to memory
w2 comp b.0                 # Compare w2 with memory - works!
```

### Bug #2: Register-to-Register Arithmetic Crashes

**Symptom**: Arithmetic operations between two registers cause segmentation faults.

**Invalid Code (CRASHES):**
```asm
w4 := $10
w3 := $20
w4 + w3                     # SEGFAULT!
w4 - w3                     # SEGFAULT!
```

**Workaround**: Store the second operand to memory first:
```asm
w4 := $10
w3 := $20
w3 =: b.4                   # Store operand to memory
w4 + b.4                    # Arithmetic with memory - works!
w4 - b.4                    # Works!
```

**Applies to all arithmetic operators:**
- `+` (add)
- `-` (subtract)
- `*` (multiply)
- `/` (divide)

### Bug #3: Logical Operations Not Supported

**Symptom**: Logical operators `&`, `!`, `^` cause crashes even with valid syntax.

**Invalid Code (CRASHES):**
```asm
w4 := $0xFF
w3 := $0x0F
w4 & b.0                    # AND - CRASHES!
w4 ! b.0                    # OR - CRASHES!
w4 ^ b.0                    # XOR - CRASHES!
```

**Status**: These operators appear to be **not implemented** in this assembler version. Logical operations may need to use different instruction mnemonics or may not be available.

### Bug #4: Incorrect Condition Syntax

**Symptom**: Using `<>` for not-equal crashes the assembler.

**Invalid Code (CRASHES):**
```asm
if <> go _label:h           # SEGFAULT!
```

**Fix**: Use `><` instead:
```asm
if >< go _label:h           # Works!
```

### Best Practices to Avoid Crashes

1. **Always use memory operands** for comparisons and arithmetic
2. **Use `b.0`, `b.4`, `b.8` etc.** as scratch locations (requires proper base register setup)
3. **Initialize base register** to point to writable data section:
   ```asm
   b := $temp_storage      # Point to data section, NOT code
   ```
4. **Use `><` not `<>`** for not-equal conditions
5. **Avoid logical operators** (`&`, `!`, `^`) entirely

### Recommended Scratch Area Pattern

```asm
.data
temp_storage:   .long 0    # Scratch area at b.0
temp_scratch2:  .long 0    # Scratch area at b.4
temp_scratch3:  .long 0    # Scratch area at b.8

.text
_start:
    b := $temp_storage     # Point to scratch area

    # Now safe to use b.0, b.4, b.8 for workarounds
    w3 =: b.0              # Store for comparison
    w2 comp b.0            # Compare safely

    w3 =: b.4              # Store for arithmetic
    w4 + b.4               # Add safely
```

---

## Quick Reference Examples

### Complete Program Template

```asm
# ND-500 Assembly Template
# Author: Your Name
# Date: YYYY-MM-DD

        .text

        .globl _main
_main:
        # Function entry
        ents $8                 # Reserve 8 bytes stack

        # Your code here
        w move $42,r1
        h add $1,r1

        # Function exit
        ret

        .data

_message:
        .asciz "Hello, ND-500!"

_value:
        .long 42

        .bss

_buffer:
        .space 100              # 100 byte buffer
```

### Addressing Mode Examples

```asm
        # All addressing modes
        w move $42,r1           # Constant to register
        w move r1,_var          # Register to absolute
        w move b.16,r2          # Local (base-relative)
        w move r1.8,r3          # Pre-indexed
        w move _array(r1),r4    # Post-indexed
        w move alt(b.16),r1     # Alternate
        w move desc(b.20)(r2),r3 # Descriptor
        w move ind(b.24),r4     # Indirect
```

### Data Definition Examples

```asm
        .data

_byte_data:
        .byte 1, 2, 3, 4

_half_data:
        .half 0x1234, 0x5678

_word_data:
        .long 42, 0xDEADBEEF

_float_data:
        .float 3.14159

_double_data:
        .double 2.718281828

_string_data:
        .asciz "Null-terminated string"

_array_data:
        .fill 10, 4, 0          # 10 words of zero
```

---

## Further Reading

- **ND-500 Architecture**: `docs/architecture/ND500_COMPLETE_REFERENCE.md`
- **Instruction Set**: `docs/reference/nd500/instructions.md`
- **Assembler Implementation**: `src/nd500-as/parse.y` and `src/nd500-as/lex.l`
- **Working Examples**: `examples/` directory

---

**Document Version**: 1.0
**Last Updated**: 2025-10-21
**Assembler Version**: nd500-as Release 3 NDIX (1988)
