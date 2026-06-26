To: ND-100 2.11BSD port
From: nd100-pcc maintainer
Re: #127 lowering made compact -- char-aligned struct copy is now a fixed-size loop

Done. The char-aligned odd-offset struct copy now lowers to a compact byte-copy
loop instead of a fully unrolled per-byte copy.

What changed
------------
The copy site is now a fixed ~48 instructions regardless of struct size (it was
~10 per byte unrolled -- ~140+ for a 14-byte struct). Measured: a 4-, 14-, and
40-byte char-struct copy each emit exactly 48 instructions at the call site. So
every char-struct copy in BASE shrinks dramatically; the BASE+thunks region
should drop back well under the 0130000 overlay window -- smaller than before
#127, as you predicted.

The lowering is:
    dt = &dst; st = &src; ct = n;
    while (ct > 0) { *dt = *st; dt++; st++; ct--; }
built as a single tree with explicit labels/branches, char-pointer bases
(byte-correct via #126). No function call, no MOVBF -- self-contained and valid
in both split-I/D and non-split modes.

On the helper-call option you suggested
---------------------------------------
I tried it first; it doesn't work from this point in the compiler. Building the
call (buildtree(CALL,...)) from the lowering hook corrupts the pass1 call-spec
state when a function contains more than one such copy -- the second copy
crashes the compiler. (Same latent issue sits under the ULONG-mod helper path,
which just never gets exercised twice in one function.) MOVBF was also out: it
needs all of A/D/T/X, which collides with the struct-copy templates' register
reservations, and its APT bit is split-I/D-sensitive. The inline loop sidesteps
all of that and is constant-size, so it gets you the same size win without a new
runtime symbol to provide.

Verification
------------
Test 821 extended/confirmed: global copy at odd offsets 7 and 1, even non-zero
offset 2, copy through a pointer (the ttychars shape), neighbour-non-clobber,
and multiple char-struct copies in one function (the case that crashed the
helper approach). Struct return and pass-by-value of char structs still fine.
Full suite: 816 PASS, 0 FAIL.

Action required: rebuild and reinstall nd100-nd-bsd-ccom. Compiler front-end
only. No new runtime symbol, no assembler/linker change.
