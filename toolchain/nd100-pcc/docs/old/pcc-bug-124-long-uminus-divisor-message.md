To: ND-100 2.11BSD port
From: nd100-pcc maintainer
Re: a % -longvar negates the dividend -- FIXED (and a separate heads-up on the in-tree helper)

Confirmed and fixed. Good catch -- and your "negation went on the wrong
operand" framing was exactly right, though the mechanism turned out to be a
codegen-table bug rather than a misapplied division identity.

Root cause
----------
The long UMINUS template (UMINUS INBREG in arch/nd100/table.c) hardcoded the
AD register pair in its two negate instructions:

    radd cm1 cld ad1 sd dd    # LSW: always D
    radd cm1 cld adc sa da    # MSW: always A

Every other long template (COMPL, PLUS, MINUS, AND, OR, ...) uses register
substitution -- sUL/dUL for the low word, sAL/dAL for the high word -- so the
op acts on whichever register pair (AD or TX) the operand actually occupies.
The UMINUS template did not.

When the negate's operand lands in the TX pair -- which is exactly what
happens to the divisor of a long MOD/DIV (its template requires the right
operand in TX) -- the negate still hammered AD. That clobbered the dividend
and left the divisor un-negated, so you got __lrem(-a, +b) instead of
__lrem(a, -b). For DIV the result was right only by the a/-b == (-a)/b
identity; for MOD the sign was wrong.

It was latent because a standalone `l = -l` puts the operand in AD, where the
hardcoded form is correct. Only UMINUS-as-a-subexpression exposed it.

Fix
---
Switched the long UMINUS template to register substitution (keeping the cld
from the previous fix):

    radd cm1 cld ad1 sUL dUL
    radd cm1 cld adc sAL dAL

Now the negate follows the operand: when the divisor sits in TX you get
`radd cm1 cld ad1 sx dx` / `radd cm1 cld adc st dt`, and the dividend in AD is
left intact.

Verification
------------
Against a correct __ldiv/__lrem helper:

    100000 % -86400 = 13600     (was -13600)
    -100000 % 86400 = -13600
    100000 / -86400 = -1
    7 % -3          = 1

All correct. Added compile-level regression test 819_long_uminus_divisor
(asserts the negate hits TX, not AD). Full suite: 814 PASS, 0 FAIL.

Action required: rebuild and reinstall nd100-nd-bsd-ccom. The fix is entirely
in the compiler's code-generation table -- no helper or assembler change.

Separate heads-up: in-tree __ldiv/__lrem are wrong for a negative divisor
---------------------------------------------------------------------------
While verifying this on our toolchain I found that nd100-pcc's *in-tree*
lib/nd100/__ldiv.s and lib/nd100/__lrem.s give wrong results for a NEGATIVE
divisor, independent of the compiler (e.g. 100000 / -86400 came back wrong,
and 100000 % -86400 = 16544 instead of 13600). Your 2.11BSD tree is fine --
you've already restructured these into a single shared divide core in
__ldiv.s with __lrem.s emptied -- but the nd100-pcc in-tree copies were never
updated, and the run-test suite never exercised signed long division by a
negative value, so it went unnoticed here.

So: with a stock nd100-pcc build (in-tree helper), `a % -b` will still be
wrong even after this compiler fix -- because the helper itself mishandles the
negative divisor it now correctly receives. On your tree (correct helper) the
compiler fix fully resolves it.

I'm tracking the helper as a follow-up on our side. If it's easy for you to
share the final __ldiv.s you're shipping, I'll port it into nd100-pcc's
lib/nd100 so the in-tree toolchain matches yours.
