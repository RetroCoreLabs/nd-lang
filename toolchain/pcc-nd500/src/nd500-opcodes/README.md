# nd500-opcodes - ND-500 Instruction Metadata Extractor

Tool to extract instruction metadata from the NDIX-C assembler's internal tables and export to various formats.

## Purpose

This tool reads the assembler's `instr_tab`, `code_tab`, and `oprnd_tab` and generates structured instruction metadata suitable for:
- C# emulator development
- Documentation generation
- Automated testing
- Instruction set analysis

## Usage

```bash
nd500-opcodes -f format [-o output_file]
```

**Note:** The `-f` (format) parameter is **required**. Running without parameters shows usage help.

### Parameters

- `-stat` - Show comprehensive statistics (standalone flag)

- `-f format` - Output format (**required** if not using `-stat`)
  - `text` - Human-readable text table
  - `table` - Markdown table format
  - `csv` - Comma-separated values
  - `json` - JSON format
  - `c` - C struct array format
  - `csharp` - C# code (requires `-o`)
  - `stats` - Same as `-stat` (can be used with `-f`)
  
- `-o filename` - Output file (default: stdout, **required for C# format**)
  - **Safety feature**: If the file exists, you will be prompted to confirm overwrite
  - Press `y` to overwrite, or `n` to abort

### Examples

#### 1. Show instruction set statistics
```bash
nd500-opcodes -stat
```
Output: Comprehensive statistics including class distribution, operand counts, prefix support, etc.

#### 2. View instruction list in terminal
```bash
nd500-opcodes -f text
```

#### 3. Generate markdown table for documentation
```bash
nd500-opcodes -f table > instructions.md
```

#### 4. Export to CSV for analysis
```bash
nd500-opcodes -f csv -o instructions.csv
```

#### 5. Export to JSON for tooling
```bash
nd500-opcodes -f json -o instructions.json
```

#### 6. Generate C struct array for C emulator
```bash
nd500-opcodes -f c -o nd500_instructions.c
```

#### 7. Generate C# code for C# emulator
```bash
nd500-opcodes -f csharp -o /path/to/Instructionset.Init.cs
```

For the C# emulator:
```bash
nd500-opcodes -f csharp -o <drive-E>/Dev/Repos/Ronny/RetroCore/Emulated.HW/ND/CPU/ND500/Instructionset.Init.cs
```

## Output Formats

### TEXT (default)
Simple text table showing opcode, mnemonic, C# function name, prefixes, operands, and variant.

### TABLE
Markdown-formatted table suitable for documentation.

### CSV
Comma-separated values with columns:
- Opcode
- Mnemonic
- FunctionName
- Prefixes (expression)
- PrefixMask (hex)
- OperandCount
- Variant
- Operand1, Operand2, Operand3 (templates)

### JSON
Structured JSON with complete metadata:
```json
{
  "generator": "nd500-opcodes",
  "architecture": "ND-500",
  "totalInstructions": 538,
  "instructions": [
    {
      "opcode": "0xFC04",
      "mnemonic": ":=",
      "functionName": "AssignTo",
      "class": "MOVE",
      "prefixes": "...",
      "prefixMask": "0x7F",
      "operandCount": 1,
      "variantNumber": 0,
      "totalVariants": 6,
      "operandTemplates": ["0x0001FFE0"],
      "allowedModes": ["..."],
      "metadata": ["..."]
    }
  ]
}
```

### C
Generates a C struct array with type definitions:

```c
/* Instruction classes */
typedef enum {
    INSTR_CLASS_ARITHMETIC = 0,
    INSTR_CLASS_BITFIELD = 1,
    // ... all 17 classes ...
} InstructionClass;

/* Instruction structure */
typedef struct {
    uint16_t opcode;
    const char *mnemonic;
    InstrHandler handler;
    InstructionClass class;
    uint8_t prefixes;
    uint8_t operand_count;
    uint8_t variant_number;
    uint8_t total_variants;
    uint32_t operand_templates[3];
} Instruction;

/* Instruction table */
Instruction nd500_instructions[538] = {
    {
        .opcode = 0xFC04,
        .mnemonic = ":=",
        .handler = nd500_AssignTo,
        .class = INSTR_CLASS_MOVE,
        .prefixes = 0x7F,
        .operand_count = 1,
        .variant_number = 0,
        .total_variants = 6,
        .operand_templates = {0x0001FFE0}
    },
    // ... 537 more ...
};

#define ND500_INSTRUCTION_COUNT 538
```

**Use Case:** C-based emulators or interpreters

### CSHARP
Generates a partial class `Instructionset` with `InitializeInstructions()` method that calls:

```csharp
AddToDictionary(new Instruction(
    0xFC04,  // opcode
    ":=",  // mnemonic
    "AssignTo",  // functionName
    AssignTo,  // operationsLogic (method in same class)
    InstructionClass.MOVE,  // class
    InstructionPrefixes.BI | InstructionPrefixes.BY | ...,  // prefixes
    1,  // operandCount
    0,  // variantNumber
    6,  // totalVariants
    new AddressingModes[] { ... },  // allowedModes
    new OperandMetadata[] { ... }  // metadata
));
```

**Note:** The C# format requires:
- The output file must be specified with `-o`
- The file should be named `Instructionset.Init.cs` (partial class)
- Your main `Instructionset.cs` must be a partial class
- You need the supporting enums/structs defined in your emulator

### STATS
Displays comprehensive instruction set statistics:

```
═══════════════════════════════════════════════════════════════
  ND-500 INSTRUCTION SET STATISTICS
═══════════════════════════════════════════════════════════════

OVERVIEW
─────────────────────────────────────────────────────────────
  Total Instruction Variants:  538
  Unique Mnemonics:            241
  Successfully Categorized:    538 (100%)
  UNKNOWN:                     0 (0%)

INSTRUCTION CLASS DISTRIBUTION
─────────────────────────────────────────────────────────────
  ARITHMETIC       117 variants ( 21.7%)
  MOVE              90 variants ( 16.7%)
  ... (all 17 classes)

OPERAND COUNT DISTRIBUTION
  0 operands:   46 variants (  8.6%)
  1 operand:   234 variants ( 43.5%)
  2 operands:  151 variants ( 28.1%)
  3 operands:   94 variants ( 17.5%)

DATA TYPE PREFIX SUPPORT
  BI (Bit):       155 variants ( 28.8%)
  BY (Byte):      334 variants ( 62.1%)
  ... (all prefixes)

MNEMONIC VARIANT DISTRIBUTION
  Single variant mnemonics:  137 ( 56.8%)
  Multi-variant mnemonics:   104 ( 43.2%)
  Maximum variants per mnemonic: 10

METADATA COMPLETENESS
  Mnemonic mappings:         ~270 (all unique)
  Invalid function names:    0
  Duplicate function names:  0
  Instructions categorized:  538 (100%)
```

## Metadata Explained

### Instruction Class
Each instruction is automatically classified into one of these classes (538 variants, 0 UNKNOWN):

| Class | Variants | Description | Examples |
|-------|----------|-------------|----------|
| `ARITHMETIC` | 117 | Math operations | `+`, `-`, `*`, `/`, `add2-4`, `mul2-4`, `div2-4`, `padd`, `pmpy`, `axi`, `ixi`, `neg`, `abs` |
| `MOVE` | 90 | Data movement | `:=`, `=:`, `a1:=`, `e2=:`, register assignments, `move`, `swap`, `clr`, `bmove`, `stz` |
| `FLOAT_MATH` | 66 | Floating-point & conversions | `sqrt`, `sin`, `cos`, `tan`, `atan2`, `exp`, `alog`, `byconv`, `fconv`, `dconv`, `*conr` |
| `SYSTEM` | 64 | System operations | `phyladr`, `laddr`, `bladdr`, `regbl`, `pmon`, `tutti`, `wdus`, `cpgu`, `cwip`, `rphs` |
| `BRANCH` | 63 | Branches & loops | `if<go`, `if=go`, `if>>=go`, `go`, `jump`, `loop`, `loopi`, `loopd` |
| `STRING` | 38 | String operations | `smove`, `sfill`, `sspan`, `smatch`, `scotr`, `smv*`, `sscan`, `sskip` |
| `COMPARE` | 20 | Comparison | `comp`, `comp2`, `test`, `scomp`, `pcomp` |
| `BITFIELD` | 19 | Bit field operations | `getbi`, `putbi`, `getbf`, `putbf`, `setbi`, `clebi` |
| `CALL` | 18 | Calls & returns | `call`, `ret`, `entm`, `entb`, `entf`, `ent*`, `ret*`, `chain` |
| `LOGICAL` | 17 | Logical operations | `and`, `or`, `xor`, `inv`, `invc` |
| `CONTROL` | 14 | Control flow | `nop`, `init`, `setk`, `sete`, `set1`, `bp`, `solo`, `clte`, `tset` |
| `SHIFT` | 11 | Shift/rotate | `shl`, `shr`, `sha`, `pshift`, `pshiftr` |
| `IO` | 1 | Input/output | `riom` |
| `DECIMAL` | 0 | Decimal/BCD | *(reserved - decr is in ARITHMETIC)* |
| `STACK` | 0 | Stack operations | *(reserved for future)* |
| `SYNC` | 0 | Synchronization | *(reserved for future)* |
| `UNKNOWN` | 0 | Uncategorized | *(all instructions now categorized)* |

**Total**: 538 instruction variants across 17 classes

### Instruction Prefixes
Bitmask of supported data type prefixes:
- `BI` (bit)
- `BY` (byte)
- `H` (halfword)
- `W` (word)
- `F` (float)
- `D` (double)
- `R_N` (register variant, adds 0-3 to opcode)

### Addressing Modes
Bitmask of allowed operand addressing modes:
- `LOCAL` - Local variable (b.offset)
- `RECORD` - Record field (r.offset)
- `CONSTANT` - Immediate value ($value)
- `REGISTER` - Register (w1, a2, etc.)
- `PRE_INDEXED` - Pre-indexed (ind(...))
- `ABSOLUTE` - Absolute address

### Operand Metadata
For each operand:
- **Role**: `Source`, `Destination`, `Operand`
- **Access**: `Read`, `Write`, `ReadWrite`
- **Type Constraint**: `SameAsInstruction`, `WordOnly`, `AddressOnly`

### Variants
Many instructions have multiple variants based on:
1. **Data Type Variants (DTS)**: Different opcodes for bi/by/h/w/f/d
2. **Register Variants**: Opcode + 0-3 for register 1-4
3. **Direct Operand Variants**: Different opcodes for operand formats

Example: `:=` has 6 variants:
- Variant 0: 0xFC04 (long form)
- Variant 1: 0x0004 (register 1)
- Variant 2: 0x0008 (register 2)
- Variant 3: 0x000C (register 3)
- Variant 4: 0x0010 (register 4)
- Variant 5: 0x0014 (register 4 + offset)

## Implementation Details

This tool:
- Does NOT modify `nd500-as` source code
- Reuses assembler headers (`structs.h`, `literals.h`)
- Links with `tables.c` from `nd500-as` to access the instruction tables
- Maps mnemonics to valid C# function names (e.g., `:=` → `AssignTo`)
- Converts operand templates to type-safe `AddressingModes` flags
- Generates complete metadata for emulator instruction decoder

## Build

```bash
cd src/nd500-opcodes
make
```

Binaries installed to `bin/nd500-opcodes`.

## See Also

- `ND500_OPCODES_IMPLEMENTATION_PLAN.md` - Detailed design documentation
- `docs/architecture/ND500_OPCODE_REFERENCE.md` - Complete opcode reference
- C# Emulator: `Emulated.HW/ND/CPU/ND500/`

