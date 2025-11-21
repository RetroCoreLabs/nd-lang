# ENTT/RETT Instruction Analysis and Required Fixes

## Investigation Summary

### Problem Statement
Attempted to assemble `entt` instruction without operands, which caused a segmentation fault with the error "too few operands, should be 2".

### Documentation Review

#### Official JSON Documentation (`instructions.json`)
```json
{
  "opcode": "0x00BC",
  "mnemonic": "entt",
  "operandCount": 2,
  "operandTemplates": ["0x0001FFE8", "0x0001FFE8"],
  "metadata": ["WordOnly, Source", "WordOnly, Source"]
}

{
  "opcode": "0x0083",
  "mnemonic": "rett",
  "operandCount": 0
}
```

#### Test File Usage (`test_call.s`)
```assembly
entt L1071:h,w2    # ENTT with 2 operands
rett               # RETT with no operands
```

#### Actual Binary Output
- ENTT assembles to opcode: `0xBC`
- RETT assembles to opcode: `0x83`
- Both match JSON documentation ✓

### Critical Findings

#### 1. ENTT Opcode Mismatch in Emulator
**Problem**: Emulator `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:10` claims:
```c
* Opcode: 0xFD3A (hex) / 0176472 (octal) / 64826 (decimal)
```

**Reality**:
- Assembler JSON: `0x00BC` ✓
- Assembler output: `0xBC` ✓
- Opcode `0xFD3A` is actually `clte` (Clear Trap Enable) instruction

**Impact**: Emulator will NEVER execute ENTT instructions because it's looking for the wrong opcode!

#### 2. ENTT Operand Count Mismatch

**Assembler** (was correct):
- instrtab.h:890: `operandCount = 2`
- &oprnd_tab[154]: Pointer to operand definitions

**Emulator** (incorrect):
- Entt.c:8: Claims "Operands: 0"
- Entt.c:179: Traps if operand_count != 0

**JSON** (authoritative):
- `operandCount: 2`
- Two operand templates defined

**Test file** (real usage):
- `entt L1071:h,w2` - clearly 2 operands

**Verdict**: ENTT REQUIRES 2 operands per ND-500 architecture

#### 3. Incorrect Fix Applied

**What I did wrong**:
```diff
- instrtab.h:890: Changed operandCount from 2 to 0
- nd500_instructions.h:760: Changed operand count from 2 to 0
```

**Why it was wrong**:
- JSON documentation clearly states 2 operands
- Test files show actual usage with 2 operands
- Changed assembler to contradict official spec

**Root cause misdiagnosis**:
- The segfault was likely NOT from operand count
- May have been from invalid operand table entries
- Or from trying to assemble without required operands

### Required Fixes

#### Fix 1: Revert Assembler Changes
**File**: `toolchain/pcc-nd500/src/nd500-as/instrtab.h:887-893`

```c
// REVERT TO:
{ "entt",
  0,
  011,
  &code_tab[316],
  2,              // ← Restore to 2 operands
  &oprnd_tab[154], // ← Restore operand table pointer
  NULL
},
```

**Status**: Currently stashed, needs proper revert

#### Fix 2: Revert Disassembler Changes
**File**: `toolchain/pcc-nd500/src/nd500-dis/nd500_instructions.h:760`

```c
// REVERT TO:
{ 0x00BC, "entt", "NONE", 2, 0, 0x00 },  // ← Restore operand count to 2
```

**Status**: Currently stashed, needs proper revert

#### Fix 3: Fix Emulator Opcode
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c:10`

```c
// CHANGE FROM:
* Opcode: 0xFD3A (hex) / 0176472 (octal) / 64826 (decimal)

// TO:
* Opcode: 0x00BC (hex) / 000274 (octal) / 188 (decimal)
```

#### Fix 4: Fix Emulator Operand Count
**File**: `~/repos/nd500x/src/cpu/instructions/CALL/Entt.c`

**Lines to update**:
- Line 8: `* Operands: 0` → `* Operands: 2`
- Line 67: `* - No operands (zero-operand instruction)` → Document 2 operands
- Line 179: Remove trap for operand_count != 0
- Add operand parsing for 2 word operands per JSON templates

#### Fix 5: Investigate Original Segfault

**Next steps**:
1. Unstash changes
2. Revert incorrect fixes
3. Rebuild assembler with correct settings
4. Test assembly of `entt L1071:h,w2` (with operands)
5. If segfault persists, debug operand table at &oprnd_tab[154]

### Open Questions

1. **Was there actually a bug?**
   - Original error: "too few operands, should be 2"
   - This is CORRECT behavior if assembling `entt` without operands
   - Need to verify if original test file had operands or not

2. **Operand template investigation**
   - Template `0x0001FFE8` needs decoding
   - May specify addressing mode constraints
   - Need to verify &oprnd_tab[154] contents

### Alignment with Documentation

**Current status**: ❌ Multiple misalignments

| Component | Opcode | Operands | Status |
|-----------|--------|----------|--------|
| JSON (official) | 0x00BC | 2 | ✓ Authoritative |
| Assembler | 0x00BC | 2→0 (broken) | ❌ Need revert |
| Disassembler | 0x00BC | 2→0 (broken) | ❌ Need revert |
| Emulator | 0xFD3A (wrong!) | 0 (wrong!) | ❌ Need fix |
| Test files | - | 2 (usage) | ✓ Matches JSON |

**After fixes**: All components must align with JSON specification

### Conclusion

The assembler was likely CORRECT before my changes. The error "too few operands, should be 2" was probably valid - ENTT requires 2 operands per the ND-500 architecture specification. The task now is to:

1. Revert my incorrect changes
2. Fix the emulator's wrong opcode and operand handling
3. Verify ENTT can assemble correctly WITH its required 2 operands
