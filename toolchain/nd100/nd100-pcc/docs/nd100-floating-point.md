# ND-100 Floating Point in the PCC Backend

Current as of 2026-09-18. Hardware facts come from the March 2026 plan
(`old/nd100-floating-point-plan.md`, sections "ND-100 Floating Point
Hardware") which cited the emulator source and the CPU manual; implementation
facts come from `arch/nd100/table.c` (FP templates, see the generated
`pcc-nd100-backend/04-templates.md`), `arch/nd100/local2.c` (`dtofix()`,
zzzcodes `Zw`, `Zp`, `Zm`, `ZX`, `Zx`), `common/softfloat.h` (`NDFLOAT`),
`lib/nd100/fcret.s`, and `old/worklog-2026-07-20.md`.
Commits: `fe962f1` (2026-03-15, hardware FP), `8d81373` (mixed-type
extraction), `e0fb42f` (2026-07-20, 32-bit conversion).

## 1. Format

One format for `float`, `double` and `long double`
(`SZFLOAT` = `SZDOUBLE` = 48 in `arch/nd100/macdefs.h`):

```
word 0 (T):  [S|EEEEEEEEEEEEEEE]   sign + 15-bit exponent, bias 16384 (octal 040000)
word 1 (A):  [MMMMMMMMMMMMMMMM]   mantissa, most significant word (normalised, MSB set)
word 2 (D):  [MMMMMMMMMMMMMMMM]   mantissa, least significant word
zero:        T = A = D = 0
```

`common/softfloat.c` implements this as `NDFLOAT` so that constant folding
in pass 1 uses the same representation. Constants are emitted as three
`.word` values in the data segment (`ninval()`); example from
`tests/nd100/350_fp_sub.expected`:

```
L261:
	.word 040004
	.word 0100000
	.word 00		# 8.0
```

## 2. Registers

The floating accumulator is the T:A:D triple. It is register class C
(`RegADT`) in `macdefs.h`, and it overlaps A, D, T, AD and TX. Only one such
triple exists, so two floating values can never be in registers at once;
every binary operation takes its right operand from memory.

## 3. Instructions used

| Instruction | Effect | Emitted by |
|-------------|--------|------------|
| `ldf ea` / `stf ea` | load/store T, A, D from/to three consecutive words | OPLTYPE / ASSIGN templates |
| `fad ea`, `fsb ea`, `fmu ea`, `fdv ea` | accumulator op memory operand | PLUS/MINUS/MUL/DIV templates |
| `bset bcm 0170 dt` (sign bit toggle in T) | negation | UMINUS template |
| `fsb` then `bskp`/`skp` on T, A, D | comparison: subtract, test sign and zero | zzzcode `Zw` |
| `nlz 020` | integer in A to floating T:A:D | SCONV int to double |
| `nlz` on both halves plus scaling | 32-bit long to double | zzzcode `Zm` |
| `dnz s` | floating to fixed with scaling `s`; 16-bit result in A; sets the Z error indicator when the magnitude exceeds 32767 | zzzcodes `ZX`, `Zx` through `dtofix()` |

The three-word width of `ldf`/`stf` matters for frames: an FP local occupies
three words and the far-access preamble (`old/nd100-large-frames.md`) handles it with a
three-word indirect sequence.

## 4. Mixed-type expressions

An `int` or `long` operand inside a floating expression is converted with
`nlz` into the accumulator, which is exactly where the other operand also has
to be. `clocal()` therefore extracts the converted operand to a temporary
first, which the register allocator spills to memory, so the binary template
can read it with a memory operand (commit `8d81373`; tests 385 to 392).

## 5. Conversion to integers: `dtofix()`

Until 2026-07-20 the double-to-int and double-to-long templates emitted one
`dnz -020` and sign-extended the 16-bit result. That made `(long)300000.0`
wrong and raised the Z indicator, which 2.11BSD maps to `SIGFPE`; awk died on
`500 * 600` (bug #130, `old/pcc-bug-130-double-to-long-16bit-dnz.md`).

`dtofix(int islong)` in `arch/nd100/local2.c` now takes the value apart into
pieces that cannot overflow, using `dnz` with three scalings:

```
hi  = |d| / 65536        dnz -040    (0..32767)
r   = |d| - hi * 65536
mid = r / 256            dnz -030    (0..255)
lo  = r - mid * 256      dnz -020    (0..255)
AD  = (hi, mid*256 + lo); negate at the end if d was negative
```

The sign is saved first and the value made positive with `bset bcm 0170 dt`.
Scratch is the eight-word helper area at `stkcallpos` (`calling-convention.md`
section 4), written through `emit_b_op()` so it stays correct in large frames.
`Zx` (to `int`) keeps only the low word.

The two scaling constants (-65536.0 and -256.0) are emitted once per
translation unit at end of file by `ejobcode()` in `arch/nd100/code.c`. The
first version placed them inline behind literal fences; two such fences in one
function broke libc's `_dp_fnum` and hung `sort` and `ptx` (bug #131,
`old/pcc-bug-131-double-to-long-regression-dp-fnum.md`). `cc2` rejects
any dot directive other than `.globl` and `.word` inside a function body, so
end of file is the only correct place.

## 6. Calls and returns

Floating arguments are stored into the argument area with `stf` (zzzcode
`Zp`, three words). A function returning a floating value ends with
`jmp i [.word fcret ]` instead of `cret`, because `cret` uses T as scratch
and would destroy the exponent word (`lib/nd100/fcret.s`).

## 7. Test coverage

Tests 350 to 368 (arithmetic, comparison, `fabs`, Mandelbrot), 385 and
391-392 (mixed types), 434-435 (double to long), 606, and 847 (32-bit
conversion, run level). All run on the `nd100x` emulator.

## 8. Known limitations

- No `float` versus `double` distinction; everything is 48 bits.
- Comparison is a subtraction; behaviour with values that are not
  representable is not specified by the manual and was not tested
  (the March plan's open question 2).
- `unsigned long` to double and double to `unsigned long` use the signed
  paths.
