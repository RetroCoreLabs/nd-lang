# Key Functions Inventory

---
[< Zzzcode Reference](06-zzzcodes.md) | [Index](index.md) | [Operators & Types >](08-operators.md)
---

This section documents the most important functions in the ND-100 backend.

### clocal()

- **File**: `arch/nd100/local.c:63`
- **Returns**: `P1ND *`
- **Description**: Machine-dependent tree transformations (Pass 1). Rewrites expression trees before IR emission.

### offcon()

- **File**: `arch/nd100/local.c:1877`
- **Returns**: `P1ND *`
- **Description**: Convert bit offset to address offset for struct member access.

### ninval()

- **File**: `arch/nd100/local.c:2039`
- **Returns**: `int`
- **Description**: Emit initialized data for global/static variables.

### defzero()

- **Description**: Emit BSS (uninitialized data) allocations via .comm/.local directives.
- *(not found in parsed files)*

### classb_reduce()

- **File**: `arch/nd100/local.c:1488`
- **Returns**: `static P1ND *`
- **Scope**: static
- **Description**: Register pressure reduction for char pointer expressions. Extracts sub-expressions to TEMPs.

### mycallspec()

- **Description**: Set up function calling convention: which registers for arguments and return values.
- *(not found in parsed files)*

### notoff()

- **Description**: Check if an offset is legal for OREG (register+offset) addressing. ND-100 B-relative range: [-128, 127].
- *(not found in parsed files)*

### offstar()

- **Description**: Convert UMUL address into OREG form, or materialize address into register.
- *(not found in parsed files)*

### shumul()

- **Description**: Shape matching for UMUL nodes: returns SROREG or SRNOPE.
- *(not found in parsed files)*

### adrput()

- **File**: `arch/nd100/local2.c:2162`
- **Returns**: `void`
- **Description**: Emit an address operand in ND-100 assembly format (B-relative, indirect, NAME).

### conput()

- **File**: `arch/nd100/local2.c:2029`
- **Returns**: `void`
- **Description**: Emit a constant or symbol reference in assembly format.

### prologue()

- **File**: `arch/nd100/local2.c:222`
- **Returns**: `void`
- **Description**: Generate function entry code: ldt NNN (P-relative, I-space safe for split I/D), copy sl da, jpl csav. Computes actual_NNN (true value, not clamped), spill detection for far-zone indirect B-relative, literal fence.

### eoftn()

- **File**: `arch/nd100/local2.c:288`
- **Returns**: `void`
- **Description**: Generate function exit code: struct return handling.

### zzzcode()

- **File**: `arch/nd100/local2.c:712`
- **Returns**: `void`
- **Description**: Dispatch table for template assembly special codes (40+ cases).

### COLORMAP()

- **File**: `arch/nd100/local2.c:2776`
- **Returns**: `int`
- **Description**: Register allocation feasibility check: can the interference graph be colored?

### myreader()

- **File**: `arch/nd100/local2.c:2611`
- **Returns**: `void`
- **Description**: ND-100 pre-processing of IR before register allocation. Computes spill state.

### rmove()

- **File**: `arch/nd100/local2.c:2744`
- **Returns**: `void`
- **Description**: Generate register-to-register move instructions.

### hopcode()

- **File**: `arch/nd100/local2.c:327`
- **Returns**: `void`
- **Description**: Emit branch instruction for comparison operator.

### twolcomp()

- **File**: `arch/nd100/local2.c:421`
- **Returns**: `static void`
- **Scope**: static
- **Description**: Generate code for 32-bit long comparisons AND char pointer comparisons (MSW-first word-by-word). Used by Zv zzzcode for charptr EQ/NE/LT/GT/LE/GE.

### classb_demote_excess()

- **File**: `arch/nd100/local2.c:2527`
- **Returns**: `static void`
- **Scope**: static
- **Description**: Whole-function pass to demote excess CLASSB TEMPs to CLASSA when possible.

### fun_leave()

- **Description**: Generate function return sequence with register restore.
- *(not found in parsed files)*


---
[< Zzzcode Reference](06-zzzcodes.md) | [Index](index.md) | [Operators & Types >](08-operators.md)
