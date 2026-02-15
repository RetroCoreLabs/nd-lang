# ND100 Assembler Bug Fixes

Assembler source: `~/repos/ragge/norsk_data/nd100-as/`

All bugs discovered 2026-02-13 during ND100 PCC test suite development.
Every PCC-generated function triggers the delay mechanism (indirect
addressing via `[.word csav]` / `[.word cret]`), so these bugs blocked
all assembly-level testing.

---

## Fix 1: Double-Free in delay_reload()

**File:** `delay.c` function `delay_reload()`

**Symptom:** `free(): double free detected in tcache 2` when assembling
any file with two or more `[.word SYMBOL]` indirect constructs separated
by a `jmp`.

**Root cause:** `delay_reload()` walks the `wpole` linked list, frees
each node, but did not reset the list head/tail pointers (`wpole`,
`wlast`) to NULL afterward. If the function was called a second time
(or if any code path checked these pointers), the freed memory was
accessed again.

**Minimal reproducer:**
```asm
.text
jpl i [.word csav ]
jmp foo
foo:
jmp i [.word cret ]
```

**Fix:** Add `wpole = wlast = NULL;` after the free loop, before
clearing the flags:

```c
void
delay_reload(void)
{
    struct wp *wp, *owp;
    char buf[ASBUFSZ];

    pback(" ; ");
    for (wp = wpole; wp != NULL; ) {
        owp = wp;
        sprintf(buf, "LA%d: %s ; ", wp->wpnum, wp->wpstr);
        pback(buf);
        wp = wp->next;
        free(owp);
    }
    wpole = wlast = NULL;          /* <-- FIX: was missing */
    delay_callme = delay_waiting = 0;
}
```

**How the delay mechanism works:**

The ND100 instruction set uses `[.word SYMBOL]` for indirect addressing.
The assembler cannot emit these inline because the word must appear
after the current instruction group. `delay_save()` captures the content
between `[` and `]`, assigns it a temporary label (`LA0`, `LA1`, ...),
and pushes the label reference back onto the input stream. When a `jmp`
instruction is encountered, `delay_reload()` pushes the saved content
(with its label definition) back onto the input, so it gets assembled
at a known position after the jump.

---

## Fix 2: SEGV in relocate() Due to Uninitialized Symbols

**File:** `symbol.c` function `next_symbol()`, line 185

**Symptom:** SEGV (address sanitizer: `heap-use-after-free` or
`SEGV on unknown address`) at `relocate.c:90` when assembling files
that use the delay mechanism.

**Root cause:** `next_symbol()` allocates symbol chunk arrays using
`xmalloc()` which does NOT zero memory:

```c
/* BEFORE (broken) */
if (symary[symp] == NULL)
    symary[symp] = xmalloc(sizeof(struct symbol) * SYMCHSZ);
```

Symbols are allocated in chunks of `SYMCHSZ` (128). When a new chunk
is allocated, all 128 symbol slots contain garbage. New symbols created
by `symlookup()` only initialize `hhdr` (the hash name) and `num`.
Fields like `sub`, `val`, and `flsdi` retain whatever was in the
malloc'd memory.

Later, `relocate()` iterates all symbols and checks:

```c
/* relocate.c:90 */
if (sp->sub == NULL || sp->sub->mch == NULL)
    continue;
```

For symbols with garbage `sub` pointers, this dereferences an invalid
address and crashes.

**Why the delay mechanism triggers it:** `delay_save()` allocates
`struct wp` nodes with `xmalloc()`, and `delay_reload()` frees them.
These freed blocks get returned to the allocator's free list. When
`next_symbol()` later calls `xmalloc()` for a new symbol chunk, it
may receive the same memory -- now containing non-zero data from the
freed `wp` nodes. This makes the garbage `sub` pointers non-NULL,
triggering the SEGV.

Without the delay mechanism, fresh `xmalloc` memory from the OS
happens to be zeroed (on Linux), masking the bug.

**Fix:** Use `xcmalloc()` (which calls `memset(..., 0, ...)`) instead
of `xmalloc()`:

```c
/* AFTER (fixed) */
if (symary[symp] == NULL)
    symary[symp] = xcmalloc(sizeof(struct symbol) * SYMCHSZ);
```

**ASAN stack trace (before fix):**
```
==PID== ERROR: AddressSanitizer: SEGV on unknown address
    #0 relocate  relocate.c:90
    #1 main      as.c:148
```

**Valgrind (after fix):**
```
ERROR SUMMARY: 0 errors (definite leaks: 0, invalid reads: 0)
```

The only remaining valgrind error is a pre-existing uninitialized
stack variable in `aout16.c:245` (`aoutwsym`), which writes
partially-initialized symbol table entries to the output file.
This is cosmetic and does not affect correctness.

---

## Fix 3: SKP Instruction Rejects Source Register Tokens

**File:** `nd100.c` function `skparg()`

**Symptom:** `junk after statement: 'INSTR'` when assembling any file
containing `skp` instructions with source register tokens like `sa`, `st`
in the second operand position.

**Root cause:** `skparg()` called `ropdreg()` for both the first and
second register operands. The first operand (bits 2-0, destination
register) correctly uses `A_ROPDREG` tokens (`da`, `dt`, etc.). But the
second operand (bits 5-3, source register) requires `A_ROPSREG` tokens
(`sa`, `st`, etc.) per the ND100 CPU documentation:

```
SKP <dr> <condition> <sr>
   bits 5-3: sr (source register)
   bits 2-0: dr (destination register)
```

**Fix:** Change the second `ropdreg()` call to `ropsreg()`:

```c
/* BEFORE (broken) */
w |= ropdreg();     /* second register */

/* AFTER (fixed) */
w |= ropsreg();     /* second register uses source tokens */
```

**Impact:** Fixed 31 tests (24 standalone, 7 combined with other issues).

---

## Fix 4: SAA Offset Range Rejects Unsigned 8-bit Values

**File:** `nd100.c` pass 2 handler for `A_OFF` instructions

**Symptom:** `expr value out of bounds` when assembling instructions
like `saa 0377` (set A to 255).

**Root cause:** The bounds check `val < -128 || val > 127` treated the
8-bit field as signed for both `A_EA` (memory displacements) and `A_OFF`
(immediate values) instruction classes. Per the CPU documentation, the
SAA/SAT/SAX/SAB instructions use an 8-bit field that is sign-extended
to 16 bits. Any 8-bit pattern (0x00-0xFF) is valid as an immediate.

**Fix:** Split the bounds check for A_OFF vs A_EA:

```c
case EVT_ABS:
    val = (int16_t)ev->val;
    if (in->class == A_OFF) {
        if (val < -128 || val > 255)
            error("expr value out of bounds");
    } else {
        if (val < -128 || val > 127)
            error("expr value out of bounds");
    }
    break;
```

**Impact:** Fixed 9 tests (3 standalone, 6 combined with other issues).

---

## Fix 5: Missing REXO Mnemonic (Register Exclusive Or)

**File:** `nd100-instr.awk` (instruction table source)

**Symptom:** `expected command, got: 'IDENT': rexo` when assembling
XOR operations.

**Root cause:** The assembler's instruction table had `rexp` (opcode
0145000) which is not a valid ND100 mnemonic. The correct mnemonic per
the CPU documentation is `REXO` (Register EXclusive Or).

**Fix:** Rename `rexp` to `rexo` in `nd100-instr.awk`:

```
# rexo  HARD  0145000  ROP
```

**Impact:** Fixed 1 test (17_bitwise_xor, combined with offset issue).

---

## Fix 6: Missing CM2 Sub-instruction (Two's Complement)

**File:** `nd100-instr.awk` (instruction table source)

**Symptom:** `junk after statement: 'IDENT': cm2` when assembling
unary minus operations.

**Root cause:** The assembler's instruction table did not include `cm2`,
which is a valid COPY/RADD sub-instruction per the CPU documentation.
CM2 performs two's complement and is equivalent to CM1 + ADC
(opcode = 0000200 | 0001000 = 0001200).

```
COPY CM2 SA DA   -- 2's complement A (equivalent to RADD CM1 ADC SA DA)
```

**Fix:** Add `cm2` to `nd100-instr.awk`:

```
# cm2  HARD  0001200  ROPARG
```

**Impact:** Fixed 1 test (20_unary_minus).

---

## Compiler Fixes (in nd100-pcc repo)

### Fix 7: Missing s/d Prefix in COPY Template

**File:** `arch/nd100/table.c` line 250

**Symptom:** Assembler error `junk after statement: 'IDENT': a` for
register-to-register int assignments.

**Root cause:** The int reg-to-reg ASSIGN template generated
`copy a t` (bare register names) instead of `copy sa dt` (with
source/destination prefixes required by the assembler).

**Fix:** `"copy AR AL"` -> `"copy sAR dAL"`

**Impact:** Fixed 4 tests (28_logical_and_or, 29_logical_not,
102_switch_complex, 106_func_ptr combined with other issues).

### Fix 8: SAD Collision with SA-D Register Name

**File:** `arch/nd100/table.c` (SCONV int->uchar, UMUL char deref)

**Symptom:** Assembler error `shift count 255` for char type
conversions and byte dereferences.

**Root cause:** The template `saZA 0377` expands the ZA macro to the
register name. When the allocated register is D, `saZA` becomes `sad`
which the assembler interprets as the `SAD` shift instruction (Shift
A-D pair) rather than "Set Argument to D". There is no `SAD` (set arg
to D) instruction on the ND100 -- only SAA, SAB, SAT, SAX exist.

**Fix:** Add `NEVER(RegD)` constraint to prevent D from being
allocated as the scratch register in templates that use `saZA`:

```c
NEEDS(NREG(A,1), NEVER(RegD)),  RLEFT,
```

**Impact:** Fixed 4 tests (27_cast, 47_char_type, 48_type_convert,
91_byte_store).

### Fix 9: Function Pointer Calls Use Invalid A-Relative EA Mode

**File:** `arch/nd100/table.c` (CALL/UCALL templates with SAREG left operand)

**Symptom:** Assembler error for function pointer calls. The compiler
generated `jpl 0,a` which is not a valid ND100 addressing mode.

**Root cause:** The CALL/UCALL templates for register-indirect calls used
`"jpl 0,AL\n"` where `AL` expands to the register name. This produced
`jpl 0,a` -- attempting to use A-relative addressing, which does not
exist on the ND100. The EA format only supports P-relative, B-relative
(`,b`), and X-relative (`,x`) modes.

Additionally, the ND100 assembler syntax places the register mode
*before* the displacement (e.g., `lda ,b 2` not `lda 2,b`), so even
if A-relative existed, the operand order was wrong.

**Fix:** Changed all 8 register-indirect CALL/UCALL templates to copy
the function pointer to the X register, then use X-relative addressing:

```c
/* BEFORE (broken) */
"	jpl 0,AL\n"

/* AFTER (fixed) */
"	copy sAL dx\n"
"	jpl ,x 0\n"
```

This works for any A-class register (A, D, T, X):
- `copy sa dx` + `jpl ,x 0` -- copies A to X, then EA = X + 0 = function address
- `copy sx dx` + `jpl ,x 0` -- no-op copy when pointer already in X

X is a TEMPREG (caller-saved), so clobbering it before the call is safe.
The callee will set its own return value registers regardless.

**Impact:** Fixed the last remaining assemble failure (106_func_ptr).

---

### Fix 10: Fixed Frame Size for Calling Convention (2026-02-14)

**File:** `arch/nd100/local2.c` function `prologue()`

**Symptom:** Function arguments corrupted -- callee reads garbage
instead of the values the caller stored.  `int id(int x) { return x; }`
called as `id(42)` returned 0 instead of 42.

**Root cause:** The csav calling convention computes
`new_B = old_B - (NNN + 2)` where NNN comes from the `.word` after
the `jpl i [.word csav]` call.  The callee expects incoming args at
`B + 2 = old_B - NNN`.  The caller stores outgoing args at
`B + stkcallpos + offset` where `stkcallpos = -(p2maxautooff + maxargsz)`
-- the caller's own NNN.

This means the caller places args at `old_B - caller_NNN`, but the
callee expects them at `old_B - callee_NNN`.  These only match when
`caller_NNN == callee_NNN`, which is rarely true across different
functions.

**Concrete trace** (`int id(int x) { return x; }` called from main):
```
main: NNN=2, B=94
  sta ,b -2    -> MEM[92] = 42  (arg stored at B - NNN_main)
  jpl _id

id csav: NNN=1, new_B = 94 - 3 = 91
  MEM[91] = 94     (saved old_B)
  MEM[92] = ret_addr  <-- OVERWRITES arg!
  lda ,b 2 = MEM[93] = garbage  (expected arg at B + 2 = 93)
```

**Fix:** Use a fixed frame size (62 words + 2 save area = 64 total)
for ALL functions, following the ND100's hardware ENTR precedent
(which uses fixed 128-word frames).  With fixed NNN, `caller_NNN ==
callee_NNN == 62` always, so args are correctly positioned.

```c
#define FIXED_NNN 62
if (p2maxautooff + maxargsz > FIXED_NNN)
    werror("frame too large (%d words, max %d)",
        p2maxautooff + maxargsz, FIXED_NNN);
printf("\t.word 0%o\n", FIXED_NNN);
stkcallpos = -FIXED_NNN;
```

**Stack usage:** 64 words per frame.  At 1024 calls deep, uses 64K
words -- the full ND100 address space.  Practical call depths (< 100)
use < 6.4K words (10% of 64K).

**Impact:** Fixed all function argument passing.  Validation tests
v00-v07 now pass at run level on the emulator.

---

### Fix 11-18: New table.c Templates (2026-02-13/14)

Templates added to `arch/nd100/table.c` for previously-XFAIL features:

| # | Feature | Template | ND100 Instruction |
|---|---------|----------|-------------------|
| 11 | Bitwise NOT (~) | COMPL INAREG | `copy cm1 sAL dAL` |
| 12 | Left shift (<<) | LS INAREG SCON | `sha zin CR` |
| 13 | Right shift (>>) signed | RS INAREG TSWORD SCON | `sha -CR` |
| 14 | Right shift (>>) unsigned | RS INAREG TUWORD SCON | `sha zin -CR` |
| 15 | Division (/) | DIV INAREG | via helper or RDIV |
| 16 | Modulo (%) | MOD INAREG | via RDIV, result in D |
| 17 | Global variables | OPLTYPE SNAME | `lda AL` / `sta AL` |
| 18 | Comparisons (<=, >=) | LE/GE/LT/GT/ULE/UGE/ULT/UGT | SKP conditions |

### Fix 19-22: Long Register Pair Dispatch (2026-02-14)

**Files:** `arch/nd100/table.c` (4 templates)

**Symptom:** Both long operands loaded into AD pair (second load
overwrites first).

**Root cause:** OPLTYPE/ASSIGN/UMUL templates for TLONG hardcoded
`ldd`/`std` which always target the AD pair, even when the register
allocator assigned the TX pair.

**Fix:** Changed 4 templates from hardcoded `ldd`/`std` to ZH/ZK
zzzcodes that dispatch based on the allocated register pair:
- ZH: `ldd AL` for RegAD, `ldt AL` + `ldx UL` for RegTX
- ZK: `std AL` for RegAD, `stt AL` + `stx UL` for RegTX

---

### Fix 23: Char Local Variable Byte Addressing (2026-02-14)

**Files:** `arch/nd100/macdefs.h`, `arch/nd100/local.c`

**Symptom:** Char local variables generated wrong byte addressing.
The compiler tried to use LBYT/SBYT (byte load/store via TX register
pair) for stack-local char access, but the byte pointer was always
`(B, 0)` -- ignoring the actual offset.  This meant all char locals
read from the same (wrong) memory location.

**Root cause:** PCC's standard flow for char locals:
1. `clocal(NAME)` calls `stref()` which creates
   `UMUL(PLUS(PCONV(REG(B)), offcon(byte_offset)), CHAR)`
2. `PCONV` converts the B register (16-bit word pointer) to a TX
   byte pointer pair: `TX = (B, 0)`
3. The MIP tries to fold `PLUS(TX, byte_offset)` into `OREG(TX, offset)`
4. But LBYT/SBYT don't support offset addressing -- the offset is lost
5. All char locals collapse to `LBYT` with `TX = (B, 0)`

Additionally, `offcon()` returned byte offsets for char types (e.g., -1
for the first local at bit offset -8) while word store `sta ,b N` uses
N as a word offset.  This mismatch meant store and load targeted
different memory locations for all char locals beyond the first.

**Fix (two parts):**

**Part A -- ALCHAR=16 (word-align chars):**

Changed `ALCHAR` from 8 to 16 in `macdefs.h`.  This ensures each char
local occupies its own 16-bit word on the stack.  With ALCHAR=16:
- First char local: `soffset = -16` bits, word offset = -1
- Second char local: `soffset = -32` bits, word offset = -2

**Part B -- Word-access for char locals in clocal():**

Added a special case in `clocal()` for char AUTO/PARAM names.  Instead
of going through `stref()` (which creates PCONV and byte pointers),
directly build `UMUL(PLUS(REG(B, PTR+INT), ICON(word_offset)), CHAR)`.

In pass2, `oreg2` converts this to `OREG(B, word_offset, CHAR)` which
matches existing word-access templates:
- Store: `sta ,b N` (template line 264, `Ze AL`)
- Load: `lda ,b N` (template line 347, `ldZA AL`)

No PCONV, no TX pair, no LBYT/SBYT -- just clean word load/store.

**Part C -- Address-of char locals (&c):**

When `&char_local` is taken, the ADDROF simplification produces
`PLUS(REG(B), ICON(word_offset))` typed `PTR+UCHAR`.  This needs to
become a valid TX byte pointer.

Added PLUS/MINUS handling in `clocal()`: wraps the base in PCONV and
converts the word offset to byte offset using `byte_off = 2*word_off+1`.
The +1 targets the low byte (byte 1 on big-endian ND100) where the
char value lives in the full word.  Example for first char local:
- Input: `PLUS(REG(B), ICON(-1))`, type `PTR+UCHAR`
- Output: `MINUS(PCONV(REG(B)), ICON(1))`, type `PTR+UCHAR`
- PCONV creates `TX = (B, 0)`, MINUS subtracts 1 byte: `TX = (B-1, 1)`

**Before (broken):**
```asm
    rclr dx          # X = 0
    copy sb dt       # T = B        -> TX = (B, 0)
    lbyt             # reads byte 0 of word B -- WRONG
```

**After (fixed):**
```asm
    saa 052          # A = 42
    sta ,b -1        # word store to B-1  -- correct
    lda ,b -1        # word load from B-1 -- correct, same location
```

**Impact:** All 6 affected tests (27_cast, 47_char_type, 48_type_convert,
85_char_ptr_arg, 90_byte_deref, 91_byte_store) regenerated with correct
output.  Test suite remains at 110 pass, 0 fail, 2 xfail.

---

## Test Results After All Fixes

| Level | Pass | Fail | XFAIL | Total |
|-------|------|------|-------|-------|
| Compile | 110 | 0 | 2 | 112 |
| Assemble | 110 | 0 | 2 | 112 |
| Run | 110 | 0 | 2 | 112 |

All 110 tests pass at compile, assemble, and run levels on the ND100
emulator.  Tests use `.rc` files to specify expected exit codes for
programs that return non-zero from main().

---

### Fix 24: HALT Instruction for Emulator Program Termination (2026-02-15)

**Files:** `nd100x/src/cpu/cpu_instr.c`, `nd100-as/nd100-instr.awk`,
`nd100-pcc/lib/nd100/crt0.s`, `nd100-pcc/tests/nd100/run_tests.sh`

**Symptom:** All run-level tests timed out (exit code 124). Programs
never terminated on the emulator.

**Root cause:** crt0.s used `WAIT` to halt after main() returns. WAIT
only stops the CPU when the interrupt system is disabled (IONI=0). With
devices active (RTC, terminals), interrupts are always enabled, so WAIT
gives up the current priority level but the CPU continues running --
it never reaches the CPU_STOPPED state that triggers emulator exit.

**Fix (four parts):**

**Part A -- Emulator handler (`cpu_instr.c`):**

Added `ndfunc_halt()` at opcode 0140200 (USER1 slot 0). This opcode is
in the USER1 range (0140200-0140277), designated as "microcode defined
by user" on real hardware. The handler unconditionally sets
`gCpuExitCode` from the A register and calls `set_cpu_run_mode(CPU_STOPPED)`.

```c
void ndfunc_halt(ushort operand)
{
    gCpuExitCode = (int)(short)gA;
    set_cpu_run_mode(CPU_STOPPED);
}
```

Exit flow: ndfunc_halt -> CPU_STOPPED -> cpu_run() detects ->
CPU_SHUTDOWN -> frontend returns gCpuExitCode as process exit code.
Same mechanism as WAIT-with-IONI-off, but unconditional.

**Part B -- Assembler mnemonic (`nd100-instr.awk`):**

Added `halt` as a NOARG instruction with opcode 0140200. This generates
`OPC("halt", A_NOARG, 0140200)` in the instruction table.

**Part C -- Runtime (`crt0.s`):**

Replaced `wait` with `halt` in crt0.s. After main() returns, the A
register holds the return value, which HALT passes as the emulator
process exit code.

**Part D -- Test script (`run_tests.sh`):**

For run-level tests, the script now merges the runtime sources (crt0.s,
csav.s, cret.s, shift helpers, pointer helpers) with the test assembly
before assembling, producing a complete executable.

**Impact:** Run-level tests now terminate cleanly with the correct exit
code. Programs returning 0 from main() produce emulator exit code 0.

---

## Remaining Known Issues

| Issue | File | Severity | Notes |
|-------|------|----------|-------|
| Uninitialized stack var | `aout16.c:245` | Low | `aoutwsym` writes padding bytes from uninitialized local struct |
| No cleanup at exit | various | Low | 22 blocks "still reachable" at exit (normal for one-shot tools) |
