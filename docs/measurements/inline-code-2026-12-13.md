# The code of an INLINE invocation, PLANC-500 G and PLANC-100 F (2026-12-13)

Measured with `tools/oracle/planc500-oracle.sh` (PLANC-500 G under nd500x, listing with `OPTION OBLIST ON`) and
`tools/oracle/planc100-oracle.sh --batch` (PLANC-100 F under nd100x in shell mode, the BRF object listed as
`NAME.CODE`), on the probes `tests/oracle/be/IL01` to `IL05` (copies for F in `tests/oracle100-fe`). Not checked
on a real ND-500 or ND-100. All four compile with 0 diagnostics on both and print the same on both:

| probe | what it invokes | prints (G and F) |
|---|---|---|
| IL01 | `ROUTINE INLINE VOID,VOID : bump` (`n + 1 =: n`), invoked twice as a statement | `7` |
| IL02 | `ROUTINE INLINE INTEGER,INTEGER : dbl` (`@ * 2 RETURN`): `w dbl =: w`, `7 dbl + 1 =: w` | `10 15` |
| IL03 | `ROUTINE INLINE VOID,VOID (INTEGER) : show(v)` (`OUTPUT(1,'I6',v)`): `show(3)`, `show(w + 1)`, `show(w)` | `3 10 9` |
| IL04 | `ROUTINE INLINE VOID,INTEGER (INTEGER, INTEGER) : add(a, b)` with a local `t` (`a * 10 =: t`, `t + b RETURN`): `add(2, 3) =: w`, `OUTPUT(1,'I6',add(w, 4))` | `23 234` |
| IL05 | `ROUTINE INLINE INTEGER,INTEGER (INTEGER) : scale(k)` with a local `t` (`@ * k =: t`, `t + 1 RETURN`), invoked inside the ordinary routine `f(m)`: `m scale(loc) =: loc`, `3 scale(m) + loc RETURN` | `38` |

## What both compilers make

No code at all for the INLINE routine itself: the listing of G has no code lines for the declaration, and the object
of F has no entry for it. At every invocation the code of the body stands in place of the call, on the line of the
invocation (G's listing gives every code line of the body the invocation's line number, and prints the body's text
again under that line in capitals, as the expansion reads it: `N  +  1  =:  N`, then `ENDROUTINE`).

**IL01**, G, lines 10 and 11: `W INCR n` once per invocation, nothing else - no call, no frame.

**An actual (or the in-value) that is a plain data-element is not copied: the body uses that data-element.**
IL02 line 10, `w dbl`: G `W1 := w ; W1 * 2B`. IL03 line 12, `show(w)`: G `W MOVE w,R.44B:S` straight into the
OUTPUT call; F `LDA I * 15` (the address word of w). IL04 line 13, `add(w, 4)`: G `W2 := w ; W2 * 12B`, F
`LDA I * 21 ; MPY * 21`. IL05 line 12, inside `f`, `m scale(loc)`: G `W2 := B.24B:S ; W2 * B.34B:S` - the
parameter m of f (`B.24B`) and its local loc (`B.34B`) are read where they lie.

**Any other actual (a constant, an expression) is worked out into a new slot of the invoking routine's frame**,
the in-value first, then the parameters from left to right:

| probe, line | G | F |
|---|---|---|
| IL02 12, `7 dbl` | `W MOVE 7B,B.24B:S`, then `W2 := B.24B:S ; W2 * 2B` | - |
| IL03 9, `show(3)` | `W MOVE 3B,B.24B:S` | `SAA 3 ; STA ,B - 172` |
| IL03 11, `show(w + 1)` | `W1 := w ; W1 + 1B ; W1 =: B.30B:S` | `AAA 1 ; STA ,B - 171` |
| IL04 11, `add(2, 3)` | `W MOVE 2B,B.24B:S ; W MOVE 3B,B.30B:S` | `STA ,B - 172` / `STA ,B - 171` |
| IL04 13, `add(w, 4)` | `W MOVE 4B,B.34B:S` (a: w itself) | `SAA 4 ; STA ,B - 170` |
| IL05 13, `3 scale(m)` in f | `W MOVE 3B,B.40B:S`, then `W3 := B.40B:S ; W3 * B.24B:S` | - |

**The body's locals get new slots at every invocation**: IL04, `t` of the first expansion is G `B.40B` / F `B-167`,
of the second G `B.44B` / F `B-166`; IL05 in f, `t` is `B.44B` and then `B.50B`. The slots seen: parameters `B.24B`, `B.30B`, `B.34B`; locals `B.40B`, `B.44B`.

**IL06** (added 2026-12-13): `ROUTINE INLINE VOID,INTEGER (INTEGER) : two(a)` with locals `t, u`
(`a + 1 =: t`, `a * 3 =: u`, `t + u RETURN`), invoked three times inside the ordinary routine `f(m)` (local `z`):
`two(5) =: z` (line 12), `two(m) =: z` (line 14), `two(z + 1) RETURN` (line 16). G and F print `21 17 73`, 0
diagnostics. The slots in the listings (G `NAME.LIST`, F `NAME.CODE`):

| line | actual a | G | F |
|---|---|---|---|
| 12, `two(5)` | 5 stored | a `B.40B`, t `B.50B`, u `B.54B` | a `B-167`, t `B-165`, u `B-164` |
| 14, `two(m)` | m itself (G `B.24B`, F `B-172`) | t `B.50B`, u `B.54B` | t `B-165`, u `B-164` |
| 16, `two(z + 1)` | z + 1 stored | a `B.44B`, t `B.54B`, u `B.60B` | a `B-166`, t `B-164`, u `B-163` |

So the locals of an expansion do not always get new slots: lines 12 and 14 use the same two (IL04 used two
different ones). In G the value of the body's RETURN stays in a register (`W2 + W1 ; W1 := W2 ; GO 2B ;
W1 =: B.34B:S`); F keeps it in A.

**The allocator is not traced.** A trace of the IL06 compile (`TRACEF`, 1.7 million lines) was taken; it shows
registers only, and the places it led to (`0801CED3`-`0801D0C0`, with `0801CF5E` and `0801D0A7`) add instruction
lengths (table `0800B874`) to the code position `0800B6D4`: that is the code buffer, not the frame. Which routine
of G hands out these slots, and by what rule, is not read; nothing about it is built. F not traced.

**RETURN at the end of the body** leaves the value where the call's value is wanted (G in `W1` or `W2`, F in `A`)
and jumps to the next instruction: G `GO 2B` (IL02 lines 10 and 12, IL04 lines 11 and 13, IL05 lines 12 and 13), F `JMP * 1` (IL04). In IL05 line 13 the
invocation is the first thing a `RETURN` of f works out, and f's `RET` follows `W1 + B.34B:S`.
Behind it the statement goes on: `W1 =: w`, `W1 + 1B`, `W1 =: R.44B:S` (the OUTPUT parameter).

**The error exit of a routine called in the body**: in IL03 (body `OUTPUT(1,'I6',v)`, invoked from the PROGRAM) G
gives the OUTPUT call the exit of a routine, `IF -K GO 12B ; R := B.0B:S ; R := R.10B:S ; TOS := R.0B:S ; RETK`,
where an OUTPUT written in the PROGRAM itself (IL01 line 12) gets `IF K RET`.

## What ours does (src/planc/fe/lower.c, THE CODE OF AN INLINE INVOCATION)

The front end keeps the body it reads again at each invocation (`fe_node.inline_body`, `parse.c inline_expand`);
lower.c lowers it in place of the call in the invoking routine's frame, with the two rules above for actuals, new
slots for the locals, and the value before the last RETURN stored to a slot that is the call's value. The program
output is that of G and F for IL01 to IL05 on the host (`e2e_host`) and on nd500x (`e2e_nd500`).

Not copied, so not byte-equal: the slot numbers (ours lays the slots out one after the other in the order it meets
them; G's allocator not read, above), G's `GO 2B` / F's `JMP * 1`, the value of RETURN kept in a register (ours
stores it to a slot and reads it back), G's order of work in an OUTPUT whose value is an invocation (IL04 line 13:
G sets up the OUTPUT parameters `R.24B`, `R.30B` before the body, ours after it), and the error exit of a routine
called in the body (ours: that of the invoking routine). No `tests/bytes` entry and no `e2e_nd100` entry for that reason.

Refused by name, not measured: an invocation that is not the first thing its statement works out (anything but the
call alone, the left-most operand of an expression statement or of the value before RETURN, or the value of
`OUTPUT` with a constant device); an invocation inside a routine inside a routine, a FOR over a list or ON; a heading with another word besides INLINE;
types other than integers, BOOLEAN and the like; an actual that is an array element, a field or a call; a body that
writes a formal or `@`, has RETURN anywhere but last, or ERRETURN, ON, GO, a label or a routine; an INLINE
routine declared inside a routine.
