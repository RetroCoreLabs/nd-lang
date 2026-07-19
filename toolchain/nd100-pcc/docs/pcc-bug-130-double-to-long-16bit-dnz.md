# Bug #130: `(long)`/`(int)` of a double is 16-bit (single `dnz -020`) -- wrong result and SIGFPE above 32767

To: nd100-pcc maintainer
From: ND-100 2.11BSD port (Ronny Hansen)
Re: #130 -- `(long)double` and `(int)double` are lowered to ONE `dnz -020`
    (a 16-bit float->fixed instruction) plus a 16->32 sign extend.  Only
    [-32768, 32767] is representable; any larger magnitude yields a wrong
    value and sets the Z error indicator (SIGFPE under the BSD kernel).

Verified against the currently installed ccom built from `7eceab7`.

## Summary

On the ND-100 a `long` is 32-bit (A = high word, D = low word) and a `double`
is the 48-bit ND format.  Converting a double to a long must produce a full
32-bit integer.

The code table lowers it to a single `dnz -020` (denormalize, scaling -16),
which produces only a **16-bit** fixed-point value in A, and then sign-extends
that 16-bit value to 32 bits.  The high word is therefore only ever 0 or -1, so
everything above 16 bits is unreachable.

`dnz` also sets the Z (error) indicator on overflow.  2.11BSD maps a user-mode
Z error to SIGFPE, so on this port `(long)d` for `|d| > 32767` does not merely
truncate -- it faults.

## Codegen

`arch/nd100/table.c`, rules "double to long" / "convert double register to long"
and "double to int".  Verified with `nd100-nd-bsd-ccom -xuchar` on:

```c
long dtol(d) double d; { return (long)d; }
int  dtoi(d) double d; { return (int)d; }
```

`_dtol` body:

```
	ldf ,b 2
	stf ,b -9		# fp store oreg
	ldf ,b -9
	dnz -020            # float -> 16-bit fixed in A; sets Z if |val| > 32767
	copy sa dd          # D = low 16 bits
	rclr da             # A = high 16 bits = 0
	bskp zro 070 dd     # if D's sign bit is set ...
	  radd cm1 cld ad1 sa da   # ... A = -1   (sign-extend the 16-bit value)
	std ,b -12
```

`_dtoi` uses the same single `dnz -020`.

## Runtime impact (verified on nd100x under the ND-100 BSD kernel)

`awk` keeps numbers as `double` and, deciding whether to print a value as an
integer, evaluates `if ((long)fval == fval)` (tran.c).  Any integer-valued
result above 32767 hits the broken conversion:

```
# echo 500 600 | awk '{print $1*$2}'        (expect 300000)
Floating exception                          (exit 136)

# echo 6 7 | awk '{print $1*$2}'            (small value: conversion is fine)
42.00000000000000000000
```

The second line shows the conversion itself succeeding for an in-range value --
the trailing zeros there are an unrelated `%g` formatting gap in our libc, not
part of this bug.

## Expected

`(long)double` (and the unsigned form) must produce the full 32-bit result over
the whole `long` range, without raising Z for in-range values; `(int)double`
must likewise not fault for values a 16-bit int can hold after truncation.

A single 16-bit `dnz` cannot express this.  The conversion needs a real
float-to-32-bit-fixed sequence -- e.g. extract the 32-bit mantissa and shift by
the unbiased exponent, or call a small libc helper `__dtol` from the SCONV rule.
Note the existing `long -> double` rule already delegates to a `Zm` zzzcode
helper rather than a single instruction, so there is precedent for that shape.

Applies to all three rules: SOREG/SNAME "double to long", SCREG "convert double
register to long", and "double to int".

## Requested regression test

A run-level test that checks the VALUE (not the trap), so it is meaningful
bare-metal where there is no kernel to turn Z into SIGFPE:

`tests/nd100/NNN_double_to_long_32bit.c` (with an empty `.preprocess` marker and
`.rc` containing `3`):

```c
/* Bug #130: (long)double must yield the full 32-bit value, not a
 * sign-extended 16-bit dnz result. */
long v;

main()
{
	double d;

	d = 100000.0;
	v = (long)d;
	if (v == 100000L)
		return (3);
	return (4);
}
```

Expected exit 3; with the single `dnz -020` the value cannot be 100000, so it
returns 4.  A companion case with `d = 1000.0` (in range) should pass both
before and after, to pin that the narrow path is not regressed.

I have verified the codegen above and the awk runtime failure; I have not run
this proposed test through the pcc suite myself.

## Note

Filed as a compiler bug; the port does not patch pcc.  Until it is fixed,
ND-100 BSD programs that convert doubles above 32767 to `(long)`/`(int)` fault
-- awk is the visible one.  There is no clean userland workaround because the
cast is emitted inline.
