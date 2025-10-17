# SINTRAN ND-500 Assembler Reference Tests

**Purpose:** Test files to assemble with working SINTRAN ND-500 assembler for comparison

**Status:** Ready for testing

---

## Test Files

| File | Instruction | Expected Bytes | Purpose |
|------|-------------|----------------|---------|
| `test_a_local.s` | `w1 := b.20` | `0C C1 14` | LOCAL addressing |
| `test_b_record.s` | `w3 := r.40` | `0E C9 28` | RECORD addressing |
| `test_c_constant.s` | `w1 := $42` | `0C CD 2A` | CONSTANT operand |
| `test_d_two_operands.s` | `w move $8,b.16` | `1A CD 08 C1 10` | Two operands |
| `test_e_register.s` | `w1 := r2` | `0C D1` | REGISTER operand |

---

## How to Use (SINTRAN System)

### Quick Test (Priority 1)

```bash
# Assemble test_a_local.s
sintran_as test_a_local.s -o test_a.o

# Show hex bytes of text section
hexdump -C test_a.o | grep "^00000020"
```

**Expected output line:**
```
00000020  0c c1 14 80 ...
         ^^^^^^^^^ - These 3 bytes are what we need!
```

**Tell us:** `0C C1 14` (just these 3 bytes)

---

### Full Test (All Files)

```bash
#!/bin/bash
# Assemble all test files

for test in test_a_local test_b_record test_c_constant test_d_two_operands test_e_register; do
    echo "Testing $test..."
    sintran_as ${test}.s -o ${test}.o
    echo "Hex bytes:"
    hexdump -C ${test}.o | grep "^00000020" | head -1
    echo ""
done
```

**Save output to:** `sintran_reference_output.txt`

---

## What We Need from You

### Option 1: Just the Hex Bytes (Easiest)

Assemble each test file and tell us the first few bytes from offset 0x20:

```
test_a_local.s:       0C C1 14 80
test_b_record.s:      0E C9 28 80  
test_c_constant.s:    0C CD 2A 80
test_d_two_operands.s: 1A CD 08 C1 10 80
test_e_register.s:    0C D1 80
```

### Option 2: Send the .o Files (Best)

Assemble all 5 test files and send us the `.o` files.  
We'll extract the bytes ourselves!

### Option 3: Run Our Comparison Script

```bash
# Copy test files to SINTRAN system
# Assemble with sintran_as
# Copy .o files back

# Then run:
./tests/tools/test_assembler_operands.sh test_a.o
```

---

## Why These Specific Tests?

### Test A: LOCAL Addressing (HIGHEST PRIORITY)
- Most common addressing mode in C programs
- Currently BROKEN (produces zeros)
- Must fix this for assembler to be usable

### Test B: RECORD Addressing
- Second most common mode
- Also BROKEN (produces zeros)
- Confirms the pattern of the bug

### Test C: CONSTANT Operands
- Partially working (address code present, but wrong position)
- Need to verify correct byte order

### Test D: Two Operands
- Tests if BOTH operands are encoded correctly
- Most complex case
- CRITICAL for real programs

### Test E: Register Operands
- Already works in our assembler
- Reference to verify we didn't break it

---

## Technical Details

### ND-500 Instruction Format

```
[Opcode] [Address Code] [Displacement/Data]
   1-2 bytes    0-1 byte      0-8 bytes
```

### Address Codes (from ND-500 ISA)

| Mode | Address Code | Usage |
|------|-------------|--------|
| LOCAL :B | 0xC1 (301B) | b.xxx byte displacement |
| LOCAL :H | 0xC2 (302B) | b.xxx halfword displacement |
| LOCAL :W | 0xC3 (303B) | b.xxx word displacement |
| RECORD :B | 0xC9 (311B) | r.xxx byte displacement |
| RECORD :H | 0xCA (312B) | r.xxx halfword displacement |
| RECORD :W | 0xCB (313B) | r.xxx word displacement |
| CONSTANT :B | 0xCD (315B) | $xxx byte constant |
| CONSTANT :H | 0xCE (316B) | $xxx halfword constant |
| CONSTANT :W | 0xCF (317B) | $xxx word constant |
| REGISTER | 0xD0-0xD3 (320B-323B) | r1-r4 |

---

## Example: Decoding test_a_local.s

**Source:**
```assembly
w1 := b.20
```

**Expected Binary:**
```
0C C1 14
```

**Breakdown:**
- `0x0C` = Opcode for `w1 :=` (load word to register 1)
- `0xC1` = Address code for LOCAL :B addressing mode
- `0x14` = Displacement value 20 in decimal (0x14 in hex)

**What our broken assembler produces:**
```
0C 00 00
```

**The missing bytes:**
- `0xC1` (address code) → replaced with 0x00
- `0x14` (displacement) → replaced with 0x00

---

## After You Provide Reference

We will:
1. ✅ Compare your bytes with ours
2. ✅ Identify exact missing pattern
3. ✅ Fix the code in optable.c
4. ✅ Rebuild and verify
5. ✅ Test that output matches yours exactly

---

## File Locations

```
tests/tools/sintran_tests/
├── README.md (this file)
├── test_a_local.s
├── test_b_record.s
├── test_c_constant.s
├── test_d_two_operands.s
└── test_e_register.s
```

---

## Contact

Once you have the reference output, run:
```bash
./tests/tools/test_assembler_operands.sh /path/to/reference.o
```

Or just send us the hex bytes or .o files!

**Thank you for helping us fix this bug!** 🙏

