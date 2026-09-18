# Bug #121: int-to-char truncation mask was sign-extended (no truncation for automatic char)

## Summary

Assigning an int to a `char` did not truncate to 8 bits for automatic
or register storage -- bits 8..15 survived.  Static/global chars
truncated correctly, so the two paths were inconsistent for the same
`c = p;`.

This blocked the 2.11BSD Bourne shell: `readc()` does
`register char c; c = peekc;` where `peekc` carries a sentinel bit
`MARK = 0100000` that char truncation is supposed to strip on readback.
With the sentinel surviving, `word()` returned `NL|MARK`, the parser
never recognized the line terminator, and the shell never executed a
command line.

## Root cause

The int-to-char conversion masks the value with `AND 0377`.  The mask
was loaded with a set-immediate instruction:

```
saa 0377      (or sat 0377 / sax 0377, depending on the assigned reg)
rand sX dY    ; value AND mask
```

The ND-100 set-immediate instructions (`SAA`/`SAT`/`SAX`) **sign-extend**
their 8-bit field.  `0377` has bit 7 set, so the immediate sign-extends
to `0xFFFF`, not `0x00FF`.  The disassembler shows it plainly:

```
SAT -1            ; "sat 0377" -> T = 0xFFFF
RAND ST DA        ; A = A AND 0xFFFF = A   (no truncation)
```

So the AND preserved all 16 bits.  The static/global path was unaffected
because it stores through the byte machinery (`sbyt`), which truncates
to 8 bits inherently.

## Fix (`arch/nd100/table.c`)

Load the mask from the literal pool, which holds the full 16-bit value
`0x00FF`, instead of the sign-extending immediate:

```
ldZA [.word 0377]     ; ld a/t/x = 0x00FF
rand sZA dZD          ; value AND 0x00FF -> truncated
```

Three templates carried the same sign-extended mask and were all
corrected:

* `SCONV int -> char/uchar` (the reported case)
* `SCONV long-in-memory -> char/uchar`
* `UMUL signed char dereference` (sign-extension helper)

## Verification

`tests/nd100/816_auto_char_truncate` (run-level, self-checking):
register / local / global char truncation of `0100012`, the exact
Bourne `MARK = 0100000` sentinel-strip pattern, and char-from-long.

The change perturbs register allocation and literal-pool/frame layout
in every function that converts int->char, so ~74 existing `.expected`
files were regenerated; all pass unchanged at run level.

## Notes / separate finding

* This fix exposed a latent defect in test 618's comparator
  (`char cmp_at()` returning `*p - *q`): with the byte now correctly
  truncated and `char` unsigned under `-xuchar`, a negative difference
  wrapped to a positive byte.  A comparator must return `int`; the test
  was corrected.
* The signed-char dereference template (`*cp` with `signed char`, only
  reachable when char is signed) additionally emits an invalid
  `bskp zro 070 <reg>` line -- a separate, pre-existing bug not
  exercised under `-xuchar`.  Out of scope here; logged for follow-up.

## Files changed

* `arch/nd100/table.c` -- three int/long/char masking templates.
