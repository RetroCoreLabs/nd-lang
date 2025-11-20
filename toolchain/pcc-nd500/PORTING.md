# PCC ND-500 Cross-Compiler Porting Guide

## Critical Build Environment Requirements

This toolchain performs **cross-compilation** from a modern host system to the vintage ND-500 architecture. Understanding the architectural differences is crucial for successful builds and debugging.

## Architecture Overview

### Original Design (1980s)
- **Host**: 32-bit big-endian systems (VAX, PDP-11, early UNIX workstations)
- **Target**: 32-bit big-endian ND-500
- **Key assumption**: Host and target have identical byte order and word size
- **Result**: No endianness conversion needed

### Current Environment (2025)
- **Host**: 64-bit little-endian (x86-64, ARM64)
- **Target**: 32-bit big-endian ND-500
- **Key differences**:
  1. **Endianness mismatch**: Little-endian host → Big-endian target
  2. **Word size mismatch**: 64-bit pointers → 32-bit target
  3. **Structure padding**: 64-bit alignment vs 32-bit layout

## Endianness-Critical Code Sections

### 1. Opcode Output (`src/nd500-as/instrs.c:141-176`)

**Issue**: Determining 1-byte vs 2-byte opcodes

**Original logic (big-endian)**:
```c
// Opcode 0x00B8 stored as [00][B8] on big-endian
if (code.ch[0]) {  // Check MSB (ch[0] = 0x00)
    lit_add(2, &code.val);  // 2-byte opcode
} else {
    lit_add(1, &code.ch[1]); // 1-byte opcode (ch[1] = 0xB8)
}
```

**Fixed logic (little-endian)**:
```c
// Opcode 0x00B8 stored as [B8][00] on little-endian
if (code.ch[1]) {  // Check MSB (ch[1] = 0x00)
    lit_add(2, &code.val);  // 2-byte opcode
} else {
    lit_add(1, &code.ch[0]); // 1-byte opcode (ch[0] = 0xB8)
}
```

**Symptoms if wrong**: Instructions output with extra 0x00 bytes, causing misalignment

### 2. Integer Constant Conversion (`src/nd500-as/arithmetic.c:513-556`)

**Issue**: Converting host-endian integers to big-endian target output

**Original logic (big-endian → big-endian)**:
```c
// Value 20 (0x14) stored as [00][00][00][14] on big-endian
// Just return pointer to last byte
return (p + 8 - size);  // Returns pointer to [14]
```

**Fixed logic (little-endian → big-endian)**:
```c
// Value 20 (0x14) stored as [14][00][00][00] on little-endian
// Must reverse bytes for big-endian output
for (i = 0; i < size; i++) {
    result[size - 1 - i] = int_p[i];  // Reverse byte order
}
return result;  // Returns [14] for size=1, [12][34] for 0x1234 size=2
```

**Symptoms if wrong**: Constants have incorrect values (e.g., `ents #335544320` instead of `ents $20`)

## Structure Padding Issues

### 64-bit vs 32-bit Alignment

**Structure in `arithmetic.c`**:
```c
static struct {
    int pad;        // 4 bytes
    union uval val; // 8 bytes (size of double)
} num;
```

**Layout on 32-bit big-endian**:
```
Offset 0-3:  pad
Offset 4-11: val (no padding)
Total: 12 bytes
```

**Layout on 64-bit little-endian**:
```
Offset 0-3:  pad
Offset 4-7:  [PADDING for alignment]
Offset 8-15: val
Total: 16 bytes
```

**Solution**: Use `sizeof()` and direct pointers instead of hardcoded offsets

## Testing for Endianness Issues

### Quick Test Case

Create `/tmp/test_endian.s`:
```assembly
.text
test:
    ents $20
    ret
```

Assemble and verify:
```bash
nd500-as /tmp/test_endian.s -o /tmp/test.o
xxd /tmp/test.o | grep -A1 "PSEG"
# Should show: b8 14 80 00
#              ^^^^^ ENTS opcode + value 20
#                    ^^^^^ RET instruction
```

Disassemble:
```bash
nd500-dis /tmp/test.o
# Should show: ents $20
#              ret
```

**If you see**:
- `ents $0` or `ents #large_number`: Integer constant conversion is wrong
- Extra 0x00 bytes: Opcode output logic is wrong
- Crash/corrupt output: Structure padding assumptions are wrong

## Porting to Other Platforms

### Big-Endian Host (e.g., PowerPC, SPARC, old MIPS)

**IMPORTANT**: The current fixes assume little-endian host!

If building on big-endian host, **REVERT** these changes:

1. **`instrs.c`**: Change back to `if (code.ch[0])` and `&code.ch[1]`
2. **`arithmetic.c`**: Remove byte-swapping loop, use original `return (p + 8 - size)`

### Detection at Build Time

Consider adding to Makefile:
```makefile
ENDIAN := $(shell echo -n I | od -to2 | awk 'FNR==1{ print substr($$2,6,1)}')
ifeq ($(ENDIAN),1)
    $(info Building on little-endian host)
    CFLAGS += -DLITTLE_ENDIAN_HOST
else
    $(info Building on big-endian host)
    CFLAGS += -DBIG_ENDIAN_HOST
endif
```

Then use `#ifdef LITTLE_ENDIAN_HOST` to conditionally compile the byte-swapping code.

## Known Issues

### Forward References in Assembly

The assembler has issues with forward symbol references in CONSTANT_SHORT contexts:

```assembly
_start:
    ents $LFU1      # LFU1 not yet defined - may fail!
    ...
    .set LFU1, 20   # Defined after use
```

**Workaround**: Define symbols before use, or use literal values for critical code

### Floating Point

Floating-point constants are **NOT** currently converted between host and target formats. The code explicitly disables Bleasdale float conversion:

```c
// Do not convert Bleasdale float to ND500 float as not Cross-ass.
```

If you need FP constant conversion, additional work is required.

## Validation Checklist

Before committing changes that might affect endianness:

- [ ] Build on little-endian x86-64
- [ ] Run test case above
- [ ] Verify `ents $20` disassembles correctly
- [ ] Check `xxd` output shows `b8 14` not `b8 00`
- [ ] If possible, test on big-endian system with reverted changes
- [ ] Document any new endianness assumptions

## Historical Context

### The Original "Little-Endian Fix" Bug (Oct 2025)

An LLM-generated commit (da6a8ced) attempted to "fix" the assembler for little-endian hosts but actually **broke** it:

**Broken "fix" in `arithmetic.c`**:
```c
/* Little-endian fix: Return pointer to val.i directly (LSB first) */
return (unsigned char *)&num.val.i;  // WRONG!
```

This assumed little-endian output was correct, but ND-500 is big-endian!

**Broken "fix" in `instrs.c`**:
```c
/* Little-endian fix: check high byte (ch[1]) instead of ch[0] */
if (code.ch[1]) { ... }  // WRONG REASONING, accidentally correct!
```

The comment was backwards (claimed to check "high byte" but actually needed to check MSB on little-endian), but the code change happened to be correct.

**Lesson**: Always understand the architectural assumptions when modifying cross-compilation code!

## Resources

- [ND-500 Technical Reference Manual](docs/) - ND-500 architecture details
- [PCC Documentation](http://pcc.ludd.ltu.se/) - Portable C Compiler documentation
- `src/nd500-as/optable.c` - Instruction encoding tables
- `src/nd500-dis/` - Disassembler (reference for correct output format)

## Contact

For questions about endianness or porting issues, check the git history for detailed commit messages explaining the fixes.
