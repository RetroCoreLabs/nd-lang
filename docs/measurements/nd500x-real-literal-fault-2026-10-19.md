# REAL literals in the real PLANC-500 G under nd500x: the fault is in the CPU emulation

Measured 2026-10-19. Answer in one line: **yes, the nd500x CPU emulation has an error, and it
is the cause of `BUGS.md` B3.** A short constant (`$10`, `$1`, the 6-bit form) used as an
operand of a float (F) or double (D) instruction is handed to the arithmetic as the plain
integer. The manual says the hardware converts it to a float or double first.

Nothing in the nd500x repository was edited, built in, committed or pushed. The probes ran
from scratch copies (removed afterwards). The nd500x checkout was at commit `b9eaf72`; the
binary used is `build/bin/nd500x` (built 2026-10-15). Not checked: that the binary was built
from exactly that commit (the behaviour seen matches the source read).

## 1. The routine in the compiler

Source of the run: a module with `REAL : r` and the statement `1.5 =: r`, compiled with
`tools/oracle/planc500-oracle.sh`-style commands and `--trace-file` (365356 trace lines,
238514 instructions). It reproduces the fault: the code listing shows `F MOVE 5B,` for `1.5`.

Only a few D (double) instructions run in the whole compile, and they are the text-to-number
conversion. The routine is in the PLANC-500 G domain at code addresses `0x08000FB2` to
`0x0800127E` (as the trace prints them). In plain steps, per literal:

| Trace address | Instruction | What it does |
|---|---|---|
| `0x08000FBA` | `w dconv b.60,W1` | digit (an integer) to a double |
| `0x08000FBE` | `d1 =: b.92` | store the first digit as the start value |
| `0x08001013` | `w dconv b.60,W1` | next digit to a double |
| `0x08001017` | `d1 =: b.84` | keep the digit |
| `0x08001019` | `d mul2 b.92,$10` | value = value * 10 (**short constant 10**) |
| `0x0800101D` | `d add2 b.92,D1` | value = value + digit |
| `0x0800124C` | `d move $1,b.100` | scale = 1 (**short constant 1**) |
| `0x0800125A` | `d mul2 b.100,$10` | scale = scale * 10 for each fraction digit (**short constant 10**) |
| `0x08001262` | `d div2 b.92,b.100` | value = value / scale |
| `0x0800127E` | `d move b.92,<global>` | keep the double |

The trace shows flags after an instruction. After `d mul2 b.92,$10` and after
`d mul2 b.100,$10` the Z flag (result is zero) is SET, with the first operand 1.0. A
multiplication of 1.0 by 10 is never zero. That is the first instruction whose result is wrong.

## 2. What the emulator does and what the manual says

Instruction: `D MUL2 b.92,$10` (bytes `FC 61 57 0A`; the last byte is the 6-bit constant 10).

- Emulator: `nd500_read_operand_value` in `src/cpu/instruction_helpers.c` (the
  `ND500_ADDR_CONSTANT_SHORT` branch at the top) returns the signed integer, whatever the
  instruction type is. The `D MUL2` code (`src/cpu/instructions/ARITHMETIC/Mul2.c`, float
  path) takes that as the bits of a double. The integer 10 as double bits has exponent field 0.
  The manual says a number with exponent 0 is exactly zero. So the product is zero.
- Manual: ND-500 Reference Manual (ND-05.009.4), "Table 13. Treatment of constants as
  operands": for instruction operand type F a `<c>:S`, `:B` or `:H` constant is **CF** (convert to
  float); for type D it is **CDF** (convert to double float); for D with a `:W` or `:F`
  constant it is **32LZ** (the 32 low bits zero filled). The manual also says the
  hardware does these conversions automatically.

No other place converts the constant: `read_operand_w` in `cpu_instr.c` and `Move.c` use the
same read, and `f move $1,z` stores `00000001`.

## 3. Why this gives the object the real compiler writes

For `1.5`: the start value is 1.0 (from `dconv`, correct). `* 10` gives zero, `+ 5.0` gives
5.0, the scale is `$1` read as bits 1 (zero), times `$10` zero. The division `5.0 / 0` sets
DZ; the emulator leaves the dividend (see 5). The result is 5.0, and the compiler writes
`F MOVE 5B`. For `1.0`: `0 * 10 + 0` is zero, so `F STZ`. This is the pattern in
`real-second-slice-2026-10-19.md`: only the last digit survives; `1.0`, `10.0` and every
`1.0E..` give zero.

## 4. Proof: minimal test, and the real compiler with one fix

Probe `nd500x-real-literal-fault-probe.s` (this directory), run with `nd500x --aout <linked>
--debug`, `step 6`, `m 0 64` (data layout: the first 16 data bytes are padding):

| Instruction | Emulator result (bytes) | Manual: Table 13 |
|---|---|---|
| `d move $1,a` | `00 00 00 00 00 00 00 01` | 1.0 = `40 40 00 00 00 00 00 00` |
| `d move $10,b` | `00 00 00 00 00 00 00 0A` | 10.0 = `41 10 00 00 00 00 00 00` |
| `f move $1,c` | `00 00 00 01` | 1.0 = `40 40 00 00` |
| `d mul2 x,$10` with x = 1.0 | `00 00 00 00 00 00 00 00` | 10.0 = `41 10 00 00 00 00 00 00` |
| `d mul2 u,y` with u = 1.0, y = 10.0 (memory operands) | `41 10 00 00 00 00 00 00` (right) | same |
| `d add2 v,y`, v = 1.0, y = 10.0 | 11.0 = `41 18 ..` (right) | same |

The bit patterns for 1.0 and 10.0 come from the manual's format description (bias 256, 9-bit
exponent, mantissa in [0.5, 1), hidden bit): 1.0 is 0.5 * 2^1, exponent field 257.
The memory-operand rows show the float arithmetic itself is right; only the constant is wrong.

Check of the cause (scratch copy only, not the repository): in a scratch copy of `src/cpu`
the `ND500_ADDR_CONSTANT_SHORT` branch was changed to build the float/double by integer steps
(normalise; exponent field = 256 + the position of the top bit + 1; drop the hidden bit) when the
instruction type is F or D. Nothing else changed. With that one change:

- the probe gives `40 40 ..` for `d move $1`, `41 10 ..` for `d move $10`, and `x` = 10.0;
- the real PLANC-500 G compiles `tests/oracle/real/RL14` with 0 diagnostics and writes real
  constants: `1.0` is `F MOVE 1B`, `1.5` is `F MOVE +10030000000B` (= `40 60 00 00`), `2.5` is
  `+10044000000B` (= `40 90 00 00`), `0.5` is `+10000000000B` (= `40 00 00 00`), `0.1` is
  `+7731463146B`, `3.14159` is `+10051103747B`;
- `RL15` compiles with 0 diagnostics and its REAL8 targets get `D MOVE` constants of four and
  eight bytes.

I checked the bits of `1.5`, `2.5` and `0.5` against the manual format by hand. I did NOT
check every other constant bit by bit, and the rounding of the compiler's own text conversion
(multiply by 10, divide by a power of 10, in D) is whatever the corrected instructions give.
These runs show the cause; they are not a proof that every REAL literal is now bit-exact.
The scratch patch is not a proposed fix: it is a probe. The proper fix is in nd500x, by the
owner, and should reuse the instruction set's own integer-to-float path (the one `CONV`
uses) so the steps are the hardware's.

## 5. Other differences found by reading the code (not run, not the cause)

- `CONSTANT` (not short) operands: the `ND500_DTYPE_DOUBLEWORD` case returns the raw value
  for 1, 2 and 4 byte constants. Table 13 wants CDF for `:B`/`:H` and 32LZ (value shifted up 32
  bits) for `:W`/`:F`; the F case has no CF for `:B`/`:H`. Same missing step as in section 2.
- Floating divide by zero: `nd500_fx_div` (`float_exact.c`) returns the dividend with DZ, and
  `Div2.c` raises the trap and does not write the destination. The manual (section on the DZ
  bit) says the destination gets the largest possible value with the sign of the dividend,
  and zero divided by zero gives zero. Code reading only; it did not decide this case.

## 6. What stays unknown

- Whether the real hardware gives bit-identical results to the corrected instructions for the
  compiler's conversion of every literal: not tested, and no hardware is used here.
- Whether other F/D instructions with a constant operand are used elsewhere in the real
  compilers and hit the same fault: the same read path is used by every instruction, so they
  would; not measured one by one.

## 7. Effect for this repository

REAL literal bits cannot be derived from the unpatched oracle. They can be measured with a
nd500x that has the constant conversion corrected. The refusals by name in the back end stay
until that is done and `RL14`/`RL15` are re-measured on the corrected emulator.
