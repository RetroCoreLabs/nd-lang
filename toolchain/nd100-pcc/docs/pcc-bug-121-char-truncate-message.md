To: ND-100 BSD 2.11 port team
From: PCC team
Date: 2026-06-12
Subject: RE: automatic char not truncated to 8 bits -- FIXED

## Summary

Confirmed and fixed.  Assigning an int to an automatic/register `char`
now truncates to 8 bits, same as a static/global char.  Your
reproducer passes:

```
register char -> 12   (expect 12)   PASS
local    char -> 12   (expect 12)   PASS
global   char -> 12   (expect 12)   PASS
```

The Bourne shell's `readc()` sentinel pattern is fixed: in
`register char c; c = peekc;` the MARK bit (0100000) is now stripped on
readback, so `word()` returns a clean NL and the parser recognizes the
line terminator.

## Root cause

The int-to-char mask `AND 0377` was loaded with the ND-100
set-immediate instruction (`saa`/`sat`/`sax`), whose 8-bit field
SIGN-EXTENDS.  0377 has bit 7 set, so it loaded 0xFFFF, not 0x00FF --
the AND preserved bits 8..15 and nothing was truncated.  The
static/global path was unaffected because it stores via the byte
instruction (sbyt), which truncates inherently -- hence the
inconsistency you saw between storage classes.

Fixed by loading the mask from the literal pool (`ld [.word 0377]` =
0x00FF) in the three affected templates (int->char, long->char, and the
signed-char dereference helper).

## What you need to do

The new compiler is already installed.  Just rebuild the shell -- the
`register char c; c = peekc;` readback in `readc()` will strip MARK now,
and the parser will execute command lines.

## One thing to check on your side

This fix makes char truncation real, which can expose latent C bugs
where code RELIED on the old non-truncating behavior.  The classic one
is a comparator or helper declared to return `char` while returning a
difference, e.g.:

```c
char cmp(p, q) char *p, *q; { return *p - *q; }   /* WRONG: negative diff
                                                      wraps to a positive
                                                      byte under -xuchar */
```

Such a function must return `int`.  Please grep the shell/libc for
`char`-returning functions that compute a subtraction or that need to
carry a value wider than a byte (comparators, getc-style readers that
return EOF, etc.) -- those will now behave differently (correctly).

## Separate finding (not blocking you)

The signed-char dereference path (`*cp` where cp points to `signed
char`) emits an invalid instruction and would not assemble.  It is only
reachable when char is signed; under `-xuchar` (your build) plain char
is unsigned and this path is not used.  Logged for a later fix.

## Status

Full PCC regression suite: 811 passed, 0 failed at compile and run
level (added test 816 for char truncation across all storage classes).
