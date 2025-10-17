# nd500-opcodes Tool - Design Plan

**Purpose:** Extract and display all ND-500 instruction metadata from the assembler's opcode tables

**Date:** October 11, 2025

---

## Requirements

1. **Read assembler tables** - Use existing tables from nd500-as
2. **No modifications** - Don't change nd500-as source code
3. **Reuse code** - Include necessary .c/.h files from nd500-as
4. **Output format** - Similar to DecodedInstruction structure
5. **Output destination** - stdout or filename parameter

---

## Tool Location

### Option A: Standalone Directory (RECOMMENDED)
```
src/nd500-opcodes/
├── nd500-opcodes.c     (main program)
├── Makefile            (build configuration)
└── README.md           (documentation)
```

**Advantages:**
- Clean separation
- Own Makefile
- Easy to maintain
- Follows pattern of nd500-dump, nd500-dis

### Option B: In nd500-as Directory
```
src/nd500-as/
├── (existing files...)
└── nd500-opcodes.c     (added file)
```

**Disadvantages:**
- Clutters assembler directory
- Harder to maintain separate build

**Recommendation:** Use Option A (standalone directory)

---

## Files to Include from nd500-as

The tool needs access to these assembler files:

### Headers (Read-only)
```c
#include "../nd500-as/literals.h"   // Constants and macros
#include "../nd500-as/structs.h"    // struct instr definition
```

### Source Files (Need to link or compile together)
```c
// Option 1: Link against assembler object files
// Option 2: Include tables.c source directly
// Option 3: Compile minimal subset
```

**Recommendation:** Compile minimal subset:
```
nd500-opcodes.c         (our main program)
../nd500-as/tables.c    (instruction tables)
```

---

## Instruction Table Structure

### struct instr (from structs.h:72)
```c
struct instr {
    char *name;              // Mnemonic (e.g., ":=", "move", "add")
    char prefixes;           // Data type prefixes (D_BI, D_BY, D_H, D_W, D_F, D_D, R_N)
    char variants;           // Number of opcode variants
    unsigned short *codes;   // Pointer to code_tab[] with opcodes
    char nr_oprnd;          // Number of operands
    unsigned int *operands;  // Pointer to oprnd_tab[] with operand templates
    struct instr *next;     // Hash table next pointer
};
```

### Tables Available
```c
extern struct instr instr_tab[];       // 241 instructions
extern unsigned short code_tab[];      // Opcode values
extern unsigned int oprnd_tab[];       // Operand type templates
```

---

## Output Format

### Based on DecodedInstruction (from DECODED_INSTRUCTION_ANALYSIS.md)

```c
typedef struct {
    // Instruction identification
    char mnemonic[16];          // e.g., "move", "add"
    uint16_t opcode;            // Base opcode value
    
    // Data type and register
    DataType data_type;         // BI, BY, H, W, F, D
    uint8_t register_num;       // 0=none, 1-4=r1-r4
    
    // Variants
    uint8_t variant_number;     // Which variant (0-7 for DTS, 0-31 for direct)
    uint8_t total_variants;     // Total number of variants
    
    // Operands
    uint8_t operand_count;      // Number of operands
    uint32_t operand_types[4];  // Template for each operand
    
    // Prefixes supported
    uint8_t supports_BI:1;
    uint8_t supports_BY:1;
    uint8_t supports_H:1;
    uint8_t supports_W:1;
    uint8_t supports_F:1;
    uint8_t supports_D:1;
    uint8_t needs_register:1;
    
} InstructionMetadata;
```

### Output Formats

#### Format 1: Human-Readable (Default)
```
Instruction: :=
  Mnemonic: :=
  Prefixes: D_BI|D_BY|D_H|D_W|D_F|D_D|R_N
  Variants: 14 (6 DTS variants × 1 direct + 6 + 2)
  Opcodes: 0xFC04, 0x0004, 0x0008, 0x000C, 0x0010, 0x0014, ...
  Operands: 1
    Operand 0: O_ALL (any addressing mode)

Instruction: move
  Mnemonic: move
  Prefixes: D_BI|D_BY|D_H|D_W|D_F|D_D
  Variants: 6
  Opcodes: 0xFC0B, 0x0019, 0xFC14, 0x001A, 0x001B, 0x002C
  Operands: 2
    Operand 0: O_ALL (source)
    Operand 1: O_ALL (destination)
```

#### Format 2: CSV
```csv
Mnemonic,Prefixes,Variants,BaseOpcode,Operands,OperandTypes
:=,D_BI|D_BY|D_H|D_W|D_F|D_D|R_N,14,0xFC04,1,"O_ALL"
move,D_BI|D_BY|D_H|D_W|D_F|D_D,6,0xFC0B,2,"O_ALL,O_ALL"
```

#### Format 3: JSON
```json
{
  "instructions": [
    {
      "mnemonic": ":=",
      "prefixes": ["D_BI", "D_BY", "D_H", "D_W", "D_F", "D_D", "R_N"],
      "variants": 14,
      "opcodes": ["0xFC04", "0x0004", "0x0008", ...],
      "operands": 1,
      "operand_types": ["O_ALL"]
    }
  ]
}
```

#### Format 4: C Header (for emulator/disassembler)
```c
// Auto-generated instruction metadata
const InstructionMetadata nd500_metadata[] = {
    {":=", 0xFC04, TYPE_BI, 1, 0, 14, 1, {O_ALL}, 1,1,1,1,1,1,1},
    {"move", 0xFC0B, TYPE_BI, 0, 0, 6, 2, {O_ALL, O_ALL}, 1,1,1,1,1,1,0},
    // ... 241 entries ...
};
```

#### Format 5: C# Emulator Format
```csharp
// Auto-generated ND-500 instruction set for C# emulator
// Generated from NDIX-C assembler tables

using ND500Emulator.Core;

namespace ND500Emulator.Instructions
{
    public static class InstructionSet
    {
        public static void Initialize(InstructionDictionary dict)
        {
            // Load instruction (bi variant, r1-r4)
            dict.AddToDictionary(new Instruction(0xFC04, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 0));
            dict.AddToDictionary(new Instruction(0xFC05, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 1));
            dict.AddToDictionary(new Instruction(0xFC06, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 2));
            dict.AddToDictionary(new Instruction(0xFC07, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 3));
            
            // Load instruction (by variant, r1-r4)
            dict.AddToDictionary(new Instruction(0x0004, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 4));
            dict.AddToDictionary(new Instruction(0x0005, ":=", AssignTo, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 5));
            
            // Move instruction
            dict.AddToDictionary(new Instruction(0xFC0B, "move", Move, D_BI + D_BY + D_H + D_W + D_F + D_D, 2, 0));
            dict.AddToDictionary(new Instruction(0x0019, "move", Move, D_BI + D_BY + D_H + D_W + D_F + D_D, 2, 1));
            
            // Add instruction
            dict.AddToDictionary(new Instruction(0xFC20, "add", Add, D_BI + D_BY + D_H + D_W + D_F + D_D + R_N, 1, 0));
            
            // ... (241 mnemonics × variants = ~1500+ instructions)
        }
    }
}
```

**Constructor Signature:**
```csharp
public Instruction(
    ushort opcode,              // Opcode value (0xFC04)
    string opcodeName,          // Mnemonic (":=")
    VoidDelegate operationsLogic, // Function name (AssignTo)
    uint prefixes,              // Numeric prefix value (calculated)
    byte operandCount,          // Number of operands (1)
    byte variant                // Variant number (0-15)
)
```

**Mnemonic to Function Name Mapping:**
```csharp
// Special cases requiring name translation
:=     → AssignTo
=:     → AssignFrom  
+      → Add
-      → Subtract
*      → Multiply
/      → Divide
if<go  → IfLessThanGo
if>=go → IfGreaterEqualGo
...    → (other translations as needed)
```

**Prefix Calculation:**
```csharp
// In C# emulator, define constants:
const uint D_BI = 0x01;
const uint D_BY = 0x02;
const uint D_H  = 0x04;
const uint D_W  = 0x08;
const uint D_F  = 0x10;
const uint D_D  = 0x20;
const uint R_N  = 0x40;

// Then the expression evaluates at compile time:
uint prefixes = D_BI + D_BY + D_H + D_W + D_F + D_D + R_N;
// Result: 0x7F
```

---

## Extended C# Instruction Class

### Available Metadata from struct instr

From `src/nd500-as/structs.h:72`, each instruction has:

```c
struct instr {
    char *name;              // Mnemonic
    char prefixes;           // Data type prefix mask (8 bits)
    char variants;           // Variant count (8 bits: 5 bits direct, 3 bits DTS)
    unsigned short *codes;   // Array of opcode values
    char nr_oprnd;          // Number of operands (0-4)
    unsigned int *operands;  // Array of operand type templates
    struct instr *next;     // (Hash table, not useful for emulator)
};
```

### Extended C# Instruction Class

```csharp
//
// SPDX-License-Identifier: MIT
// Copyright (c) 1985-2026 Ronny Hansen 
// HackerCorp Labs — https://github.com/HackerCorpLabs
// RetroCore -- Emulating yesterday's technology with today's code
//

using Emulated.HW.Common.CPU;

namespace Emulated.HW.ND.CPU.ND500
{
    public partial class Instruction : InstructionBase
    {
        // From struct instr.name
        public string Mnemonic { get; set; }  // Original mnemonic from assembler
        
        // From struct instr.prefixes (8-bit mask)
        public string PrefixExpression { get; set; }  // "D_BI + D_BY + D_H + D_W"
        public byte PrefixMask { get; set; }          // Numeric value (0x7F)
        public bool SupportsBitOps { get; set; }      // D_BI flag
        public bool SupportsByteOps { get; set; }     // D_BY flag
        public bool SupportsHalfwordOps { get; set; } // D_H flag
        public bool SupportsWordOps { get; set; }     // D_W flag
        public bool SupportsFloatOps { get; set; }    // D_F flag
        public bool SupportsDoubleOps { get; set; }   // D_D flag
        public bool NeedsRegister { get; set; }       // R_N flag
        
        // From struct instr.variants (8-bit field)
        public byte VariantField { get; set; }        // Raw variant byte
        public byte DTSVariantCount { get; set; }     // Bits 2-0: data type variants
        public byte DirectVariantCount { get; set; }  // Bits 7-3: direct operand variants
        public byte TotalVariantCount { get; set; }   // DTS × Direct
        public byte ThisVariantNumber { get; set; }   // Which variant this is (0-N)
        
        // From struct instr.codes
        public ushort BaseOpcode { get; set; }        // First opcode value
        public ushort[] AllOpcodes { get; set; }      // All variant opcodes
        
        // From struct instr.nr_oprnd
        public byte OperandCount { get; set; }        // Number of operands
        
        // From struct instr.operands
        public uint[] OperandTemplates { get; set; }  // Operand type masks
        public string[] OperandTypeNames { get; set; } // Human-readable types
        
        // Derived/computed fields
        public VoidDelegate Execute { get; set; }     // Execution function
        public string FunctionName { get; set; }      // C# function name
        public byte OpcodeLength { get; set; }        // 1 or 2 bytes
        public bool IsShortOpcode { get; set; }       // < 0xF000
        public bool IsLongOpcode { get; set; }        // >= 0xF000
        
        // Original fields
        public ushort OpCode { get; set; }            // Same as BaseOpcode
        public string OpCodeName { get; set; }        // Same as Mnemonic

        /// <summary>
        /// Full constructor with all metadata
        /// </summary>
        public Instruction(
            ushort opcode,                  // Opcode value
            string mnemonic,                // Original mnemonic (:=, move, etc.)
            string functionName,            // C# function name (AssignTo, Move, etc.)
            VoidDelegate operationsLogic,   // Execution function delegate
            string prefixExpression,        // "D_BI + D_BY + D_H + ..."
            byte prefixMask,                // Numeric prefix value
            byte operandCount,              // Number of operands
            byte variantNumber,             // This variant number
            byte totalVariants,             // Total variant count
            uint[] operandTemplates,        // Operand type masks
            string[] operandTypeNames,      // Operand type descriptions
            bool supportsBit,               // Individual prefix flags
            bool supportsByte,
            bool supportsHalfword,
            bool supportsWord,
            bool supportsFloat,
            bool supportsDouble,
            bool needsRegister
        )
        {
            // Core identification
            OpCode = opcode;
            BaseOpcode = opcode;
            Mnemonic = mnemonic;
            OpCodeName = mnemonic;
            FunctionName = functionName;
            Execute = operationsLogic;
            
            // Prefix information
            PrefixExpression = prefixExpression;
            PrefixMask = prefixMask;
            SupportsBitOps = supportsBit;
            SupportsByteOps = supportsByte;
            SupportsHalfwordOps = supportsHalfword;
            SupportsWordOps = supportsWord;
            SupportsFloatOps = supportsFloat;
            SupportsDoubleOps = supportsDouble;
            NeedsRegister = needsRegister;
            
            // Variant information
            ThisVariantNumber = variantNumber;
            TotalVariantCount = totalVariants;
            
            // Operand information
            OperandCount = operandCount;
            OperandTemplates = operandTemplates;
            OperandTypeNames = operandTypeNames;
            
            // Computed fields
            OpcodeLength = (byte)(opcode >= 0xF000 ? 2 : 1);
            IsShortOpcode = opcode < 0xF000;
            IsLongOpcode = opcode >= 0xF000;
        }

        /// <summary>
        /// Simplified constructor for basic usage (backward compatible)
        /// </summary>
        public Instruction(
            ushort opcode,
            string opcodeName,
            VoidDelegate operationsLogic,
            string prefixes,
            byte operandCount,
            byte variant
        )
            : this(
                opcode,
                opcodeName,
                MapMnemonicToFunctionName(opcodeName),
                operationsLogic,
                prefixes,
                CalculatePrefixMask(prefixes),
                operandCount,
                variant,
                0,  // Total variants - calculated later
                new uint[operandCount],  // Empty templates
                new string[operandCount], // Empty names
                prefixes.Contains("D_BI"),
                prefixes.Contains("D_BY"),
                prefixes.Contains("D_H"),
                prefixes.Contains("D_W"),
                prefixes.Contains("D_F"),
                prefixes.Contains("D_D"),
                prefixes.Contains("R_N")
            )
        {
        }
        
        /// <summary>
        /// Map mnemonic to valid C# function name
        /// </summary>
        private static string MapMnemonicToFunctionName(string mnemonic)
        {
            // Dictionary for special cases
            var mapping = new Dictionary<string, string>
            {
                {":=", "AssignTo"},
                {"=:", "AssignFrom"},
                {"b:=", "BaseAssignTo"},
                {"b=:", "BaseAssignFrom"},
                {"r:=", "RecordAssignTo"},
                {"r=:", "RecordAssignFrom"},
                {"+", "Add"},
                {"-", "Subtract"},
                {"*", "Multiply"},
                {"/", "Divide"},
                {"if<go", "IfLessThanGo"},
                {"if<=go", "IfLessEqualGo"},
                {"if=go", "IfEqualGo"},
                {"if<>go", "IfNotEqualGo"},
                {"if>=go", "IfGreaterEqualGo"},
                {"if>go", "IfGreaterThanGo"},
                // Add more as needed
            };
            
            return mapping.ContainsKey(mnemonic) ? mapping[mnemonic] : 
                   char.ToUpper(mnemonic[0]) + mnemonic.Substring(1);
        }
        
        /// <summary>
        /// Calculate numeric prefix mask from expression string
        /// </summary>
        private static byte CalculatePrefixMask(string prefixExpr)
        {
            byte mask = 0;
            if (prefixExpr.Contains("D_BI")) mask |= 0x01;
            if (prefixExpr.Contains("D_BY")) mask |= 0x02;
            if (prefixExpr.Contains("D_H"))  mask |= 0x04;
            if (prefixExpr.Contains("D_W"))  mask |= 0x08;
            if (prefixExpr.Contains("D_F"))  mask |= 0x10;
            if (prefixExpr.Contains("D_D"))  mask |= 0x20;
            if (prefixExpr.Contains("R_N"))  mask |= 0x40;
            return mask;
        }
    }
    
    /// <summary>
    /// Prefix constants (match assembler values from literals.h)
    /// </summary>
    public static class InstructionPrefixes
    {
        public const uint D_BI = 0x01;  // Bit operations
        public const uint D_BY = 0x02;  // Byte operations
        public const uint D_H  = 0x04;  // Halfword operations
        public const uint D_W  = 0x08;  // Word operations
        public const uint D_F  = 0x10;  // Float operations
        public const uint D_D  = 0x20;  // Double operations
        public const uint R_N  = 0x40;  // Needs register number
    }
}
```

---

## nd500-opcodes Tool Output for C#

### C# Format Output
```csharp
// Auto-generated ND-500 instruction set
// Source: NDIX-C Assembler Tables (tables.c, instrtab.h, codetab.h)
// Generated: 2025-10-11
// Instructions: 241 mnemonics, ~1500 total variants

using Emulated.HW.Common.CPU;
using ND500Emulator.Instructions;

namespace Emulated.HW.ND.CPU.ND500
{
    public static class InstructionSetInitializer
    {
        public static void InitializeInstructions(InstructionDictionary dict)
        {
            // ═══════════════════════════════════════════════════════
            // Instruction: := (Load to register)
            // Base mnemonic: :=
            // Function: AssignTo
            // Prefixes: D_BI + D_BY + D_H + D_W + D_F + D_D + R_N
            // Variants: 14 total (6 data types × register 1-4, but not all combos)
            // Operands: 1
            // ═══════════════════════════════════════════════════════
            
            dict.AddToDictionary(new Instruction(
                0xFC04,                                  // opcode
                ":=",                                    // mnemonic
                "AssignTo",                              // functionName
                InstructionHandlers.AssignTo,            // operationsLogic
                "D_BI + D_BY + D_H + D_W + D_F + D_D + R_N",  // prefixExpression
                0x7F,                                    // prefixMask
                1,                                       // operandCount
                0,                                       // thisVariantNumber (BI1)
                14,                                      // totalVariants
                new uint[] {0xFFFFFFFF},                // operandTemplates (O_ALL)
                new string[] {"O_ALL"},                 // operandTypeNames
                true, true, true, true, true, true, true  // prefix bools
            ));
            
            dict.AddToDictionary(new Instruction(
                0xFC05, ":=", "AssignTo", InstructionHandlers.AssignTo,
                "D_BI + D_BY + D_H + D_W + D_F + D_D + R_N", 0x7F,
                1, 1, 14,
                new uint[] {0xFFFFFFFF}, new string[] {"O_ALL"},
                true, true, true, true, true, true, true
            ));
            
            // ... Continue for all 14 variants of := ...
            
            // ═══════════════════════════════════════════════════════
            // Instruction: move (Move data)
            // Base mnemonic: move
            // Function: Move
            // Prefixes: D_BI + D_BY + D_H + D_W + D_F + D_D
            // Variants: 6 total (6 data types)
            // Operands: 2 (source, destination)
            // ═══════════════════════════════════════════════════════
            
            dict.AddToDictionary(new Instruction(
                0xFC0B, "move", "Move", InstructionHandlers.Move,
                "D_BI + D_BY + D_H + D_W + D_F + D_D", 0x3F,
                2, 0, 6,
                new uint[] {0xFFFFFFFF, 0xFFFFFFFF},
                new string[] {"O_ALL (source)", "O_ALL (dest)"},
                true, true, true, true, true, true, false
            ));
            
            // ... more instructions ...
        }
    }
}
```

### Mnemonic to Function Name Mapping

The tool will include this mapping table:

```c
// In nd500-opcodes.c

typedef struct {
    const char *mnemonic;
    const char *csharp_name;
} MnemonicMapping;

const MnemonicMapping mnemonic_map[] = {
    {":=",      "AssignTo"},
    {"=:",      "AssignFrom"},
    {"b:=",     "BaseAssignTo"},
    {"b=:",     "BaseAssignFrom"},
    {"r:=",     "RecordAssignTo"},
    {"r=:",     "RecordAssignFrom"},
    {"+",       "Add"},
    {"-",       "Subtract"},
    {"*",       "Multiply"},
    {"/",       "Divide"},
    {"%",       "Modulo"},
    {"if<go",   "IfLessThanGo"},
    {"if<=go",  "IfLessEqualGo"},
    {"if=go",   "IfEqualGo"},
    {"if<>go",  "IfNotEqualGo"},
    {"if>=go",  "IfGreaterEqualGo"},
    {"if>go",   "IfGreaterThanGo"},
    {"~",       "BitwiseNot"},
    {"&",       "BitwiseAnd"},
    {"|",       "BitwiseOr"},
    {"^",       "BitwiseXor"},
    {NULL, NULL}
};

const char* map_mnemonic_to_csharp(const char *mnemonic) {
    for (int i = 0; mnemonic_map[i].mnemonic != NULL; i++) {
        if (strcmp(mnemonic, mnemonic_map[i].mnemonic) == 0) {
            return mnemonic_map[i].csharp_name;
        }
    }
    
    // Default: capitalize first letter
    // move → Move, add → Add, etc.
    static char buf[64];
    strcpy(buf, mnemonic);
    buf[0] = toupper(buf[0]);
    return buf;
}
```

### Operand Template Decoding

```c
const char* decode_operand_template(unsigned int template) {
    static char buf[512];
    buf[0] = '\0';
    
    // Check for O_ALL (most common)
    if (template == 0xFFFFFFFF) {
        return "O_ALL";
    }
    
    // Decode individual flags
    if (template & O_LOC) strcat(buf, "O_LOC|");
    if (template & O_REC) strcat(buf, "O_REC|");
    if (template & O_CON) strcat(buf, "O_CON|");
    if (template & O_REG) strcat(buf, "O_REG|");
    if (template & O_PRE) strcat(buf, "O_PRE|");
    if (template & O_ABS) strcat(buf, "O_ABS|");
    if (template & O_LOCIND) strcat(buf, "O_LOCIND|");
    if (template & O_LOCPI) strcat(buf, "O_LOCPI|");
    if (template & O_LIP__O_LOCINDPI) strcat(buf, "O_LOCINDPI|");
    if (template & O_ABSPI) strcat(buf, "O_ABSPI|");
    if (template & O_ALT) strcat(buf, "O_ALT|");
    if (template & O_DES) strcat(buf, "O_DES|");
    if (template & O_DIR) strcat(buf, "O_DIR|");
    
    // Remove trailing |
    if (buf[0]) buf[strlen(buf)-1] = '\0';
    
    return buf;
}
```

### Complete C# Output Example

```csharp
// Generated by nd500-opcodes -f csharp

using Emulated.HW.Common.CPU;

namespace Emulated.HW.ND.CPU.ND500.Generated
{
    /// <summary>
    /// Auto-generated ND-500 instruction set initialization
    /// Source: NDIX-C Assembler Tables
    /// Total: 241 base mnemonics, ~1500 variants
    /// </summary>
    public static class InstructionSetInitializer
    {
        public static void Initialize(InstructionDictionary dict)
        {
            // Instruction 0: := (Load)
            // Variants: 14 (BI1-BI4, BY1-BY4, H1-H4, W1-W4, F1-F4, D1-D4)
            dict.AddToDictionary(new Instruction(0xFC04, ":=", "AssignTo", InstructionHandlers.AssignTo, "D_BI + D_BY + D_H + D_W + D_F + D_D + R_N", 0x7F, 1, 0, 14, new uint[] {0xFFFFFFFF}, new string[] {"source/r/t"}, true, true, true, true, true, true, true));
            dict.AddToDictionary(new Instruction(0xFC05, ":=", "AssignTo", InstructionHandlers.AssignTo, "D_BI + D_BY + D_H + D_W + D_F + D_D + R_N", 0x7F, 1, 1, 14, new uint[] {0xFFFFFFFF}, new string[] {"source/r/t"}, true, true, true, true, true, true, true));
            // ... (variants 2-13) ...
            
            // Instruction 1: b:= (Load base register)
            // Variants: 1
            dict.AddToDictionary(new Instruction(0xFC08, "b:=", "BaseAssignTo", InstructionHandlers.BaseAssignTo, "0", 0x00, 1, 0, 1, new uint[] {0xFFFFFFFF}, new string[] {"source/r/W"}, false, false, false, false, false, false, false));
            
            // Instruction 2: r:= (Load record register)
            // Variants: 1
            dict.AddToDictionary(new Instruction(0x0018, "r:=", "RecordAssignTo", InstructionHandlers.RecordAssignTo, "0", 0x00, 1, 0, 1, new uint[] {0xFFFFFFFF}, new string[] {"source/r/W"}, false, false, false, false, false, false, false));
            
            // Instruction 3: =: (Store)
            // Variants: 12 (BI1-BI4, BY1-BY4, H1-H4, W1-W4, F1-F4, D1-D4)
            dict.AddToDictionary(new Instruction(0xFC0C, "=:", "AssignFrom", InstructionHandlers.AssignFrom, "D_BI + D_BY + D_H + D_W + D_F + D_D + R_N", 0x7F, 1, 0, 12, new uint[] {0xFFFFFFFE}, new string[] {"dest/w/t"}, true, true, true, true, true, true, true));
            // ... (more variants) ...
            
            // Instruction: move
            // Variants: 6
            dict.AddToDictionary(new Instruction(0xFC0B, "move", "Move", InstructionHandlers.Move, "D_BI + D_BY + D_H + D_W + D_F + D_D", 0x3F, 2, 0, 6, new uint[] {0xFFFFFFFF, 0xFFFFFFFE}, new string[] {"source/r/t", "dest/w/t"}, true, true, true, true, true, true, false));
            dict.AddToDictionary(new Instruction(0x0019, "move", "Move", InstructionHandlers.Move, "D_BI + D_BY + D_H + D_W + D_F + D_D", 0x3F, 2, 1, 6, new uint[] {0xFFFFFFFF, 0xFFFFFFFE}, new string[] {"source/r/t", "dest/w/t"}, false, true, true, true, true, true, false));
            // ... (4 more move variants) ...
            
            // ... (238 more base instructions with variants) ...
        }
    }
}
```

---

## Tool Command Line for C# Output

```bash
# Generate C# initialization code
nd500-opcodes -f csharp -o InstructionSetInitializer.cs

# With custom namespace
nd500-opcodes -f csharp --namespace "MyEmulator.CPU.ND500" -o Instructions.cs

# With verbose comments
nd500-opcodes -f csharp --verbose -o InstructionSet.cs
```

---

## Additional C# Helper Class

The tool will also generate operand template constants:

```csharp
namespace Emulated.HW.ND.CPU.ND500.Generated
{
    /// <summary>
    /// Operand type template constants (from literals.h)
    /// </summary>
    public static class OperandTemplates
    {
        // Addressing modes
        public const uint O_ALL = 0xFFFFFFFF;  // Any addressing mode
        public const uint O_LOC = 0x00000001;  // Local (b.xxx)
        public const uint O_REC = 0x00000002;  // Record (r.xxx)
        public const uint O_CON = 0x00000004;  // Constant ($xxx)
        public const uint O_REG = 0x00000008;  // Register (r1-r4)
        public const uint O_PRE = 0x00000010;  // Pre-indexed (rN.xxx)
        public const uint O_ABS = 0x00000020;  // Absolute address
        public const uint O_LOCIND = 0x00000040;  // Local indirect
        public const uint O_LOCPI = 0x00000080;   // Local post-indexed
        public const uint O_LOCINDPI = 0x00000100; // Local indirect post-indexed
        public const uint O_ABSPI = 0x00000200;    // Absolute post-indexed
        public const uint O_ALT = 0x00000400;      // Alternative domain
        public const uint O_DES = 0x00000800;      // Descriptor
        public const uint O_DIR = 0x00001000;      // Direct operand
        
        // Size specifiers
        public const uint O_SS = 0x00010000;  // Short (6-bit)
        public const uint O_BS = 0x00020000;  // Byte
        public const uint O_HS = 0x00040000;  // Halfword
        public const uint O_WS = 0x00080000;  // Word
        public const uint O_FS = 0x00100000;  // Float
        public const uint O_DS = 0x00200000;  // Double
    }
}
```

---

## Implementation in nd500-opcodes.c

### C# Format Generation Function

```c
void print_csharp_format(FILE *out) {
    int count = 0;
    
    // Count instructions
    while (instr_tab[count].name != NULL) count++;
    
    // Header
    fprintf(out, "// Auto-generated ND-500 instruction set\n");
    fprintf(out, "// Source: NDIX-C Assembler Tables\n");
    fprintf(out, "// Generated: %s\n", __DATE__);
    fprintf(out, "// Instructions: %d mnemonics\n\n", count);
    
    fprintf(out, "using Emulated.HW.Common.CPU;\n\n");
    fprintf(out, "namespace Emulated.HW.ND.CPU.ND500.Generated\n{\n");
    fprintf(out, "    public static class InstructionSetInitializer\n");
    fprintf(out, "    {\n");
    fprintf(out, "        public static void Initialize(InstructionDictionary dict)\n");
    fprintf(out, "        {\n");
    
    // For each instruction
    for (int i = 0; i < count; i++) {
        struct instr *instr = &instr_tab[i];
        
        // Calculate variants
        int dts_variants = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
        int dir_variants = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
        int total_variants = dts_variants * dir_variants;
        
        // Add comment block
        fprintf(out, "\n            // ═══ %s ═══\n", instr->name);
        fprintf(out, "            // Variants: %d total\n", total_variants);
        fprintf(out, "            // Operands: %d\n", instr->nr_oprnd);
        
        // Generate entry for each variant
        for (int v = 0; v < total_variants; v++) {
            ushort opcode = instr->codes[v];
            const char *func_name = map_mnemonic_to_csharp(instr->name);
            const char *prefix_expr = build_prefix_expression(instr->prefixes);
            byte prefix_mask = instr->prefixes;
            
            fprintf(out, "            dict.AddToDictionary(new Instruction(\n");
            fprintf(out, "                0x%04X,  // opcode\n", opcode);
            fprintf(out, "                \"%s\",  // mnemonic\n", instr->name);
            fprintf(out, "                \"%s\",  // functionName\n", func_name);
            fprintf(out, "                InstructionHandlers.%s,  // operationsLogic\n", func_name);
            fprintf(out, "                \"%s\",  // prefixExpression\n", prefix_expr);
            fprintf(out, "                0x%02X,  // prefixMask\n", prefix_mask);
            fprintf(out, "                %d,  // operandCount\n", instr->nr_oprnd);
            fprintf(out, "                %d,  // thisVariantNumber\n", v);
            fprintf(out, "                %d,  // totalVariants\n", total_variants);
            
            // Operand templates
            fprintf(out, "                new uint[] {");
            for (int o = 0; o < instr->nr_oprnd; o++) {
                fprintf(out, "0x%08X%s", instr->operands[o], 
                        o < instr->nr_oprnd-1 ? ", " : "");
            }
            fprintf(out, "},\n");
            
            // Operand type names
            fprintf(out, "                new string[] {");
            for (int o = 0; o < instr->nr_oprnd; o++) {
                fprintf(out, "\"%s\"%s", decode_operand_template(instr->operands[o]),
                        o < instr->nr_oprnd-1 ? ", " : "");
            }
            fprintf(out, "},\n");
            
            // Prefix bools
            fprintf(out, "                %s, %s, %s, %s, %s, %s, %s  // prefix support flags\n",
                    (prefix_mask & D_BI) ? "true" : "false",
                    (prefix_mask & D_BY) ? "true" : "false",
                    (prefix_mask & D_H)  ? "true" : "false",
                    (prefix_mask & D_W)  ? "true" : "false",
                    (prefix_mask & D_F)  ? "true" : "false",
                    (prefix_mask & D_D)  ? "true" : "false",
                    (prefix_mask & R_N)  ? "true" : "false");
            fprintf(out, "            ));\n");
        }
    }
    
    fprintf(out, "        }\n");
    fprintf(out, "    }\n");
    fprintf(out, "}\n");
}

const char* build_prefix_expression(byte prefix_mask) {
    static char buf[256];
    buf[0] = '\0';
    int first = 1;
    
    if (prefix_mask & D_BI) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_BI");
        first = 0;
    }
    if (prefix_mask & D_BY) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_BY");
        first = 0;
    }
    if (prefix_mask & D_H) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_H");
        first = 0;
    }
    if (prefix_mask & D_W) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_W");
        first = 0;
    }
    if (prefix_mask & D_F) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_F");
        first = 0;
    }
    if (prefix_mask & D_D) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "D_D");
        first = 0;
    }
    if (prefix_mask & R_N) {
        if (!first) strcat(buf, " + ");
        strcat(buf, "R_N");
        first = 0;
    }
    
    if (buf[0] == '\0') {
        strcpy(buf, "0");  // No prefixes
    }
    
    return buf;
}
```

---

## Implementation Plan

### Directory Structure
```
src/nd500-opcodes/
├── nd500-opcodes.c      (main program)
├── Makefile             (builds tool)
└── README.md            (documentation)
```

### Main Program Structure

```c
// nd500-opcodes.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Include assembler headers (read-only)
#include "../nd500-as/literals.h"
#include "../nd500-as/structs.h"

// Declare external tables from nd500-as
extern struct instr instr_tab[];
extern unsigned short code_tab[];
extern unsigned int oprnd_tab[];

// Output format enumeration
typedef enum {
    FORMAT_TEXT,
    FORMAT_CSV,
    FORMAT_JSON,
    FORMAT_C_HEADER
} OutputFormat;

// Function prototypes
void print_instruction_text(struct instr *instr, int index);
void print_instruction_csv(struct instr *instr, int index);
void print_instruction_json(struct instr *instr, int index, int is_last);
void print_instruction_c_header(struct instr *instr, int index);
char *prefix_string(char prefixes);
char *operand_type_string(unsigned int op_type);
void print_all_opcodes(struct instr *instr);

int main(int argc, char *argv[]) {
    FILE *output = stdout;
    OutputFormat format = FORMAT_TEXT;
    int count = 0;
    
    // Parse command line
    // -f text|csv|json|c  : output format
    // -o filename         : output file
    
    // Count instructions
    while (instr_tab[count].name != NULL) {
        count++;
    }
    
    printf("Total instructions: %d\n", count);
    
    // Print header (format-specific)
    
    // Loop through all instructions
    for (int i = 0; i < count; i++) {
        print_instruction_XXX(&instr_tab[i], i);
    }
    
    // Print footer (format-specific)
    
    return 0;
}
```

### Key Functions

#### 1. Extract All Opcodes for an Instruction
```c
void print_all_opcodes(struct instr *instr) {
    int dts_variants = (instr->variants & 0x07);  // Bits 2-0
    int dir_variants = (instr->variants >> 3);    // Bits 7-3
    int total = (dts_variants ? dts_variants : 1) * 
                (dir_variants ? dir_variants : 1);
    
    printf("  Opcodes (%d total): ", total);
    for (int i = 0; i < total; i++) {
        printf("0x%04X ", instr->codes[i]);
    }
    printf("\n");
}
```

#### 2. Decode Prefix Mask
```c
char *prefix_string(char prefixes) {
    static char buf[128];
    buf[0] = '\0';
    
    if (prefixes & D_BI) strcat(buf, "D_BI|");
    if (prefixes & D_BY) strcat(buf, "D_BY|");
    if (prefixes & D_H)  strcat(buf, "D_H|");
    if (prefixes & D_W)  strcat(buf, "D_W|");
    if (prefixes & D_F)  strcat(buf, "D_F|");
    if (prefixes & D_D)  strcat(buf, "D_D|");
    if (prefixes & R_N)  strcat(buf, "R_N|");
    
    // Remove trailing |
    if (buf[0]) buf[strlen(buf)-1] = '\0';
    
    return buf;
}
```

#### 3. Decode Operand Template
```c
char *operand_type_string(unsigned int op_type) {
    static char buf[256];
    buf[0] = '\0';
    
    // Addressing modes
    if (op_type & O_ALL) strcat(buf, "O_ALL|");
    if (op_type & O_LOC) strcat(buf, "O_LOC|");
    if (op_type & O_REC) strcat(buf, "O_REC|");
    if (op_type & O_CON) strcat(buf, "O_CON|");
    if (op_type & O_REG) strcat(buf, "O_REG|");
    // ... more modes ...
    
    // Prefixes
    if (op_type & O_ALT) strcat(buf, "O_ALT|");
    if (op_type & O_DES) strcat(buf, "O_DES|");
    
    // Size specifiers
    if (op_type & O_SS) strcat(buf, ":S|");
    if (op_type & O_BS) strcat(buf, ":B|");
    // ... more sizes ...
    
    if (buf[0]) buf[strlen(buf)-1] = '\0';
    return buf;
}
```

---

## Makefile

```makefile
CC = gcc
CFLAGS = -g -Wall -I../nd500-as -I../include

TARGET = nd500-opcodes
SRCS = nd500-opcodes.c ../nd500-as/tables.c
OBJS = nd500-opcodes.o tables.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)
	cp $(TARGET) ../../bin/

nd500-opcodes.o: nd500-opcodes.c
	$(CC) $(CFLAGS) -c nd500-opcodes.c -o nd500-opcodes.o

tables.o: ../nd500-as/tables.c
	$(CC) $(CFLAGS) -c ../nd500-as/tables.c -o tables.o

clean:
	rm -f $(TARGET) $(OBJS) ../../bin/$(TARGET)

.PHONY: all clean
```

---

## Command Line Interface

```bash
# Default: text format to stdout
nd500-opcodes

# Specific format
nd500-opcodes -f json
nd500-opcodes -f csv
nd500-opcodes -f c

# Output to file
nd500-opcodes -o instructions.txt
nd500-opcodes -f json -o instructions.json
nd500-opcodes -f c -o nd500_instruction_metadata.h

# Filter by mnemonic
nd500-opcodes -m "move"
nd500-opcodes -m ":="

# Filter by prefix
nd500-opcodes -p D_W     # Only word instructions
nd500-opcodes -p D_F     # Only float instructions

# Show only opcodes
nd500-opcodes --opcodes-only
```

---

## Sample Output

### Text Format
```
═══════════════════════════════════════════════════════════════
ND-500 Instruction Set Metadata
Source: NDIX-C Assembler Tables
Total: 241 instructions
═══════════════════════════════════════════════════════════════

[1] :=
─────────────────────────────────────────────────────────────
  Mnemonic:     :=
  Prefixes:     D_BI|D_BY|D_H|D_W|D_F|D_D|R_N
  Variants:     14 total
    DTS variants: 6 (bi, by, h, w, f, d)
    Direct variants: 0
    Register variants: Yes (r1-r4)
  Base opcodes: 0xFC04 (bi), 0x0004 (by), 0x0008 (h), 
                0x000C (w), 0x0010 (f), 0x0014 (d)
  Operands:     1
    [0] O_ALL (any addressing mode, read access)
  
  Full variant list:
    BI1 :=  → 0xFC04
    BI2 :=  → 0xFC05
    BI3 :=  → 0xFC06
    BI4 :=  → 0xFC07
    BY1 :=  → 0x0004
    BY2 :=  → 0x0005
    BY3 :=  → 0x0006
    BY4 :=  → 0x0007
    H1 :=   → 0x0008
    ... (14 total)

[2] b:=
─────────────────────────────────────────────────────────────
  Mnemonic:     b:=
  Prefixes:     (none)
  Variants:     9 total
  Base opcode:  0xFC08
  Operands:     1
    [0] O_ALL

[3] r:=
─────────────────────────────────────────────────────────────
  Mnemonic:     r:=
  Prefixes:     (none)
  Variants:     9 total
  Base opcode:  0x0018
  Operands:     1
    [0] O_ALL

... (241 instructions total)
```

### JSON Format
```json
{
  "source": "NDIX-C Assembler Tables",
  "total_instructions": 241,
  "instructions": [
    {
      "index": 0,
      "mnemonic": ":=",
      "prefixes": {
        "d_bi": true,
        "d_by": true,
        "d_h": true,
        "d_w": true,
        "d_f": true,
        "d_d": true,
        "needs_register": true
      },
      "variants": {
        "dts_count": 6,
        "direct_count": 0,
        "total": 14
      },
      "opcodes": [
        {"prefix": "BI1", "value": "0xFC04"},
        {"prefix": "BI2", "value": "0xFC05"},
        ...
      ],
      "operands": [
        {
          "index": 0,
          "type": "O_ALL",
          "description": "Any addressing mode"
        }
      ]
    }
  ]
}
```

### CSV Format
```csv
Index,Mnemonic,PrefixMask,DTSVariants,DirectVariants,TotalVariants,BaseOpcode,AllOpcodes,OperandCount,OperandTypes
0,:=,0x7E,6,0,14,0xFC04,"0xFC04,0xFC05,...",1,"O_ALL"
1,b:=,0x00,0,9,9,0xFC08,"0xFC08,...",1,"O_ALL"
...
```

---

## Implementation Steps

### Step 1: Create Directory and Files
```bash
mkdir -p src/nd500-opcodes
touch src/nd500-opcodes/nd500-opcodes.c
touch src/nd500-opcodes/Makefile
touch src/nd500-opcodes/README.md
```

### Step 2: Write Main Program
```c
// Includes
// External declarations
// Helper functions
// main() - parse args, loop through instructions, output
```

### Step 3: Create Makefile
- Compile nd500-opcodes.c
- Compile ../nd500-as/tables.c
- Link together
- Install to bin/

### Step 4: Test
```bash
cd src/nd500-opcodes
make
../../bin/nd500-opcodes > output.txt
# Verify 241 instructions listed
```

### Step 5: Update Top-Level Makefile
Add to tools target:
```makefile
tools: nd500-dump nd500-dis nd500-opcodes
```

---

## Benefits

1. **Documentation Generation** - Auto-generate instruction reference
2. **Disassembler Verification** - Verify disassembler tables match assembler
3. **Emulator Development** - Metadata for instruction execution
4. **Debugging** - Understand what opcodes mean
5. **Reference** - Quick lookup of opcode values

---

## Questions to Decide

1. **Output format preference?**
   - Text (human-readable, default)
   - CSV (spreadsheet import)
   - JSON (programmatic access)
   - C header (code generation)

2. **Tool location?**
   - src/nd500-opcodes/ (recommended)
   - src/nd500-as/ (simpler but cluttered)

3. **Scope of output?**
   - All metadata (comprehensive)
   - Just opcodes (simple)
   - DecodedInstruction format (matches emulator needs)

4. **Link strategy?**
   - Compile tables.c separately (clean)
   - Link against nd500-as object files (complex)
   - Copy tables.c (duplicate code)

---

## Recommended Approach

1. **Create** `src/nd500-opcodes/` directory
2. **Include** assembler headers (read-only)
3. **Compile** minimal subset (nd500-opcodes.c + tables.c)
4. **Default** text format to stdout
5. **Support** -f and -o flags for flexibility
6. **Output** DecodedInstruction-compatible metadata

---

## Next Steps

**Once SINTRAN reference data is obtained and assembler is fixed:**

1. Create nd500-opcodes tool
2. Extract all 241 instructions
3. Generate comprehensive metadata file
4. Use for emulator development
5. Verify disassembler accuracy

---

## Estimated Effort

- **Planning:** ✅ Complete (this document)
- **Implementation:** 2-3 hours
- **Testing:** 30 minutes
- **Documentation:** 30 minutes
- **Total:** ~3-4 hours

---

## Alternative: Python Script

Could also be implemented as Python script (simpler, no compilation needed):

```python
# tools/extract_opcode_metadata.py

import sys

# Parse instrtab.h, codetab.h, oprndtab.h
# Generate same output formats
# No compilation needed!
```

**Advantages:**
- No compilation
- Easier string manipulation
- JSON output trivial

**Disadvantages:**
- Doesn't reuse binary tables
- Must parse text files
- Potentially different interpretation

---

## Recommendation

**Implement in C** for accuracy (uses exact same tables as assembler)  
**Add Python version later** if text format is more convenient for documentation

---

## Summary

**Tool Name:** nd500-opcodes  
**Location:** src/nd500-opcodes/  
**Purpose:** Extract instruction metadata from assembler tables  
**Input:** Built-in tables from nd500-as  
**Output:** Text/CSV/JSON/C formats listing all 241 instructions  
**Dependencies:** literals.h, structs.h, tables.c from nd500-as  
**Status:** Ready to implement after assembler is fixed

