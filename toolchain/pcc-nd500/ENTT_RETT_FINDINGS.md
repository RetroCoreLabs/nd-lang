# ENTT/RETT Alignment with YAML Documentation - Final Findings

## Summary

After thorough investigation, I discovered critical misalignments between the assembler JSON specification and the emulator implementation for the `ENTT` (Enter Trap Handler) instruction.

## Root Cause Analysis

### Original Problem
Test file `/tmp/test_both.s` attempted to assemble `entt` WITHOUT operands:
```assembly
.text
test1:
	entt       # ← NO OPERANDS!
test2:
	rett
```

### Assembler Response
Error: "too few operands, should be 2"

**Verdict**: This was CORRECT assembler behavior, not a bug!

## Official YAML/JSON Specification

From `toolchain/pcc-nd500/src/nd500-opcodes/instructions.json`:

### ENTT Specification
```json
{
  "opcode": "0x00BC",
  "mnemonic": "entt",
  "operandCount": 2,
  "operandTemplates": ["0x0001FFE8", "0x0001FFE8"],
  "metadata": [
    "new(OperandRole.Source, OperandAccess.Read, OperandDataTypeConstraint.WordOnly)",
    "new(OperandRole.Source, OperandAccess.Read, OperandDataTypeConstraint.WordOnly)"
  ]
}
```

**Key facts**:
- Opcode: `0x00BC` (188 decimal)
- Operands: **2** (both word-sized, source role)
- Templates: Same for both operands (`0x0001FFE8`)

### RETT Specification
```json
{
  "opcode": "0x0083",
  "mnemonic": "rett",
  "operandCount": 0
}
```

**Key facts**:
- Opcode: `0x0083` (131 decimal)
- Operands: **0** (zero-operand instruction)

## Actual Test File Usage

From `src/nd500-gentest/tests/asm_generated/call/test_call.s`:
```assembly
L1070:
     entt L1071:h,w2    # ENTT with 2 operands: label + register
L1075:
     rett               # RETT with no operands
```

This confirms ENTT takes 2 operands in real usage.

## Binary Verification

Assembled output shows:
- `entt` encodes to opcode: `0xBC` ✓ (matches JSON)
- `rett` encodes to opcode: `0x83` ✓ (matches JSON)

## Emulator Misalignments

### File: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c`

#### Problem 1: Wrong Opcode
```c
// Line 10 - WRONG:
* Opcode: 0xFD3A (hex) / 0176472 (octal) / 64826 (decimal)

// Should be:
* Opcode: 0x00BC (hex) / 000274 (octal) / 188 (decimal)
```

**Impact**: Opcode `0xFD3A` is actually the `CLTE` (Clear Trap Enable) instruction! The emulator will NEVER execute ENTT because it's looking for the wrong opcode.

#### Problem 2: Wrong Operand Count
```c
// Line 9 - WRONG:
* Operands: 0

// Line 68 - WRONG:
* Operand Structure:
* - No operands (zero-operand instruction)

// Line 179 - WRONG:
if (fi->operand_count != 0) {
    printf("[ERROR] ENTT expects 0 operands, got %u at PC=0x%08X\n",
           fi->operand_count, fi->address);
    trap_illegal_operand(cpu, fi->address);
    return;
}
```

**Impact**: Emulator rejects valid ENTT instructions that have 2 operands as per the spec.

## Required Fixes

### Fix 1: Correct Opcode in Emulator
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:10`

```c
-  * Opcode: 0xFD3A (hex) / 0176472 (octal) / 64826 (decimal)
+  * Opcode: 0x00BC (hex) / 000274 (octal) / 188 (decimal)
```

### Fix 2: Correct Operand Count in Documentation
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:9,68`

```c
-  * Operands: 0
+  * Operands: 2

-  * Operand Structure:
-  * - No operands (zero-operand instruction)
+  * Operand Structure:
+  * - Operand 1: Word address (label/address)
+  * - Operand 2: Word value (register/constant)
```

### Fix 3: Update Operand Validation
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:179-184`

```c
-    if (fi->operand_count != 0) {
-        printf("[ERROR] ENTT expects 0 operands, got %u at PC=0x%08X\n",
+    if (fi->operand_count != 2) {
+        printf("[ERROR] ENTT expects 2 operands, got %u at PC=0x%08X\n",
               fi->operand_count, fi->address);
        trap_illegal_operand(cpu, fi->address);
        return;
    }
```

### Fix 4: Add Operand Parsing
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:185+`

```c
    /* Parse operands */
    uint32_t operand1 = fi->operands[0].value;  // First operand (address)
    uint32_t operand2 = fi->operands[1].value;  // Second operand (value)

    /* TODO: Use operands in trap handler setup when infrastructure exists */
    (void)operand1;  // Suppress unused warning
    (void)operand2;  // Suppress unused warning
```

## Verification

### Assembler Status
- ✓ Opcode: `0x00BC` (correct)
- ✓ Operand count: 2 (correct)
- ✓ No changes needed

### Emulator Status
- ❌ Opcode: `0xFD3A` (wrong - is CLTE instruction)
- ❌ Operand count: 0 (wrong - should be 2)
- ❌ Needs fixes

## RETT Status

RETT is correctly aligned:
- JSON: 0 operands, opcode `0x0083`
- Assembler: matches JSON
- Emulator: **needs verification** (check `~/repos/nd500x/src/cpu/instructions/CALL/Rett.c`)

## Next Steps

1. ✅ Assembler - No action needed (already correct)
2. ❌ Emulator - Apply fixes to Entt.c as documented above
3. ⚠️  Emulator - Verify Rett.c aligns with JSON (opcode `0x0083`, 0 operands)
4. ⚠️  Dispatch table - Update opcode mapping in `nd500_instructions.c/h` if needed

## Documentation References

- JSON spec: `toolchain/pcc-nd500/src/nd500-opcodes/instructions.json`
- Assembler table: `toolchain/pcc-nd500/src/nd500-as/instrtab.h`
- Emulator ENTT: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c`
- Emulator RETT: `~/repos/nd500x/src/cpu/instructions/CALL/Rett.c`
- Test usage: `src/nd500-gentest/tests/asm_generated/call/test_call.s`

## Conclusion

The assembler and JSON specification are CORRECT and aligned. The emulator has wrong opcode and operand count for ENTT and needs to be fixed to match the official specification.

The error "too few operands, should be 2" was valid - the test file was trying to use ENTT without its required operands.
