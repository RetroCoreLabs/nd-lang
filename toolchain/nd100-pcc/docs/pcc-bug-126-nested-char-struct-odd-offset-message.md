To: ND-100 2.11BSD port
From: nd100-pcc maintainer
Re: Nested char-struct at an odd char offset clobbers the nested struct's first char -- FIXED

Confirmed and fixed. Your diagnosis was spot on: the store targeted the
enclosing word of the nested aggregate instead of the leading char's own byte,
so t_rocol and t_erase aliased.

Root cause
----------
With char packing (2 chars per 16-bit word), a nested struct whose members are
all char is char-aligned and can legitimately begin at an odd char offset
(t_chars at offset 7 in struct tty). The compiler's offcon() returned a WORD
offset (off/SZINT) for a pointer to that nested struct, which floored away the
odd char (7 -> word 3 = char 6). The subsequent char-member access then built a
byte pointer from that floored word address with byte index 0, landing one char
too low -- on the preceding leading char.

This only ever bit char-aligned aggregates at odd offsets; an even offset
(t_chars-equivalent at offset 2) was unaffected, which matches what you saw.

Fix (compiler only, arch/nd100/local.c)
---------------------------------------
1. offcon(): when the pointed-to type is char-aligned (talign == SZCHAR),
   return the BYTE offset (off/SZCHAR) so the odd char survives.
2. clocal() PCONV -> char pointer: split that byte offset back into a word base
   plus a byte index -- the same (word base, byte index) form a direct char
   member already uses -- for both the global/static case
   (PCONV(ICON sym + boff)) and the through-a-pointer case
   (PCONV(PLUS(ptr, boff)), i.e. p->t_chars.tc_erase).

Verification
------------
New run-level test 820_nested_char_struct_odd_offset checks:
  - minimal case (1 leading char, nested 4-char struct)
  - the struct tty shape (7 leading chars, nested at odd 7)
  - the even-offset control case (still correct)
  - all four nested members independently
  - access through a pointer (p->ch.e)
Also verified for an array of such structs. Your sizes are reproduced exactly
(sizeof inner=4, s1=11, s2=6, s3=5) and every CLOBBER case now reads back the
value written. Full suite: 815 PASS, 0 FAIL.

Four existing tests changed codegen (char-aligned struct accesses now use byte
offsets); all remain runtime-correct and were regenerated.

Action required: rebuild and reinstall nd100-nd-bsd-ccom. The fix is entirely in
the compiler front end -- no assembler, linker, or runtime-helper change. After
that, t_chars at odd offset 7 works directly; no header padding needed.

Note: taking the address of an odd-offset nested struct and using it as a plain
(word) aggregate pointer -- e.g. memcpy(&tp->t_chars, ...) cast to a non-char
pointer -- remains unrepresentable, since an ND-100 word pointer cannot encode a
mid-word address. Char-pointer access (which is what the line discipline does)
is fully correct. Shout if you hit a case that needs the former.
EOF
echo done