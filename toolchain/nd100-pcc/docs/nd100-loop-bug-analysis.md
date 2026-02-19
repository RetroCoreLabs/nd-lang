# ND100 Loop Bug Analysis

## Test Results

5 diagnostic tests created to isolate loop handling bugs:

| Test | Description | Compile | Run | Issue |
|------|-------------|---------|-----|-------|
| loop_test1 | Minimal loop (no body) | PASS | PASS | None |
| loop_test2 | Loop with accumulator | PASS | PASS | None |
| loop_test3 | Loop with pointer + array read | PASS | FAIL | Pointer/array interaction |
| loop_test4 | Loop with two pointers (exact namecmp pattern) | PASS | PASS | None |
| loop_test5 | Nested loops (4x4 = 16) | PASS | PASS | None |

## Key Finding: loop_test3 Failure

The failing test (loop_test3):
```c
static int arr[] = { 1, 2, 3, 4 };

static int
array_sum(a, n)
    int *a;
    int n;
{
    int i, s;
    s = 0;
    for (i = 0; i < n; i++)
        s = s + a[i];
    return s;
}
```

Expected: `array_sum(arr, 4)` returns 10 (sum of 1+2+3+4)
Actual: returns non-zero (test fails, exit code = 1)

## Assembly Analysis

Loop structure in loop_test3:

```
L261:                    ; Loop top - condition check
    ldt ,b -1           ; load i
    lda ,b 3            ; load n
    skp dt lst sa       ; skip if i < n (unsigned)
    jmp i [.word L259]  ; exit if condition false
    jmp L254            ; continue to body

L254:                    ; Loop body
    ldx ,b 2            ; load pointer arg a
    lda ,b -1           ; load i
    radd sa dx          ; compute pointer + i*2
    ldt ,x 0            ; load a[i]
    lda ,b -2           ; load s accumulator
    radd st da          ; s + a[i]
    sta ,b -2           ; store back to s

L257:                    ; Loop increment
    lda ,b -1           ; load i
    sta ,b -3           ; *** SUSPICIOUS: spill to B-3
    lda ,b -1           ; reload i
    aaa 01              ; i+1
    sta ,b -1           ; store i back
    jmp i [.word L261]  ; jump back to loop top

L259:                    ; Loop exit
    lda ,b -2           ; load s (return value)
    sta ,b -4           ; *** SUSPICIOUS: store to B-4
    jmp i [.word L253]  ; jump to cret

L253:
    lda ,b -4           ; reload from B-4
    jmp i [.word cret]
```

## Issues Identified

### 1. Unexpected Spill Locations
The assembly references frame locations B-3 and B-4 that have no corresponding declared variables:
- Declared locals: `int i, s;` (only 2 variables)
- Stack references: B-1 (i), B-2 (s), B-3 (?), B-4 (?)
- B-3 is spilled during loop increment (line L257)
- B-4 is used for return value staging (line L259)

The function frame:
- B+0: saved old B
- B+1: return address
- B+2: argument a (pointer)
- B+3: argument n
- B-1: local i
- B-2: local s
- B-3, B-4: ??? (compiler-generated spills?)

### 2. Why test3 Fails but test4 Passes

Both test3 and test4 involve pointer arithmetic, but:

**test3 (FAILS):** Has TWO locals (i, s) + one pointer arg (a)
- Total vars: 3 items to track (i, s, a)
- Locals at B-1, B-2
- Argument a at B+2

**test4 (PASSES):** Has ONE local (i) + two pointer args (a, b)
- Total vars: 3 items to track (i, a, b)
- Local at B-1
- Arguments at B+2, B+3

The difference: test3 has the accumulator local which creates extra register pressure when computing `s + a[i]`.

### 3. Register Pressure Scenario (test3)

In the loop body, the compiler needs to hold:
- A = value loaded from a[i]
- D or T = accumulator s
- X = pointer base a
- T = index i

This is exactly 4 registers (A, D, T, X) with zero headroom. The spill to B-3 suggests the compiler is running out of registers and materializing the "old i" before the increment.

## Hypothesis

The root cause is likely in how local variables are being allocated on the stack:
1. Fixed frame size (62) allocates B-1 and B-2 for locals
2. Additional spill locations (B-3, B-4) are allocated dynamically
3. These spill locations may be overlapping with caller arguments or other live data
4. When test3 returns, the value stored at B-4 may be clobbered or incorrectly retrieved

## Next Steps to Debug

1. Check `arch/nd100/code.c` - function prologue/epilogue generation
2. Check `arch/nd100/local2.c` - stack frame allocation logic
3. Verify that spill locations (B-3, B-4) don't overlap with caller's argument area
4. Trace test3 execution in the emulator with detailed register/memory dumps
5. Compare stack frame layouts between test2 (PASS) and test3 (FAIL)

## Test Files

- `toolchain/nd100-pcc/tests/nd100/loop_test1.c` - Minimal loop (PASS)
- `toolchain/nd100-pcc/tests/nd100/loop_test2.c` - Loop + accumulator (PASS)
- `toolchain/nd100-pcc/tests/nd100/loop_test3.c` - Loop + pointer + accumulator (FAIL)
- `toolchain/nd100-pcc/tests/nd100/loop_test4.c` - Loop + two pointers (PASS)
- `toolchain/nd100-pcc/tests/nd100/loop_test5.c` - Nested loops (PASS)
