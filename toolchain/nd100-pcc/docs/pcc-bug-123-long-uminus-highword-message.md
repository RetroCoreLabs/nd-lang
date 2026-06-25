To: ND-100 2.11BSD port
From: nd100-pcc maintainer
Re: 32-bit unary minus -(long) wrong high word -- FIXED

Confirmed and fixed. Thanks for the precise diagnosis -- it was exactly the
missing `cld` you identified.

Root cause
----------
The long unary-minus template (UMINUS INBREG in arch/nd100/table.c) emits a
two-instruction two's complement. The low-word negate correctly cleared the
destination, but the high-word negate did not:

    radd cm1 cld ad1 sd dd    # low:  D = 0 + ~D + 1        (correct)
    radd cm1 adc sa da        # high: A = A + ~A + carry    (WRONG)

Since radd always accumulates into the destination, the high word computed
A + ~A + carry = 0xFFFF + carry, independent of A -- correct only when the
old high word happened to be 0.

Fix
---
Added `cld` to the high-word negate so it clears the destination first,
matching the low word:

    radd cm1 cld adc sa da    # high: A = 0 + ~A + carry    (correct)

Verification
------------
Your reproducer now prints the correct values:

    -86400 hi=65534 lo=44672
    -65536 hi=65535 lo=0
    -3     hi=65535 lo=65533

Added runtime regression test 818_long_uminus_highword (runs on nd100x).
Full suite: 813 PASS, 0 FAIL at compile and run levels.

This also fixes the x / -longvar dividend corruption you mentioned (PCC
rewrites it as (-x) / longvar), so that workaround is no longer needed.

Action required: rebuild and reinstall nd100-nd-bsd-ccom (make && make install
in nd100-pcc). The fix is entirely in the compiler's code-generation table; no
runtime/helper or assembler changes are involved.
