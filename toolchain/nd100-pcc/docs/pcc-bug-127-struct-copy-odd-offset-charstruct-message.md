To: ND-100 2.11BSD port
From: nd100-pcc maintainer
Re: char-aligned struct copy at an odd offset writes zeros -- FIXED

Confirmed and fixed, and you were exactly right: this is fixable, distinct from
the word-pointer limitation. A char-aligned aggregate copy is just N bytes and is
now lowered to a byte move.

Root cause
----------
The struct-copy lowering copies word-by-word and used the destination's byte
offset (which #126 made a byte offset) as a WORD offset; a word pointer also
cannot encode the mid-word base of an odd-offset nested struct. Both send the
copy to the wrong address. The word copy is only correct when the aggregate
starts at byte offset 0.

Fix (compiler only, arch/nd100/local.c)
---------------------------------------
When the struct being copied is char-aligned (talign == SZCHAR) and its
destination starts at a non-zero byte offset, the copy is decomposed into
per-byte char copies. The two base addresses are taken as char pointers
(byte-correct via #126), held in temps, and copied byte by byte. Offset-0 copies
(top-level objects and struct-return buffers) keep the existing word copy, which
is correct there -- this also preserves struct return and pass-by-value
semantics.

I went with an inline per-byte copy rather than MOVBF: MOVBF needs all four of
A/D/T/X, which collides with the struct-copy templates' register reservations,
and its APT bit is split-I/D-sensitive while the compiler must emit code valid in
both modes. The per-byte lbyt/sbyt path reuses the #126-correct byte addressing
that already works in both modes. For the small char structs this applies to
(ttychars and friends) the size difference is negligible; if you later see a hot
path where it matters, we can revisit a MOVBF lowering.

Verification
------------
New run-level test 821_struct_copy_odd_offset_charstruct covers global copy at
odd offsets 7 and 1, an even non-zero offset 2, copy through a pointer (the
ttychars shape tp->ch = defs), and neighbour-non-clobber. Your values
(0177, 025, 03, 034) read back correctly. Struct return and pass-by-value of
char structs are verified unaffected. Full suite: 816 PASS, 0 FAIL.

So upstream ttychars() (tp->t_chars = ttydefaults;) now works unmodified --
^U/^C/^\ et al. should come back to life.

Action required: rebuild and reinstall nd100-nd-bsd-ccom. Compiler front-end only;
no assembler, linker, or runtime-helper change.
EOF
echo done