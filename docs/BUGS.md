# Known defects

Each entry names a real difference between this compiler and the specification or the real
PLANC-500 G compiler. An entry stays here until its cause is found and fixed. Tests that are
affected name the entry.

## B1 - What the real compiler drops after a malformed token (built 2026-10-15)

**Read and built 2026-10-15.** The mechanism was read in the real compiler's code
(`nd500/planc-500-g00.asm`) and is written with its addresses in
`docs/measurements/recovery-2026-10-15.md`: the scanner drops the rest of the line with its
line end; then error catchers decide what is read next - a routine body's statement list skips
to the next end of statement or ENDROUTINE, a list inside IF/CASE/FOR/DO/ON ends quietly (the
construct goes on), a declaration skips and passes the error on, the module's list skips only
in parse state 3 or 4; a bad token met while a catcher skips sends the error one catcher out,
and past the module's the compile is left (the "silence after four"). Two new probes checked
the reading where it predicted something not measured before: LEX71 (four bad declarations at
module level: no silence, the next line is read) and LEX72 (a bad token in a THEN part:
EXPECTS "ENDIF" ... "END OF STATEMENT", the lone ENDIF refused). Built in `src/planc/fe/parse.c`
(`catcher_skip`, `list_catches`, `module_catches`, `condition_catches`, `leave_compile`,
`put_back_eos`); the count of four is gone (`planc_options.max_chained_illegal_characters` is
now a switch). LEX04, LEX05, LEX16, LEX25, LEX26, LEX31, LEX39, LEX47, LEX60, LEX61, LEX67,
LEX71, LEX72, PRE01 and PRE02 match the real compiler's messages word for word. PRE04 too
since the included tokens are put behind the line end of the `$INCLUDE` line, which the real
compiler has read before the file (`directives.inc`, include_file): the declaration catcher
then reads on into the main file's next line and `PROGRAM : main` is lost, as there. No
probe of B1 is left in `tests/oracle/TEXT-OPEN`.

**Limits (not measured or not built):**
- Only the error of a malformed token goes to the catchers. Every other message of the real
  compiler raises the same error (`080035A8`, `0800500A`), so the same catchers decide what
  follows those too - that is B2 below, and the frame to build it in now exists.
- The expression's catcher is built for the condition of IF and ELSIF only
  (`condition_catches`); in other expressions a bad token is handled by the statement list.
  Token kinds 19H-1AH, 1CH, 1FH-22H, 25H-28H, 2AH-2CH and 2EH are not known, so that skip
  does not stop at ELSE, ELSIF or DO if they are among them.
- In parse state 4 after a routine was left, its statements are read at module level with
  the routine's scope already closed; whether the real compiler still sees the routine's own
  names there is not measured.
- A construct word other than ENDIF and ENDDO that stands alone in a routine body is not
  measured (ours: as before).
- A macro call that cannot be carried out becomes the same malformed token; whether the real
  catchers treat it the same is not measured (MAC05, MAC14, MAC17, MAC18, MAC21 match).

## B2 - Follow-on messages in a statement that already has an error (probes closed 2026-10-19; CSX closed, CSX29 closed 2026-12-11)

**2026-10-15, closed from the list below** (in the frame of
`docs/measurements/recovery-2026-10-15.md`): INI07 (INISTACK INVOCATION MISSING is given by the
statement order check before the statement is read, and the body's catcher drops that whole
statement; a lone ENDIF in parse state 3 is MISPLACED STATEMENT, in state 4 ILLEGAL SYNTAX) and
CMD35 (at the end of the source inside a routine the only message is ILLEGAL MODULE
TERMINATION); STO05 (the store reads an operator word as its target and becomes that
operator: "5 =: -a" is "5 - a", hence only the warning); LEX40 (":" is a binary operator
wherever an expression is read, not after a type).

**2026-10-14, closed from the list below:** IMP08 (the name behind a misplaced EXPORT is ILLEGAL
SYNTAX, with probe MS13); DCL20, DCL26, DCL27 (a type word at the start of a statement behind the
first one gets no EXPRESSION DOES NOT STORE A VALUE); and LR03 (a name followed by a keyword at the
outer level is read as an unknown type, as RB02 with the end of a statement). 35 probes were open in
`tests/oracle/TEXT-OPEN`. Then MPG01 to MPG05 (a broken PROGRAM heading: INISTACK INVOCATION MISSING on
the heading line; a type or "(" before the colon is taken as the name - PROGRAM for "(" - and is the
error IDENTIFIER ALREADY SPECIFIED/DECLARED, the body then standing at the outer level). Then CMD36, CMD38, CMD40 ($IF with a test that is no
BOOLEAN: MISPLACED STATEMENT and EXPRESSION DOES NOT STORE A VALUE after the ILLEGAL DATA TYPE). 27 open.

**Re-checked 2026-10-19: CLOSED for every probe named in this entry.** MAC01, TYN09, IMP08, INI07, STO05, MPG01 to MPG05, CMD08, CMD21, CMD35, CMD36, CMD38, CMD40, DCL20, DCL26, DCL27, LEX40 and LR03 are all in `tests/oracle/MANIFEST` and match word for word; `tests/oracle/TEXT-OPEN` holds LEX77 only (K2-1). The "27 open" above is history. **CSX leftover closed 2026-10-19** (`docs/measurements/csx-constant-name-2026-10-19.md`): CSX01, CSX04, CSX05, CSX07 to CSX10 and the new CSX11 to CSX18, CSX20, CSX21 are in the MANIFEST and match. It was not the failed-command mechanism: before the module a refused statement is read as an expression (warning, then the next statement on the same line). **"7 WORD" before the module, built 2026-12-11 (plan C2; read in `nd500/planc-500-g00.asm` and followed in nd500x traces of the real compile):** CSX22 to CSX28 are in the MANIFEST and match. A statement the order check refuses before the module still runs: the module list's catcher (`08004628`) sees parse state 1 or 2 and jumps back behind the order check (`0800463A`, `0800465A` to `08004692`), and the statement's own handler is called (`08004694`). So: FOR (`08009B27`) reads its head, the head's catcher (`0800D6A7`) skips to the end of the statement and reads the body (`08009CFC`), the body list ends at the MODULE of the next line (case `080049F2` of the list `0800488A`) and the FOR wants ENDFOR: EXPECTS "ENDFOR" ILLEGAL SYNTAX "MODULE"; the module is then read as usual (`08005169` runs) - the "module never opens" written here before was wrong. CASE (`08009752`) has no catcher: ILLEGAL SYNTAX for the missing selector and the CASE is given up (CSX26). WHILE (`08009D1F`) with no loop open: WHILE NOT INSIDE LOOP, new message `PLANC_D_WHILE_NOT_IN_LOOP`, PLANC076 (CSX27). RETURN and OUTPUT are routine words read after the value `7` (`0800F2B5`): RETURN takes the versions of the routine being compiled (`08008E7C`), there is none, the version check gives ILLEGAL DATA TYPE with no name (`0800A74A`; CSX22); OUTPUT's parameter list reader (`0800FC5B`) expects "(" and then reads an operand (CSX28). Ours: `misplaced_construct`, `misplaced_value`, `routine_name_after_value`, `parse_case_statement`, `stmt_list_closers` in `src/planc/fe/parse.c`. Not measured: other statement words refused there, OUTPUT with something other than the end of the statement behind it, a CASE selector that fails before the end of the statement inside a routine.

**Closed 2026-12-11: CSX29** (`7 ROUTINE` then `MODULE m`, 8 messages; in the MANIFEST and matching). ROUTINE starts a declaration (`080063D4`); the type reader `08008130` meets a word that is no type, gives ILLEGAL SYNTAX "<word>", keeps the word (not put back) and returns the error type with no error (its catcher `08008138`) - so the in-type eats the line end, the "," is EXPECTS "," ILLEGAL SYNTAX "MODULE" on line 2, the out-type eats MODULE, the ":" is EXPECTS ":" ILLEGAL SYNTAX "M"; the routine heading (`08006EFA`) takes `M` as the routine's name and enters it (`08007220`); with no MODULE read yet (`08008E34` zero, `080072CF`) the routine is MISPLACED STATEMENT "M" (`080072E8`), the declaration's catcher skips to the end of the statement, and the rest is read in parse state 3 inside `M`: ENDMODULE is MISPLACED STATEMENT "ENDMODULE", the end of the file gives nothing. Built in `src/planc/fe/parse.c`: `routine_heading_type` (the in-type and out-type of a routine heading eat a line end or a keyword that is no type, after ILLEGAL SYNTAX, and the heading reads on; other tokens there are not measured) and, in `parse_routine`, MISPLACED STATEMENT "<name>" after the routine is entered when no MODULE has been read (`module_read`), then the rest of the statement is skipped and read as the routine body. Not measured: PLANC-100 F for the same source (the PLANC-500 G rule is used on both). The 28 probes this entry once counted are all closed (see above). `CSX06`, `CMD27` and `CSX19` never finished on the real compiler (no summary line); not in the MANIFEST.

**Seen in:** message comparison for probes DCL20, DCL26, DCL27,
LEX40, MAC01, CMD35, CMD36, CMD38, CMD40, IMP08, INI07, STO05, MPG01 to MPG05
(`tests/oracle/TEXT-OPEN`).

**What is right today:** whether the program is in error, and the line of the first error, for
every probe.

**What is wrong:** after the first error in a statement the real compiler often goes on and
reports more (`ILLEGAL DATA TYPE "GO"`, a second `EXPECTS ")"`), and in some places it gives
fewer messages than we do (no `EXPRESSION DOES NOT STORE A VALUE` for a type word standing
alone). Single cases that are understood but not built:

- a declaration whose type word is followed by the end of the statement, and `: i,j` standing
  alone: nine messages for the one line the manual's own macro example gives (MAC01);
- a compiler command whose parameter is in error is read on as PLANC text: `$IF 5 $THEN`,
  `$IF n $THEN` and `$IF n = 1 $THEN` (n a data-element) give `ILLEGAL DATA TYPE`, then
  `MISPLACED STATEMENT` and the "stores nothing" warning (CMD36, CMD38, CMD40);
  `$KILL nosuch` (CMD08) and a second `$CONSTANT` for a name (CMD21) match since 2026-10-18;
- after `NOT PREVIOUSLY DECLARED` for a type name: an `IMPORT` of a routine with such a type five more and no summary line (TYN09);
- `EXPORT` after the first data declaration: `ILLEGAL SYNTAX "N"` for the name after the
  `MISPLACED STATEMENT "EXPORT"` (IMP08);
- a main program whose `INISTACK` stands inside an `IF`: after the message on the `IF` the
  real compiler reports `MISPLACED STATEMENT "ENDIF"` and nothing else (INI07);
- `5 =: -a` is taken with the warning that the expression stores nothing (STO05); ours reads
  a store and refuses it in the lowering;
- `PROGRAM : main(k)`: a second message, `INISTACK INVOCATION MISSING`, on the heading line
  (MPG01); `PROGRAM INTEGER, INTEGER : main` and the like: four messages after the
  `EXPECTS ":"` (MPG02 to MPG05);
- `$EXIT` in the middle of a routine is `ILLEGAL MODULE TERMINATION` alone; ours reports the
  end of the source as a misplaced statement first (CMD35). What the real compiler says
  when a source simply ends inside a routine is not measured.

**How to find the cause:** the same reading of the real compiler's parser as for B1, plus one
probe per case.

## B3 - Real literals come out wrong when the real compiler runs under nd500x

**Seen in:** probes LEX46, GEN01 and the REAL probes of `docs/be-nd500/code-patterns.md` 9.1.

**What happens:** PLANC-500 G, run in the nd500x emulator, turns `1.5` and `2.5` into the same
bytes (`40 D0 00 00`), compiles `1.0 =: r` to a store of zero, and the programs print `0.00`.

**Cause found 2026-10-19: the emulator (nd500x passed short constants of F and D instructions as
plain integers), fixed there the same day** (`docs/measurements/nd500x-real-literal-fault-2026-10-19.md`).
The old probe results (`1.5` and `2.5` giving 5, `1.0` giving `F STZ`, `LEX46` printing 0.00)
came from that. **Third slice, 2026-10-19: the real objects were measured again on the fixed
nd500x** (`docs/measurements/real-literals-2026-10-19.md`, probes `RL14` to `RL27`). The
question whether the compiler cuts `3.14159` to `0x40A487E7` or the emulator has a second error
is answered: the compiler cuts the double (no D FCONV runs in the compile; 110 cases of D DIV2,
MUL2 and ADD2 on nd500x equal the rounding rule of the manual, 7.2.7). No second emulator error
was found. The rules (literal: top 32 bits of the double; start value: rounded to nearest, ties
to even; at most 17 digits read; the operand forms) are in the measurement document. A literal
that starts with a dot (`.5`) is `ILLEGAL SYNTAX "."` (seen while writing RL15).

**Built 2026-10-19 (second slice, parameters; probes `RP01` to `RP05`, all in `tests/bytes/MATCH`
byte for byte and in `e2e_nd500`, the printed values are right):** a 32-bit REAL as a read
parameter, a WRITE and a READ WRITE parameter (the copy back is F MOVE), an in-value (stored
from F1 on entry, loaded into F1 by the caller), an out-value (RETURN loads F1, the caller
takes F1), a local of a routine, recursion, calls inside REAL expressions. A parameter slot
is four bytes like an INTEGER. A WRITE-only parameter does not receive the caller's value
(the slot holds zero), as for INTEGER. Not measured: a REAL through a STANDARD routine, a
routine pointer or a routine inside a routine (refused by the heading check or untested).

**Built 2026-10-19 (second slice, arrays; probes `RA01` to `RA03`, byte for byte, also in
`e2e_nd500`):** `REAL ARRAY` of the module and of a routine (one and two dimensions), the
element as a value, as a place, as an argument and as a WRITE parameter, and `REAL ARRAY` as a
parameter (descriptor, `MININDEX`/`MAXINDEX`, a loop over it). The element is four bytes and
is worked out like an INTEGER element (index in W, value in F). Not measured: an array of REAL
inside a record, an array pointer to REAL, a part of a REAL array (lo:hi), `REAL ARRAY` through
a STANDARD routine (all refused by the old checks).

**Built 2026-10-19/20 (fifth slice; `docs/measurements/real8-2026-10-19.md` 4.1, 5.1, 6.1; probes
`RD53` to `RD60`, `RD65` to `RD69`, `RD72` to `RD74`, `RD80` to `RD88`, `RL28`, `RL30` to `RL34`, all in
`tests/bytes/MATCH` byte for byte, the order list and, where they print, `e2e_nd500`):**
`$REAL-PRECISION n` (8 or more makes every REAL a REAL8, OUTPUT and INPUT move the 8 bytes),
a REAL beside a REAL8 as a parameter, an in-value, a RETURN value, a WRITE or READ WRITE argument and in
a store of an operation or an element, and the fold of arithmetic between REAL literals (also
division by zero, overflow, underflow and the whole-number test on the cut word, faults 1.42 and 1.43).
A relation between two literals is `F COMP2 const,const` (not folded). Also built: `:=:` with the left
value in no register (RX06, RX08, RX10, RX11: below), REAL and REAL8 components of records of every
place (RC20 to RC23, also INPUT into them), REAL through STANDARD routines (RS30: an address, no
conversion, faults 1.44), routine pointers and a routine inside a routine (RS31). `REAL PRECISION (v)` and
`REAL PRECISION (1.5)`: the cascade of 7 messages of the real compiler is given by ours too (RD51 in
`tests/oracle/MANIFEST`, the 14 messages word for word; checked 2026-11-30). **Open, by name:** the cross-type
store or argument of the value of a CALL, of an element of a parameter array and of a component of a
packed record is refused by name (not measured); a negative underflow beside a REAL8 (not
measured). Facts found on the way: the integer operand of a REAL8 constant is decided on the cut
word (faults 1.42), the fold has no message for a division by zero (faults 1.43), a REAL
constant 1 for a parameter is `F MOVE $1` and 0 is `F STZ`. **Built 2026-11-28:** `COMMAND NOT
PERMITTED WITHIN MODULES` for `$REAL-PRECISION` inside a module or one of its routines (RD58,
RD60), and `ILLEGAL DATA TYPE "<in-type>"` for an in-value on a STANDARD routine (RS32; RS34 line 5);
RD58, RD60 and RS32 are in `tests/oracle/MANIFEST` and match word for word (faults 2.40).
**Built 2026-11-28 (C3):** the messages behind that `ILLEGAL DATA TYPE` when the heading has a
parameter list: the routine is declared with no parameters, the list of names is `ILLEGAL SYNTAX
"("` and `"<first name>"`, the names are not declared, a call with arguments is `ILLEGAL DATA TYPE
"<routine>"` (RS34 line 8, RS35 to RS37, all in MANIFEST; faults 2.42). An 8-byte REAL8 constant as
a parameter of a STANDARD routine (RS33: `D MOVE <double>,B.24B`, in MATCH and `e2e_nd500`): the
raw-bytes writer (`emit.c`, `out`) now keeps such a line as text while its temporary has no offset,
and `frame_rewrite_text` writes its bytes once the offset is put in. **RX06 and RX08 under nd500x,
measured again 2026-11-28:** RX06 prints `5.000` twice (right) on the current nd500x, and its object
is the same as the stored golden; the stored `RX06.out` with 0.000 was made by an older nd500x and
has been made again by the oracle (RX06 is in `e2e_nd500` now). Which nd500x change mended it was not
looked for. RX08 prints `0   0`, which is right (it prints `n`, which is never set), and equals its
stored `.out`. **Built 2026-11-28 (C3): RD51**, the 14 messages of `REAL PRECISION (m)` and `REAL PRECISION
(1.5)` (the `)` is left unread and taken as a name, the `:` is dropped, the name behind it starts a new
statement; in MANIFEST, faults 2.43). **Cross-type forms built 2026-11-29 (probes `real/RD90` to `real/RD94`, in `tests/bytes/MATCH`
and `e2e_nd500`, byte for byte the real object and the same output):** PLANC-500 G takes them all
with no message and the programs print the right values. The value of a CALL: `f4 =: d` is `CALL f4; IF K RET;
F DCONV F1,D2; D2 =: d`, `f8 =: r` is `... D FCONR D1,F2; F2 =: r`; as an argument the same with
`D2 =: R.24B:S` / `F2 =: R.24B:S`. An element of a parameter array: `a(1) =: d` is `W1 := 1B; F DCONV
IND(B.24B)(W1),D1; D1 =: d`, `b(1) =: r` is `W2 := 1B; D FCONR IND(B.40B)(W2),F2; F2 =: r`; as an argument
`W3 ... D3` and `W2 ... F1`. The registers (W1/D1, W2/F2, W3/D3, W2/F1 in RD90 lines 21 to 24) are the
usual stamp rule of GIREG with D1-D4 the same entries as F1-F4 and a CALL saving every register; the one
thing that was missing in ours: the floating out-value of a CALL stamps F1 (D1) as an integer one stamps W1,
so the conversion goes to the next register (RD90 line 29, RD93, RD94; `src/planc/be-nd500/regs.inc`, call_finish). A REAL and a REAL8 in a `RECORD PACKED` lie at offsets 4 and 8 behind an INTEGER, as in a record that is
not packed (RD91: `F DCONV R.4B:S,d`, `D FCONR R.10B:S,r`); RD92 places them behind a BOOLEAN and a range: a REAL is a
whole pack word from the next byte (R.1B), a REAL8 is placed as an array (R.6B, the next component a new
word); built in `src/planc/fe/layout.inc` pack_width, ND-500 only (the ND-100 is refused by name, not measured).
**A store used as the value of the other type, built 2026-11-29 (probe `real/RD95`, in `tests/bytes/MATCH`,
`e2e_nd500` and `e2e_host`, byte for byte the real object and the same output):** the store is made first in the
register of its own type, then that register is converted, as for an operation: `r =: s =: d` is `F1 := r; F1 =:
s; F DCONV F1,D2; D2 =: d`, `show8(r =: s)` the same with `D2 =: R.24B:S`, `d =: e =: r` is `D1 := d; D1 =: e;
D FCONR D1,F2; F2 =: r`; the same as the value of RETURN (`src/planc/fe/lower.c`, real_store_operation). **REAL8 on the
host back end, built 2026-11-29:** a REAL8 parameter in its 8-byte slot, a REAL8 in-value and out-value in D1
(`planc_d1` of `src/planc/runtime/planc_core.c`); `R8A02`, `R8P01` to `R8P05`, `RD64`, `RD80`, `RD81`, `RD83` to `RD85`,
`RD88`, `RD90` to `RD95` print on the host what the real ND-500 program prints (`e2e_host`). **Built the same day
on the host** (`src/planc/be-c/emit_c.c`, `gen_call_copy_back`; both in `e2e_host`): `R8A03`, a REAL8 array element as a
WRITE argument - the real code works the index out AFTER the call (`CALL ...; W2 := 2B; R := B.10B:S; D MOVE
R.24B:S,m(W2)`, real line 31), and so does ours; an element of another size as a WRITE argument stays refused (not
measured, RA03). `RD87`, a REAL for a REAL8 WRITE or READ WRITE parameter and the other way: one conversion on each
way, `F DCONV r,D1; D1 =: R.24B:S` before the call and `D FCONR R.24B:S,r` or `F DCONV R.24B:S,d` after it.

**REAL8 on the ND-100, built 2026-11-29 in two slices (probes `tests/oracle100` `R8N01` to `R8N11` and `RD01`,
the real objects in `tests/nd100-golden`, ours byte for byte the same; in the `must` list of `e2e_nd100`;
`docs/measurements/real8-nd100-2026-11-29.md`):** a REAL8 is four words in memory in the 55-bit form of 5RCVD
(1.5 is `040140 0 0 0`), with no registers: every operation is a call of the library with addresses, and the
library gives back the address of its own four words in A. Built (`src/planc/be-nd100/emit100_real8.inc`): a REAL
literal stored into a REAL8, a copy, `+ - * /` (5DADD 5DSUB 5DMUL 5DDIV) with either operand worked out first,
all six relations (5DCMP), `n CONVERT REAL8` (5ICVD), `r CONVERT REAL8` (5RCVD), `d CONVERT REAL` (5DCVR),
`d CONVERT INTEGER` into a 16-bit data-element (5DCVI), OUTPUT, locals, elements of a REAL8 ARRAY of the module
(lowest index 0), a component of a record of the module, start values, `-d` and `ABS d` of a data-element,
`d ** k` (5DXI). Third slice, 2026-11-29 (R8N06, RD90, RD95 in `must`; measurement section 6): parameters,
in-value and out-value, each the ADDRESS of the four words in ONE word (the slot of the in-value and out-value
one word too, `src/planc/fe/lower.c` `is_ref8`), a REAL8 call as a value, a value worked out as an argument (kept in
four words of the frame), RETURN of a value or a literal, REAL ARRAY and REAL8 ARRAY parameters with a constant
index, a literal into `w(k)`, a REAL beside a REAL8 from a call, an element of an array parameter and a store
used as a value. **Still refused by name on the ND-100** (`this form of REAL8 on the ND-100 (not measured,
BUGS.md B3)`, `a REAL8 parameter of this kind ...`, `RETURN of this REAL8 value ...` and the front end's
messages): the forms named as not measured in section 5 of the measurement. Built 2026-11-29
(R8N13 to R8N15, NIN8; measurement section 7): RETURN of a REAL8 data-element or parameter, `-` and
`ABS` of a parameter, `**` of a parameter, a literal into a REAL8 WRITE parameter and the call with a
data-element as its argument, a component copied into a data-element, a value worked out into a
component, an element of an array parameter with an index worked out, INPUT into a REAL8 of the module. Built
2026-12-10 (R8N17 to R8N19 in `must`; measurement section 9): a data-element and a sum stored into a REAL8
WRITE parameter, a literal into a(k) and a(i) and a data-element into a(0) of a REAL8 ARRAY parameter, `-d`
into w(i) and into a component, `**` of w(k), w(i + 1) copied into a data-element, w(k) into w(k2) of the
same array, a local and w(k) as REAL8 WRITE arguments, a sum as a REAL8 in-value, a REAL8 out-value of a call
with a REAL8 WRITE parameter. Built 2026-12-10 (R8N20 to R8N29 in `must`; measurement section 10): a
data-element into w(i) and w(i) into a data-element, w(k) into v(i) and w(i) into v(k) of another array, a
literal into a(0) and a data-element into a(k) and a(i) of a REAL8 ARRAY parameter, `-d` into a REAL8 WRITE
parameter, `ABS d` into w(i), w(i) and a component as REAL8 WRITE arguments, a product and `-d` as REAL8
in-values; and the rule that the four words of the REAL8 copy loop are not parted by a list (limit 120 in
front of its LDA, R8N20 to R8N27). Built 2026-12-10 (R8N30 to R8N32, R8N34, R8N35, R8N37 in `must`;
measurement section 11): a REAL8 ARRAY declared in a routine (its frame word, the entry code, elements in
and out through the word as for an array parameter), an element of it or of a REAL8 ARRAY parameter into a
REAL8 local, a local into m(k), a REAL8 of the module into a REAL8 local, and that form in a routine
inside a routine. Built 2026-12-10 (R8N33, R8N36, R8N38, R8N39 in `must`, each with the typed text 000012.625;
measurement section 12): INPUT into a REAL8 local, into w(1) and w(i) of a REAL8 ARRAY of the module with
lowest index 1 (i an INTEGER of the module), into a REAL8 WRITE parameter, and OUTPUT of w(k) of such an
array. Built 2026-12-11 (R8N40 to R8N45 in `must`, each with the typed text 000012.625; measurement
section 13): INPUT into a REAL8 value parameter (its frame word holds the address, as the WRITE
parameter), into a(1) and a(i) of a REAL8 ARRAY parameter and m(1) and m(i) of one declared in the routine
(through the frame word), into a REAL8 component of a record of the module. Still refused by name: the
forms section 5 of the measurement lists (INPUT with an index other than a constant or an INTEGER of the
module, into a component of a record that is not a data-element of the module) and the neighbours of the
built forms that no probe held.

**Built 2026-10-19 (fourth slice, REAL8 and `REAL PRECISION`; probes `R8A01` to `R8A03`, `R8L01` to
`R8L04`, `R8L07` to `R8L13`, `R8P01` to `R8P05`, `R8X01` to `R8X05` (the REAL probes with REAL8 in
place of REAL), `RD01`, `RD50`, `RD52`, `RD62`, `RD63`, `RD64`, `RD70`, `RD71`, `RL15`, `RL19`,
`RL21`, `RL27`: all in `tests/bytes/MATCH` byte for byte and in the real domain list; 14 also in
`e2e_nd500`; `T1601`, `T1702`, `T1704` and `T1708` print what the real build prints; the whole
measurement is `docs/measurements/real8-2026-10-19.md`):** REAL8 is a value of class `IR_REAL_D`
(8 bytes, data type D). **D1 to D4 are the SAME four entries of the register memory as F1 to
F4** (entries 8 to 11: one stamp and one use flag for `Dn` and `Fn`; the F register that
`D FCONR` writes is the next one by the stamps the D registers made). Built: REAL8 data-elements,
arrays, locals, parameters (an 8-byte slot, four-aligned), in-value and out-value in D1,
`+ - * /`, negation, `ABS`, the six relations, `**` with an INTEGER, `++`, `--`, `n CONVERT REAL8`
(`BY/H/W DCONV`), `d CONVERT INTEGER` (`D BYCONV/HCONV/WCONV`), `r CONVERT REAL8` (`F DCONV`),
`d CONVERT REAL` (`D FCONR`), OUTPUT (`D FCONR d,Fn` and then `#UTRE`, the same call as for a
REAL: only 24 bits reach the library, real-compiler-faults 1.37), INPUT (`F DCONV R.44B:S,D1`),
start values (the two words of the double, `RL21`, `RL27`), REAL8 literals (`RL15`, `RL19`,
`RD64`: a whole number from -32767 to 32767 is an integer operand, `D STZ` for 0, anything else
the 8-byte constant `CC` and eight bytes), a REAL beside a REAL8 (the REAL is converted with
`F DCONV` into the next D register, a literal is the REAL8 constant, `RD62`, `RD71`; a REAL
data-element stored into a REAL8 is `F DCONV r,d` and back `D FCONR d,r`), named REAL constants
(`CONSTANT pi = 3.14159`, `RD70`, `RD71`), `REAL PRECISION (n)` with a constant n (7 or less
a REAL, 8 or more a REAL8, `RD50`, `RD52`). `:=:` into a REAL8 is `ILLEGAL DATA TYPE` at the
target (`R8X06` to `R8X09`, `RD61`, now also our message). **The 8-byte constant:** `nd500-as`
writes it only from decimal text through the host double (`d move $3.14159,y` gives low word `B8`,
the real compiler `B9`), so an instruction with such a constant is written as `.byte` lines with a
`.long` for each symbol (`raw_d8_line` in `src/planc/be-nd500/emit.c`, the way `raw_jump` writes a far
jump); the opcodes and the operand bytes are those of `nd500-as` for the same instruction,
the constant is `CC` and the eight bytes of the real compiler's own double (`src/planc/fe/realnum.c`,
as for the REAL literal). Other forms of operand than the ones listed there stop the compile
by name. **Still refused by name:**
- (`$REAL-PRECISION n` is built since the fifth slice, 2026-10-19: `RD53` to `RD60`, `RD65` to
  `RD69`, `RD72` to `RD74`, `docs/measurements/real8-2026-10-19.md` 6.1. Not built: the directive
  inside a module, which is `COMMAND NOT PERMITTED WITHIN MODULES` on the real compiler (RD58,
  RD60), without a number (`?`, CMD27) and on PLANC-100 F.) `REAL PRECISION (v)` with a variable
  is refused by name (the real compiler answers with a cascade of messages, `RD51`; whether it
  accepts the form with a variable that is a constant is `RD52`, built);
- (a REAL beside a REAL8 as an argument, an in-value, the value of RETURN, the store of an
  operation or an element and a WRITE or READ WRITE argument is built since the fifth slice,
  2026-10-19: `RD80` to `RD88`, `docs/measurements/real8-2026-10-19.md` 5.1.) Still refused by
  name: the value of a CALL, an element of a parameter array, a record component, a pointer
  target or an element as the argument or store across the two types (not measured);
- the host back end (`planc: not compiled yet: REAL8 on the host back end`, BUGS.md B4) and the ND-100.

**Built 2026-10-19 (second slice, `**`, `++`, `--`, `:=:`, INPUT; probes `RX01` to `RX09`):**
`REAL ** INTEGER` is `Fn AXI Fm,exponent` (RX01, byte for byte, also in `e2e_nd500`); a REAL
exponent, whatever the base, is `ILLEGAL DATA TYPE "**"` (RX07, now also our message; one more
rule of `check_binary`). `++ r` and `-- r` as a statement are `F INCR` and `F DECR` (RX02, also
on an element); as a value they stay refused (`a REAL in this place`). `r :=: s` is
`F1 := r ; F SWAP s,F1` when a register holds the left value (RX09, byte for byte).
INPUT of a REAL is `CALL #INRE` and `F MOVE R.44B:S,place` (RX03 data-element, RX04 WRITE
parameter with an element as argument, RX05 element; byte for byte; the programs print the
right values on the real build, but `e2e_nd500` cannot give them a line to read, so they are in
`bytes_nd500` and `domains_nd500` only). **`:=:` with the left value in no register, closed
2026-10-20 (fifth slice; RX06, RX08, RX10, RX11 byte for byte):** `n CONVERT REAL =: a; a =: b;
a :=: b` loads `a` into F1 because F1 is the register that holds `b` (the last store left it
naming `b`): the left value goes into the register that holds the place it is swapped with, when
there is one of the same file. The INTEGER twin does the same (RX10: `a =: b; a :=: b` is
`W1 := a; W SWAP b,W1`, where the stamp rule alone gave W2): it was not a REAL fault, the
stamp rule did not know this case (`swap_hint`, `src/planc/be-nd500/regs.inc`). The 0.000 that RX06
printed under nd500x in 2026-10 is gone on the nd500x of 2026-11-28 (5.000 twice, the same object;
see the C3 paragraph above).

**Built 2026-10-19 (first slice, ND-500 only; probes `tests/oracle/real` RL01 to RL12, all in
`tests/bytes/MATCH`, byte for byte; RL12 also in `e2e_nd500`; the tutorial programs T1701,
T1703 and T1706 print what the real build prints):** OUTPUT of a REAL (IRS_OUTPUT_REAL, F MOVE
or Fn =: into R.44B, CALL #UTRE). A 32-bit REAL data-element of the module or of a
routine (declared without a start value), `+ - * /`, unary minus, `ABS`, the six relations as
values and in conditions, `=:` between two REALs (also in place: `r + s =: r` is F ADD2), and
`n CONVERT REAL` / `r CONVERT INTEGER` for INTEGER1, INTEGER2 and INTEGER4 (BY, H and W
FCONV; F BYCONV, HCONV, WCONV) and `CONVERT REAL` of a constant that is not negative (a
constant is converted when the program runs, as BY FCONV 3B, for 0 as W FCONV, 1 to 255 as
BY, 256 to 65535 as H, more as W; `-3 CONVERT REAL` is the negation of `3 CONVERT REAL`,
RL11). The registers F1 to F4 are entries 8 to 11 of the register memory
(`src/planc/be-nd500/regs.inc`). A safety net after each routine (`real_misplaced` in
`src/planc/fe/lower.c`) refuses a REAL that reaches a path made for integers. **Built 2026-10-19
(third slice, REAL literals and start values; probes `RL14`, `RL16` to `RL18`, `RL20`, `RL22`,
`RL24`, `RL25`, `RL29`, all in `tests/bytes/MATCH` byte for byte and in the real domain list;
`RL20`, `RL22` also in `e2e_nd500`):** a 32-bit REAL literal in code is the top 32 bits of the
double the real compiler's text routine makes (`src/planc/fe/realnum.c`: 55-bit doubles, the
rounding of ND-05.009.4 7.2.7 at every `D` step, at most 17 digits read); a whole number from
-32767 to 32767 is an integer operand (`F MOVE 7B`, `F STZ` for zero), anything else the 4-byte
float word (`F MOVE +10030000000B`); the minus of a literal flips the sign of the word; `s + 1.0
=: s` is `F ADD2 s,1B` (not `F INCR`). The START VALUE of a REAL and of a REAL ARRAY (a list) is
the double ROUNDED to nearest, ties to even, always the 4-byte word (`REAL : h := 3.14159` is
`0x40A487E8`, the same literal in a statement `0x40A487E7`). `T1707` passes (`tests/tutorial/OPEN`
no longer lists it). Faults of the real compiler found on the way are in
`docs/real-compiler-faults.md` 1.31 to 1.33. **Still refused by name (REAL):** arithmetic and a
relation between two REAL literals (`a REAL literal` messages: the real compiler works `0.1 + 0.2`
out itself, probe `RL28`, rule not measured), a REAL literal on the ND-100, a START VALUE inside a
routine (the real compiler says `INITIAL VALUE ILLEGAL HERE`, `RL26`, our message is the same),
records with REAL components, `++`/`--` as a value on a REAL, `:=:` on a REAL whose left value is in
no register, CONVERT of a negative named constant, and the ND-100 back end; the host back end has
REAL since 2026-10-19 (BUGS.md H21). `CONSTANT pi = 3.14159` is built with REAL8 (above).

**Cause found 2026-10-19: the nd500x CPU emulation, not the compiler.** The compiler's
text-to-number routine multiplies a D value by the 6-bit constants `$10` and `$1` (`D MUL2
b.92,$10`, `D MOVE $1,b.100`). nd500x hands a short constant to an F or D instruction as the
plain integer (`nd500_read_operand_value`, branch `ND500_ADDR_CONSTANT_SHORT`,
`src/cpu/instruction_helpers.c`). The manual (ND-05.009.4, Table 13) says the hardware converts
it to float (F) or double (D). The integer 10 as double bits has exponent 0, which is exactly
zero, so every `* 10` gives zero and only the last digit survives. Evidence: instruction trace
of the compile, a minimal probe (`docs/measurements/nd500x-real-literal-fault-probe.s`: `d move
$1,a` stores `...01` instead of 1.0), and a scratch copy of nd500x with only that branch
changed, where the real compiler writes real constants for `RL14` and `RL15` (`1.5` is
`40 60 00 00`). Full text: `docs/measurements/nd500x-real-literal-fault-2026-10-19.md`.
**Fixed in nd500x 2026-10-19** (owner; the binary the gates use). The same table also asks for
conversions of longer constants (`:W`/`:F` as 32LZ), found by reading only; no probe needs it.
On the fixed emulator the text routine's `D` results equal the manual's rounding (110 cases,
`real-literals-2026-10-19.md` section 1).

**What the same lane gives for reals that come from whole numbers (chapter 17 of the tutorial,
`tests/tutorial/ch17`; `T1701`, `T1703`, `T1705`, `T1706`, `T1707` pass on the ND-500, `T1702`,
`T1704`, `T1708` are open with REAL8; the host back end builds no `REAL` yet):** `n CONVERT REAL`,
`+ - * /`, `ABS`, `**`, the comparisons, `CONVERT INTEGER`, literals and the `F`, `E` and `D` formats
print values that look right. Two results are written
down as measured and NOT judged: in `T1704`, `1/3` in REAL8 prints `0.333333313465118408`
(the same as REAL, since OUTPUT goes through `D FCONR`; until the nd500x rounding fix of
2026-11-23, H21 item 5, it printed `0.333333373069763183`); in `T1706` a REAL divided by a REAL zero printed 1.000 (the value x already had) when the real
build ran on the old nd500x; on the fixed nd500x (2026-10-19, short constants and divide by zero,
`docs/measurements/nd500x-real-literal-fault-2026-10-19.md`) it stores the largest value and `F8.3`
prints stars, as ND-05.009.4 section 6.5.1 says. `T1706.out` was recorded again.

**Tried 2026-10-14 (settled 2026-10-19: the cause was the CPU code shared by nd500x and
nd100x's ND-5000, see above):** LEX46 and GEN01 compiled under SINTRAN III on nd100x with
its ND-5000 give the same objects as under nd500x, byte for byte
(`docs/measurements/lane2-2026-10-14.md`). That does not decide it: nd100x builds its ND-5000
from nd500x (submodule `external/nd500x`), so both runs used the same CPU code and the same
floating point. **How to find the cause now:** run the compiler's conversion of one literal on
a CPU that is not nd500x's (for example the RetroCore ND-5000 that runs the real microcode - not tried), or read the
conversion routine of PLANC-500 G and work it through by hand for `1.5` and `2.5`.

## B4 - A set constant as the first statement of an inner block was refused (FIXED for both machines 2026-10-18; the cascade of a type word with ARRAY or POINTER built 2026-12-11, the last ND-100 pointer case FIB23 too)

**Seen in:** probe `tests/oracle/be/CS03.PLNC`, line 13: `INCASE 1` and then
`dset (tue) =: gs`. PLANC-500 G compiles the program with no message. Our front end gave
`EXPECTS ":" ILLEGAL SYNTAX "("`: it took "type name, then `(`" at the start of EVERY
statement list for a declaration (`starts_local_declaration` in `src/planc/fe/parse.c`). The real
compiler does that only for the first statement of a routine and of the main program (probes
DCL33, DCL57). **Fixed for the ND-500 2026-10-12** (probe `tests/oracle/dcl/FB01`).

**Fixed for the ND-100 and finished 2026-10-18** (`docs/measurements/inner-block-2026-10-18.md`):
- PLANC-100 F takes a set constant first in a handler, behind `THEN`, `ELSE`, `DO`, `WHILE`,
  `FOR .. DO`, `INCASE` and the `ELSE` of a CASE like PLANC-500 G (probe `tests/oracle100-fe/FIB01`,
  the same source as `FB01`; prints 2). Ours no longer keeps the old rule for target 100.
- A declaration at the start of an inner block is no declaration for either real compiler: the
  line is read as a statement, exactly as the same line after a statement (probes FIB02 to FIB12,
  FIB14 on PLANC-100 F; `tests/oracle/dcl/FB02` to `FB14` on PLANC-500 G, the same messages).
  Ours read a declaration there and compiled it. All these probes match word for word and are in
  the MANIFEST of both folders.

**Re-checked 2026-10-19:** FIB24 and FIB25 match the real messages (in the MANIFEST of `tests/oracle100-fe`).

**Built 2026-12-11 (plan C7)** - the messages after the first `ILLEGAL SYNTAX` when the type word is followed
by `ARRAY` or `POINTER`. Read in PLANC-500 G and followed with nd500x traces of the compile:
`docs/measurements/type-word-value-2026-12-11.md`. The type word is read as an operand: the whole type is
read (`08008130`) and then a VALUE of that type, by the reader a start value has (`08009377`, `08008C70`). For
an array that reader wants `(` or a string: another word gives ILLEGAL SYNTAX "<word>", is put back, and the
element type must be INTEGER, INTEGER1/2/4 or BYTE, else ILLEGAL DATA TYPE "<element type>"; the array value
then meets `:` as a binary operator (an unknown name after it: ILLEGAL SYNTAX "T"; a number or a data-element:
ILLEGAL DATA TYPE "", the version check of `:` wants a pointer), a name (warning, then the name starts the next
statement) or the end of the statement (warning). For a pointer it wants a data-element: ILLEGAL SYNTAX "<word>"
and INCOMPATIBLE DATA TYPES "<word>" (a new message, PLANC075). Ours: `type_value_operand` in `src/planc/fe/parse.c`.
In the MANIFEST and matching: `tests/oracle100-fe` FIB13, FIB15 to FIB21, FIB26 to FIB31 (PLANC-100 F);
`tests/oracle/dcl` FB13, FB15 to FB21, FB26 to FB31 (the same sources run on PLANC-500 G, the same messages)
and the new probes FIC01 to FIC10 (element types, right operands, `,` after POINTER).

**Built later on 2026-12-11 (plan C7 rest; nd500x traces of the four compiles, `docs/measurements/type-word-value-2026-12-11.md`
section 3):**
- `INTEGER ARRAY , t` (FIC11): `,` is a binary operator in a statement (`0800F15D`, `0800F1B3`), its right operand
  the unknown name: ILLEGAL SYNTAX "T". Ours: `array_value_comma`, taken only with an unknown name behind the `,`.
- `INTEGER ARRAY ) t` (FIC12): the inner list sends `)` (kind 31) to `080049F2` and ends with no message; the IF
  says EXPECTS "ENDIF", the body reads the `)` again. Ours: `stmt_list_closers`.
- `INTEGER POINTER` and `INTEGER POINTER t` (FB22, FB23): PLANC-500 G reads the class of the word's type through
  a type word that is 0 (entries `0801486A`, `08011608`; read of address 4 at `0800B45F`), the read traps and
  the compile ends with no summary line (`docs/real-compiler-faults.md` 4.18). Copied on the ND-500: the first
  message, one message of ours, nothing more (`stop_as_the_real_compiler`; FB22 and FB23 are in the list of
  `diag_text.probes_the_real_compiler_never_finished`). PLANC-100 F FIB22 (INCOMPATIBLE DATA TYPES "END OF
  STATEMENT") built. All in the MANIFEST and matching: `tests/oracle` dcl/FIC11, FIC12, FB22, FB23;
  `tests/oracle100-fe` FIB22.

**Built 2026-12-11, the last case:** `INTEGER POINTER t` on PLANC-100 F (FIB23: ILLEGAL SYNTAX "T", then `ILLEGAL
DATA TYPE` with no name). Read in PLANC-100-F00 and measured with breakpoints under nd100x
(`docs/measurements/type-word-value-2026-12-11.md` section 3b): the pointer value reader `3D68` calls the class
check `4C24` with the type word of T's entry (`2EE1`, word 9), which is 0; `4C24` reads the class at address 1
(0, no trap on the ND-100), it is not class 1, and ILLEGAL DATA TYPE is raised named by the entry at address 0,
which has no name. Ours: `type_value_operand` in `src/planc/fe/parse.c`. FIB23 is in the MANIFEST of
`tests/oracle100-fe` and matches word for word.
Not measured: a string or `(` after `INTEGER ARRAY`, NIL or ADDR after `INTEGER POINTER`, other type words before
ARRAY (BYTES, a set, a record, a RANGE type), and `TYPE` and `CONSTANT` at the start of an inner block (ours
keeps them as declarations).

## B5 - Two places where the real compiler says OUT OF RANGE and ours says nothing (FIXED 2026-10-14)

**Fixed 2026-10-14** (`src/planc/fe/parse.c`): a declaration whose type is the name of a set type that got
OUT OF RANGE gets the warning once for its line, whatever the number of names, and a start value in it
none of its own (new probe `tests/oracle/dcl/SR01`: two names, one warning; DCL37 line 4); a CASE whose
selector is `+` on a range is warned about as a plain INTEGER (CS05 line 32; only `+` is measured).
SC03 and CS05 left `tests/oracle/TEXT-OPEN`. Not measured: a set type written out in the declaration,
two start values in one such declaration, other operators as a CASE selector. Not touched: C13 d (the
32 bytes of such a set). The entry as it was opened:

Both are warnings, found with probes that are warned about on purpose:
- a data-element of a set type with more than 256 members: PLANC-500 G warns at the TYPE
  (twice) and again at every declaration of such a data-element (`tests/oracle/be/SC03`
  line 9); ours warns at the TYPE only. It also gives the set 32 bytes where ours gives 40
  (`BUGS.md` C13 d);
- a CASE selector that is an operation on a range (`CASE r + 1`, r an `INTEGER RANGE (0:5)`):
  the value is a plain INTEGER for the real compiler, which warns (`tests/oracle/be/CS05`
  line 32); ours takes the range of `r`.
The two probes are in `tests/oracle/TEXT-OPEN` under this number.

## B6 - `$DATE` is not built: a valid source gets a message that looks like the real compiler's (BUILT 2026-10-14 for the ND-500)

**Built 2026-10-14.** Measured on PLANC-500 G with the emulator's clock fixed (`ND500X_PIN_CLOCK`, nd500x's
ndmonlib), probe `tests/oracle/pre/DT01`: `JANUARY 2, 2026`, `SEPTEMBER 30, 2026`, `DECEMBER 31, 1999` - the
month in capitals, the day with no leading zero, a comma, the year in four digits; the BYTES is as long as the
text (DT01 prints `JANUARY 2, 2026/14`). The lexer makes `$DATE` a string token (`date_text` in
`src/planc/fe/lexer.c`); the day comes from `SOURCE_DATE_EPOCH` when it is set (UTC), else from this machine's clock.
The byte tests compile every probe with `SOURCE_DATE_EPOCH=1767355200` (2026-01-02, the day DT01's real object
was made on: `PROBE_DATE` in `tests/bytes/*.c`); the tutorial MANIFEST gives `ch15/T1509` `date=1791806400`
(2026-10-12, the day of its real output) and the program passes `tutorial_nd500`. DT01 is in the byte test, not
in `e2e_nd500` (that list has no date for a program). Built for the ND-100 on 2026-10-20: PLANC-100 F gives the same text
(`JUNE 8, 1988`, the date of the SINTRAN clock of the oracle machine; probes `tests/oracle100/DT01` to `DT03`,
in the `e2e_nd100` list with the real objects). A bare `$DATE` statement is `MISPLACED STATEMENT ""` and the
warning that follows stands one line later (`real-compiler-faults.md` 3.13). No unit case: the unit program cannot set the date.

The entry as it was opened:

PLANC-500 G takes `$DATE` (it is not in the compiler's HELP list; probe `ch15/T1509`,
`docs/tutorial/new-findings.md` B.12) and gives a text with the day of the compile and a four-digit
year, `OCTOBER 12, 2026`; the manual prints `month dd, 19yy`. Ours hands `$DATE` to the expression
parser, which has no case for it, and the compile ends with `ILLEGAL SYNTAX "DATE"` - measured on a
one-line module with `BYTES : b(0:9) := $DATE` (2026-10-12). That is the text of a real error for a
source the real compiler accepts (`src/planc/fe/directives.inc`, `command`, the comment at
`PLANC_CMD_DATE`). **To do:** build it, and a way to fix the date (option or environment), because the
date goes into the object and two compiles on two days cannot be the same bytes (the requirement of
`PLAN.md`). Until then the message should say `not compiled yet: $DATE`.

## B7 - A routine declared behind a statement of the routine around it (FIXED 2026-10-14)

**Measured and fixed 2026-10-14:** probes `tests/oracle/dcl/RB01` to `RB03` on PLANC-500 G. RB01: the
routine behind `1 =: x` is `ILLEGAL SYNTAX "ROUTINE"` at its line, and only that line is dropped: the
inner routine's body is read as statements of the outer one and its ENDROUTINE ends the outer one.
The call of the inner routine then stands at the outer level of the module, where a name that is not
declared, alone on a line, is read as the type of a declaration: `NOT PREVIOUSLY DECLARED`, `EXPECTS
":" ILLEGAL SYNTAX "END OF STATEMENT"` and the warning `IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF
STATEMENT"` (RB02 has the same three at the start of a module; a declared name gets `MISPLACED
STATEMENT` and `EXPRESSION DOES NOT STORE A VALUE`, RB03). Ours gives the same messages at the same
lines (`src/planc/fe/parse.c`); the three probes are in `tests/oracle/MANIFEST`. The entry as it was opened:

PLANC-500 G answers `ILLEGAL SYNTAX "ROUTINE"` to a routine declared behind a statement
(`docs/be-nd500/byte-differences.md` 16.1, a throw-away probe of round ten; the skill file says the
same). That round noted that our front end takes the source. Re-checked 2026-10-12 with `planc --lint` on
a routine with an inner routine after `1 =: x`: it gives three messages (`EXPRESSION DOES NOT STORE A
VALUE`, `ILLEGAL SYNTAX ":"`, `MISPLACED STATEMENT "ENDROUTINE"`), so today ours does refuse it, with
other text than the real one. The throw-away probe was not kept and the exact form it had is not
known, so what "takes" meant in round ten is not established. **To do:** write the probe, keep it in
`tests/oracle`, run both compilers, and give the real message and position.

## B8 - Mistakes the real compiler reports and the front end does not (17 rows of the old linter) (CLOSED 2026-10-14: every row measured)

**2026-10-14, five rows measured** with probes `tests/oracle/dcl/MS01` to `MS05` on PLANC-500 G, all
five now give the real messages (in `tests/oracle/MANIFEST`): row 1 (`ADDR(a) FORCE INTEGER4`) - the
real compiler gives NO message, the old row was wrong; row 5 (`p(a = b)` for an INTEGER parameter) and
row 34 (`'a' =: s(1)`) - `ILLEGAL DATA TYPE`, ours already did; row 14 (`WHILE a < 3 DO` outside any
loop) - `MISPLACED STATEMENT "WHILE"` and, for the ENDDO behind it, `ILLEGAL SYNTAX "ENDDO"` (built in
`parse.c`; ours used to refuse in the lowering); row 25 (two `ROUTINE VOID,VOID : p`) - the ERROR
`IDENTIFIER ALREADY SPECIFIED/DECLARED "P"` and the routine is dropped (built: a routine of a name in
use is a family member only when its in-value or parameter types differ, R-014; ours took both).
The same day, probes `MS06` to `MS12`, all now the real messages: rows 38 and 48 (two routine names
equal in ten characters) - the same as row 25, the name quoted in ten characters; row 39 (`p =: a`
with a VOID routine) and row 47 (one argument too many, one too few: `ILLEGAL DATA TYPE`, `INVALID
PARAMETER LIST`) - ours already did; row 45 (`INTEGER : k := 5` in a routine) - `INITIAL VALUE ILLEGAL
HERE "K"` (built; arrays and records of a routine with a start value are not measured and stay
refused in the lowering); row 46 (more parameter names than types) - always the same three errors,
`EXPECTS ")" ILLEGAL SYNTAX ","` and twice `ILLEGAL SYNTAX ","`, for one or two names too many (MS09,
MS11, MS12; built). Then `MS13` to `MS16`: row 2 (EXPORT behind a declaration) - `MISPLACED STATEMENT
"EXPORT"` and `ILLEGAL SYNTAX "A"` for the name behind it (built; the same as probe IMP08, which left
`tests/oracle/TEXT-OPEN`); row 8 (`IMPORT (BYTES : name)`) - `ARRAY BOUNDS MISSING`, ours already did;
row 43 (a name imported twice) - the WARNING `IDENTIFIER ALREADY SPECIFIED/DECLARED`, as ours (the
row's `ILLEGAL PREDECLARATION` was wrong); row 49 (a long line) - a line of 120 characters gets NO
message (the row's limit of 108 was wrong). Left: row 40 ("a parameter named like a module name with
an initial value") - measured with MS17 (a parameter `k` beside `INTEGER : k := 5` of the module): the ERROR
`IDENTIFIER ALREADY SPECIFIED/DECLARED "K"` at the heading, as ours. All seventeen rows are done.
The entry as it was opened:

`docs/tools/lint-rules.md` section 2 lists, as "c compiler", rows of the old `planc-lint.py` where the
real compiler gives a message and the front end said nothing on the sample: 1 (`ADDR(...) FORCE
INTEGER4`, warning `ILLEGAL DATA-ELEMENT TO BE CONVERTED`), 2 and 42 (`IMPORT`/`EXPORT` after a
declaration or the first routine: `MISPLACED STATEMENT`), 5 (a comparison passed for an `INTEGER`
parameter), 8 (`IMPORT (BYTES : name)` without bounds: `ARRAY BOUNDS MISSING`), 14 (`WHILE cond DO` as a
loop header), 25 (two routines with one name), 34 (a string stored into a `BYTES` element: `ILLEGAL DATA
TYPE`), 38 and 48 (two routine names equal in 10 characters), 39 (storing the result of a `ROUTINE
VOID, VOID`), 40 (a parameter named like a module name with an initial value), 43 (a name imported
twice: `ILLEGAL PREDECLARATION`), 45 (a local with an initial value: `INITIAL VALUE ILLEGAL HERE`), 46
(more parameter names than types), 47 (wrong number or type of arguments), 49 (a line over 108
characters: `LINE IS TOO LONG`; measured since: PLANC-100 F reads 149 characters and refuses 150, a
tab counted as its blanks, and from 151 on it reads the rest from place 152 as a line of its own,
numbered and counted (built, probes LLA/LLB/LLD/LLE/LLW in tests/oracle100-fe); PLANC-500 G reads 255, `docs/measurements/planc100-f-line-limit-2026-12-09.md`). Some of these were built in the front-end rounds of
2026-10-12 since the document was written; checked today with `planc --lint` on small sources: 42 gives
`MISPLACED STATEMENT "IMPORT"`; 43 gives the warning `IDENTIFIER ALREADY SPECIFIED/DECLARED` (the row
says the real text is `ILLEGAL PREDECLARATION`); 45 gives nothing in the front end and `planc` stops
later with `not compiled yet: a start value or an equivalence inside a routine`. The other rows were
not re-checked. **To do:** one probe per row on PLANC-500 G (and PLANC-100 F where the rule differs),
the real message, built in the front end, the row struck from the document.

## B9 - A RECORD type written on one line: the real compiler refuses it, ours takes it (FIXED 2026-10-14)

Found 2026-10-14 with probe `tests/oracle/dcl/ROL01` (`TYPE pair = RECORD INTEGER : f, g ENDRECORD` on
one line): PLANC-500 G gives `ILLEGAL SYNTAX "INTEGER"` and the warning `- IN RECORD SPECIFICATION`,
both on that line. Ours compiles the type without a word. Probably the components of a record must
start on a line of their own, but one probe cannot tell which part of the line is the fault (the
word behind RECORD, the ENDRECORD on the same line, or both). To do: vary it (components on the next
line with ENDRECORD on the same line as the last component, and the other way round), then build the
rule. DONE the same day: ROL02 (components on the next line, ENDRECORD behind them) has no message;
ROL03 (a component on the line of RECORD, ENDRECORD on the next) has the same two as ROL01. So a
component on the line of RECORD is the fault; the components are then read on as usual. Built in
`parse_record_body` (new message id PLANC_D_RECORD_SPEC); ROL01 to ROL03 are in `tests/oracle/MANIFEST`
(named RC01 to RC03 until 2026-10-14, which `be/RC01` to `RC03` already were: one `oracle-out/RC01`
held both).

## B10 - The file standard routines: built on the ND-500 and on the host; nd500x's file calls differ from SINTRAN III in two places (found 2026-10-20, tutorial chapter 19)

**Part 1: ND-500 built 2026-10-20, host built 2026-10-20 (below).** `OPEN`, `CLOSE`, `FILESIZE`, `BLOCKSIZE` and the
random `OUTPUT(f, record, array)` and `INPUT(f, record, array)` are calls of the PLANC-LIB routines
`#OPFI`, `#CLFI`, `#FILO`, `#BLACK`, `#UTFI`, `#INFI`, laid out like any call. Eleven probes
`tests/oracle/file/FI01` to `FI11` are byte for byte the real object and the real domain
(`docs/measurements/file-routines-2026-10-20.md`); `ch19/T1901` to `T1904` print what the real program
prints on nd500x. Still refused by name, not measured: a file number of OPEN that is neither a
four-byte data-element nor an INTEGER2 data-element of the module (an INTEGER2 array element, a BYTE);
the random `OUTPUT` / `INPUT` of an array that is neither BYTES nor INTEGER (an INTEGER ARRAY is ILLEGAL DATA TYPE on both machines, D47). **ND-100 FILESIZE, BLOCKSIZE and
the random OUTPUT / INPUT built 2026-11-23:** calls of `5FILO`, `5BLACK`, `5UTFI`, `5INFI`, the size of `5FILO` in
A,D (32 bits); `tests/oracle100` `FO3` and `FO4` are byte for byte the real object and program file in `e2e_nd100`. **ND-100 OPEN and CLOSE built
2026-11-22:** PLANC-100 F calls `5OPFI` and `5CLFI` of PLANC-1BANK as ordinary routines; `tests/oracle100` `FO1` (the
program of `ch19/T1901F`) and `FO2` are byte for byte the real object and program file in `e2e_nd100`
(`docs/measurements/file-routines-2026-10-20.md`, section ND-100). (Until the host part below, the host back end said `not compiled yet: the file
standard routines on the host back end (BUGS.md B10)`.)

**Host part, built 2026-10-20** (`src/planc/runtime/planc_filelib.c`; `docs/measurements/file-routines-host-2026-10-20.md`).
`planc_p_OPFI`, `planc_p_CLFI`, `planc_p_FILO`, `planc_p_BLACK`, `planc_p_UTFI` and `planc_p_INFI` take the steps
of the real routines (read with `nd500-dis` from the linked domains of FI01, FI03, FI04, FI05) and make the
monitor calls 50B, 43B, 62B, 76B, 120B and 117B straight into ndmonlib (`planc_mon_direct`); the refusal in
`src/planc/driver/planc.c` is removed. Nine programs, `tests/oracle/filelib/H01` to `H09`, print the same text on nd500x
and on the host and are in `e2e_host` (`H08`, `H09` in `e2e_nd500` too; part 4 says why not the others); the tutorial programs `ch19/T1901` to `T1904` pass natively.
`T1907` passes on the host and on nd500x (part 2: 43B of a number never opened returns normally since ndmonlib 67a0037). `T1905` passes on both since ndmonlib
049fd15 (part 2). The formatted `OUTPUT(f,'A',...)` and
`INPUT(f,'A40',...)` with a file number in a variable are in T1901 to T1904 and match on the host.

**Part 2: two places where nd500x and SINTRAN III differ.** The real PLANC-500 G, the real
linker and the real `PLANC-LIB` were run on nd500x with its own monitor calls (lane 1,
`tools/oracle/run-probes.sh`) and under SINTRAN III on nd100x (lane 2,
`tools/image/lane2-probes.sh`). Five file programs (`T1901`, `T1902`, `T1903`, `T1904`, `T1906`)
print the same on both. These two do not:

| program | nd500x (lane 1) | SINTRAN III (lane 2) |
|---|---|---|
| `T1905`: `FILESIZE` of a file made by `CreateFile` with one page, after two random writes (the last at byte 1024, 16 bytes) | 2048; **1040 since ndmonlib 049fd15** (a file 221B makes holds 0 bytes, ndmonlib BUGS.md M23; nd-lang tests/moncall M221 case 03) | 1040 |
| `T1907`: `CLOSE` of file number 77, which was never opened | the handler runs, code 90; **no error since ndmonlib 67a0037** (nd500x eedc750, ndmonlib BUGS.md M15) | no error, the program goes on |

**Both closed:** T1905 since ndmonlib 049fd15, T1907 since ndmonlib 67a0037 (43B returns normally for a file
not open, as SINTRAN III); `tutorial_nd500` passed T1907 against its SINTRAN III `.out` on 2026-12-01 and the
line left `tests/tutorial/OPEN`. The text below is the history.

The `.out` files of these two hold the SINTRAN III text. The real compiler's object (NRF) is the same
on both lanes for both programs (`lane2-probes.sh`: "NRF=same"), so the difference is in the monitor
calls: the emulator's ndmonlib answers the file-size question and `CloseFile` of a number that is not
open differently from SINTRAN III. Not verified: which handler of ndmonlib it is. To do: make ndmonlib
answer as SINTRAN III does (nd500x is not this repository's; not changed here; written in
`docs/real-compiler-faults.md` section 6). Since 2026-10-20 our object for both programs is the real one and
the gate `tutorial_nd500` holds them open and names the line that differs. Not measured: why SINTRAN III gives 1040 (the bytes up to the end of the
last record) and not the page; what the monitor manual says for CLOSE of a number that is not open.

**Checked again 2026-12-10 (sintranx PLAN.md P4): nothing of part 2 is open.** ndmonlib main holds 049fd15 and 67a0037
(`git merge-base --is-ancestor`); `mon_43B_CloseFile.c` returns normally for a number not open (ndmonlib M15);
`tests/tutorial/OPEN` names neither program. Run again on lane 1 with the oracle script (nd500x and ndmonlib main of
2026-12-10): T1907 prints its `.out` exactly; T1905 prints its `.out` exactly (`size   1040`) in a root that gets
`tools/sintran-users.json` - in a root whose own USERS.JSON has no page quota for GUEST it stops by name at 221B
CreateFile with a page count (ndmonlib M23), a setting of that root, not a difference from SINTRAN III.

**Part 3: what the library does, measured 2026-10-20** (`docs/measurements/file-routines-library-2026-10-20.md`,
probes `tests/oracle/filelib/M01` to `M05` with the monitor calls of each run). Now known: the access text is
cut to its first two characters, upper-cased and looked up in a nine-entry table (W 0, R 1, WX 2, RX 3, RW 4, WA 5,
WC 6, RC 7, D 8, DC 9; the whole text `WRITE` gives 10 and `READ` 11; anything else -1) and the code goes to
MON 50B as it is; error 68 is made by nd500x's ndmonlib (access code above 9), not by the library; the
library makes no error code of its own, it returns on K; OUTPUT and INPUT ask the monitor for the array length
rounded up to even bytes and return the unrounded length, not the monitor's count; the record number goes
through unchanged as BlockNo; BLOCKSIZE clears the lowest bit of its value; FILESIZE passes the monitor's number
on; the 16 in T1905 is the length of `rec` (BYTES(0:15)) and, with `64 BLOCKSIZE`, record 16 = byte 1024 = record 2
at the default block size 512. Measured since (2026-11-30, SINTRAN III VSX/500 L on nd100x, two boots):
`filelib/H02` - `READ` (11) and `WRITE` (10) open a file that is there, -1 is 104B (ndmonlib af07cb8 answers
so, and H02.out is that run's text); tests/moncall M50 and M221 for the other 50B and 221B answers. Still not
known: what a transfer through a file opened with 10 or 11 does (ndmonlib stops by name), every other
SINTRAN III answer (the error codes, the FILESIZE rule; nd500x answers the larger of the made size and the end
of the last write at four measured points); an empty file type, lower-case or long names; several open files
and file numbers other than the first; a second OPEN of an open file; why a failed INPUT leaves `n` at 2; the
routine of 73B SMAX.

**Part 4: open after the host part, 2026-10-20** (`docs/measurements/file-routines-host-2026-10-20.md`).
(1) The first file number: nd500x gives 65, ndmonlib on the host gives 64 (`M01`, `M02` print it; the gate probes
`H01`, `H02` do not). Not verified why; it is the monitor, not the library. (2) `OPEN(fa(2), ...)` (FI08, an array
element as the file number) is refused on the host by the general message `the host back end does not compile a
WRITE parameter that is not a plain data-element yet`. (3) The host routines stop the program by name for a
character above 7FH in a name, a type or an access text, and for an array with a negative lowest index that is
not a multiple of 4 in OUTPUT and INPUT (`planc_filelib.c`): what the real routine does there was not run.
(4) A lowest index that is positive and not a multiple of 4 reads and writes from `address + 4 * (lo / 4)` on
both machines (a fault of the library, `docs/real-compiler-faults.md` 6.3); the text cannot be compared between
nd500x and the host because the bytes before the array differ. (5) ndmonlib's 54B DeleteFile builds the host path from the name alone (`mon_build_host_path`, current directory), while OpenFile and CreateFile put the file under the SINTRAN root and user: on the host `GUEST/NAME:TYPE` finds a file made by CreateFile, on nd500x nothing does (code 46). This is why `H01` to `H07` run twice only on the host (ndmonlib is not this repository's; not changed). (6) Everything under part 3 "still not known" is
still not known; the host copies nd500x, so it gives the same answers as nd500x and not SINTRAN III's.

**Part 5: `filelib/H04` on lane 2, 2026-12-01** (two boots, the same text both times; user LANE2, so the
`GUEST/H04DATA:DATA` delete finds nothing on either lane). `100000 BLOCKSIZE` gives no error under SINTRAN III,
as tests/moncall M76 case 10 measured (76B takes even sizes up to 131070 bytes; ndmonlib 689d6eb and 0dbb05f).
H04.out held `code  124` (174B) there, nd500x's answer before 689d6eb; that line is gone. **Closed 2026-12-01:**
SINTRAN III gave `code  516` (1004B ODD BYTE ADDRESS) for the random OUTPUT of `r1` to record 1 and of `r5` to
record 2, with `n` 2 after each, and `FILESIZE` 40 at the end; nd500x wrote both and printed 1, 5 and 1050. The
call is 120B WriteToFile from `#UTFI`; both arrays start at an odd byte address. Probe
`tools/image/nd500-probes/G120` measured 117B and 120B on lane 2: an odd buffer address is 1004B, an odd count
1005B, the address first (also for count 0), nothing moved and the position kept. ndmonlib 97181b4 checks this
in the file layer for both calls (nd500x e8cf3d3); H04 on nd500x is now byte for byte a third lane-2 run, and
H04.out was made again from nd500x (`docs/measurements/moncall-120b-odd-address-2026-12-01.md`). Not measured:
where SINTRAN III puts the check against the file-number and access checks.

## B11 - `FOR i IN 0:-5 DO` on PLANC-100 F: the last of four messages is missing (found 2026-11-22)

## B12 - Probes of the doubtful spec rows (plan C13) where ours differs from PLANC-500 G (found 2026-12-11)

Each probe is in `tests/oracle/dcl` or `tests/oracle/exp` with the real compiler's `.diag` (and `.out`
when it ran); none of them is in the MANIFEST. The spec row it settles is named.

Closed 2026-12-11 (messages now equal word for word, the probes are in the MANIFEST; the rule and the
addresses are in the comment of the function named): QD35 and QD41 (`routine_undeclared_names`,
`late_undeclared_names`), QR02 (`module_item_tail`), QF31 (`conditional` in `directives.inc`),
QF15 (`parse_on_statement`), QD44 (`declare_init`, new message INITIALIZATION VALUES OVERFLOW DECLARED
SIZE in `src/planc/fe/messages.c`), QF07 (`parse_operand`), QF24 (`parse_routine_type`, new message
INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/, PLANC078), QE15 (`parse_expression_statement`), QF30
(`constant_command`, `after_put_back`), QF26 (`lex_directive` in `src/planc/fe/lexer.c`, `command`). None of
them is in `tests/oracle100-fe`.

Closed later on 2026-12-11, the same way: QD40 with QD70-QD74 (`declare_how`, the type rule in
`predeclared_same_type` in `src/planc/fe/types.inc`); the count of a ragged start value, QF38-QF41
(`declare_init`); QF44, QF30 with `cc=2` (`after_put_back`, read in an instruction trace); STI16,
INISTACK with a name never declared gives the four messages of STI03 (`prefix_inistack`).
Measured and left open:
- QF03 and QF34 themselves: the INITIALIZATION VALUES OVERFLOW message is now ours too, but the
  MISPLACED STATEMENT (no name) that follows comes only at `MAXINDEX(a,1)` of the broken array
  (`MAXINDEX(a,2)`, `a(1,1)` give nothing; `MAXINDEX(a,1) =: stack(0)` gives ILLEGAL DATA TYPE
  "STACK"; `MAXINDEX(a,2)` then `MAXINDEX(a,1)` stops the compiler with no summary line). In all
  of them nd500x logs `[MMU] TRAP: No data capability! segment=0 vaddr=0x00000004`: the real
  compiler reads through a null pointer, and what it then gets is what nd500x gives for a trapped
  read, not a rule of the compiler. Not copied; QF03 and QF34 stay out of the MANIFEST.
- QF42 and QF43 (a shorter later inner list, `((1,2,3),(4,5))`, `('abc','de')`): no message on the
  real compiler and none from ours. The start value was refused until 2026-12-18; it now compiles on
  the ND-500 (equal to G's objects, gap list row 15) and on the host; the ND-100 refuses it by name
  (PLANC-100 F not measured). Not added to the MANIFEST.
- Seen with QD40 and not built (the probes were not kept): `INTEGER ARRAY : x?` with no bounds
  gives ARRAY BOUNDS MISSING on the predeclaration line as well (ours only on the declaration);
  `INTEGER : x?` twice gives ERROR IDENTIFIER ALREADY SPECIFIED/DECLARED (ours nothing);
  `INTEGER ARRAY : x(0:3)?` then `x(0:4)` gives WARNING ARRAY BOUNDS CONFLICT WITH A
  PREDECLARATION "X" (ours nothing).

- **QD37** (X-29): a flat start-value list for a record with an array component. Real: five messages
  (ILLEGAL SYNTAX "", EXPECTS ")" ILLEGAL SYNTAX "", MISPLACED STATEMENT "", the warning, ILLEGAL SYNTAX
  ")"). Ours: three other ones.
- **QD38** (X-32): `INTEGER2 : h1 >= i1`. Real: MISPLACED STATEMENT ">=", ILLEGAL DATA TYPE ">=". Ours:
  ILLEGAL SYNTAX ">=".
- **QD51** (X-66): `days : s1 := days(mo,tu)`. Real: ILLEGAL SYNTAX "". Ours: nothing.
- **QE19** (D-09): `OUTPUT(1,'I8',a:=:b=:a)`. Real: taken, prints 3 and swaps. Ours: EXPECTS ")"
  ILLEGAL SYNTAX ":=:" and ILLEGAL SYNTAX ")" - a change in a parameter list is refused.
- **QE25** (D-27): `i IN 1,3,5 =: a` (a INTEGER). Real: ILLEGAL DATA TYPE "A". Ours: WARNING EXPRESSION
  DOES NOT STORE A VALUE.
- **QE30, QR24** (D-05 and routines D-33): a store into a routine that has an INTEGER in-value
  (`i =: rtn =: j`, `a =: rtn`). Real: taken; j gets i's value and a is unchanged. Ours: ILLEGAL DATA TYPE
  "RTN" (the rule of STO02/STO09 was measured only for routines with a VOID in-value). QF05: the real
  code calls `rtn` (its OUTPUT runs once) and j gets i's value; ours gives the same ILLEGAL DATA TYPE.
- **QE35** (D-35): `(ts[1,3] =: s)`. Real: ILLEGAL SYNTAX "[", EXPECTS ")" ILLEGAL SYNTAX "END OF
  STATEMENT", the warning. Ours: EXPECTS ")" ILLEGAL SYNTAX "[", ILLEGAL SYNTAX "[".
- **QR17** (routines D-15): a nested MODULE after a routine of the outer module. Real: MISPLACED
  STATEMENT "MODULE" and seven more. Ours: the first only.
- **QR19** (routines D-35): a routine predeclared `VOID,VOID` and declared `VOID,INTEGER`; `1 RETURN` in
  it. Real: ILLEGAL DATA TYPE "RETURN" (the predeclared types are kept). Ours: nothing.
- **QR20** (routines D-41): `EXPORT t1` after a data declaration, TYPE t1 declared after it. Real:
  MISPLACED STATEMENT "EXPORT", then WARNING ILLEGAL TO EXPORT THIS IDENTIFIER "T1" on the ENDMODULE
  line. Ours: MISPLACED STATEMENT "EXPORT", ILLEGAL SYNTAX "T1".
- **QR21** (routines D-49): `$LINE-BIAS 100` is not built: the real compiler numbers the next line 100
  (decimal) and prints `LINE:    100    102/MAIN  *** ERROR ...`; ours keeps the source line numbers.
  `tools/oracle/run-probes.sh` does not keep that line form in the `.diag`, so the golden file shows
  only the summary.
- **QD62, QD63** (X-53): a CONSTANT and a TYPE inside a RECORD body. Real: taken with no message.
  Ours: ILLEGAL SYNTAX "CONSTANT" / ILLEGAL SYNTAX "TYPE".
- **QE55** (D-65): `FOR a(1) IN 1:2 DO`. Real: ERROR ILLEGAL CONTROL IDENTIFIER. Ours: nothing.
- **QE57** (D-77): a bare `ERRETURN` in a routine. Real: ILLEGAL DATA TYPE "ERRETURN". Ours: ILLEGAL
  SYNTAX "ERRETURN".
- **QR27** (routines D-14): `EXPORT r1` after a data declaration, the routine declared after it. Real:
  MISPLACED STATEMENT "EXPORT" only. Ours: also ILLEGAL SYNTAX "R1" (IMP08's rule, measured with a name
  that was already declared).
- **QH10** (routines D-24, `tests/oracle/exp`): `ROUTINE INLINE SPECIAL VOID,INTEGER (INTEGER) : f(x)`,
  called as `f(4) =: n`. Real: WARNING TEMPORARY STACK SPACE REQUIRED on the line of the call (9/F).
  Ours: no message of the compiler's (the heading is refused as not compiled yet). The warning
  is given at the call, on a line of the inline body (9/F), so it belongs to the compiling of
  the inline call; it is not given before the refusal, as that would mean saying it without
  compiling the call.
- **QJ02** (`tests/oracle/exp`): only `i MONITOR_CALL` is left: real gives nothing, ours EXPECTS
  "(" ILLEGAL SYNTAX "END OF STATEMENT" and ILLEGAL SYNTAX "END OF STATEMENT". In an nd500x trace
  of "i MONITOR_CALL" the word is taken as an operator (`0800F1B3`) and its parameter list reader
  `0800FC5B` runs; what it does there with no "(" was not read. The other eight words of QJ02 are
  equal now (see the sixth round below); QJ02 stays out of the MANIFEST for this one line.
  Measured beside it, real: `i CONVERT`, `i FORCE` give ILLEGAL SYNTAX "END OF STATEMENT" and
  WARNING ILLEGAL DATA-ELEMENT TO BE CONVERTED; `i INSERT`, `i APPEND`, `i REMOVE` only ILLEGAL
  SYNTAX "END OF STATEMENT" (no probe kept, not compared with ours).
- **QJ08** (routines D-34, `tests/oracle/exp`): `ROUTINE INTEGER,INTEGER : +++?` reads `+++?` as
  one name (the real compile ends with no summary line, so the probe is not compared and not in
  the MANIFEST). Ours: ILLEGAL SYNTAX "PROGRAM" and other messages.
- **QJ13, QJ14** (routines D-48, `tests/oracle/exp`): `$* hello % comment`. Real: MISPLACED
  STATEMENT "" and OPERATION   NOT RECOGNIZED. Ours: the first only. `$ * hello`. Real: MISPLACED
  STATEMENT "*", ILLEGAL SYNTAX "HELLO". Ours: ILLEGAL SYNTAX "*", NOT PREVIOUSLY DECLARED "HELLO"
  and two more.
- **QG23** (routines D-45, `tests/oracle/pre`): a line `'open string` in a skipped `$IF` part. Real:
  the compile ends with no summary line, so the probe is not compared and not in the MANIFEST.
- **QK12** (expressions D-79, `tests/oracle/exp`): a GO from outside into a USING block, to a label
  inside it. PLANC-500 G takes it with no message and the program prints 1 (v1.f is not changed
  by `f + 10 =: f` there). Ours: no message, but the host program stops with PROTECT VIOLATION
  (4 bytes at address 0). What the real program wrote instead was not looked at. Messages are
  equal; QK12 is in both MANIFESTs.
- **QK16** (routines D-34, `tests/oracle/exp`): `ROUTINE INTEGER,INTEGER : +!`. Messages equal (in
  the MANIFEST); the ND-500 back end has no length for the label "+!:" (`src/planc/be-nd500/jumps.c`),
  so the program is not compiled. Real prints 6 10. Measured 2026-12-22: G's object defines and
  references the routines under their own names, (DEF,0 +!=#PCLC) and (REF,0) +!. Two tools
  refuse that name: first the jump pass of our back end (jumps.c, a label is
  [A-Za-z0-9_]+), and behind it nd500-as itself: `.globl +!` is "Fatal: syntax error" and
  `+!:` "Fatal: missing data type specifier prefix" (its lex.l, ID is [_A-Za-z][_A-Za-z0-9]*).
  The root is the assembler: it has no way to write a symbol name that G's objects carry. A
  name change in our text that ndlink turns back was built and taken out again (it made the
  bytes equal, but nd500-dump and anything else reading our a.out object would see the
  changed name). Open until nd500-as can take such a name; the same holds for the existing
  "ndlib_" and "ndnum_" forms (emit.c, link_name).
- **QK20 on PLANC-100 F** (routines D-04, `tests/oracle100-fe`): line 9, `5 && =: n` inside the main
  program. Real F: ILLEGAL CHARACTER only. Ours (target 100): EXPRESSION DOES NOT STORE A VALUE for
  the 5, then ILLEGAL CHARACTER, then ILLEGAL SYNTAX ")" on line 10. A malformed token that is not
  the first word of its line is the case `next_line_joins` in parse.c says was not read. Lines 3
  and 5 are equal. QK20 is in the PLANC-500 MANIFEST, not in the PLANC-100 one.
- **QK30** (routines D-29, `tests/oracle/pre`, `tests/oracle100-fe`): `mm($ENDIF)`, a command as a
  macro parameter. Real: WARNING INVALID PARAMETER LIST and ERROR ILLEGAL CHARACTER on line 12, the
  line AFTER the call (PLANC-100 F also ILLEGAL SYNTAX "END OF STATEMENT"). Ours: no message. Three
  more probes on PLANC-500 G, 2026-12-11 (`tests/oracle/pre`, not in the MANIFEST): QK42, the same
  call with a line holding only `)` after it: 0 diagnostics, the $IF is closed and the program
  prints 2; QK43, `mm($EJECT)`: the same two messages on the line after the call; QK44, QK30 with
  one more OUTPUT line: the messages on the first OUTPUT line. So a command in the parameter list
  is carried out, the rest of its line (the ")" too) is gone, and the list goes on on the next line;
  `OUTPUT(1,'I4',a)` there then gives the wrong number of parameters. Not built: ours reads the list
  from the text of its own line (`read_actuals` in macros.inc) and the command token is not kept
  in front of the expansion; what the parameter holds after the command was not measured.

Fixed in the eighth round, 2026-12-11 (probes in the MANIFESTs: QK19 both, QK20 PLANC-500, QK21 and
QK25 both, QK35, and two new ones QK40, QK41): EXPORT "(" drops the one word after it unless it is
SYSTEM (08005D80-08005DC3), and after an ILLEGAL SYNTAX at the first exported name the next
statement starts behind that token (parse_export); a data element named like an earlier unknown
type does not hide it (declare_how, measured by QK19 only); a malformed routine name leaves the
heading before the routine is entered (08006F03 before the order check 0800728E), so its
ENDROUTINE is MISPLACED STATEMENT; "@" or a character constant as a routine name is ERROR
IDENTIFIER ALREADY SPECIFIED/DECLARED with the last name looked up (":"; 080070D9 0800514A);
"@" with no in-value (PROGRAM, outer level) is a value of no type: "@ =: n" ILLEGAL DATA TYPE "@"
(QK40), "@ + 1 RETURN" at the outer level MISPLACED STATEMENT "@" and ILLEGAL DATA TYPE "+" (QK41);
a single "&" at the end of a "$*" line carries it on to the next line (lexer.c, PLANC-500 G).

Fixed in the seventh round, 2026-12-11 (probes QK03, QK36, QK37 in both MANIFESTs): IND without
brackets takes the name alone, as ADDR does (`IND p.f` is `(IND p).f`; `IND r.pc` with r a record
is ILLEGAL DATA TYPE "REC"); the type of an array declared with no TYPE name is named "" in
ILLEGAL DATA TYPE. `prefix_one_param` in parse.c, `type_name` in types.inc.

Closed in the fifth round, 2026-12-11 (probes in the MANIFEST): QH04 and QJ01, a one-parameter
word behind a value with the end of the statement after it (`q DISPOSE`; also CLOSE, ABS, IND,
PRED, SUCC, FILESIZE, NOT): only ILLEGAL SYNTAX "END OF STATEMENT". The parameter list reader
(`0800FC5B`) looks at the count in the routine's entry (`0800FC9A`); a count of 1 reads the operand
with no "(" (`0800FD56`, `0800FE10`). INPUT, OPEN and BIT behind a value still give EXPECTS "("
(QJ01); their count in the entry was not read.
Followed in an nd500x trace of QH04. `routine_name_after_value`. QH15 and QJ04, a name in
`IMPORT name`: declared nowhere gives NOT PREVIOUSLY DECLARED with no name (`08005B13` looks it
up with `0800BD99`, finds nothing, gives the message with entry 0 at `08005CD3`, then reads on to
the "," or the end of the statement); a CONSTANT of the module gives NOT PREVIOUSLY DECLARED "K"
(measured, not traced). `import_name_known`, called from `parse_import`.

Closed in the sixth round, 2026-12-11 (probes QJ03, QJ06, QJ10 in the MANIFEST; the rule and the
addresses are in the comment of the function named):
- QJ03, `IMPORT t` for a TYPE of the same module: the real IMPORT reads a symbol (`08005BB1`); kind
  3, a type it finds, is put back and read as a declaration (`08005BCA` calls `080063D4`), which
  takes the end of the statement as its name; the tail of IMPORT (`08005CFD`, `0800C786`) then
  gives ILLEGAL SYNTAX on the first word of the next line and puts it back. A name it does not
  find (kind 1) is looked up in the outer module (`08005C0A`): the rule for an outer module's
  type (M-035) is kept for that case. Trace of QJ03. `parse_import`, new `type_of_this_module`.
- QJ06, `$KILL t` of a TYPE, and a bare type name alone on a line at the outer level of a module:
  the statement list sends kind 3 at a parse state other than 4 to the declaration (`0800469A`,
  `080046A8`, `080063D4`): EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT" and the warning
  IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT". Trace of a module with "t" alone on
  line 3 (no probe kept). New `type_name_alone`, used by `module_item_other`.
- QJ02, eight of its nine lines: SIZE, ADDR, BIT_SIZE, BIT_POSITION, NEW, INISTACK, MININDEX and
  MAXINDEX are symbol kind 47H, which the loop after an operand (`0800F143`) does not take as an
  operator: the expression ends, the warning EXPRESSION DOES NOT STORE A VALUE follows
  (`0800D467`) and the word starts the next statement. Trace of "i SIZE".
  `routine_name_after_value`.
- QJ10, `ROUTINE VOID,VOID : r1? ALIAS 'XR1'`: the ALIAS is read with no message, as on the real
  compiler; which name the loader then sees was not measured, so the program is refused as not
  compiled ("ALIAS on a routine predeclaration"). `predeclare_routines`.

Closed in the fourth round, 2026-12-11 (probes in the MANIFEST): QD07, QD29 and QG10, a declaration
or CONSTANT at the outer level of a module that ends at a ":" or ":=" behind a name: that word gets
ILLEGAL SYNTAX, only it is dropped, and the rest of the line is the next statement (MISPLACED
STATEMENT "" and the warning for the number). After CONSTANT the word gets ILLEGAL SYNTAX twice: the
CONSTANT routine (`0800614B`) calls `0800C786` with kind 2F, which puts the word back and expects the
end of the statement (`0800C67E`); the module's catcher skips nothing. `$TARGET-MACHINE` counts as a
number there. `module_item_tail`, `colon_left`, `tok_name`, `misplaced_value`, `shadow_kind`. Other
words left behind a declaration are not measured and still skip the statement.

Closed in the third round, 2026-12-11 (probes in the MANIFEST): QG02, `FOR cur IN REVERSE head:link`
gives WARNING NOT IMPLEMENTED (`parse_for_statement`, beside the set case); QG03 and QG26, a record on the left of
FORCE is looked at by its size (`check_force`); QG05, a variant component with the name of a base
component gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED (`declare_find_old`, scope field
`rec_base`).

Program output (ours built on the host with `planc --emit c` and the runtime, against the probe's
`.out`; these probes ARE in the MANIFEST because their messages match):

- **QE59** (neighbour of QE02, closed 2026-12-11): `300 =: v; v =: by =: iv` with `BYTE : by`.
  PLANC-500 G hands on the uncut register: W1 := v; BY1 =: by; W1 =: iv prints 300 for iv (the
  register fault of BE08). The ND-500 back end copies it (bytes equal, `eval_widen` in
  `src/planc/be-nd500/regs.inc`); the host follows the manual (RM 6146) and prints 44, so QE59 is not in
  `tests/host/e2e_host.c`. A difference kept on purpose, as for BE08 (decided 2026-10-12).
  QD47, QE02, QD69 and QE58 now print the real output on the host and match the real bytes on the
  ND-500 (`tests/bytes/MATCH`).
- **ND-100 output of QE02, QE58, QE59** (PLANC-100 F, measured 2026-12-11): a BYTE and an INTEGER1 are
  not cut there - QE02 prints 300 300, QE58 prints 200 200 4464 4464 300 -1, QE59 300 300. QD47 and
  QD69 print what PLANC-500 G prints. The probes are in `tests/oracle100` and `tests/nd100-golden`;
  whether ours matches is in the e2e_nd100 run.
- **QF21** (D-79): a local `f` in PROGRAM where a global record has a component f, then `1 =: f` and
  `USING v1` with `5 =: f`. Messages match (WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "F"); linked
  anyway, real prints 5 and 5, ours on the host 1 and 5. Why the real local f is 5 is not read.
- **QF04** (X-17): record component MOD. **Built 2026-12-11** for a record that is not packed, ND-500,
  ND-100 and host (layout_record in `src/planc/fe/layout.inc`, the rule and evidence in its comment): the
  component starts on the next multiple of n bytes from the record start, in place of its own
  alignment (also when n is smaller); on the ND-100 then the next word; MOD 0 is no MOD; the record
  size is not rounded up to n; the whole expression is read (`MOD 2+2` is 4). Probes
  `tests/oracle/dcl` MD01-MD05 (`tests/bytes/MATCH`, e2e_host, e2e_nd500) and `tests/oracle100`
  RMD1-RMD4 (e2e_nd100 must). Found on the way and fixed: on the ND-100 a record that is not packed
  ends on a whole word (RMD6: `INTEGER1 : c; BYTES : bb(0:2)` is 6, ours gave 5). **Still open,
  refused by name** (the record gets no size): MOD in a RECORD PACKED - one point each, not the rule
  above: `RECORD PACKED INTEGER1 : c; INTEGER2 : a MOD 4` is SIZE 2 on PLANC-500 G (MD06) and 6 on
  PLANC-100 F (RMD5); MOD on an equivalence (`= name`) and a MOD value that is not a constant at or
  above 0 - not measured. The manual (RM 5257) asks only that the size be a multiple of the MOD value, so the
  host follows the ND-500; MOD 0 the manual does not cover.
- Refused by name on the host ("not compiled yet"), so not compared: QF09 (store through ADDR of an
  expression), QF10 (`t(2) (3)`, `IND (ap) (2)`), QF19 (ERRCODE outside ON), QF20 (ERRETURN in the main
  program), QF27 ($OPTION BOOLEAN2-ENUMERATION2), QD42 and QE50 (store of a part of
  an array that is not BYTES), QE31 (a part of an array as a target), QR11 and QR14 (BIT), QE38
  (`TRUE =: BIT(i,3)`), QE56 (`5 =: ERRCODE`).
- **C13 round 9 (probes QL01-QL21, 2026-12-11).** Equal and in the MANIFEST: QL01, QL03, QL04,
  QL07, QL08, QL10, QL12, QL13 (also in `tests/oracle100-fe` but QL08). Measured and open:
  - **QL02, QL15, QL16, QL17: FIXED 2026-12-11**, equal on PLANC-500 G and in `tests/oracle/MANIFEST`;
    QL15 and QL17 also on PLANC-100 F (`tests/oracle100-fe/MANIFEST`). The reader `08008F46` was read
    and followed in nd500x traces of QL15-QL17: a level below the last that does not start with "("
    asks for a string (ILLEGAL SYNTAX "<word>", no error), and when that level is not the last one
    INCONSISTENT DIMENSIONS "<name>" (`08008FF6`) ends the statement; a list that does not end with
    ")" gets EXPECTS ")" (`0800C786`) and the declaration ends there, the word left starting the
    next statement; "(1,2)" where an INTEGER is due is UNABLE TO EVALUATE EXPRESSION AT
    COMPILE-TIME (`0800D64B`). Built in `start_value_shape` (src/planc/fe/parse.c) with the addresses;
    `misplaced_value` now lets a list of numbers go on past the second "," (trace of QL16).
    Still refused by name: those shapes with element types other than INTEGER, a string in place
    of an inner list, or more items than a bound has room for. QD37 (a record) gives the same five
    messages through the record reader, which was not read; ours still differs there.
  - **QL18, QL19**: a nested MODULE after a data declaration of the outer module. Real: MISPLACED
    STATEMENT "MODULE", MISPLACED STATEMENT "EXPORT", then on `INISTACK stack` in the second nested
    module EXPECTS "(" ILLEGAL SYNTAX "STACK", ILLEGAL SYNTAX "STACK", EXPECTS ")" ILLEGAL SYNTAX
    "STACK", INVALID ARRAY FOR INISTACK INVOCATION "INISTACK". Ours: the first two, then ILLEGAL
    SYNTAX "R1" (as QR27) and none of the INISTACK ones.
  - **QL05, QL09, QL11**: a `$MACRO` with no `$ENDMACRO` (also `$EN-MA` that does not close it). Real
    (G, and F for QL09): no message and no summary line. Ours: refused by name ("$MACRO without
    $ENDMACRO"); an ending with no summary is not copied.
  - **QL06, QL14, QL20, QL21**: front-end messages equal (none), but the host refuses
    (MONITOR_CALL with a stored result; a subarray of an array of arrays; nested modules), so not in
    the MANIFEST.
- **C13 round 10 (probes QM01-QM31, 2026-12-12).** Equal and in the MANIFEST (PLANC-500 G): QM02-QM04,
  QM06, QM08-QM14, QM16, QM17, QM19-QM22, QM24-QM30; in `tests/oracle100-fe` (PLANC-100 F): QM01-QM06,
  QM08-QM11, QM13, QM15-QM17, QM20, QM21, QM25-QM27, QM30. Measured and open:
  - **QM05** (`tests/oracle/dcl`, PLANC-500 G): a `PROGRAM : inner` inside a routine. Real: WARNING
    ILLEGAL SYNTAX "INNER" on line 5 and MISPLACED STATEMENT "INISTACK" on line 6. Ours: ILLEGAL SYNTAX
    "PROGRAM" on line 5 and MISPLACED STATEMENT "ENDROUTINE" on line 8. On PLANC-100 F (real: only the
    MISPLACED STATEMENT "INISTACK") ours is equal.
  - **QM31** (`tests/oracle/exp`, G and F the same): after `INTEGER : 1PACK` standing after a statement
    (ILLEGAL SYNTAX ":" and ILLEGAL CHARACTER, equal), ours gives one message more, MISPLACED STATEMENT
    "ENDMODULE" on line 14; the real compilers give none there.
  - **QM01** (`tests/oracle/dcl`): `INTEGER : x` before the first MODULE. PLANC-100 F: MISPLACED
    STATEMENT "MODULE" on line 2, ours the same (in the F MANIFEST). PLANC-500 G: no message and no
    summary line (nd500x shows an MMU trap at address 0 in the compiler); ours gives the F message.
    An ending with no summary is not copied (as QL05).
  - **QM07**: ENDMODULE with no module open. Real (G and F): MISPLACED STATEMENT "ENDMODULE", then no
    summary line. Ours: the same message; the ending with no summary is not copied.
  - **QM15, QM18, QM23** (G) and **QM18, QM24, QM29** (F): front-end messages equal (none), but the
    host refuses (ERRETURN in a nested routine; nested modules; MONITOR_CALL; a set start value on the
    ND-100; SUCC on the ND-100), so not in the MANIFEST.

## B13 - `FOR OVERFLOW` in a routine body: three messages more than the real compilers - closed 2026-12-11

**Closed:** the real FOR (`08009B27`) reads its head (control variable, IN, ranges, DO) in
`0800D69F`. An error there goes to that routine's catcher `0800D6A7`, which reads symbols up to the
end of the statement (`0800BF1A` until kind 2F) and then reads the body (`08009CFC`); back in the FOR,
EXITFOR, EXITWHILE and ENDFOR are taken as usual, so the ENDFOR on line 6 closes the loop with no
message. Read in `nd500/planc-500-g00.asm` and seen in an nd500x trace of the PLANC-500 G compile of
FT04 (`0800E416`, `0800500A`, `0800D6A7`, `0800D6B1`, `08009CFC`, then `08009C1B` takes the ENDFOR).
PLANC-100 F prints the same one message; its FOR routine was not read in its code. Ours:
`parse_for_statement` in `src/planc/fe/parse.c` (an error in the head skips to the end of the statement
and reads the body, with no EXPECTS "DO"). FT04 is in `tests/oracle/exp` and `tests/oracle100-fe`, in
both MANIFESTs, and matches.

What was open:

Found by the parser test `tree.random_words_give_a_tree` (plan H3). A FOR whose control variable
is a condition word, then `ENDFOR` on the next line, in a routine body (probe FT04 in
`docs/measurements/condition-word-in-inner-list-2026-12-11.md`). PLANC-500 G and PLANC-100 F both
give one message, `5/P *** ERROR - ILLEGAL SYNTAX "OVERFLOW"`, and nothing for the ENDFOR. Ours
gives ILLEGAL SYNTAX "OVERFLOW", EXPECTS "ENDFOR" ILLEGAL SYNTAX "OVERFLOW", ILLEGAL SYNTAX
"OVERFLOW", ILLEGAL SYNTAX "ENDFOR". What the real compiler does with the rest of the FOR after the
error in its control variable is not read yet. Before H3 this source made our parser loop until
memory ran out; that part is fixed (the same measurement, probes FT01 to FT03).

## B14 - PLANC-100 F: a scanner error behind a statement on the same line gives no warning on the next line (found 2026-12-12, plan C17) - closed 2026-12-12

Probes `tests/oracle100-fe/FSC01`, `FSC03`-`FSC06`, `FSC09` (line 6 is `1 =: a` followed by a bad
token: `%% %%`, `9B 9B`, `9B %%`, `%% 9B`, `%% 3 =: b %%`, `_ 12B3`; line 7 is `2 =: b`). The real
PLANC-100 F gives one ILLEGAL CHARACTER on line 6 and nothing more. Ours gave also
`7 WARNING - EXPRESSION DOES NOT STORE A VALUE`: the bad token went to the list's catcher and
`next_line_joins` (parse.c), the path of a bad token that is the FIRST word of its line
(`FSC07`, `FSC10`, `FSC11`, where the warning is right).

Cause, read in `nd100/PLANC-100-F00.PROG` with `nd100-dis` (the Ghidra project's copy needs a
language upgrade that the Ghidra tools cannot accept - `open_program` fails with "Minor language
change 1.0 -> 1.2" and has no upgrade option - so it was not opened there). `1 =: a` is read by
the expression statement `5b72` (outer list arm `1c6f`-`1c73`). The bad token is met while it
reads the expression; the scanner error (code 0: `1599` ends at `15a7`-`15a8`) reaches `5b72`'s
own catcher `5b76`: a non-zero code is passed up (`5b79`, `5b7e`), code 0 calls `89e6` and leaves
by the NORMAL exit (`5b7a`-`5b7c`, `ee5a`), before the store tests (`5bc0` on). So the statement
just ends; the list's tail `1cd7` reads on from line 7 (the scanner's error exit `04b6` has dropped
the rest of line 6 and its line end). Nothing is skipped and no word is read again, so `2 =: b` is
an ordinary statement. A bad FIRST word comes back in the tail (`1cd7`, error word `1cd8`) and goes
to the list catcher `1c3a` instead: the `next_line_joins` rule, unchanged. Not read: whether a
catcher inside the expression reader between `514b` and `5b72` sees the error first; the
probes give the same result as the reading.

Built in `parse_expression_statement` (parse.c): for `--target 100` a malformed token that stops
the expression ends the statement with no skip. The six probes are in the MANIFEST; all 11 FSC
probes and the 36 FS[WXYZ] probes are equal.

## B15 - A data declaration with `=` after a record type name: ours gives one message on a later line (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `type_name_statement`): at the outer level of a module a declared TYPE name that starts a statement (symbol kind 03) goes to the declaration reader whatever word follows it, as the statement list of PLANC-500 G does (put back at `0800469A`; the parse state is not 4 at `080046A8`, so `080063D4` reads a declaration). Ours sent it there only when the end of the statement or a type word followed, so `address = nd` was read as nothing. Now: EXPECTS ":" ILLEGAL SYNTAX "=", the "=" taken as the declared name (the warning), and ND starts the next statement, the same 8 messages as G and F. QN03 is in both MANIFESTs. Not measured: the same inside a routine (state 3 already goes by kind) and in parse state 4. The entry as it was opened:


Probe `tests/oracle/dcl/QN03` (copy in `tests/oracle100-fe`), spec row X-08: `address = nd := (20, 10)`
at module level, `address` a record type. PLANC-500 G and PLANC-100 F give the same 8 messages: seven on
the declaration line 8 (EXPECTS ":" ILLEGAL SYNTAX "=", IDENTIFIER ALREADY SPECIFIED/DECLARED "=",
NOT PREVIOUSLY DECLARED "ND", EXPECTS ":" ILLEGAL SYNTAX ":=", IDENTIFIER ALREADY SPECIFIED/DECLARED ":=",
MISPLACED STATEMENT "(", WARNING EXPRESSION DOES NOT STORE A VALUE) and NOT PREVIOUSLY DECLARED "ND" on
line 11. Ours says nothing on line 8 and gives ILLEGAL SYNTAX "ND" on line 11. The fix is in the
declaration reader of `src/planc/fe/parse.c`, which another agent edits (K4), so it is not built here. QN03 is
not in either MANIFEST.

## B16 - PLANC-100 F: an unknown word in a routine heading (`ROUTINE NATIVE VOID,VOID : r`): ours gives ILLEGAL SYNTAX "," where F gives IDENTIFIER ALREADY SPECIFIED/DECLARED "VOID" (FIXED 2026-12-12, plan K4)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `parse_declaration` and `parse_routine`; target 100 only). Read in
`nd100/PLANC-100-F00.PROG` with nd100-dis (code addresses): the declaration reader `299F` reads the type (`35FA` at
`29B9`), then asks for ":" through `54E8` (kind 33H, `29BC`-`29BE`). On another word `54E8` gives EXPECTS ":" (`2025`
at `5574`), puts the word back (`54AF` at `5548`) and returns NORMALLY (`EE5A` at `554A`); for a routine type
(`29C0`-`29C5`) the routine declaration `2E95` is then called (`29C8`) and reads that word as the name (`514B` at
`2E9A`). A new name (kind 1) or kind 4 class 0BH goes on; anything else - here the "," - goes through the cell at
`2F16` to `2F72`: `20B6`, IDENTIFIER ALREADY SPECIFIED/DECLARED with the entry looked up last (VOID), error exit, the
catcher `29A3`-`29B3` skips the statement, the routine is not entered, so the body lines are MISPLACED STATEMENT.
K4P127 and K4P129 are in the F MANIFEST. Not changed: PLANC-500 G (not read), IMPORT, the end of the statement as the
name (not probed). The entry as it was opened:

Probes `tests/oracle100-fe/K4P127` and `K4P129` (F has no word NATIVE; PLANC-500 G has it, the same
probes in `tests/oracle/dcl` match). F: NOT PREVIOUSLY DECLARED "NATIVE", EXPECTS "," ILLEGAL SYNTAX
"VOID", EXPECTS ":" ILLEGAL SYNTAX ",", IDENTIFIER ALREADY SPECIFIED/DECLARED "VOID", then MISPLACED
STATEMENT "INISTACK" on line 5. Ours has the first three, then ILLEGAL SYNTAX "," and nothing on line 5.
How F's routine declaration reads the name after the failed ":" is not read (it may be the same reader
as B15). Both probes are not in the F MANIFEST.
Looked at 2026-12-12: it is not the reader of B15 (that fix changed nothing here). F takes the word behind the ","
that failed the ":" as the routine's name (ERROR, the routine is not entered, so line 5 INISTACK is MISPLACED); ours
says ILLEGAL SYNTAX ",". Still to read: F's routine heading after the failed ":" (nd100-dis of the byte-swapped
PLANC-100-F00.PROG, or the nd100x shell lane with a breakpoint on the message call).

## B17 - A list with `,` after IN: ours refuses it (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `infix_param_operand`): in PLANC-500 G "," is an operator of strength 6 (its entry `08013C74`, kind 34, word +24 = 1AE00000: strength 6 in bits 26-29, operation code 2EH), below ":" (7) and "+" (8) and above IN (5). So the right operand of IN, read above strength 5, takes `1:2, 5` as one "," tree, and the IN routine (code 17H: `0800F401` -> `080111E7`) walks it: `08011249` goes into both operands of a node whose code is 2EH (`08011263`-`080112BE`). Ours now reads the operands behind each "," above strength 6 into the list IN takes; the C output of QO02 tests 1..2 or 5, 1 or 5, 9 or 4..6. QO02 is in both MANIFESTs. Not built: a "," tree anywhere else (INSERT, APPEND, REMOVE, a statement); its readers there are not read. The entry as it was opened:


Probe `tests/oracle/exp/QO02` (copy in `tests/oracle100-fe`), spec row D-22 of section 5. `IF n IN 1:2, 5 THEN`,
`IF n IN 1, 3+2 THEN` and `IF n IN 9, 4:6 THEN` are taken by PLANC-500 G and PLANC-100 F with no message and
all three are TRUE for n = 5 (prints 1 1 1). Ours gives EXPECTS "THEN" ILLEGAL SYNTAX ",", EXPECTS "ENDIF"
ILLEGAL SYNTAX "," and ILLEGAL SYNTAX "," on each of the three lines, on both targets. The fix is in the
expression reader of `src/planc/fe/parse.c`, which another agent edits (K4). QO02 is not in either MANIFEST.

## B18 - PRIORITY on a routine heading: on the ND-500 ours leaves out the first message (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `parse_routine`): the end-of-heading check was built for PLANC-100 F only. PLANC-500 G has it too: the routine reader `08006EFA` enters the routine (`08008E68` set at `08007219`, so the message carries its name), then asks for kind 2FH through `0800C67E` (`08007553`), which gives ILLEGAL SYNTAX "<word>" and returns normally, and the body list (`08004620`, called at `0800755A`) reads the word. QO03 is in the G MANIFEST (it was in the F one); every other G probe still matches. The entry as it was opened:


Probe `tests/oracle/exp/QO03` (copy in `tests/oracle100-fe`), spec row D-42 of section 5.
`ROUTINE INTEGER,INTEGER : dblp PRIORITY +`: both real compilers give the same six messages, the first
ERROR ILLEGAL SYNTAX "PRIORITY" on line 8. Ours with `--target 100` gives all six (QO03 is in the F MANIFEST);
with `--target 500` the first one is missing and the other five are equal. The heading reader is in
`src/planc/fe/parse.c` (K4 agent). QO03 is not in the G MANIFEST.

## B19 - PLANC-100 F commands: `$LOAD` and `$MESSAGE-TO-TERMINAL` (OPEN, found 2026-12-12, plan C13 round 12)

Spec rows D-09 and D-53 of section 6. Probe `tests/oracle100-fe/QO07`: `$LOAD` alone on the first line;
PLANC-100 F answers NO SUCH FILE NAME on the terminal and ends with `2 LINES COMPILED. 0 DIAGNOSTICS.`
(PLANC-500 G: ERROR INVALID COMMAND, equal to ours, in the G MANIFEST). Ours with `--target 100` gives
INVALID COMMAND. run-probes100.sh wrote an empty QO07.diag, because the summary comes after the terminal
text; QO07 is not in the F MANIFEST. Probe `tests/oracle100-fe/QO14`: F writes `'HELLOXQ'` on the terminal
during the compile; ours writes nothing (terminal text is not compared by the tests; QO14 is in the F
MANIFEST for its messages). The command reader is in `src/planc/fe/directives.inc`, part of `src/planc/fe/parse.c`. Still open 2026-12-12: F's command
table and what `$LOAD` does with a file name (and with none) are not read, so nothing is built; QO07 also needs a
golden file with the summary line, which run-probes100.sh does not write when terminal text comes first.
Read 2026-12-12: F's command table has the row `LOAD <FILE-NAME>` (its text in `nd100/PLANC-100-F00.PROG` at byte
2337CH), and MESSAGE-TO-TERMINAL; G's table has no LOAD (B22, B26). What F's LOAD handler does is still not read.
`$MESSAGE-TO-TERMINAL` on G is code 1EH, handler `080033E3` (jump table `08008778`), not read either.
Read and measured 2026-12-12 (B26): `$LOAD` and `$LO` alone (QP32) on F read the NEXT line as the file name and end the
compile with NO SUCH FILE NAME and `2 LINES COMPILED` after `*EXIT`; G's XREF/CROSS-REFERENCE handler does the same
(B26). Ours refuses `$LOAD` by name on the ND-100 outside a module (what F does with an existing file is not read);
inside a module it is built since 2026-12-13 (see the next line). G's
MESSAGE-TO-TERMINAL handler `080033E3`: reads the rest of the line (`08001FE2`); if it is empty it prompts
(`080039A8`, text `0800876C`) and reads again with `08007614` set; then adds CR LF (`0800342A`-`08003436`) and writes the
text as it stands to the file in `080073CC` (`0800013B`). Ours writes nothing (still OPEN: the front end has no channel
for compile-time terminal text; this needs a driver decision). F's MESSAGE-TO-TERMINAL handler is not read.
**Built 2026-12-13 on F: `$LOAD` inside a module** (commit "Front end, PLANC-100 F: end of the main file..."; `src/planc/fe/directives.inc`
`load_in_module_on_f`): F's LOAD handler `1380` tests data word `1BE2` and raises COMMAND NOT PERMITTED WITHIN MODULES
(code 23H) through `1599`, the command-error path. Probes `tests/oracle100-fe` QP65 (routine body: the next line joins,
EXPRESSION DOES NOT STORE A VALUE) and QP66 (between declarations) are in the F MANIFEST. `$LOAD` outside a module stays refused.

## B20 - `OPEN(...) =: n`: ours takes it, both real compilers say ILLEGAL DATA TYPE "OPEN" (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `predeclare` and the store check): the out-type of a standard routine is read from its predeclared entry in PLANC-500 G: the word at +14H points at the routine type, +18H is the out-type and +28H the in-type (VOID is the entry `08013BE0`). Every version of OPEN (`08013910` -> `08012A94`), CLOSE (`08013940`), DISPOSE (`08013A60`) and BLOCKSIZE (`08013970`, in-type INTEGER) has out-type VOID; BIT and FILESIZE have one version each way, OUTPUT, INPUT and MONITOR_CALL give INTEGER, PRED and SUCC ENUMERATION. Ours gives those four the out-type VOID, and a standard routine with no out-value as the source of a store is ILLEGAL DATA TYPE "<word>" (this replaces the test by the words DISPOSE and CLOSE; probes STL24, STL28 still match). QO08 is in both MANIFESTs. The entry as it was opened:


Probe `tests/oracle/exp/QO08` (copy in `tests/oracle100-fe`), spec row D-11 of section 6. OPEN gives no value:
PLANC-500 G and PLANC-100 F give ERROR ILLEGAL DATA TYPE "OPEN" on line 8. Ours gives no message (on
`--target 100` only the back end's refusal of 32-bit arithmetic). The type of OPEN is in the standard routine
table of `src/planc/fe/parse.c` (`{"OPEN", 0, -1, 11, 0}`, K4 agent). QO08 is not in either MANIFEST.

## B21 - IMPORT of a CONSTANT of the outer module: ours says NOT PREVIOUSLY DECLARED (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/parse.c`, `import_name_known`): read in the IMPORT reader of PLANC-500 G (`08005B13`): the symbol reader (`0800BF1A` at `08005BB1`) looks in the table of this module only; a name found there that is no TYPE (kind not 1, `08005BF0`-`08005BF2`) goes to `08005CE9`, NOT PREVIOUSLY DECLARED with its name (QJ04); a name not in this module is looked up in the module around it (`0800BD99` at `08005C0A`): a CONSTANT (kind 2) or TYPE (kind 3) is taken (`08005C20`-`08005C26`), nothing found gives the message with no name (`08005CD3`, QH15). Ours gave the message for every CONSTANT found anywhere. A name of another kind found outside (`08005C28` also takes kind 4BH, not mapped to ours) is refused by name. QO11 is in both MANIFESTs (the front end is quiet; the lowering still refuses nested modules). The entry as it was opened:


Probe `tests/oracle/dcl/QO11` (copy in `tests/oracle100-fe`), spec row D-40 of section 6. `CONSTANT k = 4` in
the outer module, `IMPORT k` in a nested module: both real compilers take it and the program prints 4.
Ours gives ERROR NOT PREVIOUSLY DECLARED "K" on line 5 on both targets, as for a CONSTANT of the same module
(QJ04, where the real compilers do give that message). The IMPORT reader is in `src/planc/fe/parse.c` (K4 agent).
QO11 is not in either MANIFEST.

## B22 - Cut command names: `$EO`, `$TH`, `$ENDI`, `$ELS` and `$I` are read another way than by the real compilers (FIXED for PLANC-500 G 2026-12-12; for PLANC-100 F 2026-12-13)

**Fixed 2026-12-12 for G** (`src/planc/fe/lexer.c`, `commands` and `find_command`; `src/planc/fe/directives.inc`,
`conditional`). Read in PLANC-500 G: the command table at `08007C1C` has 35 rows of five words (flag, code,
address of the text, 0, last index of the text; HELP, CALL-HIERARCHY, COMPILE, CONSTANT, CROSS-REFERENCE,
DEBUG-MODE, EJECT, EOF, EXIT, IF, THEN, ELSIF, ELSE, ENDIF, INCLUDE, KILL, LIBRARY-MODE, LINE-BIAS,
LINKAGE-REFERENCE, LIST, MACRO, ENDMACRO, MODULE-LIBRARY-MODE, MESSAGE-TO-TERMINAL, CPU-EXTENSION, NOLIST,
OBLIST, OPTION, TARGET-MACHINE, DATE, REAL-PRECISION, SEPARATE-DATA, XREF, "*"). The search `08002094` takes a
row the given name stops inside of (the next character of the row is not a blank, `080021AB`-`080021C5`) as a
cut name, and a cut name of a row with code 16H-1AH (IF, THEN, ELSIF, ELSE, ENDIF; `080021CB`-`080021D9`) does
not fit. So the `$IF` words are taken only in full: `$TH`, `$ENDI`, `$ELS` are INVALID COMMAND, `$I` is
`$INCLUDE` and `$EO` is `$EOF`. Ours: a `whole` mark on those five rows. Also read: EOF (code 0DH) and EXIT
(code 0) go to the same handler `0800239D` (jump table `08008778`), so `$EOF` in the main source file now ends
it as `$EXIT` does: ILLEGAL MODULE TERMINATION on its line inside a routine (QP02). And a command word that is
no command where `$THEN` should be gives its INVALID or AMBIGUOUS COMMAND on the `$IF` line (before, the
message stood on a token of the skipped branch and was thrown away with it); which branch G compiles then is
not read, so ours refuses that compile by name (QP10 stays out of the MANIFEST for that error of ours).

In the G MANIFEST now: QP02, QP06 (G never ends it, so only "no verdict" is compared; ours now reads `$I` as
`$INCLUDE` too), QP17, QP18. Still open:

- **F part fixed 2026-12-12** (`src/planc/fe/directives.inc`, `command_error_joins`) for INVALID and AMBIGUOUS COMMAND:
  read in F, the command reader `0DDD` raises both through `1599` (codes 0FH at `0E1A`-`0E1F`, 11H at
  `0E24`-`0E29`), the raiser ILLEGAL CHARACTER uses too (`14EF`), which ends with the error exit, code 0
  (`15A7`-`15A8`). So a command error at the start of a line in a routine body takes the path of a malformed
  first word (next_line_joins). FLEX88-FLEX92, QP03, QP17, QP18 are in the F MANIFEST. Still open: QP02 (`$EO`,
  ILLEGAL MODULE TERMINATION, then F gives ILLEGAL SYNTAX "JUNK" - not a scanner error, not read) and QP10 (the
  command word inside `$IF`).
- (as opened) PLANC-100 F gives one message more on the line after the command in QP02 (ILLEGAL SYNTAX "JUNK"), QP03,
  QP10, QP17, QP18 (ILLEGAL SYNTAX ")"). It is the same F rule as `tests/oracle100-fe/FLEX88` to `FLEX93`
  (A14 (b)): after a command error at the start of a line inside a routine, F gives a message on the next line.
  Not read. None of these is in the F MANIFEST; QP06 neither (F does not come back, no summary line).
- QP10 **fixed 2026-12-12** (`src/planc/fe/directives.inc`, `conditional`, `else_command`, `command_error_line_gone`;
  `src/planc/fe/parse.c` `if_else_on`): read in G, the `$IF` handler `08002D8D` keeps the skip flag of the text around it
  (`080070D4`) in `080070D8` (`08002DC5`); the test reader `0800C07C` clears `080070D4` before reading the test
  (`0800C083`) and, when the test fails, returns at `0800C09D` without putting it back; `$ELSE` (`08002DE1`) sets
  `080070D4` from `080070D8`. So after a failed test every branch is compiled. Measured on G and F with TRUE and FALSE
  and an error in each branch (new probes `tests/oracle/pre/QP41`-`QP43`, copies in `tests/oracle100-fe`). On F the
  line after the `$IF` line takes the malformed-first-word path (next_line_joins: QP10 ILLEGAL SYNTAX ")", QP41 "aa"
  read again); measured, F's `$IF` reader not read. `$ELSIF` after such a `$IF` is not measured: refused by name.
  QP10 in the G MANIFEST; QP10, QP41-QP44 in the F MANIFEST. G gives no message for the line after the `$IF` line: fixed
  with B27, QP41-QP43 in the G MANIFEST since.
- QP02 on F **fixed 2026-12-13** (`src/planc/fe/lexer.c` `main_file_end_on_f`; `src/planc/fe/parse.c` tk(),
  `modules_open`; `src/planc/fe/directives.inc` `end_command_on_f`, `command_error_raises_id`). Read in
  `nd100/PLANC-100-F00.PROG`: the jump at `0E2B`-`0E30` is `LDX ,B -165` (the row), `LDA ,X 1` (its code),
  `COPY A to X`, `LDX I ,X 64` (post-indexed: the pointer word at `0E63` holds 1AE0, and with X in the address the
  word is read from the DATA segment, file word 10000H + 1AE0 + code), `JMP ,X 0`. F's command table is at data
  `1753`-`17E9` (five words a row: flag, code, text, 0, last index; EOF code 0DH flag 0, EXIT code 0 flag 1). EOF and
  EXIT both go to `0E6F`. There: an included file open (data `1536` not 0) ends that file; a macro text open (depth
  word data `1416` above 0) another path; else (`0E8A`-`0E92`) data word `1BE2` not 0 raises code 1AH, ILLEGAL MODULE
  TERMINATION (text data `19DC`), through the raiser `1599` (`0E93`-`0E97`), whose error exit goes to the command
  reader's error exit `0DE6` (`0E98`, pointer `0EE0`) - the path of an INVALID COMMAND (`0E1A`-`0E1F`). So the
  reading goes on and the next line joins (next_line_joins): QP02 ILLEGAL SYNTAX "JUNK". The LOAD handler (`1380`,
  below in B19) tests the same word `1BE2` for COMMAND NOT PERMITTED WITHIN MODULES. What sets `1BE2` is not read;
  measured (new probes `tests/oracle100-fe` QP55-QP64): inside a module the message comes and the next lines are
  compiled (QP55, QP56 between declarations, QP59 in a DO loop: ours equal); before MODULE (QP60, QP61) and after
  the last ENDMODULE (QP58) the compile ends with no message. A word behind `$EOF` gives nothing (QP64). Ours does
  that on `--target 100` while a MODULE is open. QP02, QP55, QP56, QP58-QP61, QP63, QP64 are in the F MANIFEST.
  **`$EXIT` with nothing behind it in a module fixed 2026-12-13** (`src/planc/fe/lexer.c`, the ivalue of the EXIT
  token; `src/planc/fe/directives.inc` `end_command_on_f`, `command_error_raise`, `command_error_keeps_line_end`;
  `src/planc/fe/parse.c` tk()). Followed with nd100x `--shell -t` traces (QP57, QP63, QP82, QP55, and a source of
  two modules with a misplaced MODULE inside the second):
  - `1BE2` is the count of open modules. The COMPILE handler clears it (`0F12`); the MODULE statement (`20C7`, called
    from the body catcher at `1C9B`) counts it up (`20F6`-`20F8`), ENDMODULE (`21ED`, from `1C9E`) down (`235F`-`2361`);
    traced 1, 0, 1, 2, 1, 0 for MODULE, ENDMODULE, MODULE, misplaced MODULE, ENDMODULE, ENDMODULE. The compiler's
    command loop sets -1 (`02AC`-`02AD`) after a compile that ended with the count at 0 (`029F`-`02A0`), and the next
    COMPILE clears it; so the -1 test at `0E8B`-`0E90` is met only by a command typed at the compiler's own prompt
    (traced: the EXIT typed after the compile of QP57 finds -1, goes from `0E90` to `0E99`, and the compiler is left),
    never by one in a source. `02BB` was not executed in any trace.
  - `14FE` (called for a row with flag 1, `0DFB`-`0DFD`; F's rows with flag 1: EXIT, INCLUDE, LIBRARY-MODE, LINE-BIAS,
    LINKAGE-REFERENCE, LIST, LOAD, MODULE-LIBRARY-MODE, MESSAGE-TO-TERMINAL, ND100-EXTENDED, OPTION, PROG-FILE,
    REAL-PRECISION, SEPARATE-DATA; table data `1753`-`17E9`): with text from the main file (data `1417` = 0;
    `1417` 1 to 3 is text from a macro or an include, docs/measurements/lexer-real-2026-10-15.md 6.3) it copies data
    `134E`, the last character read (`083B`), into data `134F`, the put-back cell the character reader takes first
    (`07E6`) (`150C`-`150D`; the earlier note here had the two words the other way round). That is the character
    that ended the command name. After ILLEGAL MODULE TERMINATION the rest of the line is gone, but that character is
    read again (traced: QP57 15B, CR, read again at the next word; QP82 40B, blank, then the next character read is
    the "1" of line 8). What `1C3A`, `1C3B`, `1C32`, `1C33` hold (the other branches of `14FE`) is not read.
  - So what stands right behind `$EXIT` decides (measured, new probes `tests/oracle100-fe` QP82-QP90): a blank (QP63,
    QP82 blanks, QP83 a blank and a comment, QP84 a blank and ";") is skipped and the next line joins, as after
    `$EOF`; the line end (QP57, QP62, QP90), ";" (QP85, QP89; QP87 ";2", the 2 is gone with the line) or "%" (QP86,
    QP88) ends the statement there and the next lines are read as they are. QP62's line 8 ("junk =: junk" read as a
    declaration) is what F gives for that line right after INISTACK with no `$EXIT` at all (measured). Ours: the line
    end stays after the error for those three; any other character right behind the name, or the end of the file,
    is not measured and refused by name. Measured in a routine body only. QP57, QP62, QP82-QP90 are in the F MANIFEST.
- G's and F's tables have rows ours lacks: BUGS.md B26.

## B23 - Macro calls nested deeper than 15: ours gives ILLEGAL CHARACTER after TOO MANY NESTED (FIXED for PLANC-500 G 2026-12-12; for PLANC-100 F 2026-12-13)

**F part fixed 2026-12-13** (`src/planc/fe/macros.inc` `expand_macro`, `src/planc/fe/parse.c` `list_catches`). Read in
`nd100/PLANC-100-F00.PROG` and followed with an nd100x instruction trace of QP15 in shell mode (`-t`; code
address = word of the file after its first 512 bytes, checked: the trace stops at `055742` = `5BE2`):
- the scanner `514B` takes the name as a macro (kind 4BH, `5193`-`519B`) and calls the macro opener `53C9` (`519E`);
  no parameters (count word +12 = 0, `53CE`-`53CF`) goes to `5420`; `5455`-`5457` put 2 in the read state, `5458`
  calls the depth check `0B68`. The 16th open finds the depth word 15 (trace: 0..15 at `0B6C`) and raises code 0;
- the error leaves `0B68` (`0B74`), the opener (`5459`), the scanner (`519F`) and the word reader `54CB` (`54CF`)
  through their error exits - not through the scanner's error exit `04B6` that cuts the line - so the rest of the
  text line stays. It comes back in the statement tail (`1CD8`) and goes to the body catcher `1C3A`: the path of a
  malformed first word (parse.c next_line_joins), words skipped to the end of statement, the word before it read
  again. QP15: "+ 1" left, "1" read again = a statement of its own, the expression statement `5B72` raises code 20H
  (text data `1C98` "EXPRESSION DOES NOT STORE A VALUE") at `5BE2`-`5BE7` through the warning raiser `2079`.
Measured (new probes `tests/oracle100-fe` QP67-QP81): "rr x1 x2 x3" gives X3 (QP68), "rr x1 ; x2" X1 then
X2, "rr k k k" the warning, a text line with nothing behind the name nothing more (QP73); a call inside an expression
(QP78-QP80) gives no END OF STATEMENT (ours gave one before). Ours on F: the name becomes a malformed token and
the line stays. QP13-QP15, QP67-QP76, QP78-QP80 are in the F MANIFEST.
**QP77 fixed 2026-12-13** (`src/planc/fe/parse.c` `list_catches`), followed with an nd100x `--shell -t` trace of QP77
("IF k = 0 THEN rr ENDIF" on one line): the depth error (`0B68` at `5458`, under the IF statement `3F8B` (`1C83`), its
list reader `1CE7` (`3F9A`) and the word read `514B` (`1CFB`)) lands in the list reader's catcher `1CEB`, which calls
`54AF` (`1CEE`) and the list ends. `54AF` sets the word history's cursor, data `1C41`, to the node before
(`54B2`-`54B4`), so the next read gives again the word read before the call. IF reads it (`54CB` at `3F9E`), and its
ENDIF check `54E8` (`3FEE`) raises EXPECTS "ENDIF" ILLEGAL SYNTAX on it through `2025` (`5574`); the statement tail
then raises ILLEGAL SYNTAX on the same word (`2025` at `1CD5`); the " + 1" of the 15 open texts are 15 expression
statements (ILLEGAL DATA TYPE "+", `43B3` at `63C1`, B28), and ENDIF gives ILLEGAL SYNTAX at `1CD5`. On a line of its
own the word before is the line end (QP75, QP76: "END OF STATEMENT"). Ours puts back the word before the call (the
end of statement, as before, when it was a line end). Measured more (new probes `tests/oracle100-fe` QP91 ";" before
the call: "END OF STATEMENT"; QP92 after ELSE: EXPECTS "ENDIF" ILLEGAL SYNTAX "ELSE", ILLEGAL SYNTAX "ELSE"; QP93
"DO rr OD": EXPECTS "ENDDO" ILLEGAL SYNTAX "DO"), all equal. QP77, QP91-QP93 are in the F MANIFEST. Not read: the
catcher's path for other errors than this one (only the depth error is built so). QP81 differed for another reason, not of macros: B28 (fixed 2026-12-13; QP81 is now in the
F MANIFEST). G unchanged. The parameter path (MAC21) on F not measured.

**Fixed 2026-12-12** (`src/planc/fe/macros.inc`, `expand_macro`). Read in PLANC-500 G: the depth check `08001CBC`
(depth word `080073C0` >= 15: the message, then return with the error mark) is called from two places that open
a macro's text, `0800C55B` for a macro with no parameters and `0800C5BD` for one with parameters (which first
moves the read place back two characters, `0800C5B1`). Measured: with no parameters (QP13-QP15) the rest of the
line of the call is gone with no other message and reading goes on behind it: 14 ILLEGAL DATA TYPE "+" from the
" + 1" of the 14 texts around it (ours gave 13 and an ILLEGAL CHARACTER: it made the call a malformed token).
With parameters (MAC21) the message is followed by ILLEGAL CHARACTER, as before. Ours now does each of the two
as measured. QP13, QP14, QP15 are in the G MANIFEST. Still open: why the parameter path gives ILLEGAL CHARACTER
(what G reads after it moved back) is not read; and PLANC-100 F gives a WARNING EXPRESSION DOES NOT STORE A VALUE
before the "+" messages in QP13-QP15, ours does not (not read on F); they are not in the F MANIFEST.
Checked again 2026-12-12: that warning is the only difference on F for QP13, QP14, QP15 (ours otherwise equal);
F's macro depth check and where it gives the warning are still not read, nothing built.
Read 2026-12-12 in `nd100/PLANC-100-F00.PROG` (nd100-dis of the byte-swapped file, first 512 bytes dropped; the
data segment starts at word 10000H of that file), not yet enough to build:
- F's depth check is the routine at `0B68`: it loads the depth word `1416` (pointer `0BCD`, `0B6B`), and when it is
  15 or more (`0B6C`-`0B6E`) raises code 30H with the text at data word `170D` ("TOO MANY NESTED INCLUDES,
  MACRO/INLINE EXPANSIONS", pointer `0BCE`) through `1599` (`0B6F`-`0B73`), the same raise the command reader uses
  for INVALID COMMAND (B27).
- `0B68` is called through seven pointers, from `035D`, `1037`, `129A`, `13A7`, `34F9`, `5458` and `5481`; the
  error exits of `1037`, `129A` and `13A7` go through pointers (`100C`, `12C0`, `1355`) that all hold `0DE6`. Which
  of the seven opens a macro with no parameters is not read.
- The expression statement (entry `5B72`) calls the expression reader `6250` at `5BB1` with its error exit to the
  catcher `5B76`; only on a normal return does it go on to `5BB3`-`5BE7`, which looks at the top node of the
  expression and at `5BE2`-`5BE7` raises code 20H with A = 0 through `5C47`. That this is the WARNING EXPRESSION
  DOES NOT STORE A VALUE is NOT checked (the text of code 20H and what `5C47` is are not read). If it is, the
  warning in QP13-QP15 comes from an expression that ended normally, so the depth error was caught before `6250`
  (by the statement reader that reads the first word); that is a guess to check with a trace, not a finding.
Nothing built for F.

## B24 - `$CONSTANT` and `$MACRO` live on into the next COMPILE; ours compiles one file per run (OPEN, found 2026-12-12, plan C13 round 13; design note 2026-12-12)

Spec rows D-46 and D-47 of section 6. Measured on PLANC-500 G with the new `ORACLE_FIRST` of
`tools/oracle/planc500-oracle.sh` (two COMPILE commands in one start of the compiler): `$CONSTANT cc = 7` in
the first file (`tests/oracle/pre/QP11A`), then `OUTPUT(1,'I4',cc)` in the second (QP11), which does not give
cc: no message, prints 7. A `$MACRO seven` in the first file (QP12A) is used in the second (QP12): prints 7.
Ours has no session of several COMPILE commands: `planc` reads one source, so QP11 gives ILLEGAL SYNTAX "CC"
and QP12 NOT PREVIOUSLY DECLARED "SEVEN" and two more. Not measured on PLANC-100 F: `planc100-oracle.sh`
starts the compiler once for each file. QP11 and QP12 are in neither MANIFEST.

Design note (not built, it is a new driver command shape): the real compiler is a program with a prompt, and
COMPILE is one of its commands (row COMPILE of the command table, B22); what one COMPILE leaves behind is seen
by the next. To copy it, `planc` would take several sources in one run, in order, each compiled as its own
COMPILE with its own output, and the front end would keep one command state across them: the `$CONSTANT` names
and the macros (QP11, QP12), and whatever else G keeps, which is not read yet (`$KILL`, `$OPTION`, `$LIST`,
`$LINE-BIAS`, `$REAL-PRECISION`, the program's own names). Before building: read in G which tables survive the end of a COMPILE (the COMPILE handler, code 1,
`080024F9` in the jump table `08008778`), measure the same on F with a two-COMPILE start of `planc100-oracle.sh`,
and add a test form that compiles QP11A then QP11. The owner decides whether the driver gets this shape.

## B25 - ND-100 inline assembly with several unknown words: ours reports only the first line (FIXED 2026-12-12)

**Fixed 2026-12-12** (`src/planc/fe/asm100.inc`, the word table). Probe `tests/oracle100-fe/QP16`: six lines
`$* BFILL`, `$* MOVBF`, `$* MOVB`, `$* PAN`, `$* PANC`, `$* ACTL`; PLANC-100 F gives ERROR ILL. REFERENCE(S) on
each. BFILL was in the table of words measured as ILL. REFERENCE(S); the other five were not, so ours refused
them as not measured (only line 6 showed a message). The five are added to
that table, measured alone on the line; with an operand behind them they take the operand shapes measured for
the other words of the table. QP16 is in the F MANIFEST.

## B26 - The command tables of the real compilers have rows ours lacks (FIXED 2026-12-12; XREF, CROSS-REFERENCE, LINKAGE-REFERENCE open a work file: refused by name)

**Fixed 2026-12-12** (`src/planc/fe/lexer.c` `commands`, `src/planc/fe/planc.h`, `src/planc/fe/directives.inc`). Read: G's table
(`08007C1C`, data at file offset 27000H of `nd500/planc-500-g00.dom`) and F's (rows from byte 2304CH of
`nd100/PLANC-100-F00.PROG`, five words each) give the same codes to the same names: XREF 4, NOLIST 0FH, OBLIST 1FH,
LOAD 5, PROG-FILE 7, DEFINE 24H, OVERLAY 27H, LINK-TO 28H, "*" 1BH. F has no CPU-EXTENSION row. In G's jump table
`08008778`: XREF goes to `08002E6E`, the handler of CROSS-REFERENCE and LINKAGE-REFERENCE, which tells them apart only by
26H (`08002F04`); NOLIST (`08002CB4`) sets what LIST OFF sets and reads no parameter; OBLIST (`08002943`) sets what
OPTION OBLIST ON sets (`08002B01`) and reads no parameter. Ours now has those rows: XREF is CROSS-REFERENCE, NOLIST and
OBLIST are taken (the object is byte-equal to the one without them on G, NRF, and F, BRF: QP29, QP30, QP38, QP39
against QP37), DEFINE, LINK-TO, LOAD, OVERLAY and PROG-FILE exist on the ND-100 only and are refused by name.
Measured (probes `tests/oracle/pre/QP27`-`QP40`, copies in `tests/oracle100-fe`): `$O` AMBIGUOUS COMMAND on both
(QP27), `$N` NOLIST on G, AMBIGUOUS on F (QP31), `$LO`, `$OV`, `$P`, `$DEF`, `$LINK-T` INVALID COMMAND on G
(QP32-QP36). In the G MANIFEST: QP27, QP29-QP39; in the F MANIFEST: QP27, QP29, QP30, QP31, QP37, QP38, QP39.
Still open:
- `$X` (QP28), `$XREF XRF` (QP40), `$CROSS-REFERENCE XRF` (QP53), `$LINKAGE-REFERENCE XRF` (QP54): read 2026-12-12 in
  G, measured on G (lane 1, nd500x with ndmonlib). Codes 4 (XREF), 8 (CROSS-REFERENCE) and 26H (LINKAGE-REFERENCE)
  all go to `08002E6E` (jump table `08008778`, rows 4, 8, 26H). It does nothing when a work file is open already
  (`080075FC` not 0, `08002E6E`-`08002E74`); else it reads a file name with `08001A1C` (the reader COMPILE uses for its
  three names), with the descriptors `08008618` (buffer `08007560`, 95H bytes), `08008624` (default type `XREF`) and
  `08008630` (prompt `WORK FILE-NAME:`); a line end before the name is passed over (`08001A2E`-`08001A32`), which is
  why with no name the next line is the name. The open is MON 50B (`080212A1`, through `080004A2` called at
  `08001BD3`); for LINKAGE-REFERENCE bit 9 of `0800710C` is then set (`08002F04`-`08002F0C`). Measured: with no such
  file MON 50B answers 2EH, `08001B5D` hands the error back, the terminal shows NO SUCH FILE NAME and the COMPILE
  ends after line 1 with 0 diagnostics (the summary comes after `*EXIT`, so the stored `.diag` is empty and the
  probes give no verdict; not in the MANIFEST). With `XRF:XREF` put into the user folder (`ORACLE_PUT`), G maps the
  file with MON 412B, access code 10, and ndmonlib stops there ("not measured on SINTRAN III"), so what G writes
  into the file and how the compile goes on is not measured. Ours, 2026-12-12 (`src/planc/fe/directives.inc`): the three
  commands are no longer taken and passed over; they are refused by name on both targets, until the open-file
  path is measured (it needs MON 412B with access code 10 in ndmonlib, the sintranx session's work). F's handler
  is not read. The same on F for `$LO` (QP32) and `$P` (QP34).
- `$OV` (QP33), `$DEF` (QP35), `$LINK-T` (QP36) on F read the next lines as their parameters; ours refuses them by
  name; F's handlers are not read.

The entry as it was opened:

Read 2026-12-12 while fixing B22. PLANC-500 G's table (`08007C1C`, list in B22) has XREF, NOLIST, OBLIST and "*"
besides the commands ours knows. PLANC-100 F's table (text in `nd100/PLANC-100-F00.PROG` from byte 231F0H) also
has DEFINE, LINK-TO, LOAD, ND100-EXTENDED, NOLIST, OBLIST, OVERLAY, PROG-FILE and XREF. A short name that fits
one of those is read another way by ours: for example `$O` fits OBLIST and OPTION on G (and OVERLAY on F), so it
should be AMBIGUOUS COMMAND, ours takes it as `$OPTION`; `$X` is XREF there, INVALID COMMAND here. Not measured
with probes, and what each of those commands does is not read; adding the rows only for the name match would
make ours take commands it cannot carry out. To do: probes for the short names, then read each command's
handler (G jump table `08008778`) before building it, or refuse it by name.

## B27 - After a command error in a routine body, PLANC-500 G gives no message for the next statement; ours does (FIXED for PLANC-500 G and PLANC-100 F 2026-12-12)

**Fixed 2026-12-12 for G** (`src/planc/fe/parse.c` `tk`, `peek1`; `src/planc/fe/directives.inc` `command_error_raises`,
`conditional`). Followed in nd500x traces of QP44 and QP45 (`TRACEF` of `tools/oracle/planc500-oracle.sh`) and read
in `nd500/planc-500-g00.asm`: the message was written at once (`08007630` was 0, nothing held). After an error message
`080035A8` returns with the error mark and code 0 (`080035D4`-`080035D6`); the command reader's catcher `0800220B`
passes it on (`08002237`), so does the word reader's catcher `08000DF7` (`08000E31`-`08000E33`): the path a malformed
token takes. The command took its whole line with the line end. At a statement start in a routine body the body's
catcher `08004628` reads words (`0800C652`) to kind 2FH (end of statement) or 2DH (ENDROUTINE) (`08004643`-`0800464D`),
puts it back (`0800C618`) and goes on: in QP44 it read `aa`, `=:`, `aa` and the line end of line 7 (kinds 1, 39H, 1,
2FH). Behind `)` (QP45) the expression's catcher `0800E41E` skips the same words, puts the line end back and passes the
error on; the statement's catcher `0800D344` ends the statement normally. So the line after a command error is lost
whatever it holds: new probes `tests/oracle/pre/QP46` (an empty line is that line), QP47 (text behind the bad command
changes nothing), QP48 (a good command loses nothing), QP49 (a comment line is that line). Ours: tk() gives the
message, goes past the command and its line end and hands the parser a malformed token in its place (in `eos_back`);
the catchers of a malformed token do the rest. `$IF FALSE $TH` takes the same way (QP41-QP43). In the G MANIFEST:
QP41-QP49. PLANC-100 F: QP46-QP49 measured and equal to ours (F MANIFEST).

**Fixed 2026-12-12 for F** (`src/planc/fe/parse.c` `tk`, `parse_expression_statement`). QP45 on F was not a command
matter: new probes `tests/oracle100-fe/QP50` (`1 =: a %%`), QP51 (`OUTPUT(1,'I4',1) %%`) and QP52 (`1 =: a $ENDI`),
each followed by `aa =: aa` and `dd =: dd`, give on the real F the same as QP45: the message, nothing for the next
line, ILLEGAL SYNTAX "DD" on the line after it. So every scanner error behind an expression statement takes the next
line with it; FSC01, FSC03-FSC06, FSC09 have a good statement there and could not show it. Read in
`nd100/PLANC-100-F00.PROG` (code address = word of the file with the first 512 bytes dropped):
- the command reader `0DDD` raises INVALID COMMAND (code 0FH, `0E1A`-`0E1F`) and AMBIGUOUS COMMAND (11H,
  `0E24`-`0E29`) through `1599`, which ends with the error exit and code 0 (`15A7`-`15A8`), as ILLEGAL CHARACTER
  does (`14EF`); the scanner's error exit `04B6` zeroes `13A4`, `13A5` and `152F` (pointer words `052C`-`052E`):
  the rest of the line and its line end are gone;
- the expression statement calls the expression reader `6250` (pointer `5BFA`); its catcher `6254` reads words
  through `514B` (pointer `62CF`) from the kind of the word read last (`B-160`) until one of kind 18H to 2FH
  (`6257`-`6266`), puts that one back through `54AF` (`6267`, pointer `62D1`), calls `8982` (zeroes the word at
  `250D`, `6269`) and passes the error on with its code (`626C`-`626D`): the same skip as G's `0800E41E`;
- the expression statement's catcher `5B76` returns normally for code 0 (`5B79`-`5B7C`);
- the statement tail `1CD7`-`1CDC` reads words while they are of kind 2FH and puts back the first other one
  (`54AF` at `1CDD`), then the body list goes on (`1CDF`, pointer `1CE5` = `1C51`).
Since the line end of the bad line is gone, the skip of `6254` runs to the line end of the next line. Ours: on F as on
G, tk() raises the command error where the word is asked for (command_error_raises), and the F branch of
parse_expression_statement skips with expression_catcher_skip as G does. QP45, QP50-QP52 in the F MANIFEST. Not
followed: what `6254` does when its own read meets a malformed token (its error exit `625F`). The entry as it was
opened:

Measured (probes `tests/oracle/pre/QP41`-`QP45`, copies in `tests/oracle100-fe`):
- `$ENDI` alone on a line in a routine body, then `aa =: aa` and `dd =: dd` (QP44): G gives INVALID COMMAND and
  nothing for line 7, then the messages of line 8. F reads "aa" again alone (next_line_joins); ours equals F, and on G
  gives the line-7 messages too.
- The same after `$IF FALSE $TH` / `$IF TRUE $TH` (QP41-QP43): G nothing for line 7.
- `OUTPUT(1,'I4',1) $ENDI` then the two lines (QP45): G and F both give nothing for line 7 and ILLEGAL SYNTAX "DD" on
  line 8; ours gives ILLEGAL SYNTAX "AA" on line 7 and "DD" on line 8.
Read so far: G's command reader (`08002094`) writes INVALID COMMAND at `080022B5` through `080035A8` and goes on to
the jump table (`080022F0`-`080022FA`) with the row for no command, code 23H, handler `08003464` (clears `080070F4`,
returns `b.0x58`), the same end `$ENDIF` takes (`08002E6B`). So the difference to a good command is not in the
handler; what makes G skip the next statement (the message writer `080035A8` or the statement reader seeing the
message count) is not read. Nothing built. QP41-QP45 are not in the G MANIFEST, QP45 in neither.

Read further (2026-12-12): the message writer does not always print. `080035A8` returns at once while
`080070D4` (skip) is set; its inner part `080035D7` tests `08007630` (`080035DD`). `08007630` is the state of the
reader coroutine: `08000AA2` sets it to 1 and calls the reader `08004620`; `08000AD3` switches between the parser
and the reader (frames kept in `08007634`/`08007638`, states 1, 2, 3); the parser asks for the next word through
`080034FA` (called at `080012C8`, `0800145D`, `080017AE`), which calls `08000AD3` (`08003559`). While the reader runs
(`08007630` not 0) a message is NOT written: its 12 bytes go to `0800763C` and `08007648` is set to 3FH
(`080035E5`-`080035EE`); unless `08007024` is set, an error then returns with the skip mark (`08003601`) and a
warning is dropped (`08003606`). `08000B4F`-`08000B7B` hands `0800763C`-`08007648` back to the parser as the word
read, kind 3FH (command words are handed back the same way with kinds 40H-44H, `08002CA2`, `08002D77`, `080027CD`).
So INVALID COMMAND from the command reader reaches the parser as a word of kind 3FH in place of a statement word;
the message is written later by the parser (`080007F8`-`08000803` writes `0800763C` for kinds 2EH/2FH). Not read
yet: what the statement reader does with a kind-3FH word, which is where the next statement is passed over
without messages. Nothing built.

## B28 - An operator with no one-operand form at the start of a statement: ours said ILLEGAL DATA TYPE before reading the operand (FIXED 2026-12-13)

Found in B23's probe QP81 (`tests/oracle100-fe`): "+ x1" as a statement, x1 not declared, is ILLEGAL SYNTAX "X1" on
PLANC-100 F; ours gave ILLEGAL DATA TYPE "+". Not of macros and not of F only: PLANC-500 G does the same.
Measured (probes `tests/oracle/dcl` K4P134-K4P148, the same sources in `tests/oracle100-fe`; G and F give the same
messages for every one): "+ x", "- x", "+ x =: n", "+ x + y", "-- x", "+ (x)", "* x", "* n ** x", "+ n * x", "><" x
give ILLEGAL SYNTAX "X"; "+ n" and "+ n + x" ILLEGAL DATA TYPE "+", "** n * x" ILLEGAL DATA TYPE "**"; at the outer
level of a module "+ x" is MISPLACED STATEMENT "+" then ILLEGAL SYNTAX "X" (K4P142).
Read in PLANC-500 G (`nd500/planc-500-g00.asm`) and followed with nd500x traces (`TRACEF`) of K4P134 and K4P136: the
general operand reads the operator's operand through `0800FC5B` (call `0800E89D`, error exit `0800E8A5` to the
catcher `0800E41E`); `0800FC5B` takes the strength from bits 26-29 of the word at +24 of the operator's entry
(`0800FC90`) and passes it through `0800FE10` to the expression reader `0800E416` (`0800FE4D`). An unknown name there
is the operand-start table's ILLEGAL SYNTAX (raise at `0800F119`, K4P134). Only after a normal return does `0800E8B0`
call the version selection `0800A1BA`, which raises ILLEGAL DATA TYPE "<operator>" (`0800A73F`, K4P136).
Built (`src/planc/fe/parse.c` `parse_operand_op`): the operand is read at the operator's strength + 1 (the rule NOT
and ABS already had, K4P56-K4P61), and ILLEGAL DATA TYPE comes only when that read gave no error. The same in an IF list (K4P149, K4P150), in brackets inside an expression (K4P151, K4P152) and with more words on the line (K4P153), equal on G and F. K4P134-K4P153 are in
both MANIFESTs, QP81 in the F MANIFEST.
**Read in PLANC-100 F 2026-12-13** (`nd100/PLANC-100-F00.PROG`; nd100x `--shell -t` instruction traces of K4P134 and
K4P136; code address a = file word a+100H, data word d = file word 10100H+d): F reads the operand first, as G does.
The expression statement `5B72` calls the operator reader `6250` (`5BB1`); for an operator it calls the operand reader
`6BBA` (`63BD`), which reaches `6250` again through `6C93` (`6CA7`) for the operand itself, and only after a normal
return the version selection `43B3` (`63C1`). An unknown name there (K4P134) takes the kind-1 branch of `6250`'s jump
(`6276`-`6278`) to `6718`-`671F`: code 0DH, text data `1C7F` "ILLEGAL SYNTAX", raised through `2025`; `43B3` is never
called. In `43B3` (K4P136) the loop `44EC`-`460C` walks the operator's version list (next link at word +17 of a node,
`4609`); at the end of the list with no version taken (`460D`-`460E`, word B-170 = 0) it raises code 10H with text
data `1C76` "ILLEGAL DATA TYPE" (`4614`-`4617`, the pointer word `4640` is the one of the 16 that is used) through
`2025` (`461A`). The strength F passes to the operand is not read; F's answers are measured equal to ours on all 20
probes.

## K2-1 - `$` goes on with a run of operator characters in the real compiler - closed 2026-12-11

The real scanner takes `$` (class 9) as a character that goes on with a run, so `+$` is ONE
token (`08000F3B`-`08000F87`: the run loop goes on while the class is 3 or 9, `08000F6A`-`08000F70`).
The text cut at the `$` in `LEX77` is the compiler's own: its message text writer (`080039A8`)
writes a line end for every `$` and goes on, so ILLEGAL SYNTAX "+$" comes out as `"+` and a second
line `"` (seen in the compile log and in the listing file; the `.diag` capture keeps the first
line). Measured again with `LEX136` to `LEX140` (`+$+`, `+$X`, `+$` at the line end, `+$$$`, `<$`).

Built in `src/planc/fe/lexer.c`: `is_run_char` takes `$`, and the macro body mode of the real compiler
(flag `08008F6C`, set at `0800C302`, cleared at `0800321D`): between `$MACRO` and `$ENDMACRO` a `"`
at the start of a token is a token of its own (`08000E4D`), so `"p1""p2"&` and a next line
`$ENDMACRO` do not join into one run (unit test `macro.text_is_joined`, probe MAC20).
`src/planc/fe/macros.inc`: in a body `$` keeps a run open and starts none. `tests/unit/test_diag_text.c`
compares our text up to its first `$`, as the real writer prints its first line. `LEX77` is out of
`tests/oracle/TEXT-OPEN` (now empty); `LEX136` to `LEX140` are in the MANIFEST; all match.

## K2-2 - What follows a dot after a number (`7B. =: a`) - closed 2026-10-18

The number ends at the B, `.` is its own token (probe `LEX78`), and a `.` behind a number
that is followed by something that is no name is the record dot with nothing to select:
ILLEGAL SYNTAX at that token, nothing else (parse.c, primary).

## K2-3 - The warning OUT OF RANGE after a keyword that is declared (probes LEX89, LEX95, ENX01-ENX06) - closed 2026-10-18

A data-element named ENUMERATION (or its first ten characters) gets, after the warning for the
taken name, the check the base type of an enumeration gets: INTEGER and a range that is not
small give OUT OF RANGE, BOOLEAN and REAL give ILLEGAL DATA TYPE "<type>", a small range
gives nothing. Built in parse_declaration. Why the check runs for this word is read as: the
declaration overwrites the type field of the ENUMERATION entry (BUGS.md B2); not read in
the asm.

## Found by the comment audit of 2026-10-12 (A numbers)

The audit read every source file and listed code that no entry, measurement or manual line
stands behind. The full list, with file and function for each, is section 8 of
the audit file (removed 2026-12-12; last in commit e33604e9). The entries here are the ones where our program does
something else than the real compiler, or gives a wrong result without saying so.

The front-end entries were worked through on 2026-10-12, each measured on the real compilers
first (`docs/measurements/commands-2026-10-12.md`, `frontend-2026-10-12.md`,
`constants-2026-10-12.md`). Closed and taken out: A4, A5, A7, A8, A12. Rewritten to what is
still open: A1, A2, A3, A6, A14, A15, A16, A17 (the last one measured, not built). A9, A10
and A11 were not touched.

### A1 - The inline assembler is built for the measured forms only (ND-500 2026-10-14, ND-100 2026-10-18)

**Built 2026-10-18 for the ND-100** (`src/planc/fe/asm100.inc`, `src/planc/be-nd100/emit100_asm.inc`; the
measurements, every rule and its probes: `docs/measurements/inline-asm100-2026-10-18.md`). A `$*` line of
MAC instructions is taken for: the 23 memory reference words (STZ STA STT STX STD LDD STF LDF MIN LDA LDT
LDX ADD SUB AND ORA FAD FSB FMU FDV MPY JMP JPL) with `I`, `,X`, `,B`, `*`, a name or an octal number; the
8 constant words (SAA to AAB); COPY SWAP RADD RSUB RAND REXO RORA with every pair `Sr Dr`; EXIT IOF ION POF
PON LBYT SBYT; RDIV and RMPY with ST or SD. A name is a one-word INTEGER data-element of the module (the
word of the list of address words the ordinary statements use), a local or a parameter (`,B d`). Several
instructions on a line, empty ones, `%` comments, case. The messages `ILL. REFERENCE(S)` (CH17),
`ILL. CHARACTER` and `ILL. INSTRUCTION/EXPRESSION`, one per line, the first mistake. Behind the line the
compiler forgets A, T, X, the STZ memory and the pair A,D, as the real one does. The gate: `e2e_nd100` (107
started programs and 77 objects that are not started, all the real object; started programs also the real
`:PROG` and the same output), 63 probes in `tests/oracle100-fe/MANIFEST`.

**Still open on the ND-100, each refused by name** ("an inline assembly instruction of a form that was not
measured", or the back end's own text), nothing dropped:
- **Built 2026-12-18** (section 7 of `docs/measurements/inline-asm100-2026-10-18.md`; 159 probes IM, IQ,
  IS, IT, IW, IN, IO are the real object in `e2e_nd100`): the words that add their operands - the
  conditional jumps JAP to JXN with a number, EXR, SKP, SHA, SHD, SHT, SAD, RINC, RDCR, RCLR, the bit
  instructions, IOX, MON, WAIT, TRA, TRR, MST, MCL, LRB, SRB, INIT, NLZ, DNZ, IRR, IRW, numbers behind EXIT,
  IOF and the like, COPY with one operand and the flag words CLD, CM1, CM2, AD1, the symbols of SKP, the
  shifts (ZIN, `SHR n`) and TRA/MST; sums of numbers behind SAA and LDA (`5 6`, `5+1`, `5-1`); a name with
  a sign and a number (`n+2`, `n*2`, `5 + n`: the number dropped, `real-compiler-faults.md` 1.27).
- **Built 2026-12-23** (B42; commit 99fd078fa): a PLANC name behind a conditional jump (IR01; with I or ,X on
  the name and `,B` behind a jump the real error, IR02, AXTL, AXTM); `*` between numbers (IN26); a CONSTANT
  as operand (IE10); INTEGER1, INTEGER2, INTEGER4, BOOLEAN and REAL module data (IE08, IE09); flags and `*`
  on a local or a parameter (IX01 to IX04, AXT1); `JPL` behind a PLANC name (JA25, IZ23); a negative number
  behind a word that adds (AXS6).
  (`,B` behind a data-element of the module was built earlier: the `I` word with the B bit added and the same
  distance from P, IO27 045417B, written `lda i ,b Lp-.`; IO25, IO27, IO38 to IO40, IZ01 to IZ22 equal the real
  objects.)
- still open, refused by name: `RETURN` (IM138, IQ138), `SAA 5,` (IN30) and `LDA main` (IO24), all in B42;
  a symbol behind a word it was not measured with (`COPY SA DA ZIN`, AXSA); a number above 1000B (IOX
  3777B) behind these words; an expression of other forms (`*+5`, `n 5`); `ADD k` with k out of range, a
  constant with flags, a negative number next to other operands or beyond 201B, a jump behind a local
  (B42); a record or an array (IE07);
- a `$*` with nothing behind it, not even a blank: the real compiler takes the NEXT line as its text
  (JB04, JB06; `real-compiler-faults.md` 2.14);
- a number in place of the instruction name (the manual allows it, not measured);
- `COPY X` with a bare register letter is `ILL. REFERENCE(S)` on the real compiler (IW14, first message of
  the line); ours refuses the one-operand COPY;
- the order of two mistakes inside ONE instruction is not measured (`LDA zz,Y`, `LDA 8,Y`): ours reports the
  one met first from the left;
- a `$*` line outside a routine: PLANC-100 F gives `MISPLACED STATEMENT ""` and then still reads the line
  (`ILL. REFERENCE(S)` for `W1 := n`, tests/oracle100-fe FASM2, FASM5); ours gives neither. The two probes
  are not in that folder's MANIFEST for this reason;
- the host (the ND-500 paragraph below).

**Built 2026-10-14 and 2026-10-19** for PLANC-500 G's measured forms (`src/planc/fe/asm500.inc`; every rule and
probe: `docs/measurements/inline-asm500-2026-10-19.md`): `Wn`, `Hn`, `BYn` with `:=`, `=:`, `+`, `-`, `*`, `/`,
`AND`, `OR`, `XOR` and a data-element, a decimal or `B` octal number (also `-n`, two numbers with `+` or `*`)
or a word register; `W` with `STZ INCR TEST MOVE ADD2 COMP2 SHA`; `GO label` and `IF cond GO label` (cond `=
>< > < >= <= >>`, the label declared with `LABEL`); empty instructions, lower case; the messages
`ILLEGAL REFERENCE(S)`, `OPERATION   UPON WRONG DATA TYPE` and `ILLEGAL GO DESTINATION`. The parser keeps the
instruction as a text with its data-elements bound (`parse_asm500`), the ND-500 back end writes it and forgets
what the registers held (`IRS_ASM` format 500, `regs.inc`) - the real compiler also loads `loc` again behind
the line (ASM3: `W1 =: B.34B; W1 := B.34B; RET`). 43 probes are the real objects and domains (`bytes_nd500`,
`domains_nd500`, `e2e_nd500`); the tutorial program `ch16/T1605` passes.

**Built 2026-10-21 for the ND-500, second round** (`src/planc/fe/asm500_words.inc`, `asm500_expr.inc`,
`src/planc/be-nd500/jumps_forms.inc`; every rule and probe: `docs/measurements/inline-asm500-2026-10-21.md`): the message
`OPERATION   NOT RECOGNIZED` for a first word that is in none of the real assembler's tables, a type letter followed
by a word it does not take, a register number outside 1 to 4, a register followed by a word it does not take, and the
special registers with a wrong operator (ASM4, ASM14, ASM21, ASM49 to ASM51, ASM57, ASM60, `ASN01` to `ASN23`,
tutorial T2007, T2016; checked on 5749 battery lines, 0 wrong claims); number expressions of an operand (`+ - * /`,
parentheses, one sign, decimal, `B`, `D` and `H` numbers, 32 bits, with the messages ILLEGAL EXPRESSION, BAD
OPERAND, BAD NUMBER, ATTEMPT TO DIVIDE BY ZERO, ILLEGAL REFERENCE(S) and OPERATION   UPON WRONG DATA TYPE for
names; `ASE01` to `ASE57`); a bare `$*` takes the next line (ASM13, `ASB01` to `ASB08`); the instructions without
operands (`RET RETK RETB RETBK RETD RETT NOOP SETK CLRK SOLO TUTTI BP PCC DCC DMON PMON DMOF PMOF CPGU CWIP PCTSB
DCTSB`, `ASZ01` to `ASZ25`, ASM32 is the same as `ASZ25`); every other typed word and register word with its
operands (names, numbers, registers of the letter of the instruction; `MISSING OPERAND(S)` and `TOO MANY
OPERANDS` from the count of the word; `ASW01` to `ASW101`, `ASO01` to `ASO26`; 1021 patterns equal to the real
object). The lengths for the jump pass are made from nd500-as by `tools/oracle/gen-lengths.py`. Also `IF cond GO
label` with the conditions `Z -Z S -S K -K >>= C << -C <<=`, `IF K RET`, `GO` or `IF = GO` without a label
(`MISSING OPERAND(S)`) and `NOT RECOGNIZED` for the other `IF` forms (`ASJ01` to `ASJ22`, `ASJ24`).

**Still open on the ND-500, each refused by name** ("an inline assembly instruction of a form that was not
measured", or the text of the back end):
- the string words `SMVTR SMVTU SCOTR SCOPT SSCAN SSPAN` and `BLADDR RLADDR` with an operand that is a
  record inside a longer operand (`g+1`, a component): not measured. (Built 2026-12-12, second round,
  `docs/measurements/inline-asm500-2026-10-21.md` 5f: an element in any place is SYNTAX ERROR IN GENERAL
  OPERAND, ASP87; a record alone - of the module, a local, a parameter - is taken with no message and
  its address or frame place written, in these words and in `W1 := g`, `W MOVE`, `W STZ`, `W1 LADDR`,
  `F1 := g`, `D1 =: g`, `TOS =: g`, `W PLCCN`, ASP88, ASP91, ASP92, equal byte for byte, `src/planc/fe/lower.c`
  lower_asm_statement; NOT in MATCH: the real link did not run, see ASP86 below.) (Built 2026-12-12: a number of
  any size in any place of these words, one byte from -32 to 31, CD and one byte to 127, CE and two
  bytes to 16 bits, CF and four beyond, probes `tests/oracle/pre/ASP83` (written place) and `ASP84`
  (read places), in MATCH; a type letter other than BY on a string word is OPERATION NOT RECOGNIZED on
  PLANC-500 G and in ours, ASP85; `docs/measurements/inline-asm500-2026-10-21.md` 5e.) (Built 2026-12-11: a number outside -128 to 127
  there, `BY SMVTR n,n,500` ... `BY SCOPT n,n,500,n`, 70000, -200, `W H BY F D BLADDR` and `RLADDR` with
  500, 70000, -40000, probe `tests/oracle/pre/ASP71`, in MATCH: three bytes, five beyond 16 bits, as for
  the other words. nd500-as refuses a constant in that place (`Operand 3 - invalid type`, `Operand 1 -
  invalid type`), so the back end writes the whole instruction as bytes, `src/planc/be-nd500/emit.c`
  raw_long_written_line; the opcodes are the ones nd500-as writes for the word, `F BLADDR` = `W BLADDR`
  FD 63, `F RLADDR` = `W RLADDR` BE, the same in the real object.) (Built 2026-12-11: `CLEBI SETBI`
  with W H BY, `BY TSET`, every conversion `BYCONV HCONV WCONV FCONV DCONV BYCONR HCONR WCONR FCONR` with
  each letter PLANC-500 G takes, probes ASP69, ASP70; `PUTBI PUTBF PHYLADR CHAIN MUL4 DIV4 UMUL UDIV REM`
  and `F CLEBI` with a type letter are OPERATION NOT RECOGNIZED on PLANC-500 G, the same in ours.) (Built 2026-12-10: after `Wn Hn BYn Fn Dn =:`
  and in the places those 18 words write to, every letter, two bytes to -128 and 127, three to 16 bits, five
  beyond, whatever the type letter; ours writes the size into the text, `$500:h`, since nd500-as sizes an
  unmarked constant by the type; ASP57, ASP59, ASP65 to ASP67, `docs/measurements/inline-asm500-2026-10-21.md`
  5d. Built 2026-12-03: a number from -32 to 31 there, `W1 =: 5`, `W STZ 6`, `W MOVE n,5`, ASM53,
  ASP11, ASP14, the real object byte for byte and the same output; it needs nd500-as from pcc-nd500 commit
  40aba44, which assembles it with a warning, an older nd500-as stops on it; `real-compiler-faults.md` 1.29, 1.47.)
- `LOOP`, `LOOPI` and `LOOPD` with operands other than data-elements and a label (built: `W LOOPI` and
  `W LOOPD`, ASL01 and ASL02, 2026-11-28; built 2026-11-29: `W LOOP n,k,m,lab` with count, step and limit,
  ASP01, and `LOOPI` and `LOOPD` of H, BY, F and D on data-elements of that type, INTEGER2, INTEGER1, REAL,
  REAL8, ASP02 to ASP05; all in MATCH and `e2e_nd500`, the real object and the same output; the opcodes
  from nd500-as, `src/planc/be-nd500/jumps.c` loop_forms. `LOOP` of H, BY, F and D built 2026-12-04,
  ASP27 (two bytes of opcode each, as W). The long jump back of an F or D loop and of `LOOP` built 2026-12-04, ASP28 (F LOOPI, D LOOPD, W LOOP, F LOOP over 24 statements). Built 2026-12-04/05: `W LOOPI` and `W LOOPD` with a
  number as the limit or a W register as the counter, ASP38; a BYTES alone as counter or limit, ASP42; a data-element
  of another size or type in a loop of any letter (INTEGER, REAL, REAL8, INTEGER2, INTEGER1, BOOLEAN), ASP43 to
  ASP47. Built 2026-12-10: a register of the loop's letter in every place, every letter; a number from -32 to
  31 as the counter or limit of LOOPI/LOOPD and as the step or limit of LOOP, every letter; 100 as the limit of
  a W H F D loop, the counter of W LOOPI and the step of W LOOP; ASP52 to ASP56, ASP59, ASP68. Built
  2026-12-11, probes ASP72 and ASP73 in MATCH: any number as the counter and the limit of LOOPI and LOOPD,
  every letter; as the count of LOOP for W and H; as the step of LOOP for W H BY F; as the limit of LOOP,
  every letter - one byte from -32 to 31, two to -128 and 127, three to 16 bits, five beyond, whatever the
  letter (`src/planc/fe/asm500.inc`, the loop part). Built 2026-12-12, probe ASP86: its real object
  `tests/bytes/golden/ASP86.NRF` was equal to ours byte for byte (bytes_nd500 with ASP86 in MATCH), but
  the real link did not run - ND Linker B01 stopped before its banner for every probe that day, ASP71
  too. Later on 2026-12-12 the linker linked again (first seen with ASP108): ASP86, ASP88, ASP91 to ASP94
  are now in MATCH and tests/ndlink/whole with their real domains: any number as the count of BY F D LOOP and as the step of D LOOP, the same sizes; so every place
  of LOOP, LOOPI and LOOPD takes any number); `IF ST GO` and `IF -ST GO` (the real compiler
  answers ILLEGAL DATA REFERENCE, ASJ23; nd500-as does not know them); the operators on F and D registers beyond
  what was measured (built 2026-11-30: `F1 := q`, `F1 + s`, `F1 =: t`, `F2 * q`, `F2 - q`, `F2 / s`,
  `F3 := F2`, `F3 + F2` on REAL, and the same with D on REAL8, probes ASP12 and ASP13, the real object, in
  MATCH and `e2e_nd500`, `src/planc/fe/asm500.inc` a5_float_form; a number with `:= + - * /` built 2026-12-04, ASP18 and ASP19 (one byte for -32 to 31, two for 40 and 100), a register of the same letter with `* - / =:` built 2026-12-04, ASP20, a number from -32 to 31 after `=:` built 2026-12-04, ASP21, a register of another letter after any operator gives WRONG REGISTER TYPE as the real compiler does, ASP22 and ASP23, any number after `=:` built 2026-12-04, ASP24 (two bytes for 40 and -100), AND OR XOR on F and D is OPERATION NOT RECOGNIZED as on the real compiler, ASP25; a data-element of another type (INTEGER, INTEGER2, INTEGER1, BOOLEAN, REAL after D, REAL8 after F) with each of the six operators, its address, built 2026-12-10, ASP58, ASP59, ASP68; a data-element named `R` alone as the operand is
  `SYNTAX ERROR IN GENERAL OPERAND` whatever its type and the word (the real compiler reads it as the
  register R), built 2026-12-12, ASP06, ASP07, ASP89, ASP90, ASP95, ASP96, all in tests/oracle/MANIFEST,
  `real-compiler-faults.md` 2.45; built 2026-12-12: `R` alone with no data-element R is the same message,
  ASP97; `R` or `B` at the start of an operand with `+ - *` glued behind is SYNTAX ERROR IN GENERAL
  OPERAND, further in with the end or `)` behind and no name before it ILLEGAL EXPRESSION, ASP98; built
  2026-12-12, ASP111: at the start with `/` or a blank behind SYNTAX ERROR IN GENERAL OPERAND, further in
  with a name before it and the end behind, or `+` behind and no name before, ILLEGAL EXPRESSION; built
  2026-12-12, ASP119: R or B further in with more text behind it, with or without a name before it, is
  ILLEGAL EXPRESSION too, so R or B anywhere but at the start is that message); (built 2026-12-12, ASP129,
  the real object and the same output: `$* GO lab` and `$* ... IF Z GO lab` to a label that an ordinary
  `GO` also reaches);
- the words that nd500-as does not know or the jump pass has no length for: `POLY` in the forms not
  measured (built 2026-12-11, `emit.c` raw_long_written_line, bytes read from the real objects ASP80 and
  ASP82, not from the listing, which loses step behind POLY, `real-compiler-faults.md`: Fn FC E0+(n-1), Dn
  FC E4+(n-1), then each operand as written, as for the 1987 words; two to eight operands; INTEGER, REAL
  and REAL8 data-elements of the module, locals and a parameter in every place; a register of the letter
  of the instruction in places 1, 3, 4, 5 and 8; numbers of every size in places 1 to 4 and 6 to 8;
  WRONG REGISTER TYPE for any register in place 2 (ASP76) and a W register in place 3 or 4 (ASP81); one
  operand MISSING OPERAND(S); built 2026-12-12, ASP105, ASP107: a register of the letter in place 6 and 7,
  a number in place 5, INTEGER2, INTEGER1 and BOOLEAN data-elements, the real object; a D register in
  place 1 or 3 of an F POLY is WRONG REGISTER TYPE). Built 2026-12-12 (probes ASP109 to
  ASP115, `docs/measurements/inline-asm500-2026-10-21.md` 5h): nine operands with up to eight
  data-elements, a register of the letter or a number in place 9 (ASP109, the real object; the IR
  statement holds nine data-elements, `ir.h` IR_ASM_MORE); a register of another letter in any place is
  WRONG REGISTER TYPE (ASP110); a BYTES, a record or a whole array of the module, its address (ASP115, the
  real object); an element SYNTAX ERROR IN GENERAL OPERAND (ASP110). Built 2026-12-12
  (probes ASP117, ASP118, ASP122, the real object, `docs/measurements/inline-asm500-2026-10-21.md` 5i): ten
  to forty operands, each written in order; a local BYTES, record or array of one dimension, the place in
  the frame of its first byte. Built 2026-12-12 (ASP128, the real object): a record parameter in every
  place, its slot in the frame. Still refused by name: more than forty operands (not measured); the 1987 words and `REXT WEXT AREMB AMODB` with an element are
  SYNTAX ERROR IN GENERAL OPERAND (built 2026-12-12, ASP103), with a record its address (built 2026-12-12,
  ASP104, the real object). Built 2026-12-12 (ASP126, ASP136): every register letter in every place of the
  1987 words - W taken everywhere but places 1 and 2 of SSMOV, BY taken only there, H F D always WRONG
  REGISTER TYPE (`asm500.inc` a5_1987_register); `AREMB AMODB` after H or BY with one W register in either
  place is WRONG REGISTER TYPE, as with two (ASP76). Built 2026-12-11 (`emit.c` raw_long_written_line, all as
  bytes): the 1987 words `W PLCCN` FF FD, `W NCPLC` FF FE, `BY WHOLE` FE 9D, `BY RHOLE` FE 9E, `BY MHOLE`
  FE 9F, `BY SSMOV` FE 77 with data-elements of the module (ASP51), locals, a parameter, W registers and
  numbers of every size in every place (ASP74: one byte from -32 to 31, CD and one byte to -128 and 127, CE
  and two to 16 bits, CF and four beyond); the register places PLANC-500 G takes (ASP79; `asm500.inc`
  a5_1987_register): W in every place of PLCCN and WHOLE, in place 2 of NCPLC, place 3 of RHOLE and SSMOV,
  place 1 of MHOLE, BY in places 1 and 2 of SSMOV; WRONG REGISTER TYPE for a BY register in WHOLE (every
  place), RHOLE place 3, MHOLE place 1, SSMOV place 3, and a W register in SSMOV places 1 and 2 (ASP74,
  ASP76, ASP78, the real compiler's messages). `W1..W4 REXT` FF E8..EB, `WEXT` FF EC..EF, `AREMB` W FF
  B8..BB, H FF B4..B7, BY FF B0..B3, `AMODB` W FF C4..C7, H FF C0..C3, BY FF BC..BF, with data-elements of
  the module, locals, a parameter, registers of their letter and numbers (ASP75, ASP77, every register);
  each in MATCH, the real object byte for byte. And the special registers (`L := x`, `TOS =: x`, `CAD := x` ...: the real compiler takes
  them; built 2026-12-03: `TOS =: n`, `L =: m`, `B =: k`, `R =: j` into an INTEGER data-element, ASP15, and `HL LL ST1 THA CAD
  OTE1 OTE2 =: name`, ASP16, and the same eleven with `:= name`, ASP17 (2026-12-04; `R :=` has a one-byte opcode), and `CED CES CAS PS P MTE1 MTE2 CTE1 CTE2 TEMM1 TEMM2 =: name`, ASP26 (2026-12-04; the program then stops with "illegal instruction" on nd500x, not known on a real ND-500), the real object byte for byte (a data-element named B there is SYNTAX ERROR IN
  GENERAL OPERAND in the real compiler, built 2026-12-04, ASP31); built 2026-12-04: `LL := 5`, `LL =: W1`,
  `LL := W1`, `TOS =: 3`, ASP34; a W register or a number from -32 to 31 with every special register, ASP35, ASP36;
  a number of any size, ASP37; built 2026-12-10: a data-element of any type (REAL, REAL8, INTEGER2, INTEGER1,
  BOOLEAN) with every special register, its address, ASP61, ASP62, and a register of another letter than W is
  WRONG REGISTER TYPE as on the real compiler, ASP60, ASP63, ASP64; the real ND-500 Assembler 2.15 does not know WHOLE PLCCN NCPLC MHOLE SSMOV either
  (`docs/measurements/asm500-unknown-words-2026-12-05.md`; the 1987 words: P33); the rest is not built; measured 2026-11-29, ASP08: `TOS =: n`, `L =: m`, `B =: k`, `R =: j` compile,
  `W1 := TOS` is ILLEGAL REFERENCE(S), ours gives the same message); `ENTD`, `ENTS`, `CALL` ... (words of one name with operands):
  the forms the real compiler takes are still refused by name; their messages are BUILT 2026-12-12
  (`asm500.inc` a5_plain_form, probes ASP133 and ASP138 in tests/oracle/MANIFEST): one operand taken by RPHS
  WPHS JUMPS SVERS SCPUNO JUMPG ENTS ENTF ENTB SETE CLTE (two: TOO MANY OPERANDS); two taken by SREGBL LREGBL
  SCNTXT CALLG ENTSN ENTFN ENTT FREEB PSHIFT PSHIFTR PCOMP PPACK PPACKR PUPACK PUPACKR, two or three by CALL
  (one: MISSING OPERAND(S)); three by LCNTXT INIT ENTM PADD PADDR PSUB PSUBR PMPY PMPYR (four: TOO MANY,
  measured for LCNTXT INIT ENTM PADD PMPY); ENTD takes none, TOO MANY OPERANDS with one or two; with none every
  word but ENTD is MISSING OPERAND(S). Each operand is looked at before it is counted: `ENTD zz` ILLEGAL
  REFERENCE(S), `RPHS 8B,n` BAD NUMBER (ASP138). Not built: the bytes of the taken forms. Probe
  `tests/oracle/pre/ASP139` (every taken form of ASP133) compiles, links and runs on the real tool chain (no
  message, prints `ok`); its listing shows CALL's operand written without the operand byte and `ENTF 5` as
  four bytes, so each word needs its bytes read from the real object (`ndlink --dump-nrf`) before it is built.
  Not measured, refused: three operands of the two-operand words but CALL, four of CALL, a register, label or
  empty operand, a mistake in an operand beyond the count;
- a record operand of the words not in ASP88, ASP91, ASP92, ASP104 (built 2026-12-12: a record alone in
  those words, the address of a record of the module, the frame place of a local record or a record
  parameter, `docs/measurements/inline-asm500-2026-10-21.md` 5f; a record inside a longer operand is
  OPERATION UPON WRONG DATA TYPE, `g.x` BAD OPERAND, `(g)` and `+g` the address, ASP99, ASP100, 5g); typed words
  with data-elements of other sizes than measured (built 2026-12-12: an H word - STZ INCR DECR TEST MOVE
  ADD2 SUB2 COMP2 ADD3 - with INTEGER2 data-elements in every place, an H register with an INTEGER or
  INTEGER1 and a BY register with an INTEGER2 after `:= =: + - * /`, ASP93, ASP94; BY STZ INCR TEST MOVE
  ADD2 COMP2, BY1 LADDR, H STZ INCR MOVE ADD2, W STZ INCR MOVE ADD2 COMP2 with INTEGER, INTEGER2 or
  INTEGER1 of any size, ASP101; built 2026-12-12: H DECR TEST SUB2 COMP2 ADD3, BY DECR SUB2 ADD3, W DECR
  TEST SUB2 ADD3, W1 LADDR, H1 LADDR with data-elements of other sizes, ASP113; all in MATCH; built
  2026-12-12, ASP121: the F and D words STZ INCR DECR TEST SET1 MOVE ADD2 SUB2 COMP2 MUL2 DIV2 SWAP ADD3
  SUB3 MUL3 DIV3 and LADDR after every register with a REAL, REAL8, INTEGER, INTEGER2, INTEGER1 or BOOLEAN,
  the address, in MATCH; built 2026-12-12, ASP123 to ASP125, ASP127, ASP134, ASP137: every typed word but
  the loops after W, H, BY, F and D - SMOVE SMOVN BMOVE and the conversions too - and every register word
  and operator after W1 to D4, with a REAL, REAL8, INTEGER, INTEGER2, INTEGER1 or BOOLEAN in every place,
  the address, no message (1788 lines); F and D LIND and CIND, which nd500-as refuses, written as bytes FF
  D0/D4/D8/DC + register - 1 (`emit.c` raw_long_written_line), a register of another letter WRONG
  REGISTER TYPE (ASP135); all in MATCH); a special register
  with an array: an INTEGER ARRAY of the module with low bound 0, the address of element 0, built
  2026-12-12, ASP102 (a BYTES there was built before); built
  2026-12-12, ASP112: an array of the module of any type and low bound, the address of element 0; a
  local INTEGER ARRAY, its place in the frame; built 2026-12-12, ASP120: a local array of any type and
  low bound, its place in the frame (first element), in MATCH. An element of an array or a BYTES (`W1 := a(2)`, `BY1 := txt(1)`)
  is SYNTAX ERROR IN GENERAL OPERAND, as on the real compiler, built 2026-12-04, ASP09, ASP29. A BYTES alone is
  built 2026-12-04: of the module, its address, ASP30, ASP39; local, the place in the frame of its first byte for
  any lowest index, ASP39, ASP40; after an F or D register, ASP41; in a loop, ASP42; (`%` comments are built: ASC01, ASC02, real-compiler-faults.md 2.44).
  Strings and quotes, registers inside a number expression, two mistakes in one operand: BUILT 2026-12-12
  (`asm500_expr.inc`, probes ASP130 to ASP132 and ASP138 in tests/oracle/MANIFEST, every line the real
  message; `docs/measurements/inline-asm500-2026-10-21.md` 5j and 5k). Strings (ASP130, 30 lines): a quote
  where an operand should stand is ILLEGAL EXPRESSION, whatever follows (`'A' % c`, `'A;B'`, `-'A'`, `F1 :=
  'A'`); behind a name BAD OPERAND (`n'`, `n"`), behind a number `'` BAD NUMBER and `"` BAD OPERAND. Registers
  (ASP131, 104 lines): a register at the start of an operand with more behind it is BAD OPERAND for the
  letter of the instruction and WRONG REGISTER TYPE for another letter; anywhere else (`1+W2`, `(W2)`, `-W2`,
  `n+F2`) ILLEGAL EXPRESSION; TOS, L and ST1 in an expression are ILLEGAL REFERENCE(S) everywhere. Two mistakes
  (ASP132, 60 lines): the first one met from the left wins, where arithmetic on a name counts when the
  operator is worked out - `n+8B` BAD NUMBER but `n+m+8B`, `n+1x`, `n*2 3`, `(n+1` OPERATION UPON WRONG DATA
  TYPE; `n+zz`, `n*zz` ILLEGAL REFERENCE(S); `n+(1`, `n+` ILLEGAL EXPRESSION; `n+1/0` ATTEMPT TO DIVIDE BY ZERO;
  and a register of the wrong letter in operand 1 comes before any mistake in operand 2 (`H MOVE W1,zz`, `H
  MOVE W1,8B` WRONG REGISTER TYPE, now ours too: a typed word checks the letter of a register as each operand
  is met). ASP138 (75 lines): a letter glued to a number - A C E F BAD NUMBER, G Q Z ILLEGAL REFERENCE(S),
  X ends the number (BAD OPERAND); `'` behind `)` or a blank BAD OPERAND, glued to a number BAD NUMBER even
  after `n+`; a register at the start with more behind after every operator, in STZ MOVE ADD3, after H BY F
  D and after the special registers (W is their letter). Still refused by name: the other letters glued to a
  number, a quote before any operand, a word behind a blank after worked-out arithmetic, a register with
  more behind in POLY, the 1987 words, the loops, the string words and the conversions; a blank inside a word where the real compiler takes it (`IFKGO`, `real-compiler-faults.md` 1.48; built:
  `W 1 := n` is W1, ASP33; `F 1`, `D 2`, `BY 1`, `H 1` are the register, ASP48, ASP49; `W1 : = n`, `W1 = : m`,
  `L L`, `H L` are OPERATION NOT RECOGNIZED, ASP32, ASP48; built 2026-12-12: a blank inside a word,
  inside `BY` or inside `TOS` is OPERATION NOT RECOGNIZED, ASP106; `W 1 LADDR`, `W 2 REXT`, `W 1 AREMB`,
  `H 2 AMODB`, `W 3 WEXT` and `W1 :=n` are taken, ASP108, the real object; built 2026-12-12: blanks
  around commas, inside brackets, before and after the instruction and around operators between numbers
  are taken, ASP116, the real object; `n + 1` and `- n` OPERATION UPON WRONG DATA TYPE, ASP114); the order of two mistakes in ONE instruction is measured only for the count
  and the operands (`W STZ zz,m`);
- a `$*` at the very end of the source with nothing behind it (not measured);
- the host, part of it: since 2026-11-29 the host carries out the instructions the ND-500 back end writes
  for a `$*` line on copies of W1 to W4 (`gen_asm` in `src/planc/be-c/emit_c.c`, `planc_aw` and `planc_ac` in
  `src/planc/runtime/planc_core.c`; owner Q12, PLAN A18): `Wn` with `:=`, `=:`, `+`, `-`, `*`, `/`, `MOD`, `AND`, `OR`,
  `XOR`; `W STZ`, `W INCR`, `W MOVE`, `W ADD2`, `W SHA`, `W COMP2`, `W TEST`, `IF > GO`, `GO`, with the same
  runtime routines the compiled PLANC code uses. 75 probes of `tests/oracle/pre` (ASM1, ASM3, the ASE and
  ASC rows, ...) and the tutorial programs `ch16/T1605`, `ch20/T2001` to `T2005` and `T2015` print the
  real program's output (`e2e_host`, `tutorial_host`); no probe with a real output prints anything else.
  Still refused by name on the host (158 probes): every other instruction and condition (`H` and `BY`
  registers, the typed words other than those above, LOOPI/LOOPD, the conditions other than `>`, ...);
  a register read that no instruction of the same run of `$*` lines wrote (it holds what the compiled code
  before the line left, which the host does not follow: 3 probes); an IF after no COMP2 or TEST of the
  run; an operand that is no INTEGER word (3 probes).
(The ND-100 and `ILL. REFERENCE(S)` are built since 2026-10-18, see above.)

The entry as it was opened:

No longer silent (2026-10-12): the front end takes a `$*` line inside a routine as the real
compilers do, and the compile fails with `not compiled yet: an inline assembly line ($*)`.
Outside a routine it is the real `MISPLACED STATEMENT ""`. The other commands of the old
entry are settled one by one - refused where they change the object, taken where the object
was measured to stay the same (`docs/measurements/commands-2026-10-12.md`; `command` in
`src/planc/fe/directives.inc`; unit cases `commands.*`).

**Still open:** the assembler itself. The real compilers translate the line (probes ASM1,
ASM3, CH11). What building it needs for each back end is the last section of the
measurement file. Until then a program with `$*` cannot be compiled, and the two messages
for a mistake inside such a line are not given: `OPERATION   NOT RECOGNIZED` (PLANC-500 G,
probe `tests/oracle/pre/ASM4`) and `ILL. REFERENCE(S)` (PLANC-100 F, probe
`tests/oracle100-fe/CH17`). Both probes were kept out of their MANIFEST for that reason (CH17 is in
since 2026-10-18).

### A2 - Packing by bits: built for the ND-500 and the native program; some uses and the ND-100 open

**Rewritten 2026-10-13 (third time).** The layout is built for both machines; the code that
reaches a bit is built for the ND-500 and, since this round, for the native program (the
host back end). Measurements with every probe line: `docs/measurements/packed-2026-10-13.md`
(sections 6, 7, 9, 10, 11).

**Built, ND-500** (`src/planc/be-nd500/packed.inc`, the places `IRX_BITFIELD` and `IRX_BITELEM` of
`src/planc/ir/ir.h`, `src/planc/fe/packed.inc`):
- a component of some bits read as a value and as the target of a plain store, of a record of
  the module, in a routine, behind a pointer and in a record parameter: `Wn GETBF / PUTBF
  word,bit,width`, one bit `GETBI / PUTBI`, the two `W SHA` behind the read of a type that can
  be negative, `BYn := byte; BYn AND mask` for a BOOLEAN component as a condition; an
  enumeration component the same way (probe `PKU07`);
- an element of a `BOOLEAN ARRAY PACKED` / `BITS` read and stored - of the module, declared in
  a routine, a parameter: `BI SET1 / STZ / TEST array(Wn)`, `W BICONV`, `BI WCONV`,
  `BIn := array(Wn)`, `BIn AND / OR / XOR array(Wn)` (OR and XOR measured with `PKU06`);
- the start value of a row of bits of the module and of a record with components of some
  bits (`PKU09`);
- a range with a negative lowest value whose highest value has more binary digits than the
  size of the lowest one: a sign bit is added, as the real compiler does (`PKW03`; A19 has
  the rule and the ranges that stay refused);
- 8, 16 or 32 bits `=` a component that starts on a byte: A18.
- a REAL (a whole pack word from the next byte) and a REAL8 (placed as an array) in a packed record
  (probes `real/RD91`, `RD92`, 2026-11-29; BUGS.md B3). Not on the ND-100: refused, not measured.

**Built, ND-100, 2026-12-10** (`docs/measurements/bit-rows-2026-12-10.md` section 4): an element of a
row of bits with lowest index 0 in a packed record of the module (`tests/oracle100` PKQ1), an element
of a row of two dimensions with lowest indexes 0 (PKQ2) and BYTES `= other` over a row of as many bytes
with lowest index 0 or 1 (PKQ3); all three are the real objects and program files in `e2e_nd100` (PKQ1
since nd100 D53 was closed).

**Built, ND-100, 2026-12-11** (`docs/measurements/bit-rows-2026-12-10.md` section 5): a relation of an
INTEGER4 or REAL data-element and a constant stored into an element of a row (PKQ4, PKQ5); an element of a
row in a packed record with lowest index 0 to 31 (PKQG, PKQF), at the start of the record (PKQC) and in an
imported record (PKQ8 with PKQ9); BYTES `= other` over a row with lowest index 0 or more, as long as the
row or shorter (PKQE). Still refused: a row in a record with lowest index below 0 or above 31, BYTES with
an unused byte in front over a row (PKQA `wh(1:2)`), BYTES over a packed record, BYTES longer than the row.

**Built, the native program** (`src/planc/be-c/packed.inc`, included by `emit_c.c`): the same two
places, each as the same step on the byte array - the pack word read and written as four
bytes, the bit number counted from the bottom of the word, the width, the two shifts by the
runtime's `planc_sha`, the byte and mask of a BOOLEAN component as a condition, an element by
the runtime's `planc_bit` / `planc_bit_put`. Those two took a negative index for an address
far outside the storage until now (`pd(-8)` of probe `PKA03`); `src/planc/runtime/planc_rt.h`,
`planc_bit_byte`, has the rule.

**Proof.** Byte for byte the real compiler's object (`tests/bytes/MATCH`):
`tests/oracle/dcl/PKR01`, `PKR03`, `PKW03`, `tests/oracle/be/PKR07`, `PKA03`, `PKU06`,
`PKU09`. Running with the real output and on `tests/bytes/OPEN` for causes that are not in
the bit code: `PKA02` (C13); `PKR06` (C10) and `PKU07` (C8) became the real object in round fourteen. All ten are in the run-and-compare
lists of `e2e_nd500` and of `e2e_host`. Unit cases for the word, bit number and width of
single components and the byte and bit of single elements, both machines:
`tests/unit/test_layout.c` (`planc_component_get` and `planc_bit_element_get` in
`src/planc/fe/planc.h` are there for them).

**Closed by card R2 (2026-10-13), copied from PLANC-500 G against the manual (`PKU01`, the real
object now):** the value of `++` or `--` on a component of some bits WITHOUT a sign,
when it is used ("++ v.py =: n"). PLANC-500 G hands the uncut register on (`W2 + 1B; W2 PUTBF;
W2 =: n`: n is 8 after 7 where the component holds 0, as `PKU08` below). The value of
`++ x` is the new content of x (RM 6148); until card R2 ours wrote `W2 AND 7B` first. Now ours
writes what the real compiler writes (`docs/be-nd500/byte-differences.md` 27). The component
with a sign is cut by the two `W SHA` in the real code too.
**NOT a written difference, and wrongly said to be one until round fifteen:** `:=:` on a
component (`PKU02`). The real code leaves `n` as it was in `n :=: v.py`, and so does the
manual: the exchange of two places is `i :=: j =: i` (RM 6219). Real, manual and ours print
6 6 6 2. With a component WITH a sign (`PKU12`, round twenty, INTEGER RANGE (-8:7) and
(-1024:1000)) the real code is the same with the two `W SHA` behind the `GETBF`; real and ours print
-5 -5 -5 2 300 300 300 -1 and the object is the real one byte for byte (section 21.6 of
`docs/be-nd500/byte-differences.md`).

**Closed by card R2 (2026-10-13), copied from PLANC-500 G against the manual:** the value of a
store into a component of some bits, when it is used ("m =: v.py =: n"). PLANC-500 G stores the
uncut register on: its program prints 13 for n where the 3-bit component then holds 5, and 300
where it holds 4 (probe `tests/oracle/be/PKU08`, listing 62B to 103B). The manual: the
value is converted, and cut, to the receiving data-element before the store, and the store leaves
the value as it is (RM 6148, 6163). Until card R2 ours cut the register to the
component after the store (`Wn AND mask`, or the two `W SHA` for a component with a sign) and
printed 5 and 4. Now ours writes no cut, on the ND-500 and natively, and prints 13 and 300:
`PKU08` is the real object and the real domain file, and it is in `e2e_nd500` and `e2e_host`
(`docs/be-nd500/byte-differences.md` 27, which also lists the shapes that were not measured).

**Refused by name** (`not compiled yet: ...`), each measured on PLANC-500 G unless said
(section 11 of the measurement file has the real code of each):
- (round thirteen: `++` and `--` on a signed INTEGER1 or INTEGER2 component of a RECORD
  PACKED that starts on a byte is BUILT - GETBF, + 1B, PUTBF, the two `W SHA`; probe `PKI01`,
  `be/BE11`; `docs/be-nd500/byte-differences.md` section 19, item 6. A component that is never negative, a
  local record, a record behind a pointer and a record of under four bytes stop the compile
  by name.)
- (round fifteen, ND-500 only, a record of the module: `++` and `--` on a component of SOME
  BITS (`PKU01`, `packed_incr`), `:=:` on one without a sign (`PKU02`) and with a sign (`PKU12`, round twenty) (`packed_change`), a
  component as a `WRITE` or `READ WRITE` parameter (`PKU04`) and as the control variable of a
  FOR that counts up over a number without sign (`PKU05`) are BUILT; `docs/be-nd500/byte-
  differences.md` section 21.3. `PKU02`, `PKU04`, `PKU05` are the real object; `PKU01` is held
  to ONE place (below). What still stops the compile by name: a FOR variable with a sign
  whose limit is worked out, and every one of them on the ND-100 and in the native program.)
- (round D6/D7, 2026-10-18, probes `be/PKV01` to `PKV32`, all the real object and domain
  and the real run output: `++` and `--` (value used or not), a `WRITE` and a `READ WRITE`
  parameter, and a FOR control variable (up, signed, enumeration, IN REVERSE of each) on a
  component of some bits of a record in the frame, behind a pointer and in an element of an
  array of records with a constant index; `++` and `--` on a component of ONE bit in the
  same four places (`GETBF` / `PUTBF` with width 1). Only for the ND-500. The FOR in an element
  needed the index register shared by the step and the compare (`pin_index` in `ir.h`). In
  the native program these are refused by name: `PKV01` to `PKV06`, `PKV25` to `PKV28` are
  not in `e2e_host`. `PKV33` to `PKV38` (two reads of a component of an element in one
  expression; an element whose index is worked out, as the record of a `++`, a `WRITE`
  parameter or a FOR variable): equal, see BUGS.md PD4.)
- `ADDR` of a component of some bits: PLANC-500 G takes it without a message and gives the
  address of a byte that is not the component's - `IND` of it reads 0 where the component
  holds 3 (`PKU03`). COPIED 2026-12-22 on the ND-500 layout: the first whole byte at or
  behind the component's top bit, as a component of the component's own type
  (`packed_addr_offset`, src/planc/fe/packed.inc; probes PKU03, PKU26, PKU27 equal G's
  objects; docs/real-compiler-faults.md 1.15). The ND-100 still refuses it (not measured);
- a component of some bits in `MONITOR_CALL`: built for the ND-500 as a parameter (round D9, below); as the NUMBER of the call and an element of a `BOOLEAN ARRAY PACKED` refused (PD5);
- a row of bits inside a record (`PKU10`: the address of the row into a word of the frame,
  `BI SET1 IND(B.24B)(Wn)`) and one of two dimensions (`PKU11`, `PKU25`: one row of bits, the
  index is first * length of the second + second): BUILT on the ND-500 layout and the host,
  2026-12-22 also a row with lowest index 1 (`PKU32`) and a record of the frame or behind a
  pointer (`PKU33`: `W1 LADDR B.25B`, `W2 LADDR W1.1B`; a store into it forgets nothing through
  a pointer and only the row's own bytes in the frame, regs.inc bit_store_note). All equal G's
  objects. A record of the frame or behind a pointer on the ND-100: refused, not measured;
- a row of bits declared in a routine as a whole argument, and a start value of one
  declared in a routine: **not measured**;
- a data-element of the module declared `= other` over a row of bits (`BYTES : wa(0:1) =
  pa`, probe `PKA01`): BUILT 2026-12-10 for the ND-500 layout and the host, a row of one
  dimension and a BYTES of the same number of bytes (docs/measurements/bit-rows-2026-12-10.md);
  2026-12-22 on the ND-500 layout also a BYTES longer or shorter than the row, with lowest index
  1, over a row of two dimensions with lowest indexes 0: it takes no place, past the row it reads
  and writes what follows in the data area (PKU11 `wm` reads 73 54, the text 'I6'; PKU28 to
  PKU31; docs/real-compiler-faults.md 1.15a). All equal G's objects. The ND-100 rules are in
  A21 / bit-rows-2026-12-10.md (PKA01 there stops at NEGATIVE BOUND);
- `BOOLEAN ARRAY ARRAY PACKED` (PKU11): until 2026-12-10 the ND-500 layout gave it the size of
  an unpacked array of BOOLEAN and compiled a wrong program; since then 4 bytes for pm(0:2,0:9),
  built with both lowest indexes 0 (PKU25, PKU11); another lowest index is refused (not measured);
- the ND-100: measured and built for a read, a plain store and a BOOLEAN condition since
  2026-10-13 - what is built and what is refused there is A21, `INTEGER1 ARRAY PACKED` A20;
- a packed record with a range the real compiler gives too few bits: A19;
- a range of 21 to 31 bits (ND-100: 17 to 31), a range that holds only 0, an enumeration of
  one value or of more than 128, a pointer in a packed record on the ND-100.

`PKU10`, `PKU11`, `PKU28` to `PKU33` are in the run lists of `e2e_nd500` and `e2e_host` since
2026-12-22 (PKU10 was in `e2e_nd500` already). **`PKR02`** stays out of the run
lists (`PKU01`, `PKU02`, `PKU04`, `PKU05` are in the list of `e2e_nd500` since round fifteen),
refused by name (PKR02 has the ranges of A19). `PKR04`,
`PKU03` (with PKU26, PKU27, PKR12, PKR13, PKR14) are in the ND-500 run list since 2026-12-22;
PKU27, PKR04 and PKR12 are not in the host run list (reason in tests/host/e2e_host.c).
`PKR05` and `PKU08` compile and are kept out because the real program's output is
not the manual's.

### A18 - An equivalence in a packed record: PLANC-500 G's place is not the manual's - COPIED by card R8 (2026-10-13)

**Card R8, 2026-10-13: ours now puts such a component where PLANC-500 G puts it** (owner's rule "copy the
real compiler"; `layout_record` in `src/planc/fe/layout.inc`; `docs/be-nd500/byte-differences.md` 33). Measured
with four new probes (`tests/oracle/dcl/PKR08` to `PKR11`): in a `RECORD PACKED`, 8 or 16 bits declared
`= g` END on the last byte of `g` (so 16 bits over the first byte of a record start one byte in front of
the record, and 8 or 16 bits over an INTEGER4 are its low end); 32 bits over a byte component are the
four-byte pack word that holds the byte. `PKR05` and the four probes are the real object, the real domain
file, and are in `e2e_nd500` and `e2e_host` (the place is decided in the front end, so the host program
prints 1 and 515 too). Still refused by name: 32 bits over a component that is not one byte of a pack word
and does not start one (not measured), and the two cases under "Still refused by name" below. The ND-100
is not changed (PLANC-100 F puts the two at the same start, `PKL1`). The text below is the record of what
was built before.

In `RECORD PACKED` with four `INTEGER RANGE (0:255)` components and
`INTEGER RANGE (0:65535) : w1 = b1`, PLANC-500 G reads `w1` at the byte in FRONT of `b1`
(`H2 := R.-1B`) and `w2 = b3` at byte 1: the program prints 1 and 515 where the bytes 1 2 3 4
give 258 and 772 (probe `tests/oracle/dcl/PKR05`, listing 324B and 373B). PLANC-100 F
prints 258 and 772 (`tests/oracle100/PKL1`). The manual says the two share their storage
(RM 4541).

**Built 2026-10-13: ours follows the manual - a written difference from PLANC-500 G.** On the
ND-500 layout a component of 8, 16 or 32 bits (with a type of just that size) declared `=`
a component that starts on a byte is plain bytes from that byte on (`layout_record` in
`src/planc/fe/layout.inc`, the comment at rule 6): `w1` is bytes 0-1, `w2` bytes 2-3. Our program
prints 258 and 772, on the ND-500 and natively; the size of the record is the measured one.
`PKR05` is on `tests/bytes/OPEN` (its object cannot be the real one) and in no
run-and-compare list (the real output is not the manual's). `in_w1` and `in_w2` of ND's
`SLinaddr` are of this kind: a program that was written around the real compiler's reading
of them gets other bytes from ours.

**Still refused by name:** an equivalence of some bits (`INTEGER RANGE (0:7) : x = b1`), or
one over a component that does not start on a byte - the manual does not say which bits are
meant and PLANC-500 G was not measured (`packed_component_refused` in `src/planc/fe/packed.inc`).

### A19 - A range with a negative bound in a packed record: PLANC-500 G often gives it too few bits

**Decided 2026-12-19 and BUILT for the ND-500: the real compiler's width (choice 1 below),
with a warning.** Our compiler gives such a range the bits PLANC-500 G gives it, bit for bit,
and warns (PLANC093): "the range (-1:1) does not fit the 1 bit the real PLANC-500 compiler
gives it in a RECORD PACKED: only -1 to 0 read back as stored". A constant stored into it is
loaded in a register of the bytes of its bits and cut to them, as G does (-129 into
(-129:127) is BY := 177B). PKW01, PKW02, PKR02 and PKD01 equal G's objects byte for byte
(real NRF/LIST in tests/bytes/golden) and are in the e2e_nd500 list. The ND-100 (PLANC-100 F
not measured for these ranges) and the host back end still refuse them by name. Code:
pack_width_integer and fe_packed_range_short in src/planc/fe/layout.inc, warn_short_ranges in
parse.c, short_range in ir.h.

Measured 2026-10-13 with 52 ranges (probes
`tests/oracle/dcl/PKW01`, `PKW02`, also `PKR02`; the table is section 9 of
`docs/measurements/packed-2026-10-13.md`).

**1. The real compiler's rule.** With L the size of the lowest value (-lo), H the highest
value and "bits of n" the number of binary digits of n: if H has more binary digits than L
the width is (bits of H) + 1; otherwise it is (bits of L), with no bit for the sign. The
component is read with the sign of its top bit, so w bits hold -2**(w-1) to 2**(w-1) - 1.
It follows that a range with a negative lowest value is held right only when H has more
digits than L, or L is exactly a power of two and H is below it: (-2:1), (-8:7), (-128:127),
(-1024:1000), (-1:2), (-100:128) are right; (-1:1) 1 bit, (-3:3) 2, (-7:7) 3, (-5:3) 3,
(-100:127) 7, (-129:127) 8, (-1000:1000) 10 are wrong - the real program prints -1 after
storing 1 into (-1:1), 24 after storing -1000 into (-1000:1000).

**2. What the manual says.** RM 11998: such a component is given the bits its range needs, rounded up to
the next power of 2. The bits
necessary to hold lo to hi with a sign are the smallest w with -2**(w-1) <= lo and
hi <= 2**(w-1) - 1: 2 for (-1:1), 3 for (-3:3), 4 for (-7:7), 9 for (-129:127), 11 for
(-1000:1000). (The rounding to a power of 2 in that sentence is not done by the real
compiler for any range.)

**3. The two choices.**
- The real compiler's width: the record lies bit for bit as PLANC-500 G lays it, so it can
  be shared with real code and files; a program reads back another value than it stored for
  the values the bits cannot hold.
- The width the values need: a program reads back what it stored; every component behind
  the first such range lies at least one bit further down and may move into the next pack
  word, so the record can be longer and is NOT the layout real code and files have.

**Today:** ours gives such a record no size and refuses every data-element of it by name
(`pack_width` in `src/planc/fe/layout.inc` returns -1; unit case
`layout.packed_by_bits_is_refused`). No width of our own is built and no warning is given.
`pack_width` works the width out as (bits of the larger of L and H) and refuses when those
bits cannot hold the range: that refuses every range the real compiler gets wrong. The
ranges where H has more digits than L ((-1:2), (-100:128)) are BUILT since 2026-10-13 on the
ND-500 layout by rule 1 - one bit more than the digits of H - because there the real
compiler's width holds the range and is what the manual asks for; probe
`tests/oracle/dcl/PKW03` (17 such ranges) is the real object byte for byte and runs with the
real output on the ND-500 and natively. ND-100: the same rule is built since 2026-12-11 (probe
`tests/oracle100/PKN8`, (-1:2) and (-100:128) from PKN4, in the `must` list of `e2e_nd100`).

Gap list row 22 (2026-12-19): `tests/oracle/dcl/PKD01` stays refused on this entry - its record r9
holds `INTEGER RANGE (-1:1)`, which PLANC-500 G gives one bit (SIZE 1), so `SIZE(r9)` is refused by
name until the choice above is made. In the same row, MOD in a RECORD PACKED is built only for MOD 4
on a component of 8, 16 or 32 plain bits on the ND-500 (`dcl/MD06` equals G's object); every other
MOD value in a packed record, and every one on the ND-100, stays refused by name
(`layout_packed_mod4` in `src/planc/fe/layout.inc`, docs/real-compiler-faults.md).

### A20 - `INTEGER1 ARRAY PACKED` on the ND-100: PLANC-100 F reads an element without its sign

Measured 2026-10-13, probe `tests/oracle100/PKN3`. PLANC-100 F lays `INTEGER1 ARRAY PACKED`
out and reaches it exactly as BYTES: `SIZE` is 6 for (1:4), 4 for (0:3), 4 for (2:5), 2 for
(3:3) - the words from the one that holds the byte of the lowest index to the one with the
highest - and an element is `SAX i ; LDT * ; SBYT` and `LBYT`. `LBYT` gives 0 to 255: `-2 =:
pe(4) ; pe(4) =: n` prints 254 and `IF pe(4) < 0` does not hold. The manual gives INTEGER1
the values -128 to 127, so the real code is not the manual's.

**Built 2026-12-11** by the owner's decision of 2026-12-04 (the real compiler's width and read
on the ND targets, the manual's on the host and .snx). ND-100: laid out and reached as BYTES,
an element read without its sign (`fe_int1_packed_bytes` in `src/planc/fe/layout.inc`; PKN3 in the
`must` list of `e2e_nd100`), `BYTES : xe(0:5) = pe` over its whole words. ND-500: PLANC-500 G
reads the element WITH its sign - `tests/oracle/be/PKI02` (PKN3 with xe(0:3)) prints -2, -1
and 99; ours is that object byte for byte (tests/bytes/MATCH). The host takes the ND-500
layout and reads with the sign (PKI02 in `e2e_host`). Left: an enumeration `ARRAY PACKED`
on the ND-100 (size measured in PKL1, code not measured; refused by name).

### A21 - Packing by bits on the ND-100: built for the measured uses, the rest refused

Built 2026-10-13 from measurements on PLANC-100 F (`docs/be-nd100/data-patterns.md` section
3; `src/planc/be-nd100/emit100_packed.inc`; the ND-100 branches of `src/planc/fe/packed.inc`): a
component of some bits of a `RECORD PACKED` read, stored into and, a BOOLEAN one, as a
condition - in a record of the module, behind a pointer, in a record parameter and in a
record declared in a routine; an element of a `BOOLEAN ARRAY PACKED` of the module or of a
parameter read and stored into; the row as an argument; start values of both. Fifteen
probes are the real object and program file byte for byte (`e2e_nd100`, list `must`: PKM1 to
PKM8, PKN2, PKN5, PKN6, PKN7, PKO1, PKO2, PKO3).

Built 2026-12-11, the forms PKP1 mixed, one probe each, measured on PLANC-100 F (data-patterns
3.9; `e2e_nd100` list `must`, PKP1 too): a row of bits declared in a routine, lowest index 0
(PKR6; `packed_local_bits` in `src/planc/fe/packed.inc`); a component of 8 bits on a byte of a
record declared in a routine stored into, three words (PKR1; `pk_field_store`); a bit as an
operand of AND / OR as a value - a bit and a BOOLEAN data-element, a data-element and a
component of a record of the module, two elements (PKR2, PKR3; `pk_andor`); `pa(i) =: pa(i
+ c)` (PKR4; `pk_elem_copy`); a relation stored into an element with a constant or a
worked-out index (PKR5; `pk_elem_store`).

Built 2026-12-11 (PLAN.md D8; `docs/measurements/bit-rows-2026-12-10.md` section 6; `e2e_nd100`
list `must`: PKQ6, PKQ7, PKQA, PKQH): BYTES over a packed record of the module, from index 0 and
as long as the record (`bytes_over_rec`, `lower_equivalence`); BYTES with an odd lowest index
over a row, its unused byte over the row's first byte (PKQA `wh(1:2)`); a row in a record with
lowest index above 31, the word of index 0 in front of the record, `AAX -1` (PKQH).

Built 2026-12-11 (PLAN.md D8, E17; `docs/measurements/bit-rows-2026-12-10.md` section 7;
`e2e_nd100` list `must`): a row in a record with a negative lowest index, twelve probes (PKQI to
PKQQ, PKQT to PKQV) - the row takes (highest / 16 rounded down) - (lowest / 16 rounded towards 0)
+ 1 words, the word of index 0 is counted with the lowest index rounded down, so index 0 can lie
on the component behind the row, and a negative index is shifted as an unsigned number and
reaches a word far behind the record (the real code, copied; `layout_packed_field`,
`packed_field_bit_elem`); an enumeration ARRAY PACKED laid out and reached as BYTES, one byte per
element, with BYTES "= other" over it and a start value (PKQR, PKQS; `fe_int1_packed_bytes`),
up to 256 literals.

Built 2026-12-11 (PLAN.md D8; `docs/measurements/bit-rows-2026-12-10.md` section 8; `e2e_nd100`
list `must`: PKQW, PKQX, PKQY, PKQZ): a BYTES from index 0 longer than the row of one dimension
(lowest index 0 or more), the row of two dimensions (both lowest indexes 0) or the packed record
of the module it lies on - it takes no place, its bytes past the end are those of the
data-elements declared after it, with the plain BYTES code (`lower_equivalence`;
`docs/real-compiler-faults.md`).

Refused by name:

- an enumeration ARRAY PACKED of more than 256 literals on the ND-100: not measured;
- a longer BYTES with an unused byte in front over a row, BYTES over a record shorter than it
  or with another lowest index, BYTES over a plain record, a longer BYTES on the ND-500: not
  measured;
- of those forms, what the probes did not have: a row in a routine with another lowest index
  or a start value; AND / OR of a BOOLEAN and an element, of a component and an element or
  a component, of a component of a record not of the module; an element stored into an
  element with other indexes or rows than PKR4; an index that is an array element, a record
  component or a call;
- a store into a bit used as a value, a call in the value stored into a component, a
  component in an array of records or in the record a routine returns, `OUTPUT` straight
  of a bit: not measured;
- every other use (ADDR, `++`, `:=:`, WRITE parameter, the variable of a FOR), as A2;
- the ranges of A19 that PLANC-100 F gives too few bits.

Measured on the ND-100 for A19 (PKN4, the widths read from the bytes printed): (-1:1) 1 bit,
1 reads back -1; (-3:3) 2 bits, -3 reads 1 and 3 reads -1; (-129:127) 8 bits, -129 reads
127; (-3:-2) 2 bits, -3 reads 1; (-1:0) 1, (-8:7) 4, (-1:2) 3 and (-100:128) 9 bits, all
read back as stored. The same rule as PLANC-500 G; the added sign bit is switched on for
the ND-100 too since 2026-12-11 (`pack_width_integer`, probe PKN8).

Not measured: TRUE stored into an element of a row of bits straight behind a TRUE stored
into a component (does PLANC-100 F leave out the `SAA 1`?) - ours always writes it; a
negative index (PLANC-100 F warns `NEGATIVE BOUND ILLEGAL` at the declaration).

### A3 - A set whose member range starts at 1 (FIXED 2026-10-19; SQ25 fixed 2026-11-28; PLANC-100 F open)

`INTEGER RANGE (1:20) SET` is taken by the real compiler without a message and is laid out and
worked exactly as a range from 0: 4 bytes, the value v is bit v from the top, `NOT` turns all 32
bits, `ABS` is the number of bits the set has room for. Measured with one probe for each of NOT,
ABS, the set operators, set constants, INSERT, REMOVE, the relations and IN (`SL01` to `SL12`;
no trap came back when each was alone), and the same programs with the range from 0 (`SM01`,
`SM07`, `SM08`) give the same object but for the start value
(`docs/measurements/set-from-one-2026-10-19.md`). Built: `set_shape` lets a range from 1 through,
and `NOT` of a one-word set of numbers is `W INV` alone (before: refused). SL01-SL07, SL09-SL12,
SM01 and SM07 are the real object and domain byte for byte.
**Fixed 2026-10-21** (`docs/measurements/set-temps-2026-10-21.md`, probes SQ01 to SQ27): SL08 and SM08 are the real object
now. The cause was not a frame gap: the real compiler takes the RESULT of a set operator first and the COUNT behind it
(ours: count first), and the count is free again behind its loop. And the size of a set is a power of two of bytes (4, 8,
16, 32; ours had whole words, 12 bytes for 65 to 96 members). SQ01 to SQ24, SQ26, SQ27 are the real object.
**Fixed 2026-11-28:** SQ25, `IF NOT d = e` between two sets: the real compiler works the relation out as a value (flag,
count, `BI4 INV`, test); ours folded the NOT into the jump. Now copied (`val_jump`, `real-compiler-faults.md` 2.39); SQ25
is the real object. **Open:** the same on PLANC-100 F is not built: sets
are still refused there by the lowering (the front end takes them; `set_word` is 0 for that machine).

### A6 - A predeclared name that was declared again keeps its old meaning in the real compiler

Built 2026-10-18 for what was measured (`docs/measurements/predeclared-names-redeclared-2026-10-18.md`,
probes STD, STE, STF, STG, STH; PLANC-500 G and PLANC-100 F agree): 13 standard words keep their
meaning after `INTEGER : w` (the name is not entered), 19 others become the program's variable;
the store-target check names 13 words. In `declare_how` and the store check of `src/planc/fe/parse.c`;
T1508 matches.
**2026-10-19** (`docs/measurements/set-from-one-2026-10-19.md`, probes STI, STJ, STK, STL, STM, STN,
STP; G and F agree except the `*ELSTR` warning): INISTACK declared keeps its meaning too (14 words);
built and equal: the five infix words `insert append remove convert force` first in a statement
(ILLEGAL SYNTAX with the word), `monitor_call` with no bracket (silent), `new =: n` (extra warning),
`new(m) =: n` (ILLEGAL DATA TYPE with the target), INISTACK with a data-element, a sign or brackets
round a data-element (INVALID ARRAY ...), INISTACK after a statement (MISPLACED STATEMENT), the name
`BIT_POSITI` cut to ten letters in the store message, the G-only warning ILLEGAL DATA TYPE "*ELSTR"
(STD07, STD11, STP01-STP10).
**2026-10-21 (C9, `docs/measurements/inistack-cascade-2026-10-21.md`): 22 of the 23 probes that
differed are built and in the MANIFEST** (STI03, STI07, STI11, STI13, STJ16, STL01-STL03, STL05,
STL09, STL11, STL19, STL24, STL27, STL28, STL32, STM02, STM04-STM07, STM09). Built in
`prefix_inistack`, `parse_symbol_operand`, `check_store`, `check_std` and `parse_expression_statement`:
INISTACK followed by `=:`, a number or the end of the statement gives the four messages (EXPECTS "(",
ILLEGAL SYNTAX, EXPECTS ")", INVALID ARRAY with the word); in brackets the name is read, ")" is asked
for at the next token and the array is checked at once; `INISTACK a, b` is ILLEGAL SYNTAX ","; `INISTACK
stack(0)` gives the NO STORE warning; the word as a value before ")" is ILLEGAL SYNTAX with the word;
OR XOR AND IN SHIFT MOD BLOCKSIZE first in a statement with "(" behind are ILLEGAL DATA TYPE with the
word; `dispose(..)` and `close(..)` as the source of a store are ILLEGAL DATA TYPE with the word
(`close(f)` alone is taken, probes file/FI02, FI07); `open(n)` with one parameter and
`bit_position(n)` with a plain INTEGER are INVALID PARAMETER LIST.
**2026-12-11 (C9): STD06 built**, probes `tests/oracle/dcl/SMD01`-`SMD25` measured on PLANC-500 G under
nd500x. MOD, SHIFT, AND, OR, XOR or IN declared as a data-element (module or routine, SMD14) and
written behind a value is read as a call that needs "(" and the list is refused: `2 mod (3)`,
`(3, 4)`, `(3) + 1` give INVALID PARAMETER LIST "MOD"; with no bracket, EXPECTS "(" ILLEGAL SYNTAX
"<token>" first, then the operand behind is read (a number, a name, `-3`, `ABS 3`: INVALID PARAMETER
LIST "MOD"; `=:` and the end of the statement: ILLEGAL SYNTAX with the token). A plain variable there
(`2 w 3`, SMD06) gives two NO STORE warnings, as ours did. Built in `infix_word_declared` and
`infix_word_variable_step` (`src/planc/fe/parse.c`, called from `parse_expr`); STD06 and 21 SMD probes in the
MANIFEST and equal. Left out, measured, not built: `2 mod * 3` (SMD24: real ILLEGAL DATA TYPE "*", ours
ILLEGAL SYNTAX "*"; what an operand-reader gives for "*" is one probe); MOD declared as a ROUTINE
(SMD10-SMD12: real refuses the declaration with ERROR IDENTIFIER ALREADY SPECIFIED/DECLARED "MOD" and
the body becomes MISPLACED STATEMENT; ours takes the routine). A CONSTANT or TYPE named MOD (SMD09,
SMD13) already matched. Also open: why these words keep their meaning (the flag of the real
entry is not read). The shapes built are the measured ones; for other tokens behind INISTACK, other
argument types of DISPOSE and CLOSE, other counts of OPEN and a component for BIT_POSITION, the
result is not verified.

### A9 - Host: the string literal layout fits neither the design nor the ND-500 emitter (FIXED 2026-10-14)

`src/planc/be-c/emit_c.c`, `module_size`, `text_span`, `emit_placing`. The real number reader
looks at the byte after a format text, so a format followed by a text that starts with a
digit can print differently on the host. Whether any gate probe has that shape is not
checked.
**Measured and fixed 2026-10-14:** probe `tests/oracle/be/FM01` on PLANC-500 G -
`OUTPUT(1,'A3','9abcdef')` prints the text in a field of 39 (the two literals of the
statement are one run, `A39abcdef`, and #GETNO takes the 9); the host printed `9ab`. The
ND-500 back end now says which literal follows which in a run (RUN facts, `pool_text`) and
the C back end lays them out the same way (`string_layout`). FM01 is the real object and
domain and passes `e2e_nd500` and `e2e_host`. Not copied: what follows a run that is a
multiple of four long on the ND-500 (that statement's descriptors, starting with an address
or a length; no digit).

### A10 - Host: `OUTPUT` to a device other than 1 stops the program (FIXED 2026-10-14)

`src/planc/runtime/planc_io.c`, `planc_outbt`. The real library makes monitor call 2B with that
device. `docs/host/design.md` 6 stated the stop as a rule with no measurement behind it.
**Fixed:** `planc_outbt` makes monitor call 2B through ndmonlib for every device but 1
(`planc_mon_outbyte`), as the real `#OUTBYT` does; ndmonlib's console takes devices 0 to 77B.
The tutorial program `ch04/T0411` (devices 0 and 2) prints natively what it printed under
nd500x. Left: an error of that monitor call stops the host program by name, where the real
routines return with K set behind the byte (the C routines do not return per byte).

### A11 - ndlink: a domain with undefined references is written as the real linker writes it; what is left

**Done (2026-10-12).** `src/ndtools/ndlink/link.c` (`ndl_close`, `refer_to`), `dom.c`, `main.c`.
`ndlink` writes the domain: one link information entry per waiting place, the number of
the reference at the place, bit 16 of the attributes in the program part when a reference
to a program symbol waits and in the data part when one to a data symbol waits; it prints
the real linker's two lines and its list of undefined entries and ends with status 2
(0: complete, 1: nothing written). Eight real domains are compared whole by `ndlink_oracle`
(`tests/ndlink/order`: LK02, LK03, U1 to U3, T1311, T1404, and LK05 without a main
program); LK02 and LK03 from OUR whole chain are the real file too (`domains_nd500`). The
measurements: `docs/ndlink/measurements.md` section 13.

**Left, each by name:**

- A later session on such a domain: measured 2026-10-19 (`docs/ndlink/measurements.md`
  section 14), **not built**. `OPEN-DOMAIN "APA"`, `LOAD RAA` (REF AA), `CLOSE`, `EXIT`; then, in
  a new run of the linker, `APPEND-DOMAIN APA` (the name must be written WITHOUT quotes here:
  with quotes the linker answers "Illegal character in parameter" or stops), `LOAD DAA`
  (DEF AA), `CLOSE`: the domain is the same as one session `LOAD RAA`, `LOAD DAA` byte for
  byte, except FLAGS (header byte 06H) F8H instead of F0H, "trap block valid". The data
  load address of the second session starts behind the trap area of the first (2004B), and no
  second trap area is made. `ndlink` takes all objects in one run and needs no append; reading an
  existing domain into the symbol table would be a new part. Only this one case is measured.
- In the printed list: names of 16 to 70 letters are built and measured (section 14, test
  `ndlink_long_names`). What "pppp" stands for is not measured.

**Closed on 2026-10-12 (the linker round after the corpus programs):**

- **The mark of the list of undefined entries.** Three corpus domains (CHATARR, CHATCTST,
  CHATVT) had 40, 3 and 3 entries with `17H` where `ndlink` wrote `07H` at 07B. Cause: when
  B01 closes a domain with undefined entries it first PRINTS them, in four passes of its
  list routine (kinds `01H`, `03H`, `05H`, `07H` of the byte 07B), and each pass clears the
  bit DMPF (`10H`) in every entry and sets it in every entry it prints (B01 1EB5F; called
  from 1C3AE). The last pass is the one for kind `07H` - a reference to a DATA symbol from a
  place in the DATA area - so those entries keep the mark in the file. No probe before had
  such an entry. `ndlink` now runs the same passes at close (`lit_list` in
  `src/ndtools/ndlink/linkinfo.c`, `ndl_close`), and its printed list is the list those passes
  give: four groups, a place in the data area as `11744B D01`.
- **The bit map behind bit 16** is read to the end: B01 1D5AD sets, for every undefined
  entry, bit 2 x segment (+1 for a reference to a data symbol), the segment taken from the
  address of the waiting place; B01 8888 copies the bits into the attributes. That is the
  rule `src/ndtools/ndlink/dom.c` had from the seven measurements.
- A reference from an nd500-as object that does not say its kind counts as one to a
  program symbol (N18).

### A14 - Special cases built by likeness, not by a probe

The audit listed about thirty places that follow a rule only one case was measured for, or
none (section 8 of the audit file, "Special cases built by likeness"; removed 2026-12-12, last in commit e33604e9).

**Settled 2026-10-12** (the front-end ones; evidence in
`docs/measurements/commands-2026-10-12.md` and `frontend-2026-10-12.md`): the command table
(`KILL`, `EJECT`, `SEPARATE-DATA`, `ND100-EXTENDED` are measured; `$KILL` too), a name that is
no command and a name that fits several (`INVALID COMMAND`, `AMBIGUOUS COMMAND`), the
message of a `$IF` whose test has no value (it was the wrong one, and it was lost with the
Also settled 2026-12-11: `%%` (ILLEGAL CHARACTER) on a line a `$IF` skips in an INCLUDED file
(probe `tests/oracle/pre/LKN20` with `LKNINC1.SYMB`, now in the MANIFEST): PLANC-500 G gives no
message and reads the rest of the file (output `7 77`). Ours now matches: in an included file
the lexer no longer stops at an ILLEGAL CHARACTER; the parser ends the file when it READS the
token (`tk` in parse.c, `stop_included_file` and `include_file` in directives.inc,
`scanner_error` in lexer.c), so a skipped line never stops it. PRE04 (the same error on a
compiled line) still matches.
skipped branch), and the character after a double quote in a macro body (only `)` is taken,
the four others are refused).

**Settled 2026-12-11 (PLAN.md C10)** by probes `LKN01`-`LKN19` in `tests/oracle` (in the
MANIFEST, with CMD41, CMD44, OPT3): `$IF 1/0 = 1`, the option table, the type name of a number,
PRED / MOD / SHIFT, the fold of 140B-177B and `%%` in skipped main-file text. The rules and
probes are written at the code (`eval_binary`, `eval_call`, `option_command`, `type_name`).

**Still open or refused by name:**
- Limits of that fix, not measured: an included file with NO `$EOF` that holds an ILLEGAL
  CHARACTER is read the old way (the first one stops the file, skipped or not), and the other
  scanner errors (LINE IS TOO LONG, ILLEGAL NUMBER BASE, ...) on a skipped line of an included
  file still stop it. Written at `include_file` and `scanner_error`.
- `$OPTION` with no name (probe `LKN14`, not in the MANIFEST): PLANC-500 G reads the NEXT
  line as the option, says INVALID COMMAND there and ends without a summary line. Refused:
  ours gives an error of its own on the `$OPTION` line.
- A string not closed in text a `$IF` skips (probe `LKN04`, not in the MANIFEST): PLANC-500 G
  ends the compile without a summary line; ours gives its own error (string not closed before
  the end of the file). Refused by name.
- (closed 2026-10-19, C11, `docs/measurements/lexer-leftovers-2026-10-19.md`: `$` and a digit
  or class-3 character is a command word, `$` and any other character ends the statement and
  takes that character with it; `%%` and `&&` outside a string are ILLEGAL CHARACTER; control
  characters, `#` at a line end and reserved words over 10 characters match on both compilers.)
- C11, open, probes kept and NOT in the MANIFEST: (a) `tests/oracle/lex/LEX106`: two lines in a
  row with a bad token (`1 =: a %% 2`, `1 =: b && 3`) then `ENDROUTINE`: the real G gives the
  two messages and the normal summary; ours adds MISPLACED STATEMENT "ENDMODULE" (the model of
  `recovery-2026-10-15.md` LEX67 would eat `ENDROUTINE`; the real compiler does not here; not
  read why). (b) `tests/oracle100-fe/FLEX88` to `FLEX93`: PLANC-100 F after INVALID COMMAND or
  ILLEGAL CHARACTER, a next line that starts with a number gives EXPRESSION DOES NOT STORE A
  VALUE or, for FLEX93, a second ILLEGAL CHARACTER: the F after-error rule, not the lexer. (c)
  `LEX114` and `FLEX101` (`1 =: assertfalsex`): the real message is ILLEGAL OPERAND FOR STORE
  OPERATOR "ASSERTFALS" and then ILLEGAL SYNTAX "ASSERTFALS" (ten characters); ours gives
  ILLEGAL SYNTAX "ASSERTFALSEX". The store-target list in `parse.c` (`store_target_refused`) does
  not know the word ASSERTFALSE; what a store into each keyword gives was not measured. On G the
  compile of LEX114 ends without a summary line (`real-compiler-faults.md`).
- `lexer.c`, `fold`: the code folds 140B-176B, the measurement file says 140B-177B; only `~`
  and `{` were measured.
- `types.inc`, `type_name`: every number up to 127 is named "INTEGER1"; only 1 was measured.
- `types.inc`, `check_std`: PRED on an integer, and MOD / SHIFT with a non-integer on the
  left, give a message; only "a BOOLEAN on the right" and SUCC were measured.

**Not looked at in this round** (other owners): the items of that list in `lower.c`,
`layout.inc` lines 71-73, `emit.c`, `emit_c.c`, `planc_mon_ndmon.c`, `link.c`, `emit100.c`,
`brf.c`.

### A15 - No test makes any of the seven monitor calls of H1

The other half of the old entry is done (2026-10-12): the cases
`lint.reports_past_four_chained_illegal_characters` and
`lsp.reports_past_four_chained_illegal_characters` (`tests/tools`) hold the linter and the
language server to all six messages of a chain the compiler stops after four of. Still
missing: a test that makes one of the seven monitor calls H1 refuses, so that nothing fails
if one is taken off the refused list.

### A16 - Two constants in one expression: the width is not the cause (see A17)

Measured 2026-10-12 (`docs/measurements/constants-2026-10-12.md`; probes
`tests/oracle/exp/KC01`, `tests/oracle100-fe/KC01` to `KC03`). The entry used to say "`unify`
gives an operation on two constants the size 4, so `--target 100` refuses `a + 4 * 2 =: b`;
fix the width per target". No width is right: PLANC-100 F works the part out when it compiles,
in 32-bit arithmetic, and cuts the result to the word afterwards (`1000 * 1000 / 1000` is
1000, not the 16 a 16-bit multiply gives; the object of `a + 4 * 2 =: b` is `LDA a`,
`AAA 10`, `STA b`). Giving the operation two bytes on the ND-100 would compile the line and
print a wrong number for such a case, so nothing was changed in `unify`: the line is still
refused for the ND-100, loudly, by the back end. The cause is A17.
**Closed for the ND-100 too, 2026-10-13:** the part is worked out when compiling (nd100
D22), so `a + 4 * 2 =: b` compiles and is the real object (`tests/oracle100` KG9).

### A17 - A constant expression is worked out at run time, and on the ND-500 the result can differ

Both real compilers work a part between constants out when they compile (PLANC-500 G: one
constant in the object, probe MAC06; PLANC-100 F: probes KC02, KC03), in 32-bit arithmetic
that wraps, and the one constant that comes out then takes its size from the operand beside
it like a written constant. Ours makes an operation and gives it four bytes. This is not
only a matter of bytes: for `INTEGER2 : h1` the line `h1 + 200 * 200 =: w` is a halfword add
in the real program and prints -25535 (`tests/oracle/exp/KC01.out`), and a four-byte add in
ours, which gives 40001 (read from the widths `unify` gives; KC01 has not been run through
our tool chain, it is not in the run list of `e2e_nd500`). On the ND-100 the line does not
compile at all (A16). **To fix, one thing for both targets:** in `src/planc/fe/lower.c`, an
operator whose two operands are constants becomes the constant `eval`
(`src/planc/fe/directives.inc`) gives for it; what `eval` calls "not known" (a divide by zero,
`**` with a negative exponent) is not measured between constants and must be refused, not
worked out at run time. C11 is the same matter seen from the bytes.

**Done for the ND-500 sizes, 2026-10-12** (`fold_constants` in `src/planc/fe/lower.c`, with every
measured result in its comment block; probes `tests/oracle/be/KF01` to `KF09`): PLANC-500 G
works out every operator between constants, `CONSTANT` names too, and gives no message for
anything - `7 / 0` is 2147483647, `-7 / 0` is -2147483648, `7 MOD 0` is 0, `2 ** -1` is 0,
`1 SHIFT 40` is 1. Nothing had to be refused. The native program gets the same constants,
because it is lowered with the ND-500 sizes and its gate compares with what the real ND-500
program printed. **Done for the ND-100, 2026-10-13** (nd100 D22, closed): PLANC-100 F was
measured for every operator (`docs/be-nd100/const-patterns.md`); `/`, MOD, `**` and SHIFT
give other values there than on the ND-500 and are worked out per machine
(`src/planc/fe/fold100.inc`).

### A22 - `$INCLUDE`: what is measured and what is left (2026-10-20)

The look-up is measured on both compilers (`tests/oracle-include/RESULTS.txt`, section 3 of
`docs/measurements/include-lookup-2026-10-20.md`) and `planc_include_find` agrees with it. Left:

1. **An include name with no type, and no `NAME:SYMB`.** PLANC-100 F then read `NAME:PLNC` of the
   compiling user (the first version of the probes, where the include had the name of the source).
   Which types it tries, and in which order, is not measured; ours takes SYMB only and says the file is
   not there. Probes to write: a file `NAME:PLNC`, `NAME:DEFS` and `NAME:DATA` alone, with the source
   named otherwise. Not verified on PLANC-500 G (its source has type SYMB in the nd500x harness).
2. **A file that is not there.** The real compile ends at once: the ND-100 compiler writes the SINTRAN
   text (`NO SUCH FILE NAME`, `NO SUCH USER NAME IN MAIN DIRECTORY`, `NOT READ ACCESS`), `*EXIT` and
   `ILLEGAL MODULE TERMINATION`, with no summary line. Ours gives the error `cannot read the $INCLUDE
   file` and reads on, so that the linter and the language server show the rest of the file. That is a
   written difference of the tools, not of the compile; the compile (`planc SOURCE -o OUT`) should
   stop as the real one does and print the SINTRAN text. Not built.
3. **A plain directory.** For a name WITH a user ours also tries `DIR/FILE` after `DIR/USER/FILE`; the
   real compiler looks in that user's directory only. This is for a folder of include files that is not
   a SINTRAN root (`tests/corpus/include`, a project folder). The look-up the compiler does is the strict
   one first; the plain directory is only reached when no user directory has the file.

### A23 - A string as an operand of `+`: ours gives a warning, the real compilers an error

`n + 'ABC'` (and `n + $DATE`) is `ILLEGAL DATA TYPE "+"` on both compilers (probes
`tests/oracle/pre/DT07`, `DT08`, `tests/oracle100-fe/DT10`, `DT11`; not in a MANIFEST). Ours takes the
statement as `EXPRESSION DOES NOT STORE A VALUE`. The same for the other operators with a string; not
probed. For `$DATE` the error stands one line later, as the warning of the bare `$DATE` does
(`real-compiler-faults.md` 3.13).
### A24 - PLANC-100 F against G (plan K5): what is still open (2026-12-11)

The K5 rounds are built and checked in F's code (`docs/real-compiler-faults.md`, last section;
`tests/oracle100-fe/MANIFEST`, FDLV19 to FDLV22 added for the start value read at 3C10 and the `,` at a
line end). Not copied, by decision (as KW16, `docs/real-compiler-faults.md` section 4): FDCL31 and a line
`[1 2]` alone end F with ` - ASSERT VIOLATION AT 136747B` (BDE7; record codes 4ED4h and 4081h measured,
KW16 brings 0). Still open:
- **A statement at the outer level that begins with `-`, a character constant or a real number.** F:
  `-1`, `#A`, `1.5` alone on a line give MISPLACED STATEMENT "-" / "" / "" and then EXPRESSION DOES NOT
  STORE A VALUE (traced probes of 2026-12-11, not kept). Ours gives MISPLACED STATEMENT without the
  warning, and names the real number "1.5" (`misplaced_value` takes only a name, an integer, a string,
  `(`, `@` and $TARGET-MACHINE). So `:= -1`, `:= #A`, `:= 1.5` behind an array differ after the first
  message. F's code for it was not read.
- A `;` behind the `,` of the unknown declaration's name list: not measured.

## Compiler (ND-500 back end)


### C3 - nd500-as crashes on a name that starts with L in an expression

**Seen in:** the corpus program `tests/corpus/ndinsight/CHATVT.PLNC`, which imports
`lenMbrRoom(1:16)`. Our text for `n =: lenMbrRoom(slot)` is `w1 =: LENMBRROOM-4(r2)`.

**What happens:** `nd500-as` prints `Fatal:` and ends with a segmentation fault when a symbol
that is neither defined in the file nor declared with `.globl` starts with a capital `L` and has
`+` or `-` beside it. Two lines are enough:

```text
        .text
x:      w1 =: LEN-4(r2)
```

`XEN-4(r2)` and `LEN(r2)` assemble. With `.globl LEN` in the file, or `LEN:` defined anywhere
in it, `LEN-4(r2)` assembles too.

**What was done here:** the emitter declares every imported data-element and routine with
`.globl NAME` at the start of the module - a statement of fact about the name that the text did
not make before. For names that assembled before, the object is byte for byte the same with and
without the line; CHATVT now assembles.

**Re-checked 2026-10-19: still open.** The two lines above, run through the installed `/usr/local/bin/nd500-as` (dated 14 Oct, the old build), end with a segmentation fault (exit 139).

**What stays open:** the fault is in the assembler (the pcc-nd500 repository), not found and not
fixed. Why a capital `L` matters was not looked up (`l` is a register of the machine). Whoever
writes assembly text by hand can still hit it.

### The bytes are not yet the real compiler's bytes (C5 to C13)

The test `bytes_nd500` compares every probe's object with the real compiler's
(`tests/bytes/golden`). 111 of 160 probes match (after round three, 2026-10-12);
`tests/bytes/OPEN` names the other 49, each with the entry below that causes its FIRST
difference as it is today: C10 14, C12 11, C13 11, C8 8, C9 4, C11 1, C7 none. The table with
one probe and source line per cause is `docs/be-nd500/byte-differences.md` section 4; what was
read in the real compiler and measured in round three is its section 9.

**After round four (2026-10-12): 132 of 186 probes match, 54 are open** - C10 22, C12 11, C8
11, C9 7, C13 2, C11 1 (section 4 of that document has the probes of each; section 10 what
was read, measured and built). The first 1 100 bytes of the chat client's program and the
first 1 700 of the chat server's are the real bytes, and both data areas have the real order
and length; section 10.7 lists what is left there by cause.

**After round five (2026-10-12): 147 of 199 probes match, 52 are open** - by the entry of
the first difference: C10 18, C8 12, C12 11, C9 8, C11 1, C13 1, A18 1 (section 11 of that
document). The chat client differs in 28 places (79 before), the chat server in 33 (92);
their program lengths are 17 407 against 17 399 and 24 769 against 24 771 bytes. Section
11.6 has the table by cause; 16 and 8 of the places are one cause that is measured and
not built (the words of the frame, C9 below).

**After round six (2026-10-12): 153 of 205 probes match, 52 are open** - by the entry of
the first difference: C10 19, C8 12, C12 11, C9 7, C11 1, C13 1, A2 1 (section 12 of that
document). The chat client differs in 7 places (28 before): 5 masks that are written
differences and one statement with a call inside a parameter. The chat server has the
real length and differs in 3 places (34), all the fill of a BYTES in one routine (C10).

**After round seven (2026-10-12): 162 of 210 probes match, 48 are open** - by the entry
of the first difference: C10 17, C8 13, C12 11, C9 4, C11 1, C13 1, A2 1 (section 13 of
that document). **The chat server is the real compiler's object, byte for byte.** The chat
client differs in six instructions that are written differences (the five masks of round
six and one found in this round, C8 below) and in nothing else. A probe that is open
because of a written difference now states the exact places in its line of
`tests/bytes/OPEN` and the test fails on any other byte: eleven probes are held that way
(`CHAT`, `RM07`, `PT01`, `CS08`, `CS09`, `FL04`, `PKU08`, `BE40`, `BE06`, `NW01`, `TS05`).

### C5 - nd500-as rounds text and data to an even length

The assembler adds a zero byte to an odd text or data part (`pass2.c`, `mk_header`). The real
compiler's module has its true length, so our domain said one byte more of program (GEN04: 24
for 23) and every later module lay one byte off. **Done here:** our object says where both parts
end (`planc_text_end`, `planc_data_end`) and `ndlink` loads that length (`src/ndtools/ndlink/link.c`,
`aout_true_length`). **Open:** the assembler itself; an object without the two labels is loaded
rounded.

### C6 - nd500-as drops every name that starts with a capital L, a global one too

Without the option `-L` such a symbol is not in the object (`symtab.c`). An exported PLANC name
that starts with L was not defined for other objects, and nothing said so (probe BE43,
`LONGDATANA`). **Done here:** the tests call `nd500-as -L`. **Open:** anyone who assembles the
compiler's text by hand must do the same; `planc` does not call the assembler itself. C3 is
about the same letter.

### C7 - Jumps: the forms are the real compiler's now; two things are left

**Done:** every `GO`, `IF rel GO`, `LOOPI` and `LOOPD` gets the one-byte or the two-byte form by
the real compiler's own method - two windows of 127 bytes over the code as it is made, read in
its code at `0801C521`-`0801D0C0` and measured with the probes `be/JMP01` to `JMP05`: forward
short up to a distance of 126, backward down to -127, each jump decided while the jumps after it
are still long. It is a pass of its own over the finished text, `src/planc/be-nd500/jumps.c`; the
method, the addresses and the table are in `docs/be-nd500/byte-differences.md` section 8. The
test `bytes_nd500_lengths` holds the instruction lengths the pass counts against the address
`nd500-as` gives every label of every probe.

**Open:**
- A jump over more than 32767 bytes (D13, measured 2026-10-18, probes `be/MJ01` to `MJ06`,
  `real-compiler-faults.md` 2.22): PLANC-500 G writes the two-byte form with the distance modulo 65536 and no
  message, so the program jumps to a wrong place. **Forward** (an `IF` over a long body, `IF .. ELSE`):
  built, the object is the real one (`MJ01`, `MJ02`, `MJ04`; `MJ01` runs, the other two stop in the real run
  too). **Backward** (a `FOR` loop with a long body `MJ03`, `IF .. THEN GO` back `MJ05`, `GO` back `MJ06`, a loop
  variable in the frame `MJ07`, `FOR .. REVERSE` `MJ08`): built 2026-10-19, the objects and the whole domains are the
  real ones. `nd500-as` writes opcode `BF` for a `loopi` back over more than 32768 bytes where the real compiler writes
  `E1`, and ends with a fault of its own (segmentation fault, no message) for `go L:h` back over that; so
  `jumps.c` (`raw_jump`) writes such a jump as `.byte` lines (and a `.long` for the address of a data symbol) with the
  low 16 bits of the distance. The raw form is the same object as the instruction wherever `nd500-as` can write the
  instruction (checked by cmp at a distance of -3003 for `go`, `loopi`, `loopd` in BY, H and W, the loop variable as a
  data symbol, a symbol plus a number, `b.n` in all three displacement forms, a constant of -32 to 31). Still refused
  by name: `if C go` back over more than 32768 bytes (the opcodes of the conditions in the two-byte form were not
  assembled for this), and a loop variable or constant of another form. No probe has either. Exactly 32768 back is
  written right by `nd500-as` (`go L1:h`, measured); where the real compiler's behaviour changes at 32767/32768 is
  not measured.
- (`HST02` and `HST05` stood here unsorted. `HST02` matches now; `HST05` is a shift count,
  C10.)
- `nd500-as` ends with a fault of its own (no message, no object) when a `:b` distance does not
  fit: `go L1:b` over 133 bytes. The pass never writes such a line; a hand-written one hits it.

All five `JMP` probes match now. No probe has its first difference in a jump any more.

### C8 - Register memory and register choice

The real compiler remembers what W1..W4 and R hold and what constant a data-element was given,
leaves loads out, and gives out registers "least lately used first" (`GIREG`, `0801BFD5` in
`nd500/planc-500-g00.asm`; tables at `0800B6F0`, `0800B720`, `0800B750`, counter `0800B6E0`).
**Built in round two** (`src/planc/be-nd500/regs.inc`; what was read, measured and built:
`docs/be-nd500/byte-differences.md` section 6) for stores into data-elements, arithmetic,
relations, calls of ordinary routines, `OUTPUT`, `RETURN`, labels and jumps. **Built in round
three** (section 9 there): array elements, record components through R and through pointers,
`IND` and VAR parameters, `:=:`, relations as values, compares (`Wn COMP`, `W TEST` for all
six relations), the divide without sign, a failed ASSERT's call, the store rule of `GSTOR`
with its test routine `0801C234` read in full, and the questions round two left (a constant
is NOT reused from a register; entries 0, 1 and R ARE forgotten at a call - probes RM08 to
RM10). **Open:** sets, text, lists, routine pointers, STANDARD routines, MONITOR_CALL, parts
of arrays and nested routines still go through the old code, which works in register 1,
always loads, and runs between two fences that forget everything (BE16, BE24, BE29).
The register memory may only leave out work whose result is already there. **(Card R1, 2026-10-13: probe BE08 is NOT a written difference any more - ours copies the real
compiler, section 26 of docs/be-nd500/byte-differences.md. Card R5, 2026-10-13: probe RM07 is not one either -
ours copies the real compiler for every operation in place, probes RM07A to RM07C, section 30. Card R6,
2026-10-13: probe PT01 is not one either - a store through a pointer forgets nothing, probes PT03, PL01 to
PL03, section 31. So none of the three below is a written difference any more; the text is kept as the
record of what was believed.)** **Three written
differences that stay, because the real compiler's own memory changes what the program
computes:** probe BE08 (after `BY1 =: u1` it takes the whole W1 for `u1`: 300 where the manual
gives 44), probe RM07 (`0 =: d; ++ d; d =: e` stores 0 into `e`: `INCR` does not forget "last
stored with 0"; the real program prints 19, the manual gives 20), and - found in round three
- probe PT01 (`ADDR a =: p; c + 1 =: a; 7 =: IND(p); a =: d`: a store through a pointer
forgets nothing, so the register that held `a` is stored into `d`; the real program prints 4
and 4, the manual gives 7 and 9). Ours follows the manual in all three (`store_note` in
`regs.inc` for the last); none is in a run-and-compare list, RM07 and PT01 are in
`tests/bytes/OPEN`. **Not settled, of the same kind:** ours clears the rest of a register
before it uses a narrow in-value, the out-value of a narrow routine or the result of a narrow
divide as a word (`W1 AND 377B`), the real compiler does not (BE06, BE36, BE40). Whether the
real program can go wrong there was not measured; ours stays on the safe side.

**Card Q1B (2026-10-13):** the `W AND 377B` for a narrow out-value, a CASE selector and a narrow in-value that is in W1 is
GONE, as the real compiler does (owner rule: copy the real compiler; `docs/be-nd500/byte-differences.md` section 24, probes
`MK01` to `MK07`). The nine places of the chat programs match. **Open:** (1) `TESTUI` real domain file: DONE (2026-10-13, card R25).
ND Linker B01 under nd500x linked the real object `tests/bytes/golden/TESTUI.NRF` with `INTERF` (screen), `COBOL-85-LIB` (vtm),
`MON-CALL-LIB-A00` and `PLANC-LIB` (in that order, as CHAT does); it printed "Undefined entries: None". With COBOL-85-LIB, MON and
PLANC alone it printed 30 undefined entries (FRAME, BYTDIS, INTDIS, BLANKSCREE, RESETSCREE and the VT names), so INTERF is needed.
The file is `tests/ndlink/order/TESTUI.packed`; live lines in `tests/ndlink/order/LIST` and `tests/bytes/DOMAINS`;
`test_oracle.c` now loads the library words screen, vtm and xmp;
(2) MK07 (the real MON1, with input) is not in the run list of `e2e_nd500`; (3) `be/CS09` still has the mask behind
`a - 43 =: u; p(u)` that the real compiler does not write (the case of BE08, in `tests/bytes/OPEN`).

**Round four (2026-10-12), measured with probe `be/NW01`:**
- BE06, a narrow in-value: the real code is RIGHT - every caller loads W1 narrow
  (`W2 := big; BY1 := BY2`), so the routine may take the whole register. To match, ours must
  cut the value at the call and drop the mask in the routine; every way of calling (routine
  pointers and the old code too) must then do so. Not built.
- BE40, the out-value of a narrow routine: the real program is WRONG when the value does not
  fit the type - `fw(70000)` with an out-value of `INTEGER RANGE (0:65535)` gives 70000, the
  manual's value is 4464; `fb(255)` with `a + 1 RETURN` of a `(0:255)` gives 256. A written
  difference; ours keeps the mask at the caller.
- BE36, the whole register after a narrow `DIV4`: under nd500x the rest of the register is
  cleared by the divide. The ND-500 manual says that for loads and the logical operations
  and nothing for `DIV4`. **The owner's to decide** (trust the emulator and drop the mask, or
  keep it).

**More written differences found in round four** (ours follows the manual, the probes are in
`tests/bytes/OPEN` and in no run list):
- `be/PL01` - a POINTER stored through a pointer to a pointer (`ADDR r2 =: IND(qq)`, `qq`
  pointing at `q`): the real compiler goes on reading through the register that held `q`
  and prints 4 and 4 where the manual gives 4 and 6. **Ours had the same fault until this
  round** (the exception for "data-elements the routine uses as pointers" in `store_note`
  was made for every store); it now forgets those too when the value stored is a pointer
  (`ir_expr.holds_ptr`), and `tests/unit/test_be_nd500.c` holds the text.
- the chat client, program 2146B - a CASE selector worked out in a word and stored into a
  one-byte word of the frame: the real compiler compares one byte with the limit and jumps
  with the whole register. Ours clears the rest of the register first. No probe that goes
  wrong was written for it yet.

**Round five (2026-10-12)** (`docs/be-nd500/byte-differences.md` section 11):
- built, each read in the real compiler: the right operand of a compare keeps the stamp
  of its register (probe `be/RM11`); a RETURN without a value leaves what W1 holds
  (`be/RM12`); the right operand of `X COMP2` is set up first (`be/CP01`, which matches);
- **BE36 is settled and closed: after a narrow `DIV4` the rest of the remainder's
  register is zero.** The ND-500 Reference Manual gives the rule in general and for
  loads (ND-05.009.4, 7.4) and is silent in its DIV4 section; the ND-5000 microcode
  (MICRO-5800-B30, `DIV4_COMM` 027474 to 027500) writes the remainder with the same typed
  word as a load, and the Microprogram Guide (ND-05.022.1, 5.5) says that pass is what
  cuts a byte or halfword result down. Ours drops the mask; BE36 matches. Section 11.3
  there has every line that was read and what was not found;
- **the CASE selector is measured (probe `be/CS09`): a written difference.** "a - 43 =: u;
  CASE u" with a = 300 and u an `INTEGER RANGE (0:255)`: the real program jumps through
  word 257 of a table of three and stops at address 0 (and prints 257 for `p(u)`); the
  manual gives 1 21 31 7. A selector that is read from memory or loaded is right in the
  real code, and there ours has the real bytes;
- not built: the narrow in-value cut at the call (BE06, NW01). Open by first difference in
  12 probes: the written differences RM07, PT01, PL01, NW01, BE40, CS09 and the chat
  client; BE06; BE16, BE24, BE29 (old code); PKU07 (the PACKED worker's). The chat client has three masks behind
  the out-value of the imported BYTE routine `MON1`, which are the case of BE40 (section
  11.6 says what the owner would have to decide to make those three match).

**Also built in round four** (section 10.4 of `docs/be-nd500/byte-differences.md`): one
member of a set through the register memory; a register loaded with a constant counts as
"not empty" at a label; a MOVE into a place no register holds forgets "last stored with 0";
a wider data-element stored into a narrower place leaves no name in the register; an
imported name overlaps only a name with the same loader name (`may_alias`).

**Round six (2026-10-12)** (`docs/be-nd500/byte-differences.md` section 12.2), each read
in the real compiler or measured with a probe that now matches:
- a register stored into a parameter slot names that slot afterwards (`be/RM13`);
- a BOOLEAN part result that was tested gives its register back with its stamp
  (`be/RM14`; measured, the routine was not read);
- a wanted register (RETURN, in-value) is not emptied first for an indexed operand, so
  the index may go into that register (`be/RM15`; the load routine `0801A5D7` read in
  full);
- a wider element stored into a narrower place is loaded before the index of the
  destination is worked out (`be/RM15`);
- the first new value in a handler goes to W1 (`be/FL02`; `GENON` sets no stamp).
With these the "register choices whose cause is not found" of round five are gone from
both chat programs. Open by first difference in 12 probes: the written differences RM07,
PT01, PL01, NW01, BE40, CS09 and the chat client (five masks, at the lines section 12.5
names); BE06; BE16, BE24, BE29 (old code); PKU07 (the PACKED worker's).

**Round seven (2026-10-12)** (`docs/be-nd500/byte-differences.md` 13.4 and 13.5):
- **built: a narrow in-value is cut by the caller, and the routine takes the whole of
  W1** - as PLANC-500 G has it on both sides (probes `be/NW01`, `be/BE06`: `W2 := big;
  BY1 := BY2`; a constant is `BY1 := 54B`). Until now ours passed the wide register and
  cleared the rest in the routine, which was WRONG when ours called a routine the real
  compiler made (a library) with a value that did not fit. `BE06` and `NW01` are down to
  the out-value masks (the case of `BE40`), stated as exact places;
- **a new written difference, probe `be/TS05`: PLANC-500 G does not cut a narrow
  in-value that is in W1 already when its call comes.** With m = 300 and an in-value of
  `INTEGER RANGE (0:255)`: `m same` as the first value of a routine gives 300, `(m + 1)
  same` gives 301, `m =: b; b same` with a BYTE b gives 300 (W1 counts as holding b - the
  case of `BE08`); the manual's values are 44, 45 and 44. Ours clears the rest of W1 in
  front of the CALL (`W1 AND 377B`) unless it is known to be zero; its program prints 44
  45 51 44 (run under nd500x). `TS05` is in `tests/bytes/OPEN` with its three places and
  in no run-and-compare list;
- **the chat client has one such place, its sixth mask**: `carriageRet =: b; b
  MON2(dev)` at program 6215B (listing line 2327) - the whole word of `carriageRet` is
  the BYTE in-value of `MON2` in the real program. Until this round ours wrote the same
  bytes there, the fault of `BE08` copied without knowing. **The owner's to decide**
  whether any of the six masks is to be given up;
- `Wn AND constant` in a word now counts as leaving the register zero above the bytes
  of the constant (it does), so a value the source masked is not masked again.
Open by first difference in 13 probes: the written differences RM07, PT01, NW01, BE40,
BE06, CS09, TS05 and the chat client, each held to its exact places; PL01 (a written
difference with open ones beside it); BE16, BE24, BE29 (old code); PKU07.

**Round nine (2026-10-12): one more PLACE of the kind of PT01, probe `gen/GEN22`.** With
the record forms built, the only thing left in `GEN22` is "9 =: IND(ip); ra(i).a =: x"
(lines 30 and 31): PLANC-500 G multiplies the register it loaded `i` into three
statements before (`W4 * 40B`) although a store through a pointer stands between - wrong
when `ip` points at `i`; ours forgets at such a store and loads `i` again (`store_note`).
Its program prints nothing that shows it (`ip` points at `x`). The probe is in
`tests/bytes/OPEN` with that cause; its exact places are not stated yet. Looked for and
NOT found: a fault in the block move - PLANC-500 G forgets nothing at `BY BMOVE`
(`08015478` touches no table), but a component of a local record is not remembered in a
register after a store either (probe `be/RC03`, routine "stale": "lr.ca + 1 =: lr.ca;
r1 =: lr; lr.ca =: x" is `W1 =: B.24B; BY BMOVE r1,B.24B,14B; W MOVE B.24B,x`), so the
copy cannot leave a stale register there.

### C9 - Part results are kept in the frame, so the stack demand is bigger

Ours stores part results, parameters that need code and the value of OUTPUT in temporaries of the
frame (`push_temp` in `src/planc/be-nd500/emit.c`); the real compiler keeps them in registers and
converts straight into the parameter slot (`H WCONV t1,R.44B`, DCL04 line 8). The `INIT`/`ENTS`
operand is 4 to 8 bytes more and the instructions differ. **Done in round two for what the
register memory writes** (C8): a part result stays in its register and goes into the frame only
when the register is taken or a call comes (`savrg` in `src/planc/be-nd500/regs.inc`). **Open:** the
forms the old code still writes (`push_temp` in `src/planc/be-nd500/emit.c`); a call inside the
value of an `OUTPUT`, where the real compiler fills the first parameters, moves FREES up
(`W ADD2 B.10B,44B`), calls and moves it back (BE01, DCL30, BE28); and GEN03, where the real
`INIT` asks for 8 bytes more than ours with no instruction that uses them (cause not found).

**Round five: which words of the frame the real compiler takes is measured (probe
`be/FL01`), and not built.** PLANC-500 G has one pool of one-word temporaries - the lowest
free word, else a new one behind everything used so far. A part result takes one for a
statement; the limit of a FOR that is worked out, the return address of a handler
(`L =: B.x`) and the number of a MONITOR_CALL take one from the same pool, and the first
two never give it back. Ours gives FOR limits and handler return addresses words of their
own in front of every temporary (they are made by `frame_alloc` in `src/planc/fe/lower.c`), so
words lie in another order and the stack demand is 4 to 12 bytes bigger: 16 of the 28
places left in the chat client, 8 of the 33 in the chat server. To build it the front end
must say which words of the frame it made by itself and at which statement, and the
ND-500 back end must place them. Built in round five: the three words in which the
descriptor of a part of an array is built are a temporary of their own kind (`desc_take`
in `src/planc/be-nd500/regs.inc`; probe `be/AP03`). First difference in 8 probes (BE01, BE28,
DCL30, GEN03, USE01, BE22, FL01, CHATSV).

**Round six: the words of the frame are built** (`docs/be-nd500/byte-differences.md`
section 12.1). The routine that hands out every temporary was read in the real compiler
(`0800B6D1`: the first free one of the same SIZE in the order they were made, else a new
one at the frame counter the locals use; `GENSTAT` frees them all; the parser takes some
out of the list for good). The front end now says which words of the frame it made by
itself (`ir_hidden` in `src/planc/ir/ir.h`; the ND-100 and the host back end read none of it and
their text is unchanged for every probe), and the ND-500 back end places them at their
statement: the limit of a FOR, the selector of a CASE, the return address of a handler
(lowest free, kept), the return address of a FOR over a list (a new word, kept). Probes
`be/FL01`, `FL02`, `FL03` match. Open:
- **`be/FL04`: copied from the real compiler by card R7 (2026-10-13), the real object now.**
  PLANC-500 G lets a handler's own part result take
  the word the statement it is called from keeps its part result in: "f(m + 10) + bad(7)
  =: s" under a handler with "f(m) + f(m + 2) =: t" gives 14 in the real program (the 14
  of f(m + 10) is overwritten with 4). Until card R7 ours kept the two apart and printed 24;
  now the words a handler took are free again for the code behind it and ours prints 14.
  The new probe `be/FL05` (two part results in the handler, two behind it, two handlers in a
  row) is the real object too (`docs/be-nd500/byte-differences.md` 32).
- a narrow temporary is a whole word in ours and one byte at the frame counter in the
  real frame (seen in `BE33`); the words of the set operators, of NEW of an array and of
  a routine inside a routine are not placed by the back end (`BE22`, `USE01` not read
  again); a call inside a parameter or an OUTPUT value (BE01, DCL30, BE28, the chat
  client's line 5715); GEN03.
First difference in 7 probes (BE01, BE28, DCL30, GEN03, USE01, BE22, FL04).

**Round seven (2026-10-12)** (`docs/be-nd500/byte-differences.md` 13.1 and 13.3):
- **built: a temporary of the frame has its true size at the frame counter** - one byte
  anywhere, two bytes on an even place, everything bigger on a multiple of four; the
  placing routine was read (`0800CE90`, called through `08009570` from `0800B6D1`) and
  measured (probes `be/TS01`, `TS02`, which match). The front end says how far the frame
  reached before each word it made (`ir_hidden.before`; nothing changes for the ND-100
  and the host: 825 sources compared on one snapshot);
- **built: a call inside the value of a parameter or of OUTPUT** - the parameters are
  filled in the order written and FREES is moved up around each such call (`W ADD2
  B.10B,offset` and back; probe `be/TS04`). `BE01`, `BE28`, `DCL30` match, and the chat
  client's line 5715. Not measured and still worked out in front of the block: a WRITE
  parameter in front of the call, an inner call with an in-value that is worked out or
  with a WRITE parameter, a call inside a routine declared in a routine, every call
  the old code writes.
Open, first difference in 4 probes: `GEN03` (8 bytes of stack demand nothing uses - it
has no fill of a BYTES, so that is not the cause), `USE01`, `BE22` (the words of the set
operators), and the written difference `FL04`, held to its three places.

**Round eight** (2026-10-12): GEN03's eight bytes are found and built - a text move takes
eight bytes of the frame for the string descriptor of its target, also when the target is
BYTES of the module and the bytes stay unused (probe TM01; `regs.inc`, `val_text_move`).
Open under this entry: USE01, BE22, and the written difference FL04.

### C10 - Instruction forms the emitter does not write yet (CLOSED 2026-10-12, round fifteen)

**Closed, proved with `bytes_nd500` on 2026-10-12 (round fifteen, Debug with sanitizers, 258 probes, 0 failed):** every
probe this entry names is the real object (`BE35`, `BE18`, `USE06`, `BE37`, `HST05`, `BE38`, `BE39`, `BE23`, `GEN08`, `BE26`,
`BE11`, `BE33`, `GEN35`, `BE12`, `BE17`, `CP01`, `BE14`, `BE27`, `AL01`, `PKR06`, `NW02`, `BE20`) except two that are
WRITTEN DIFFERENCES held to exact places under their own entries: `GEN22` (C8, the fault of `PT01`) and `PKR05` (A18). The
old statement and expression code is deleted (`BUGS.md` C12, round fifteen), so no form is left that "the emitter does not
write yet" without stopping the compile by name. The history below is kept.

**Done in round three:** a VAR parameter through `IND(B.x)`, a component of a module record
through `R := address`, `W MOVE R.4B,g`, a narrow constant cut at compile time, a narrow
out-value loaded narrow, a call with only a WRITE parameter. **Open, each with its probe:** an
array inside a record that is reached through a pointer (`W2 LADDR W1.10B; W2 =: B.24B`, then
`IND(B.24B)(Wn)` - GEN22 line 27, BE35; needs a new form in the intermediate form); an add
in place on a component (`W ADD2 sum,R.0B`, BE18; inside USING, USE06); a shift count that is
converted first or stands in the instruction (BE37, HST05, BE38, BE39); a part of an array as a
parameter (BE23, GEN08); a record parameter passed on (BE26); a halfword at an odd place
(BE11); the fill of BYTES (BE33); the descriptor of a local array (GEN35). First difference in
14 probes.

**Round four:** done - `a - x =: a`, `a * x =: a`, `a / x =: a` in place (`SUB2`, `MUL2`,
`DIV2`; probe IP01). Sorted here from C13, because the data differs only as a consequence:
a WHOLE array as a parameter has its descriptor built in the parameter block by code in the
real object, where ours moves 12 bytes that lie in the data area (BE12, BE17, CP01); a text
stored into BYTES of the frame builds its string descriptor in the frame (BE14); a text move
through a descriptor (BE27). New: a component of an element of an array of records is reached
with `BY RLADDR array(Wn)` and `R.0B` (AL01); `x + 0` as an operand of a compare or an add
loads x into a register and writes no add (NW02 - read in `ASSM`, `0801B276`); element
against component in a compare sets up the right operand's register first (CP01). First
difference in 22 probes.

**Round five:** done - arrays as parameters through the register memory, in the turn of
the parameter: a whole array of the module whose lowest index is not 0 and every local
array have their descriptor built in the parameter block (no descriptor in the data
area), a part of an array has it built in three words of the frame and moved, also as
the text of OUTPUT; `ADDR(a(i))` as a value is `Xn LADDR a(Wn)` in one register (probes
`be/AP01` to `AP03`, which match; BE12, BE17, BE23, GEN08, CP01 and PKA02 match now).
**Open:** a part of an array in a call the old code writes, or with a call in a bound;
`ADDR` of an element of a local array or of an array of records; the text moves and
SFILL (BE14, BE27, BE33, GEN35 - whose descriptor matches now); everything else named
above. First difference in 18 probes.

**Round seven (2026-10-12):** done - the fill of a BYTES, "value =: bytes"
(`docs/be-nd500/byte-differences.md` 13.2; `val_fill` in `src/planc/be-nd500/regs.inc`; probes
`be/TS01`, `TS03`, `BE33`, which match, and the chat server, which is the real object
now): the value into a temporary of its own size that is never used again, eight bytes
kept for a string descriptor whether it is used or not, `W2 CLR`, `BYn SFILL`, and W1 to
W4 forgotten behind it. Read from the listings; the routine of PLANC-500 G that writes
it was not read. A constant outside 0 to 255 as the value stays the old code's. Still
open: the text moves (BE14, BE27, GEN35), everything else named above. First difference
in 17 probes.

**Round eight** (2026-10-12; `docs/be-nd500/byte-differences.md` section 14): done - the
text move in the register memory (`val_text_move`: eight bytes of the frame for the target
always, a descriptor built with `LADDR` / `W ADD3` for BYTES of the frame and for a lowest
index that is not 0, `IF < GO`; probes TM01, GEN03, GEN35); the text of OUTPUT that is a
whole BYTES with another lowest index; SHIFT (a narrower count converted first, a count of
one byte in the instruction; SH01, BE37, BE38, BE39, HST05); `x + 0` (the left operand is
loaded; NW02) and the constant 0 beside a value of one or two bytes, which makes the
operation a word (`src/planc/fe/lower.c`, `binary`; NW03 - ND-500 and host; **not built for the
ND-100 layout: PLANC-100 F was not asked**); an add or subtract in place with a component
as its operand (IP02; BE18's loop); the address of an element of an array parameter (CO01;
the corpus program CHATLIB). **Open:** a component of an element of an array of records
(`BY RLADDR array(Wn)`, then `R.offset` - AL01, GEN22, PKR06, PKR05; `rladdr` is not in the
length table of `jumps.c` yet); an array inside a record behind a pointer (BE35); a
whole-byte component of a RECORD PACKED, which PLANC-500 G never lets stand in a MOVE or a
conversion (`BY3 := R.0B; BY WCONV BY3,W2` - BE11, BE14; the intermediate form does not
say that the record is PACKED); NEW through a word of the frame (BE18); a record parameter
passed on and the copy of a record (BE26, BE27); an add in place on a component inside
USING (USE06: measured in IP02 that outside a USING it is never in place, so the
intermediate form must say that the name came from a USING). First difference in 10
probes, and the open part of PKR05.

**Round nine** (2026-10-12; `docs/be-nd500/byte-differences.md` section 15): **the record
forms are built from the mechanism, each read in PLANC-500 G** - the base of a component
(`080145D8`), the address of an operand (`0801A71B`) and the block move (`08015478`):
- a component of an element of an array of records, and of a record inside a record (of
  the module, a local, behind a pointer, a record parameter): R := the address with
  `BY RLADDR`, one per level, and R keeps nothing (probes `be/RC01`, `RC02`, `RC03`;
  `is_rladdr` and `asm_place` in `src/planc/be-nd500/regs.inc`; the front end says a record
  inside a record as "the component of the record at ADDR(outer.inner)", `record_through`
  in `src/planc/fe/lower.c`, ND-500 layout only);
- an array inside ANY record goes through `Wm LADDR component; Wm =: B.t` and
  `IND(B.t)(Wn)` - a local record, a record parameter, a pointer, an element of an array
  of records, and with index 0 in front of the record (`W1 LADDR R.37777777774B`); the
  intermediate form says the element a second way for it (`ir_expr.shape` 3 on `IRX_AT`);
- a record stored into a record (`val_copy`): the store test `0801C234` says whether the
  destination stands in the `BY BMOVE` as it is or its address goes into a register first
  (`Wn.0B`);
- an address ("ADDR place", a record as a parameter, in-value or out-value) is loaded by
  the instruction that needs it and never moved (`addr_load`; `ir_expr.rec_addr`);
- a place that is a component of a LOCAL record is never done in place and a register
  stored into it does not hold it afterwards; a constant index into an array of records
  is multiplied when the program is compiled.
`AL01`, `BE26`, `BE27`, `BE35` and `USE01` match now, and the three new probes. **Open:**
`GEN22` is down to one written difference of the kind of `PT01` (C8; not yet held to
places); `PKR06` (the register of a `GETBF` of an element of an array of records is given
out behind the index, ours in front - `packed.inc`); `BE11`, `BE14` and the open part of
`PKR05` (a whole-byte component of a RECORD PACKED goes through a register; the
intermediate form does not say PACKED); `BE18` (NEW through a word of the frame);
`USE06` (add in place inside USING; and "USING pointer" as one MOVE - seen, not
measured further). Not measured and left to the old code: an array of records that is a
parameter or behind a pointer, an element of a local array of two or four bytes under
`ADDR`, an array pointer stored into another. First difference in 6 probes (`BE11`,
`BE14`, `BE18`, `USE06`, `PKR06`, and the open part of `PKR05`).

**Round ten** (2026-10-12): done - `value :=: place` on a place that needs a register
(`W3 := 1B; W2 := ia(W3); W4 := 5B; W SWAP ia(W4),W2`, BE10 line 82; `regs.inc`, `eval`).
Nothing else of this entry was touched: the six probes above are open as they were.

### C11 - No arithmetic on constants at compile time

**Done in round three for the ND-500 sizes** (`fold_constants` in `src/planc/fe/lower.c`; measured
with the probes `be/KF01` to `KF09`, which all match byte for byte and are in the
run-and-compare list): every operator between constants, `CONSTANT` names, wrapping, divide
and MOD by zero, `**` with a negative exponent, SHIFT counts outside -31..31, relations (an IF
on one has no compare). **Open:** the index of a two-dimensional array with constant indexes
is still multiplied and added in the program, the real compiler has one constant (BE10); an
operand that is a character constant, an enumeration value or `SIZE(...)` is not measured and
stays an operation; nothing is done for the ND-100 (A16).

**Round ten** (2026-10-12): done - two constant indexes of a two-dimensional array are one
constant (`src/planc/fe/lower.c`, "two constant indexes are one constant"; BE10 and BE15 match).
One constant index beside one that is none is not measured and stays an operation.

**Round D14** (2026-10-18): closed. Measured with `be/MX01` to `be/MX03` (module array, frame array, 2-byte and
1-byte elements, an index that is an operation): a constant FIRST index is `first * length` at compile time and
is loaded before the second index is added (`W1 := 4; W1 + j`); a constant SECOND index stays `W1 := i; W1 * 4;
W1 + 2`; `h(2,j+1)` is `W1 := j; W1 + 1; W1 + 8`. All three match byte for byte, as whole domains and in the
run. The ND-100 layout is not measured and unchanged.

### C12 - FOR, USING, CASE and handlers have another shape (CLOSED 2026-10-12, round fifteen)

**Closed, proved with `bytes_nd500` on 2026-10-12 (round fifteen, 258 probes, 0 failed) and `e2e_nd500` (226 of 226):** every
probe this entry names is the real object (`GEN16`, `BE09`, `CS01` to `CS04`, `CS07`, `GEN07`, `BE15`, `BE13`, `BE16`,
`BE19`, `BE41`, `BE42`, `FR01`, `FR02`, `FR05`, `BE20`, `BE21`, `FL01` to `FL03`, `OE02`, `OE03`) or a WRITTEN DIFFERENCE
held to exact places that has its own entry: `CS08`, `FR04`, `FL04` (C9), `FR06` (C15). The fence of the old code is gone.
The history below is kept.

**Done in round three:** the start value of a FOR is stored first and a constant one keeps its
own size (`BY WCONV 2B,i`; probes FR01, FR02 - the order was wrong in `src/planc/fe/layout.inc`, so
a limit that reads the control variable gave another loop); the bounds `MININDEX:MAXINDEX`
and the pointer of a USING go through a register; no `GO` behind the loop instruction.
**Open:** CASE as a jump table in the data area, `W1 := c; JUMPG table(W1)`, where ours
compares (GEN16, BE09; read in the real compiler: the table has one address per value from 0
up, an empty slot goes to ELSE or the end); a routine inside a routine lies BEFORE the entry
instruction of its outer routine with no jump around it (GEN07, BE15); a call while a handler
is in force (BE13); FOR over a list of records and the list operators (BE19, BE41, BE42,
old code); FOR with a limit of another size than its variable, and with a variable of a range
type - the real compiler ends those loops with an add and a compare, not `LOOPI` (FR01,
FR02); BE20. First difference in 11 probes.

**Round four:** done - CASE as a jump through a table in the data area for a selector of an
enumeration or of a one-byte range (`IRS_CASE`; probes GEN16, BE09, CS01 to CS04, CS07, all
matching); no RET for the ENDROUTINE behind a CASE with ELSE whose groups all return; `FOR i
IN 3:1 DO` as a plain jump; the limit of a FOR through a register. **Open, new:** a CASE
selector of two or four bytes that is no enumeration still gets the compares (the real
compiler warns `OUT OF RANGE` there, probe CS05); FOR with a control variable of an
ENUMERATION ends with `W INCR; W COMP2; IF <<= GO` (BE21). **Copied from the real compiler
against the manual by card R4 (2026-10-13; probe `be/CS08`, the real object now):** a routine
whose last statement is a CASE WITHOUT ELSE in which every group ends with RETURN gets no RET
for its ENDROUTINE, so a value without a group runs on into the code of the next routine - its
program prints 1 and stops where the manual gives ten numbers. Until card R4 ours wrote the
RET; now it writes none, and the ND-500 program prints 1 and stops like the real one
(`docs/be-nd500/byte-differences.md` 29). The host program still returns from the routine
there (`PLAN.md` Q21).

**Round eight** (2026-10-12): done - **a call inside a later handler of a routine has the
EARLIER handler in force** (BE13 line 66: `IF -K GO; CALL first handler`; RM 7549). Until
then ours had no handler in force inside any handler body, so a call that failed there
left the routine where the real program runs the first handler and goes on: ours was
wrong against the manual, not only against the bytes (`src/planc/fe/lower.c`, `N_ON`; ND-500
and host - **for the ND-100 layout it is as before, not measured on PLANC-100 F**). Done
too: the end of a handler forgets nothing by itself, so the registers its body used are
given out last behind it (BE16). **Open:** a routine inside a routine before the entry of
its outer routine (GEN07, BE15); FOR over a list (`W MOVE R.4B,cur` and a test in memory;
BE19, BE41) and the list operators (`W2 := address of the head; W1 := record; W3 := offset;
CLRK; CALL #REMV; IF K RET` - also under a handler, where ours calls the handler; BE42);
FOR without `LOOPI` (FR01, FR02, BE21); BE20. First difference in 9 probes.

**Round ten** (2026-10-12; `docs/be-nd500/byte-differences.md` section 16): done - **a
routine declared inside a routine** lies in front of the entry of the routine around it,
is written by the register memory, is called with its parameters stored straight into
their words of the frame, and has a pool of temporaries of its own right behind its
locals (`src/planc/be-nd500/emit.c`: `nested_statement`, `frame_plan`, `emit_unit`;
`regs.inc`, `val_call`; GEN07, BE15 and the new NR01, NR02 match). Done - **FOR that ends
with an add and a compare** for a control variable of an enumeration, one that is never
negative, and a limit that is a data-element of another size (`src/planc/fe/lower.c`,
`lower_for_range`; FR01, FR02 and the new FR05 match; BE21's loop matches and the probe
is open for its set operators). **Copied from the real compiler against the manual by card R3
(2026-10-13; probe `be/FR04`, the real object now):** FOR over an enumeration IN REVERSE ends a
round with a compare WITHOUT sign (`W DECR c; W TEST c; IF >>= GO`), so a loop down to the first
value of the type never ends by itself - its program prints 3 5 12 where the manual gives 3 5 8
(RM 7157: REVERSE counts down to the lowest value of the range). Until card R3 ours compared with
sign there; now ours writes the real compare and prints 3 5 12
(`docs/be-nd500/byte-differences.md` 28). The same loop over an enumeration that is a component
of some bits was measured with the new probe `PKU24` and is the real object too. **Open:** FOR
over a list (BE19, BE41) and the list operators (BE42); BE20; the set operators of BE21.
First difference in 5 probes. See also C15 (the limit of a FOR).

### C13 - Data area: nameless constants, order of literals, predeclared data-elements

(a) A set constant in a statement lies with the literals of its routine in the real object, among
the data-elements in ours (BE22 line 77). (b) The order of literals and descriptors differs in
routines with handlers, text in the frame and array pointers (BE14, BE12, CHATSV from byte
11 900). (c) `INTEGER : later?` followed later by `INTEGER : later := 7`: the real compiler lays
it out at the full declaration, our front end at the predeclaration (DCL10 line 5; that is the
layout in `src/planc/fe`, not the emitter). Not touched in round three. First difference in 11
probes (BE12, BE14, BE17, BE21, BE22, BE27, DCL10, DCL38, USE01, CHATSV, CHAT; their lines in
`tests/bytes/OPEN` say which of the three it is, read from the first difference only). Seen
on the way: two uses of the same literal on ONE source line share one descriptor in the real
object (EXP08 line 11, both `'I8'` at the same address). The simple cases are fixed
(literals statement by statement, CP 1.4), and the data-elements of the module match in every
probe but DCL10.

**Round four - done, all three and two more** (`docs/be-nd500/byte-differences.md` 10.1):
(a) a set constant, also one of a single word, is a literal of its routine (probes SC01,
SC02; DCL38 matches); (b) the "order of literals" was two things - a data-element declared
BEHIND a routine lies behind that routine's literals, because the real compiler has one data
counter (probe DL01; the first difference of both chat programs, whose data areas now have
the real order), and in BE12, BE14, BE17 and BE27 a descriptor that the real compiler builds
by code (moved to C10); (c) the front end's place was right and the emitter wrote the
data-elements in list order (DCL10 matches); (d) new: an array of records of the module
starts on a multiple of four (probe AL01; USE01's data matches). **Open:** (e) a set type of
more than 256 members is 32 bytes in the real object and 40 in ours - both compilers warn
`OUT OF RANGE` at such a type (probe SC03, kept for its listing; `BUGS.md` B5). Not
measured: the order inside one statement that has both a text and a set constant; an array
of records as a component of a record or as a local.

### C14 - A data-element of the module declared twice: the compiler ended with a signal (fixed), two types are refused

**Seen in:** `planc --target 500 tests/oracle/dcl/DCL11.PLNC` (`INTEGER : x, y, x := 4`)
ended with `abort()`, exit 134: the lowering named the second data-element `X.2`, and the
pass that sizes the jumps could not read `w move d_X.2,r.36`. **Two causes, both fixed
2026-10-12:**
- a line the size pass cannot read ended the PROCESS (`abort()` in `nd500_emit`). It ends
  the compile now: the message, no text, a non-zero exit of `planc`;
- what a twice-declared name means was built by likeness and was wrong. Measured (probes
  `dcl/DCL11`, `dcl/RD01`): PLANC-500 G warns, gives the second declaration room and its
  start value, and the NAME GOES ON MEANING THE FIRST data-element. Built so in
  `lower_data` (`src/planc/fe/lower.c`, "declared twice"); DCL11 now has the real bytes and is in
  `tests/bytes/MATCH`; `tests/unit/test_be_nd500.c` (`declared_twice`) holds both cases.

**Refused by name, a fault of the real compiler that is not copied:** a second declaration
of ANOTHER type. PLANC-500 G then uses the first one's place with the second one's type -
`INTEGER : x := 1`, `INTEGER2 : x := 2`, `OUTPUT(1,'I8',x)` is `H WCONV` on the first two
bytes of the word, and `7 =: x` is `H MOVE` into them (RD01, which has warnings and so no
output to compare). Also refused: an exported name declared twice (not measured which one
the loader sees), a start value that is no single number, more than sixteen such names.
**Not measured:** PLANC-100 - for the ND-100 the lowering is as it was (two places, the
name means the later one, the label `X.2`).
**Still ending the process** in `src/planc/be-nd500` when a limit of the back end itself is hit
(none is reached by any probe or corpus program): more than 256 words of temporaries in
one routine, no free register, more than 64 indexed operands in one statement, more than
64 CASE statements inside each other, out of memory. They print a message and `abort()`;
turning them into a refused compile needs a way out of the middle of the emitter.
**Done in round five:** all five end the COMPILE now - one message that names the limit
and the source line (`nd500 back end: more than 64 CASE statements inside each other
(source line 13)`), no text, a non-zero exit of `planc`. `nd500_emit` sets a way back
with `setjmp` and `limit_hit` (`src/planc/be-nd500/emit.c`) goes there; the unit case
`be_nd500.limits` reaches each of the five with the limits set low
(`nd500_emit_test_limits`). **Left:** `src/planc/be-nd500/packed.inc` has one `abort()` of its
own (its owner's file, not changed); and the text of a routine's head that was being
held while its body was written is not given back when a limit is hit there.

### C15 - The limit of a FOR is read at every round by both real compilers; the manual has it worked out once - DONE as the real rule (card Q2A, 2026-10-13); the cases not measured stay open

**The manual** (ND-60.117.5 page 115, RM 7146, 7148): the data-elements of the list of a FOR are worked
out once, when the loop starts, so a change during the loop to a name used in them does not change
how the loop runs; the bounds of a range are worked out at the same time, in the same way.
**Both real compilers** (PLANC-500 G, PLANC-100 F; probes `tests/oracle/be/FR06` and `FR10`, 15 loops, both agree):
a limit that is the NAME of a plain variable (global or local, any size, also in a range of a list and as the lower
bound of a REVERSE range) is read again at every round; a constant, an operation, a function result, a record
component and an array element (constant or variable index) are worked out once. FR06 prints **1 1 1 4** (manual
**3 5 4 4**); FR10 prints **1 3 3 3 8 3 3 3 3 1 3 1 3 5 1**.
**Ours now does the same** (`for_limit_is_plain_variable` in `src/planc/fe/lower.c`; ND-500 and host back ends): FR06 and FR10
are the real object byte for byte (`bytes_nd500` MATCH), have a packed real domain, and print the real numbers
(`e2e_nd500`). The difference with the manual is written in `docs/be-nd500/byte-differences.md` section 25. The old
`for_keeps` guess (copy the limit when the body might change it) is gone.
**Not measured, left as ours had it, still open:** a pointer as the control variable; an enumeration limit that is a
variable (ours reads it at every round); a limit reached through a pointer; a reference parameter; a control variable
that is a component of some bits with a limit that is a record component or an operation (refused by name now; it read
the component at every round before); the ND-100 back end: the front-end change reaches it (a record component limit is copied once, as PLANC-100 F does); the ND-100 sweep (`tools/oracle/nd100-diff/sweep.sh`) is the same before and after, 419 same, 3 different, 8 refused; FR10 itself was not compiled and compared on the ND-100.
Probe each on the real PLANC-500 G before building anything for them.

### C16 - `nd500-as` could not write a halfword literal for a BY instruction (CLOSED 2026-10-14)

**Closed 2026-10-14, with the owner's leave to change the assembler.** In `pcc-nd500`,
`src/nd500-as/optable.c`, `decide_operand`: when a constant does not fit the instruction's data type and the
text gives an explicit length (`$128:h`), that length now stands; without a suffix nothing changed (the
largest size of the type, as before). Built and installed as `/usr/local/bin/nd500-as` (the old binary is
kept beside it as `nd500-as.before-2026-10-14`); committed in that repository, not pushed. Ours writes
`by2 := $128:h` for a byte constant above 127 (`regs.inc`, eval of `IRX_CONST` shape 1). `be/BE22` is the real
object: `bytes_nd500` 329 of 329, `tests/bytes/OPEN` holds no probe. Measured for 128 only; 129 to 255 take the
same form for the same reason (they do not fit a signed byte), not run on the real compiler. The text below
is the entry as it was opened.

PLANC-500 G loads the number 128 (`ABS` of a set of 100 members; probe `be/BE22` line 66) as
`BY2 := CE 00 80` - a literal of two bytes, because 128 does not fit a signed byte. `nd500-as`
cuts the constant to the data type of the instruction and writes `CD 80`, whatever suffix the
text gives (`$128`, `$128:h`, `$128:w`, `$0x80:h` all give `05 CD 80`; tried 2026-10-12). The
program runs the same; the object is one byte shorter and every address behind the place is one
less. Our back end writes `by2 := $128`; the jump pass counts what the assembler writes.
`be/BE22` is held to this one place in `tests/bytes/OPEN` (`P2152B CE0080/CD80`). The fix
belongs in `pcc-nd500` (phase 2 todo 9 of `PLAN.md`, with C3, C5, C6, C7).

**Where it is decided (read in round fourteen, `src/nd500-as/optable.c` of pcc-nd500, not changed):** `min_size()` finds that
the constant 128 needs a halfword data part (`T_S_INT`, above 0x7f: `min_d_sz = O_HS`); `max_size()` gives a constant operand
of an instruction with an implicit data type the ceiling of THAT type (`O_CON`, `dt_mask` set: `max_sz = 1 << plbit(dt_mask)`,
for `BY` the byte); `min_sz > sz_ceiling` returns `NOT_OK` ("Data Part is too big"). What the caller does with `NOT_OK` for an
operand so that the byte comes out as `CD 80` was NOT read. The suffix of the operand (`:h`) is not consulted before that
ceiling. The table `op_code[]` has the form for it - CONSTANT with `:h` is `0xCE` - so the assembler can write what the real
compiler wrote; the ceiling says it must not. Whether the ND-500 manual lets a `BY` instruction take a halfword constant
(the real compiler's object says the machine does) was not looked up in the manual. **What the compiler could do:** nothing in
the text - no suffix reaches the encoder; writing the four bytes with `.byte` would be direct binary (decided against). So it
stays open here, with the fix named: in `max_size()` let a CONSTANT operand have the ceiling of its own data part (`O_WS`)
when the text names it with a suffix, or always. Owner of that repository to decide.

### C18 - A FOR limit that is a record component was read again every round (CLOSED 2026-10-13, card Q2A)

Found by the analysis of Q2 (`docs/be-nd500/byte-differences.md` section 25). Probe `be/FR10` loop 7: both real compilers copy the
limit `r.c` once and run 3 rounds; ours read the component at every round and ran 1. Cause: `once()` in
`src/planc/fe/lower.c` keeps any data-element of the right size as it is, so a component (an `IRX_VAR` with a record offset)
went into the loop instruction. Fixed: only the NAME of a plain variable is kept; every other data-element limit is
copied with `once_copy`. FR10 is MATCH and in `e2e_nd500`.

### C19 - `++` or `--` on a plain data-element whose value is used was not built (CLOSED 2026-10-13, the same day)

**Closed.** Three more probes (`tests/oracle/be/RM07E`, `RM07F`, `RM07G`) measured the shapes this entry
listed: `--`, a data-element of a routine, INTEGER2 and INTEGER1, a range (0:255), a parameter, the value
as an operand, as a parameter and in a compare, twice in a row, and a data-element a register holds. Built
in `val_incr_plain` (`src/planc/be-nd500/regs.inc`): a data-element of the module goes through R (`R := its
address`, or `W RLADDR g` when a register holds it), one of a routine through its word of the frame or
the register that holds it. `RM07D` to `RM07G` are the real object and the real domain file and are in
`e2e_nd500`; unit case `be_nd500.incr_value_plain`; `docs/be-nd500/byte-differences.md` 34. The host back
end was not looked at for this form. The text below is the entry as it was opened.

`++ g2 =: g3` with `g2` an INTEGER of the module stops the compile ("an expression the register memory
does not write"). Measured once on PLANC-500 G (probe `tests/oracle/be/RM07D`, listing in
`tests/bytes/golden`): `R := address of g2; W2 := R.0B:S; W2 + 1B; W2 =: R.0B:S; W2 =: g3` - through R
and a register, not `W INCR` - and `g2 =: e` behind it is still `W STZ e` when `g2` was last stored with
0 (the rule of card R5, `docs/be-nd500/byte-differences.md` 30; the real program prints 0 and 1).
Not measured: `--`, a data-element of a routine, other sizes, what R and the register are taken to hold
afterwards, a use other than a store. `RM07D` is in `tests/oracle/MANIFEST` (its messages are compared)
and its real listing and object are kept; it is in no byte or run list, because the byte test fails a
probe ours does not compile and this entry is the place that names it. To do: one
card - probe those forms, then build it in `eval` (`src/planc/be-nd500/regs.inc`, case `IRX_INCR`).

### C20 - The value behind two pointers as a parameter: the real compiler stores R into a frame word (CLOSED 2026-10-13, the same day)

**Closed.** A second probe (`tests/oracle/be/PL05`, eight shapes) gave the rule: R is stored into a new
word of the frame when it holds a pointer that was itself read through R by `IND(IND(pp))` and R is then
loaded for the parameter block in the same statement; not behind one pointer, not when the value goes
into a data-element first, not for a chain of record components (`BE18`). Built as a mark in the register
memory (`r_part`, `load_frees` in `src/planc/be-nd500/regs.inc`). `PL04` and `PL05` are the real object and the
real domain file and are in `e2e_nd500`; unit case `be_nd500.r_part_result_saved`;
`docs/be-nd500/byte-differences.md` 35. Not measured, no mark: `IND` of a component that is a pointer, and
a component behind `IND(pp)`. The text below is the entry as it was opened.

`p(IND(IND(ppa)))` with `ppa` an `INTEGER POINTER POINTER`. PLANC-500 G (probe `tests/oracle/be/PL04`,
listing in `tests/bytes/golden`): `R := ppa; R := R.0B:S; W2 := R.0B:S; R =: B.24B:S; R := B.10B:S;
W2 =: R.24B:S; CALL` - it stores R into a new word of the frame (the stack demand of the routine is one
word more) and nothing reads that word again. Ours writes no such store: three bytes less in the
program and `INIT ..,14H` where the real object has `18H`. Both programs print 5 and 5. Found by card
R6; why the real compiler saves R there was not read in its code and no second shape was probed, so it
is not built. `PL04` is on `tests/bytes/OPEN` under this entry. To do: one card - probe the shapes (one
IND, two, three; as a parameter, in a store, in OUTPUT), read the routine that writes `R =:`, build it.

### C21 - `nd500-as` crashes now and then (a segmentation fault), on programs that assemble at other times

2026-10-14, twice in runs of the twelve gates, each time after a front-end change that does not touch
the program: `domains_nd500` on EXP08 (the log was empty) and `bytes_nd500` on BE43 (the log holds
`Segmentation fault (core dumped)`). In both runs the other test assembled the same program and it
matched; the next runs passed. By hand the same `BE43.s` assembled 310 times without a crash.
**Found:** valgrind on that `BE43.s` reports `Syscall param write(buf) points to uninitialised byte(s)`
from `xpr_end` (pcc-nd500, `src/nd500-as/intfiles.c` line 195, called from `put_xnode_list`,
`put_expr`, `ops_out`): the terminator record `struct xnode_disk` is written to the intermediate file
with parts never set (only the two name arrays and five fields are). Pass 2 reads these records back;
whether it reads a part that was not set, and so whether this is the crash, is NOT proven - a crash
that comes and goes with what memory held fits it. The first fix to try belongs in the pcc-nd500
repository (owner's, PLAN.md D19): clear the whole record (`memset(&disk_terminator, 0, sizeof
disk_terminator)`) and the records `xpr_add` and `rel_add` write; then run valgrind over every probe.
Until then a gate may fail on this by chance; the failing run names the program and the next run passes.
A third time the same day, in `e2e_nd500` on KW30, the assembler did not crash but stopped with
`Fatal: unknown instruction` at the label line `planc_sync0_t:` of a text that assembles at every
other time (the byte test assembled KW30 in the same run, and `e2e_nd500` passed it right after): a
wrong reading, which fits garbage in the intermediate file as well as the crash does.

**Fixed in pcc-nd500 (owner's go-ahead 2026-10-14; commit `f591df0` there, not pushed).** valgrind
over all 1964 assembler files of the build found uninitialised data in 661, from three places:
`new_xnode` handed out nodes as `malloc` or the retired list left them (`op_node` sets only
`n_type`; `xpr_add` reads `rel_p` of every node and copied a name through a garbage or stale
pointer - the crash); `num_node` copied the whole `union uval` though its callers set one member;
and the three disk records were written with their padding unset. After the fix valgrind reports 0
of 1964, and `bytes_nd500`, `domains_nd500`, `e2e_nd500`, `tutorial_nd500` and `ndlink_chat` pass
with it. **Left:** the gates take `nd500-as` from the PATH, which is `/usr/local/bin/nd500-as`, the
old build; installing the new one there needs root. Until then a gate can still fail on this by
chance.

### C17 - A routine inside a routine inside a routine (depth 2 built; deeper and the first routine with a temporary open, card T3b)

**Done.** Probes `be/LR04` (depth 2, parameters and values) and `be/LR08` (two routines inside one, a local word, a
### C22 - `ROUTINE REFERENCE`: built for the ND-500 in the measured forms; the rest refused (OPEN, 2026-12-11, PLAN.md C12)

**What the real compiler does** (PLANC-500 G, probe `be/AQ02`, prints `6 8 10 13`): a REFERENCE routine gets
every parameter by address, as a STANDARD routine does (`docs/be-nd500/code-patterns.md` 3.5): the caller puts the
argument count and one address per parameter in the `CALL` itself (`CALL byref,1B,w`); a constant or an
expression is first stored in a frame temporary (`W MOVE 11B,B.24B:S`; `W2 =: B.24B:S`) and its address goes in
the `CALL`. Inside, the parameter is read `W1 := IND(B.24B)`. The one difference seen from STANDARD: the call is
followed by `IF K RET`, as an ordinary call is (a REFERENCE routine may ERRETURN, UG 3822). Inside the value of
an OUTPUT the call stands between `W ADD2 B.10B,44B` and `W ADD2 B.10B,-44B`, as an ordinary call does.

Measured the same day, each with its real object and listing in `tests/bytes/golden`:

- **In-value** (`be/AQ03`, prints `15 18`): loaded into W1 behind the parameters, just before the CALL
  (`W MOVE 3B,B.24B; W1 := w; CALL addin,1B,B.24B`); the routine stores it in the value slot behind the
  parameters (`W1 =: B.30B`, first local at `B.34B`).
- **ERRETURN** (`be/AQ04`, prints `2 1`, as BE04 for an ordinary routine): `W1 := IND(B.24B); RETK`; the caller's
  `IF K RET` passes it on.
- **INTEGER ARRAY parameter** (`be/AQ05`, prints `24 6 3`): the dimensions do travel (UG 10031). The caller builds
  the three words of a descriptor in its own frame (address for index 0, lowest, highest index) and passes three
  addresses: `CALL sum,3B,IND(B.24B),IND(B.30B),IND(B.34B)`. So the routine holds the address, the lowest and the
  highest index in three words, as an ordinary routine's descriptor (`MAXINDEX(a,1)` is `W1 := B.34B`). These three
  words are never given back in the routine: each array argument takes new ones, also in later statements
  (`be/AQ08`, prints `3 5 9 3 8`: B.24B, B.40B, B.60B, B.74B, B.110B, while a one-word temporary B.54B is reused).
- **WRITE and READ WRITE** (`be/AQ06`, prints `5 6`): the address of the data-element, written `W1 =: IND(B.24B)`.
- **REFERENCE routine inside a routine** (`be/AQ07`): compiles with 0 diagnostics but the program prints nothing
  (an empty line instead of `12`). The routine gets `ENTD; L =: B.34B`, reads `IND(B.40B)` and leaves with
  `CLRK; JUMPG B.34B`, while the call passes `CALL inner,1B,B.50B`; UG 10031 says it does not run right.
  Written in `docs/real-compiler-faults.md`. Ours copies it on the ND-500, fault and all (see below).

**Ours, built** (ND-500 only; `lay_out_reference_signature` in `src/planc/fe/lower.c`, `val_std_call` in
`src/planc/be-nd500/regs.inc`): INTEGER parameters read or WRITE / READ WRITE, a one-dimension INTEGER ARRAY of the module
or of the frame with a lowest index other than 0, an INTEGER in-value beside an INTEGER out-value (a constant or a
data-element of the module as the in-value), an INTEGER out-value, ERRETURN, and a call inside the value of an OUTPUT with a
data-element, a constant or a plain expression as argument. A REFERENCE routine inside a routine without an in-value
(AQ07): made as any routine inside a routine (`lower_routine_inside`), its parameters laid out as for REFERENCE in
the frame around it, and called as a REFERENCE routine to its ENTD (`std_call_plain`, `val_std_call`) - the real
compiler's faulty code, so the program prints an empty line as the real one does. AQ02 to AQ08 equal byte for byte
in `tests/bytes/MATCH`. The host back end (`src/planc/be-c/emit_c.c`) writes the same calls with the IF K RET, and refuses
an array argument and a REFERENCE routine inside a routine (the manual is the rule there: it does not run right, UG 10031).
PLANC-100 F with the AQ07 source: see `docs/real-compiler-faults.md`; ours refuses REFERENCE on the ND-100.

**Still refused by name** (not measured): a REFERENCE routine inside a routine with an in-value, or on the host; a call
through a pointer to a REFERENCE routine; any REFERENCE routine on the ND-100; REAL, REAL8, record, narrow INTEGER
or BOOLEAN parameters and values; an array other than a whole one-dimension INTEGER ARRAY with a lowest index
other than 0 (a part, a WRITE array, two dimensions, BYTES, a lowest index 0, an array parameter passed on); an
array argument on the host; an in-value without an out-value, or one other than a constant or a data-element of the module. A REFERENCE call with an
in-value inside the value of an OUTPUT, and a REFERENCE call inside a parameter of another (`byref(byref(v))`,
written as for STANDARD, BE24), are compiled but their bytes were not measured.

temporary in the last one, a temporary in the routine around) and `be/LR09` (a temporary in an inner routine that is not the last) are MATCH, have a packed real domain and a line in
`tests/ndlink/order/LIST`, and are in `e2e_nd500`. The layout rule is `docs/be-nd500/byte-differences.md` 22.7.
Two causes were found and fixed: (1) the emitter kept one list of pieces for the first level (`nest_from`, `nest_to`);
it keeps one piece per routine at any depth now, in the order the routines end, each without the pieces inside it;
(2) `lower_routine` set the leave slot to 0 after an inner routine ended, so the next call in the routine around it
wrote `IF K RET` instead of `IF -K GO; JUMPG B.slot`; it is restored to the slot of the routine around it now. The refusal
in `lower.c` is gone.

**Left, each by name.** (a) Words the front end makes by itself (descriptors, `IRH_*` words of `rt->hidden`) inside a
routine at depth 2 are taken as words of the first-level routine around it (`frame_plan`); not measured. (b) Depth 3 and
deeper: the code is written the same way, no probe. (c) A routine at depth 2 with a handler or a FOR list inside: no probe.

## ndlink - what the linker does not do

`ndlink` (`src/ndtools/ndlink/`) stops with a message that carries the number below whenever it meets
one of these; it never guesses. Evidence and the measurements behind each entry:
`docs/ndlink/measurements.md`. "LM nnnn" is a line of the ND Linker manual ND-860289-2.

### N14 - The link information area: written as the real linker writes it; what is left

**Done (2026-10-12).** `ndlink` keeps the symbol table the way ND Linker B01 keeps it in its
memory and writes the area out of it by B01's method (`src/ndtools/ndlink/linkinfo.c`; the format,
the routines read in `LINKER-B01:DOM` and the measurements:
`docs/ndlink/link-information-format.md`). Fed the real compiler's objects and the real
libraries, the WHOLE domain file is the real linker's, every byte and the same length: 205
probes (`tests/ndlink/whole`, test `ndlink_oracle`), TRAP2 and LEX46, and the chat client
and server (`ndlink_chat`). The real linker appends to a domain `ndlink` wrote and resolves
references from its link information. No test is red for N14 any more.

**Left, each by name:**

- **The LINKLOCK (bytes 0 to 3 of a domain file).** ND Linker B01 under SINTRAN III
  writes another number for every link (`06360000H`, `06350000H`, `08040000H`,
  `09C40000H` in four links; "a random number", LM 8962); under nd500x it writes 0, and so
  does `ndlink`. Where B01 takes the number from was not read. The 13 vendor domains of the
  oracle root: nine have `FFFF0000H`, four a 16-bit number in the upper half; the lower 16
  bits are 0 in all of them (`docs/ndlink/measurements.md` section 17).

  **The two segment numbers are decided (owner, 2026-10-14, PLAN.md Q5):** `ndlink`
  writes SINTRAN III's 0 (its table) and 1 (the domain file) by default, so a domain from
  `ndlink` is the file B01 writes under SINTRAN III but for the LINKLOCK. Measured
  2026-10-12 on three probes (`tests/ndlink/sintran`) and again 2026-10-14 on the linked
  probes of `tests/oracle` (`tools/image/lane2-probes.sh`, `tools/image/dom-diff-kind.py`;
  the count is in `docs/measurements/lane2-2026-10-14.md`), all under SINTRAN III VSX/500 L
  booted on the nd100x emulator with its ND-5000. The tests that compare with domains made under nd500x before nd500x 57f6143 (`order`,
  `chat`, the domains of `tests/bytes`, `TRAP2.DOM`, `LEX46.DOM`) set the old nd500x's 2 and 3 (`LIT_ND500X_TABLE_SEGMENT`,
  `NDL_ND500X_FILE_SEGMENT`; `--table-segment 2 --file-segment 3`); the links of
  `tests/ndlink/sintran` use the default and so hold it. Since nd500x 57f6143 (422B and
  412B pick segments as SINTRAN III) nd500x gives the linker 0 and 1 too; `tests/ndlink/whole`
  was made again with it on 2026-12-01 and uses the default
  (`docs/measurements/realnrf-segments-2026-12-01.md`).
- **The size of the linker's table segment** was not read; B01 stops with error 452H when
  it is full, `ndlink` does not.
- **A second domain opened in the same run of the real linker**: whether the table memory
  is cleared was not read; if not, bytes of the first domain could lie behind the list of
  the second. The oracle and `ndlink` make one domain per run.
- **Entries `ndlink` never makes**: common blocks (N3), routine vectors, SAVE-ENTRIES,
  DELETE-ENTRIES, symbols of segments linked to.

### N18 - The order of the orders in an nd500-as object: built; what is left

**Done (2026-10-12).** The link information of a domain made from OUR compiler's objects
is the real linker's: the compiler says the kind of every use of an exported or imported
name (`ndref_NAME`, `nddrf_NAME`) and how its text and data were interleaved
(`planc_syncN_t`, `planc_syncN_d`), and `ndl_load_aout` carries out definitions and
references in the order the real object has them (`src/ndtools/ndlink/link.c`, `AOUT_SYNC_PREFIX`
and `aout_reference_name`; `src/planc/be-nd500/emit.c`, the lines marked N18). The facts, the
real objects decoded in order and the contract: `docs/ndlink/aout-object-order.md`. The
test: `domains_nd500` (`tests/bytes/domains_nd500.c`) compares the WHOLE domain file from
our whole chain with the real one for every probe of `tests/bytes/MATCH` and for the links
of `tests/bytes/DOMAINS` (several objects, both load orders).

Three corpus domains that were listed open under this number (CHATARR, CHATCTST, CHATVT)
were no fault of the order: CHATCTST and CHATVT were the mark of the list of undefined
entries (A11, closed), and CHATARR was also a fault of the test, which linked a module
without a main program WITH the library (`libraries_of` in `tests/bytes/domains_nd500.c`).
All three are the real file now, from the real objects and from ours.

**Left, each by name** (not measured in the round of 2026-10-12 either; looked at again
2026-10-19: the first three cannot be measured on the real linker - it reads NRF files only and
never sees an object from nd500-as, so there is no real file to compare with; they stay as
written):

- **A plain outside name** - an object written by hand or by another compiler, and the
  run-time routines our compiler calls as `ndlib_X` - does not say its kind (`REF_ANY`):
  it is entered as a reference to a program symbol and the definition of a data symbol
  takes it out all the same (`lit_define`, `any_kind`). The link information of such an
  object is the real one only when no data symbol is referred to before it is defined.
- **An object without the marks** is loaded in the order of its tables (symbols, text
  relocations, data relocations), as before.
- **Module boundaries** inside one object are not said. The real linker takes names that
  start with the byte 1EH out at the END of a module; PLANC-500 G makes none.
- **The stack array of INISTACK or of a routine with a stack of its own**, if exported:
  the emitter writes its own label, the real compiler would write a DRF. Not measured: it is a
  question to PLANC-500 G (a probe with an exported stack array and its NRF), not to the linker;
  not done in the linker round of 2026-10-19.

### N8 - A module that ends with the file, without END: built for a library with a vector and for a file without one

**Done (2026-10-12) for a module the fast load vector names.** The last module of the real
`PLANC-LIB-F00` (LIB `FREE_P`) has no END group, and the real linker ended with the data
address 4 bytes higher than its groups explain. The cause, read in LINKER-B01 and seen in
an instruction trace: the group executor ends every group with "load address of the mode
in use += table[control byte of the group just read]" (B01 1E0D4; the table is at 261B8H
of its data segment: NL for LDI and ADI, NL or 4 for REF, DRF and LRF, 4 for APA and ADA,
0 for all others). The routine of a vector entry reads the module's groups until one says
"end"; END does, and so does a read behind the last byte of the file - and then the cell
still holds the control byte of the module's LAST group, so that group is counted twice.
`FREE_P` ends with `LDI NL=4` in data mode: 4 more. `ndlink` does the same
(`src/ndtools/ndlink/link.c`, "A MODULE THAT ENDS WITH THE FILE"); a program that needs `FREE_P`
links. Measured with the real library and with six libraries written by hand (last group
END, LDN, LDI, REF, APA, LDI in data mode), whole files compared: `tests/ndlink/order`
N8, NVEND, NVLDN, NVLDI2, NVREF, NVAPA, NVLDI3.

**A file without a vector: built 2026-10-19** (`docs/ndlink/measurements.md` section 14, "N8").
The end of the file ends the module like END, but the names that start with 1EH stay in the
table and no checksum is looked at; `tests/ndlink/order` F1A to F1L (the last group LDI, REF,
DRF, APA, REP), F1C, F1N, F1O, F1P, F1P2 (libraries). The same round found that the real linker
accepts a BEG inside a module (it changes the language), runs groups behind an END as if the
module went on, loads a module with a LIB that no DEF follows without a message (so `ndlink`
no longer stops for that), and does not call a missing END a fault anywhere.

**Left, by name:** a last group that is MIS (vector or not); what a module loaded AFTER a
vector module that ends with the file meets (B01 leaves its mark "inside a vector module" set,
cell 2614CH); groups behind the END of a module that ended in DATA mode (probe `G1`: the real
linker loads the byte into the PROGRAM segment at the data load address and moves the data
load address; `ndlink` refuses it, nothing understood); groups at the start of a file, before
any BEG (refused as before).

### N15 - Fast load vector entry without a symbol (closed 2026-10-12)

Its module is loaded in the first pass of the file, whoever refers to what, as LM 8397
says, and the entries behind it are read as always - read in B01 (2470F-24725) and
measured with three libraries written by hand, with `SPECIAL-LOAD ... LIBRARY` and with
`LOAD` (the same file both ways): `tests/ndlink/order` NUONE, NUTWO, NULAST. The earlier
measurement ("not loaded") could not be repeated; its file was not kept. Read at the same
place and built: another pass over the vector is made when a module was loaded in the
pass AND any name of the whole table is still undefined (not only names of the vector),
and the end of the vector is the number -1 alone. `src/ndtools/ndlink/link.c`, `load_by_vector`.

### N19 - REF, DRF and LRF with a numeric field of 1 to 3 bytes: ND Linker B01 does not do what the manual says (CLOSED 2026-12-11, PLAN.md F6)

**Closed: `ndlink` copies B01** (owner 2026-12-04: copy the real linker for short link fields).
Measured with eleven hand-made links (`tests/ndlink/order` N4B, N19A to N19OF, in `LIST` and
`NEWER-ND500X`; `docs/ndlink/measurements.md` section 16): the place is four bytes and the load
address moves by four; with the symbol defined, the first NL bytes get the top NL bytes of
(value << 8 * (4 - NL)) + N, N sign-extended; with the symbol not defined, the top NL bytes of N,
and the definition adds the value to all four bytes; the other bytes are not touched; no message.
Built in `src/ndtools/ndlink/link.c` ("A SHORT NUMERIC FIELD"); unit test
`measured_short_numeric_fields`; `ndlink_oracle` gives the real file for all eleven.
**Still refused by name:** a MIS ADD/SUB/MUL/DIV in front of such a reference (N1N, `apply_mis_op`).
**Not measured:** NL 5 to 7 (`ndlink` does what the manual says).

The text below is the first finding, kept as it was.

LM 8280-8285: "NL<>0, the symbol value will occupy the next N bytes", the sum of the
numeric value and the symbol value, and the load address moves by that many. `ndlink` does
that (`reference_symbol`). ND Linker B01, measured 2026-10-12 with
`tests/ndlink/order/N4B.NRF` (DEF AA at 4B; LRF NL=2 N=5 AA; LRF NL=2 N=5 BB; LRF NL=1 N=7
AA; REF NL=2 N=5 AA, each with an LDI in front): every such group takes FOUR bytes of the
area, the place of `NL=2 N=5 AA` holds `00 04 00 00` and that of `NL=1 N=7 AA` holds
`04 00 00 00` - the low NL bytes of the symbol value at the front, the number not added.
With NL 0 and NL 4 the two agree (every reference of the 231 real objects and the 13 real
libraries looked at has NL 0 or 4). The routine (B01 23863) was not read to the end, so it
is not known whether this is meant. **Decision needed from the owner:** follow the manual
(as now; `ndlink`'s domain of N4B differs from B01's in 13 bytes) or the real linker.
`N4B.NRF` is kept; it is in no list.

### N19b - LDN with a two-byte count: ND Linker B01 loads nothing (found 2026-10-19, open)

A hand-made module `BEG, DEF AA, LDI 11 22, LDN (control byte DAH, count 00 02, bytes 31 32), END`
(`tests/ndlink/order/make-f-cases.py` had it as `F1K` while the round was on; the file is not kept)
linked by B01 gives program 6B: the LDN loaded nothing. `ndlink` loads the two bytes (program 10B).
The same with a one-byte count (`D9 02`, section 10 of `docs/ndlink/measurements.md`, `NVLDN`)
works: the two bytes are loaded. No real file has an LDN with NL 2. Whether B01 reads the count
differently (as a symbolic length? as a count in words?) is not known. Not built; not in any list.

Measured again 2026-10-20 while the NRF converter was built (`docs/measurements/emit-nrf-2026-10-20.md`
section 5), with a module `BEG, DMO, LDN, 16 bytes, PMO, MSA, LDI, END` and the real linker
(`tools/oracle/link-nrf.sh`): the count in one byte (`D9 10`) loads the 16 bytes (data 24B); the count
in two bytes (`DA 00 10`) and in three bytes load NOTHING (`Program: 4B  Data: 4B`, and at CLOSE
`Program segment 1 not loaded upon`); a two-byte count of 300 fills the linker's screen with text and
makes no domain. `ndlink` loads all three. The converter writes only one-byte counts (runs over 255
bytes are cut), as all 32182 LDN groups of the real libraries and objects are. `ndlink` has no refusal for
NL 2 and NL 3; what the real linker does with the bytes behind such a group is not known.

### N20 - `ndlink` fed the real object of `be/OC02` did not give the real domain (CLOSED 2026-10-12, round fourteen)

**Cause: the test line, not the linker.** The real domain of `OC02` was made by the harness with the root that holds the
Monitor Call Package: its job `LINKER-AUTO-PLNC:JOB` loads `MON-CALL-LIB-A00` BEFORE `PLANC-LIB`, and that library has its
own copy of `#DEMAND` (23 bytes in the domain: `9C FE 03 54 03 E4 3C 54 42 ...` against the 19 bytes of PLANC-LIB-F00). The
object calls `#DEMAND` (NEW), so the real linker took it out of the first library and loaded it before `#UTI4`. The test line
`OC02 planc OC02` said PLANC-LIB alone. Read in order: the real DOM's program segment from the end of the object (277B) is
`#DEMAND` of MON-CALL-LIB, then `#UTI4`, and the link information entries carry other addresses; `ndlink -l MON-CALL-LIB-A00
-l PLANC-LIB` on the same real object gives the real file with 0 differing bytes.

**Fixed:** `tests/ndlink/order/LIST` knows the word `mon+planc` (the same word `tests/ndlink/whole/LIST` has), the line is
`OC02 mon+planc OC02`, and `order_links` in `src/ndtools/ndlink/tests/test_oracle.c` loads `NDLINK_MON_LIB` in front of the library for
it; without the variable the line is reported NOT RUN (ctest "Skipped"), never passed. Every probe of round fourteen that
calls `#DEMAND` (`OD01` to `OD06`) has that word too.

**What to remember:** a real domain made with `SINTRAN_ROOT=~/npc-oracle-root` has the Monitor Call Package in front of
PLANC-LIB whether the program uses it or not, and its copies of the runtime modules (`#DEMAND` at least) win. A link that
differs from the real file in the ORDER of the library modules should first be tried with that word.

### Points the manual leaves open, with no real file to settle them

Every group of every object and library at hand was decoded and counted on 2026-10-12: the
231 objects of `tests/bytes/golden`, the ten libraries of the standalone SINTRAN root
(PLANC-LIB, PLANC-LIB-B, PLANC-LIB-F00, NC-LIB, NC-LIB-A06, CAT-LIB, CAT-LIB-B06,
COBOL-85-LIB, USLIB3, DEBUGGER-B), MON-CALL-LIB-A00, XMP-500-B02 and INTERF. Each entry
below says what that count found.

All the entries here that name a "measured 2026-10-19" are in `docs/ndlink/measurements.md`
section 14, with the hand-made files (`tests/ndlink/order/make-f-cases.py`) and the real domains
(`tests/ndlink/order/*.packed`, listed in `tests/ndlink/order/LIST`).

- **N1 - MIS ADD / SUB / MUL / DIV** (LM 8412-8415): **built 2026-10-19.** The operation waits
  for the next REF, LRF or DRF (any groups in between), is carried out on the four bytes at BP
  as signed 32-bit numbers if the symbol is defined, and BP moves four bytes; an undefined
  symbol drops the operation and the table entry carries it (field OPER 0 to 3). Cases `M1A` to
  `M1X`. **Left:** a reference with NL 1 to 3 after the MIS (`N1N.NRF` gave 08000010H where
  the manual's sum is 08000018H; it is the N19 behaviour of NL 1 to 3 and refused); division by
  a symbol of value 0 (the real linker stops with `*** ND LINKER abortion ***`, `N1J.NRF`;
  `ndlink` stops by name); whether the operation lives on into the next module (`ndlink`
  forgets it).
- **N2 - REP with count 0** (LM 11005-11007, "is not repeated"): **built 2026-10-19.** The next
  group or compound group is loaded zero times; the count is unsigned (`REP` with FFH is 255).
  Cases `N2A` to `N2E`.
- **N4 - LRF (closed 2026-10-12).** B01 has no LRF routine: it sends message 40CH ("LRF NRF
  contol group used") and calls the routine of REF. Measured with
  `tests/ndlink/order/N4A.NRF`, whole file compared; `ndlink` carries LRF out as REF. No
  file holds an LRF group. Decoded again 2026-10-12 from `tests/ndlink/order/N4A.packed`
  (the real linker's file): the second LRF (name BB, never defined) leaves four zero bytes
  at program byte 0AH AND an entry in the link information (flags 01H, value `0800000AH`),
  so the place waits like a REF. The NDInsight `NRF-FILE-FORMAT.md` row for LRF follows the
  manual (the field is written as zero) and does not say that; see
  `docs/ndlink/measurements.md` section 17.3, doc bug 5. The message 40CH does show on the console, once
  per LRF group (seen 2026-10-19; the first run missed it); `ndlink` prints it now.
- **N5 - a group that changes bytes still waiting for an undefined symbol** (ADI, a second
  REF, a load on top of them): **built 2026-10-19.** All are carried out like on other bytes;
  the definition ADDS the symbol value to the bytes the place holds (it does not overwrite
  them with the stored numeric value). Cases `N5A` to `N5L`, `D5A` to `D5Q`. The earlier
  refusal of `ndlink` was a gap in `ndlink`, the real linker has no such stop.
- **N6 - REF to a symbol defined by DDF, or DRF to one defined by DEF**: **built 2026-10-19.**
  Two symbol tables; a REF finds only DEF symbols, a DRF only DDF symbols; the other stays
  undefined. Cases `N6A`, `N6B`, `L61` to `L66`. (A reference out of an nd500-as object that does
  not say its kind, N18, still takes whichever is defined.)
- **N7 - a symbol defined twice**: **built 2026-10-19.** The first definition stays, the second
  gives `*** WARNING - Redefinition of AA = 1000000005B ignored.` and changes nothing; DEF and DDF
  of one name are two symbols. Cases `N7A` to `N7E`. **Left:** the text is checked by eye only
  (the order tests compare domain files, not the console text); a redefinition by a module of
  another language is not tried.
- **N10 - BEG with a target machine or operating system byte** (LM 8174-8214): **built
  2026-10-19 for a machine byte outside 32 to 63.** The 4th byte goes to header byte 07H, the
  5th to 08H, the first non-zero value of each stays; priority, address length and later bytes
  change nothing. Cases `N10A` to `N10L`, `V10`, `V31`, `V64`. **Left:** a machine byte of 32 to 63
  (`N10V44.NRF`; FLAGS 70H, THA 0, data size 0 and the data part not used; refused by name);
  the BEG of a library module that is left out; a BEG inside a module with these bytes.
- **N11 - SPECIAL-LOAD LIBRARY of a module that has no LIB group** (LM 7485, "only loads
  entries which are referred"): **built 2026-10-19.** The module is loaded group by group up to
  its first DEF or DDF; a wanted name accepts the module, any other stops its load there.
  Cases `L1` to `L9`. **Left:** the language bit in the header for a module that stopped at
  its first definition.
- **N12 - bytes loaded above the place where the load address ends** (a module that moves PP
  or DP back): **built 2026-10-19.** They are in the file; the size stays the load address;
  the trap area zeroes them in the data segment. A program segment the load address never
  moved in has size 0, is not "used", and the linker says "Program segment 1 not loaded upon,
  segment not allocated." Cases `N12A` to `N12K`. **Left:** the groups behind an END in data
  mode (`G1`, see N8).

### Parts not written

- **N3 - common blocks**: LIB in data mode with a size, DDF with a size in C, COBOL, FORTRAN,
  PASCAL (LM 8247, 8303-8311), and the common load address #CCLC.
- **N9 - debug information** (DBG groups, LM 8396). The debug area of the domain is empty.
- **N16 - nd500-as objects with bss, common symbols, or global symbols that are not text
  or data.** nd500-as puts bss after the data and adds the data size to its addresses;
  nd500-ld rounds between the two. No object with any of these has been taken apart, and
  our compiler writes none.
- **N17 - relocations in nd500-as objects that are one or two bytes long, or relative to
  their own place.** The format has them and nd500-ld handles them; every relocation in the
  objects looked at is four bytes and not relative.
- Not numbered, because nothing in an object file leads to them: segments other than
  number 1, free segments (`:SEG`), linking to other files, SET-TRAP-CONDITION, the
  compressed file layout, and the NRF writer of `docs/ndlink-design.md`.

### N21 - `ndlink --emit-nrf`: what is not measured (opened 2026-10-20; the main part closed 2026-10-20)

The NRF that `ndlink --emit-nrf` writes from an object of our compiler is the real compiler's
file byte for byte in 203 of 203 probes (`emitnrf_bytes_nd500`, `tools/oracle/emitnrf-bytes-check.sh`;
`docs/measurements/emit-nrf-2026-10-20.md` section 4). The a.out object cannot say several things, so
the back end writes local labels into the assembly text (no byte of code or data) and `src/ndtools/ndlink/aorder.c`
reads them: `planc_stoN_d` / `planc_enoN_d` (declared storage, `REP`), `planc_lateN_bB_t` (the frame size
of `INIT`, `ENTM`, `ENTS`), `planc_jmpN_t` (the two-byte distance of a jump), `planc_rtN_t` (the end of a
nested routine), `planc_rdN_d` (where the data-elements declared behind a routine start), `planc_modN_t` /
`planc_modN_d` (a further module). What is still open, each named, none seen in the 203 probes:

1. **A data field that names a later address** (a table or descriptor in the data that points forward).
   The real compiler's patch for it was not seen (all 1595 `FMO` groups are preceded by `PMO`, and none
   is for a field in the data); the converter writes such a field as before (`ADA` with the offset
   now), and the real linker makes the real domain from it. Not verified against the real file.
2. **Jumps the jump pass writes as bytes** (`raw_jump`, `jumps.c`) and the four-byte `GO` (`:w`) get no
   jump mark; whether the real compiler patches their distance is not measured. The forward jump with a
   two-byte distance is a patch (`ADI` of two bytes, target - field); a jump whose distance field is zero
   or negative is taken as a backward jump.
3. **The order of a global definition and a patch at the same address.** The converter patches first, then
   writes the `DEF` / `DDF` group (the unit test `emit`). The 203 probes have 15 definitions and do not decide it.
4. **An object without the marks** (made by hand or by another compiler) gets the same groups as before
   in the order of its tables, with the forward references patched; declared storage is plain zero bytes,
   frame sizes are plain bytes, and the module is one `BEG` .. `END`.
5. **Data of module N before its start.** The padding that `.align 2` puts in front of a further module
   is written at the end of the module before it. The four probes with two modules (GEN09, BE17, BE27,
   BE43) are equal; whether one of them has such padding was not checked.

## host - the C back end and libplanc

The gate is the ctest target `e2e_host`. Every program that is red is named here.

### H1 - Monitor calls the host refuses where ndmonlib's answer is not SINTRAN III's (seven until 2026-11-30, none now: 66B and 313B taken off with ndmonlib 430df6d, 122B with e6c1877, 214B with 5f1b694)

**2026-12-05:** the refused list `not_settled` in `src/planc/runtime/planc_mon_ndmon.c` is empty; its head comment
names the ndmonlib commit and the test for each call taken off (214B: the three-argument form only; other
forms and a second call in one program stop by name inside ndmonlib).

Probe BE29 (calls 0, 2B, 11B, 32B) passes since monitor calls go through `#MON_P` as read from
ND's library and ndmonlib (`src/planc/runtime/planc_mon_ndmon.c`). For seven calls that ndmonlib has a
handler for, the handler reads its parameters another way than `#MON_P` hands them over, so the
result would be wrong: 22B OutUpTo8Bytes, 24B Out8Bytes, 122B ReserveResource, 162B OutString,
214B GetUserName, 313B InBufferState, 327B FileSystemFunction (function 3). The host runtime
stops the program with a message that says which. One of the two sides is wrong for each call;
which one can only be settled on real SINTRAN. The cases are in
`docs/host/ndmonlib-review.md` section 6.

**214B, 2026-10-12:** the chat client calls it, and the real client on real SINTRAN printed the
right user name (`docs/chat/status.md` 5.5), which tells that the real monitor writes the name
where the string descriptor points. A program that links `src/planc/runtime/planc_monx.o` (the chat) gets
a host handler that does that (Q19). Without that object 214B is still refused. The other six
stay refused; the chat does not use them.

**2026-11-29** (`docs/measurements/power-and-moncalls-2026-11-29.md`, probe MC22): under nd500x
(lane 1, which answers with ndmonlib) 24B prints the descriptor's eight bytes, 22B prints nothing,
162B returns status F8000072H and 214B writes no name: the mismatch of `ndmonlib-review.md`
section 6, seen in a real PLANC-500 G program. A lane 2 run (SINTRAN III on nd100x with its
ND-5000) was started on a private copy of `ND5000.IMG`; the terminal said `SYSTEM UNAVAILABLE` and
no login was made, so the seven calls are still not settled and stay refused.

**2026-11-30, lane 2 reached** (`power-and-moncalls-2026-11-29.md` section 4): after `SET-AVAIL` on the
console the telnet terminal logs in; MC22 compiled, linked with the real `MON-CALL-LIB-A00` and ran
under SINTRAN III. 22B and 24B print the text `ABCDEFGH`, 162B prints `ABCDE` and returns status 0;
214B with a BYTES parameter stops with PROTECT VIOLATION (open). So ndmonlib differs from SINTRAN III
on 22B (prints nothing), 24B (prints the descriptor) and 162B (status F8000072H); reported, ndmonlib not
changed. 122B, 313B and 327B were not run.

**2026-11-30, the rest measured and ndmonlib corrected** (`docs/measurements/moncalls-lane2-2026-11-30.md`,
probes MC23 and MC24 under SINTRAN III, lane 2): 22B and 24B write min(count, 8) bytes through the
descriptor; 162B gives status 0 in W1; 122B gives 0 or -1 in W1 and, with WaitFlag 1, no error
return; 313B's two-argument form is (device, NoUntilBreak) with NoInBuffer in W1; 327B function 3
writes the full name `(PACK-ONE:USER)NAME:TYPE;1` and an apostrophe through the descriptor. ndmonlib
commit 51a3e6e answers so (not pushed). **Still open here:** the submodule pointer is not moved, so
`src/planc/runtime/planc_mon_ndmon.c` still refuses all seven calls (`not_settled`); taking six of them off
that list waits for the owner to move the pointer. 214B stays refused: the five-parameter form took
the error return for every index pair tried (ndmonlib `docs/BUGS.md` M3). Differences left in
ndmonlib: the 313B break count (M1) and no device list for 122B (M2).

**2026-11-30, pointer moved to ndmonlib de96316** (ndmonlib b623bfd: 21B, 13B, 66B, 36B,
307B and the 313B break count as SINTRAN III answers them, `moncalls-lane2-break-2026-11-30.md`;
de96316 and fb8bfc8: 13B drops only the keys typed ahead at a terminal, not the lines of a pipe,
a file or a MODE file - b623bfd read the whole input away, which ended LINKER-B01 under nd500x
with piped commands). de96316 is not on ndmonlib's origin yet, so this pointer is not pushed.
`not_settled` now refuses four calls, each by name and each made in `test_refused`:
122B (no device list, ndmonlib M2: device 511 and the line printer are reserved where SINTRAN III
gave -1), 214B (M3), 313B and 66B (ndmonlib M7: they count ndmonlib's own queue, not the
program's terminal, so they would give 0 with bytes typed; seen under nd500x with probe MCB6).
Made again and held to the SINTRAN III answer in `tests/host/test_mon_binding.c` `test_settled`
and `test_start_and_stop`: 22B, 24B (the text, at most 8 bytes), 162B (ABCDE, status 0), 327B
function 3 (the full name and an apostrophe), 21B (8 bytes, then 3 with the CR, after SetBreak 1),
13B (the typed-ahead bytes gone), 36B and 307B (No Wait: 1B with nothing typed gives error 3).
For No Wait the host runtime's console does not wait any more when it is asked whether a byte is
there (`con_available`). Not shown by the test: the test hook cannot tell "nothing typed yet"
from "the input has ended", and both give error 3.

Still not known for 32B: whether real SINTRAN sends the zero bytes of `BYTES : msg(0:9)`
holding `HIJ` to the terminal. `#MON_P` hands over all ten bytes and an apostrophe; ndmonlib
stops at the first zero byte; the terminal shows no difference.

**2026-11-30, pointer moved to ndmonlib e6c1877** (its BUGS.md M2 and M8,
`docs/measurements/moncalls-m8-2026-11-30.md`, probes MC31 and MC32 under SINTRAN III): 122B
answers from the device lists SINTRAN III gave on the lane-2 pack (input part up to 1794,
output part up to 1789) and stops by name above them, so it comes off `not_settled`; it is
held to SINTRAN's answer in `test_settled_m8` (own terminal, output part, status 0; 511 status -1;
1800 stopped). In the same test: 143B gives 0 1 1 11 for user M8C of the list USER-INDEXES.TXT in
the SINTRAN root (SINTRAN III gave 0 1 1 11 for M8C in user-file slot 13B) and stops for a user
the list does not name; 100B gives error 1013B, as SINTRAN III. `not_settled` now refuses one
call: 214B (ndmonlib M3).

### H5 - The host gate takes about 8 minutes, it took about 70 seconds (closed 2026-10-19, cause measured)

Cause: where the build directory lies, and how busy the machine is. Nothing in the test or
the runtime. `e2e_host` (140 programs, each: planc, cc with the sanitizers, link with
`libplanc.a`, run) measured 2026-10-19, WSL, 20 cores, Debug build, source tree on the
Linux disk in every run (the earlier runs of 2026-10-12 had it on the Windows disk):

| build directory | machine | `e2e_host` wall time |
|---|---|---|
| Linux disk of WSL | idle (load 0.7) | 67.5, 64.0, 62.0 s (user 10.5, sys 6 s: the rest is waiting) |
| Windows disk seen from WSL | idle | 480.8 s (user 19, sys 46 s) |
| Linux disk of WSL | 20 busy loops added, load 24 before | 713.4 s |

So the 512 s of 2026-10-12 is the Windows-disk case (3.4 s per program against 0.46 s). One
program's compile and link, measured apart: library and output on the Windows disk 1.72 s;
library there, output on Linux 0.83 s; library on Linux, output on Windows 1.28 s; both on
Linux 0.27 s. Writing the 0.96 MB executable and reading the 2.7 MB library through the
Windows disk are the two costs. The 70 seconds are 140 times 0.46 s of process starts and
file writes, 16 s of it CPU time. No code was changed: the build directory of the host gates
belongs on the Linux disk of WSL (`docs/setup-new-machine.md`). A gate run beside other
agents' emulator runs can take ten times as long without any fault.

### H2 - A failed ASSERT without a handler prints `(HOST)` in place of the address (closed 2026-10-19 with the reason; the output stays different)

Measured 2026-10-19 with `tools/oracle/planc500-oracle.sh` on `tests/tutorial/ch11/T1106`
(nd500x, PLANC-500 G, ND Linker B01): the program's last line is
`ASSERT VIOLATION AT 01000000103`, and the emulator adds its own text behind it on the same
line (`[ENTF] Using fixed data area at B=0x08000530, args=0, ret=0x08000043`). 01000000103
octal is 0x08000043, the `ret=` of the emulator line: the address of the instruction behind
the call of `#FATA`, in the domain (the placement line says `domain 1, start 0x08000004`).
Between the line end of the text before and the `A` of `ASSERT` the raw run log holds no other
byte, so the two bytes that H2 asked about are not seen at the console of nd500x (not
verified where else they go).

Why the host cannot print it: the number is a place in a linked ND-500 domain. The host
program is C; the ND-500 back end writes assembler text, not object code, so no offset of
that call exists in this tree, and the domain start depends on the link. A made-up number
would look like an address and be wrong, so the host prints the words the real routine prints
and `(HOST)` where the number stands. The line cannot equal the real `.out` either way: that
file holds the emulator's `[ENTF]` text. `tests/tutorial/HOST-OPEN` keeps `ch11/T1106` with
this reason; no gate probe reaches `planc_fata`.

Checked again 2026-11-21: the `[ENTF] ...` text is printed by nd500x itself, an unconditional
`printf` at the end of the ENTF instruction (`src/cpu/instructions/CALL/Entf.c` of the nd500x
repository, the line `[ENTF] Using fixed data area at B=0x%08X, args=%u, ret=0x%08X`). It is
emulator trace output, not the program's nor SINTRAN's, and it is in `T1106.out` because the
oracle script keeps the emulator's whole console. That is a defect of nd500x (a trace line on
the program's console) and is not fixed in this repository; the host does not print it.
**2026-11-30:** nd500x 85c2af6 prints the line only when the trace is on, and `T1106.out` was made
again with `tests/tutorial/run.sh` (no `[ENTF]` text now). Still the line stays different on the host: `01000000103` is the return address
`0x08000043` in the linked domain, which the host program does not have. T1106 stays on
`HOST-OPEN` under this entry.

### H6 - The monitor call routines MON1 ... MN120 are written from the manual, not read from the real code

`src/planc/runtime/planc_monlib.c`: the signatures are those of ND-60.117.5 appendix E, the monitor call's
parameters in the order ndmonlib's handlers read them. The code of the real routines
(`MON-CALL-LIB-A00:NRF`) is not on this machine in a form that can be read, so it is NOT known whether
the real `MON1` goes through `#MON_P` or makes the call itself, nor what it leaves in registers
and its frame. A program can see the out-value, W1 and K, and those are given. If the real
routines differ in something visible, this is where it shows. To close: disassemble the module of
`MON1` from `MON-CALL-LIB-A00` or `COBOL-85-LIB` in a linked domain (`nd500-dis`) and compare.

### H7 - The real VTM sends one cursor position the host screen library does not

In the console stream of the real chat client (`tests/host/chat/real-client-console.bin`), where the
client clears its "who is here" and "rooms" panels (`VTCREC` over 7 rows, 31 columns, with a
viewport), the stream holds `ESC [ 13 ; 25 H` after the 31 blanks of row 13 and before `ESC [ 14 ; 25 H`.
It is there in both panels of every real run (the four pairs of `docs/chat/status.md` 12), 201
bytes after the start of the output of that call (the `ESC [ 22 ; 4 H` of the call before, then 194
bytes of clearing). The host library does not send it. The screen text is the same. Not understood:
a guess is that VTM's output buffer of about 200 bytes is flushed there and VTM sends the cursor
position again; but the frame of the same client (2000 bytes in one go) has no such position, so
the guess is incomplete. `e2e_chat_host` holds the host stream to exactly these two tokens in these
two places and fails on any other difference. To close: measure `VTCREC` with other sizes on real
SINTRAN (the KEYPROB-style probe of `VTM-KEY-CODES.md`) and find the rule.

### H9 - Rules of ndlibxmsg that are guesses

The list is `docs/host/ndlibxmsg.md` section 4: what a joiner past the last seat gets back
(`XRBUS`), two ports of one name, `XMPFREA` for more than the message holds, the port current and
the task current message being one, the high word of a magic number, the extra out-values of
`XMPFM2P`, a negative `XMPINFC`, the message space. None is reached by the chat script. Each is
measured on real SINTRAN (the chat server and a test client, or the sample of the manual) and the
entry closed one rule at a time.

### H10 - `build.bat` (release) stopped on GCC 16: `-Werror=clobbered` in `nd500_emit` - FIXED 2026-10-12

Cause: `nd500_emit` (`src/planc/be-nd500/emit.c`) read its arguments `unit` and `len` after the
`longjmp` return, and GCC 16 `-O2` may keep them in registers over `setjmp`. Fix: the two
arguments are copied to static variables before `setjmp` and only the copies are read after it.
Behind it, the release build showed the real `-Wformat-truncation` stops of PLAN.md phase 5
todo 8 (it was a guess then, it is real now): four `snprintf` of an operand text into a buffer
as long as its symbol (`regs.inc`, `packed.inc`) - now checked by `operand_fits`, which ends the
compile like any back-end limit if a text is cut (PLANC names are 10 characters, no program
reaches it) - and buffer sizes in `e2e_nd100.c`, `bytes_nd500.c`, `domains_nd500.c`.
Checked: `build.bat` (release) builds all of it on Windows; Linux Debug with
`-fsanitize=address,undefined`: ctest 15 of 20 pass, 5 skipped, 0 fail.

### H11 - `build.bat debug` stopped: `%lu` for a 64-bit value in `e2e_nd500.c` - FIXED 2026-10-12

`unsigned long long` and `%llu` now (`long` is 32 bits on Windows). `build.bat debug` builds.

### H13 - `tools_unit` `lsp.include_files_are_found` fails on Windows: a file URI loses its drive letter

2026-10-12, Windows (release build, MinGW). `tests/tools/test_lsp.c:143`: the message of a
diagnostic names the path without its drive letter (`/Dev/.../tests/tools/data/BADSYM.SYMB`) where the
path with the drive letter in front is wanted. The path made from a file URI (or into one) drops the drive letter. Open, not looked into. The
other 48 cases of `tools_unit` pass on Windows.

### H15 - Tutorial programs the host back end refuses, or runs with another output (gate `tutorial_host`, 2026-10-14)

The first run of `tutorial_host` (2026-10-14): 116 of the 131 programs with a real output printed
the same natively. Two were faults of ours and were fixed the same day: `ch12/T1207` ran without
end (the C back end called the ROUTINEERROR handler behind `#NEW`; PLANC-500 G writes `IF K RET`
there, `docs/be-nd500/byte-differences.md` 36) and `ch08/T0806` printed `0 0 0 0` for `a =: b`
with INTEGER arrays (the C back end counted the lowest index and the length of a whole array of
words in bytes, BUGS.md T7); `ch16/T1603` failed because the test did not give the folder of the
MON-CALL-NAMES file. The rest, each named in `tests/tutorial/HOST-OPEN`, open here unless another
entry has it:

- FIXED 2026-10-14 (PLAN.md A19, A21; `text_span` and `gen_output` in `src/planc/be-c/emit_c.c`, as
  the ND-500 back end's `text_side_build` and `comp_array`): T0805, T0902, T0904, T0907 pass
  natively; TM01 to TM03 are in `e2e_host`. A20, the same day: two BYTES compared as a whole
  (`planc_scopa`, BY SCOPA of ND-05.009.4 14.12: unsigned, pad 0); T0809 and TR01 pass.
  The items below as they were opened:
- **Text stores the host refuses** (`this kind of text in a text store`): a part of a BYTES on
  either side, `'abracadabra' =: magic(5:15)` and `magic(9:13) =: word` (`ch08/T0805`); a text into
  a BYTES component of a record, through USING (`ch09/T0904`) and as `folk(1).hname`
  (`ch09/T0907`). Built for the ND-500 (BUGS.md T6); the C back end's `text_span` takes a literal,
  a whole array and one row of a BYTES array only.
- **Two BYTES compared as a whole** (`ch08/T0809`): built for the ND-500 (T8), the host refuses.
- **A record that holds a BYTES stored whole into an element** of an array of records,
  `b1 =: shelf(i)` (`ch09/T0902`, `this kind of array argument`).
- **The register memory of the real compiler** (`ch07/T0705`, `w =: u; u =: w` prints 300 on the
  ND-500, 44 natively): FIXED 2026-10-14 (PLAN.md A4, `docs/host/register-memory-on-host.md`):
  the host prints 300; T0705 passes. The other shapes (RM07, PT01, PL01, FL04, CS08) are PLAN.md
  A5 to A9.
- **A routine called with one parameter short** through a wrong IMPORT (`ch14/T1406`): the real
  program reads the word behind the operands in the frame, and `amount` read as INTEGER1 is 8
  afterwards; natively it is 0. What lies in that word on the ND-500 was not read; the host's
  frame has something else there. Measured 2026-11-21 (oracle run of `ch14/T1406.PLNC`, the
  domain disassembled with `nd500-dis`, the data part read from the `.DOM`): `addto` is
  `ENTS` and reads `a` at `B.24B` and `b` at `B.30B` (byte 0x14 and 0x18 of its frame). The
  caller writes only `R.24B` (`W SET1 R.24B:S`) before `CALL ADDTO`; the word at `R.30B` is
  Read in the run 2026-12-11 (PLAN.md A22, oracle on nd500x): T1406 run again prints the
  the one the OUTPUT before it left there: `BY BMOVE $0x80004F4,R.30B:S,14B` copied the
  12-byte format argument of `'I5'`, whose first word is `0x080004F0`, the domain address of
  the text `I5` in the data part. So `b` = 0x080004F0 and `amount` = 1000 + 1 + 0x080004F0 =
  0x080008D9, whose first byte is 8. The value is an address the linker gave a constant in
  the ND-500 domain; the host program keeps its texts at host addresses and passes OUTPUT's
  format another way, so the word is not determinable on the host. It stays open; T1406
  stays on `HOST-OPEN` under this entry.
  stored output (`0`, `8`); the listing shows only `W SET1 R.24B:S` between the last OUTPUT's
  `BY BMOVE ... R.30B:S,14B` and `CALL ADDTO`. A copy of T1406 with `amount` imported as
  INTEGER and printed with `'I12'` prints `1000`, then `134219993` = 0x080008D9 = 1001 +
  0x080004F0, so `b` is 0x080004F0 in the run. In `T1406.DOM` the text `I5` (0x49 0x35) lies at
  data byte 0x4F0, followed by its descriptor `08 0004F0`, 0, 1 - the first word the BMOVE
  copies. The word is the caller's own argument area, written by the OUTPUT call before it,
  holding a linker-given ND-500 domain address; it is no rule a host program can copy (its
  texts have host addresses, BUGS.md H2 has the same cause). Decision: T1406 stays named open.

### H21 - REAL on the host: built 2026-10-19; what is left (PLAN.md B3)

**Open, measured 2026-12-10: RD66 stays out of `e2e_host`.** Its second line prints `v(n)` with
n = 5 for `REAL ARRAY : v(0:2)` (REAL8 behind `$REAL-PRECISION 15`), a read 16 bytes past the
array. The real PLANC-500 G prints `0.000`, the host `*******`. Cause, read in the real domain
(`RD66.DOM` of the oracle run, data of module rd66): behind the last data-element (`i`, ends at
2344B) PLANC-500 G puts the first statement's text `F8.3` at 2344B and then that text's
descriptor at 2350B (address word `08 0004E8`, then 0, then 3, the length less one); `v(5)` at
2354B reads the descriptor's last two words, 0 and 3, a double with exponent 0, printed as zero.
The host lays only the characters of the texts behind the data (`string_layout` in
`src/planc/be-c/emit_c.c`, BUGS.md A9: "the descriptors ... not copied"), so at the same place it has
the next `F8.3`. To build: lay the host's module data as the ND-500 back end does (texts, padding,
then every descriptor and pooled constant of the statement in the order the code uses them,
`src/planc/be-nd500/emit.c` pool_flush), with the host's own addresses in the address words. Not
guessed with zeros. INPUT into a REAL8 and OUTPUT behind `$REAL-PRECISION` are built
(item 1); R8X03, R8X05, RD56, RD57, RD67 to RD69, RD72, RD73 are in `e2e_host`.

**Built** (`docs/measurements/real-host-2026-10-19.md`): a 32-bit REAL is the ND-500 float word in a
`uint32_t`; `+ - * /`, negation, `ABS`, the six relations, `++` and `--`, `i CONVERT REAL`,
`r CONVERT INTEGER`, REAL constants (the float word, or a whole number the machine converts),
parameters, in-values, out-values, array elements and `OUTPUT` of a REAL in `F`, `E` and `D`
(`planc_utre`). The arithmetic is `src/planc/runtime/planc_real.c`: the ND-500's own format and the rounding of
ND-05.009.4 7.2.7, exact result and one rounding, no host float anywhere. `#UTRE` is
`src/planc/runtime/planc_real_out.c`, ported step for step from the library's machine code (domain of probe
RL12). Tests: `host_unit_real` (the arithmetic against a second implementation of the manual written
with another representation, against 1400 rows measured on nd500x, and `#UTRE` against the
printed lines of the real runs); `e2e_host` has `real/RL12`, `RP01` to `RP05`, `RA01`, `RA02`,
`RX02`, `RL20`, `RL22` and the new `RO01` to `RO04` (about 3000 lines of `#UTRE` output for 160
values in 28 formats, and REAL arithmetic in loops, overflow, underflow and division by zero);
`tutorial_host` passes `ch17/T1701`, `T1702` (REAL8, item 1), `T1703`, `T1705`, `T1706`, `T1707`. INPUT of a REAL: `#INRE` in
`src/planc/runtime/planc_real_in.c` (item 3).

**Open, each refused or stopped by name (none prints a guessed value):**

1. **REAL8 and `REAL PRECISION`: what the host does not build yet.** Built 2026-11-21: a REAL8 is
   the 64-bit word of the ND-500 double in a `uint64_t` (`dt[n]` in the C text, `planc_ld8` /
   `planc_st8`, high word first), with `planc_d_*` of `src/planc/runtime/planc_real.c` for `+ - * /`, `NEG`,
   `ABS`, the relations, `INCR`, `DECR`, `W/H/BY DCONV`, `D WCONV`, `F DCONV` and `D FCONR`, and
   `OUTPUT` through `D FCONR d,F1` (real-compiler-faults 1.37). Tests: `host_unit_real`
   (`test_double_forms`), `e2e_host` (`R8A01`, `R8L01` to `R8L04`, `R8L07` to `R8L13`, `R8X02`,
   `RD01`, `RD50`, `RD52` to `RD55`, `RD62`, `RD65`, `RD70`, `RD71`, `RD82`, `RD86`), `tutorial_host`
   `ch17/T1702`. Built 2026-11-29: a REAL8 parameter (its 8-byte slot), in-value and out-value
   (D1, `planc_d1`): `R8A02`, `R8P01` to `R8P05`, `RD64`, `RD80`, `RD81`, `RD83` to `RD85`, `RD88`,
   `RD90` to `RD95` in `e2e_host`; `R8A03` and `RD87` the same day (B3). Built 2026-12-10: INPUT into a REAL8
   (`F DCONV R.44B:S,D1` behind `#INRE`: `R8X03`, `R8X05`; `D MOVE R.44B,x` behind the directive,
   `RD74`, not in `e2e_host`: its stored output does not say which lines were typed; `R8X04` prints 7.250 but its stored
   output lacks the echo of the typed line) and OUTPUT of the eight bytes behind `$REAL-PRECISION 8` or more (`D MOVE x,R.44B`:
   `RD56`, `RD57`, `RD67` to `RD69`, `RD72`, `RD73`, `RD59` (its `1.5 ** 2` is an exact power, item 2); `RD66` see the top of
   H21); under
   -DPLANC_REAL_IEEE that OUTPUT stops the program by name. Still refused by name by
   `src/planc/be-c/emit_c.c`: a REAL8
   read served from a register copy (the copies `rg[]` are 32-bit). `ch16/T1601` and `ch17/T1708`
   pass `tutorial_host` since the nd500x fix of item 5 (2026-11-23).
2. **`r ** n` on a REAL** (`RX01`, the REAL part of `T1704`): the manual (12.1) says what `F AXI`
   gives, not how it multiplies; repeated multiplication and squaring differ in the last bit. The
   microcode was not read. nd500x would give a value, but that is the emulator's, not the machine's.
   **Read 2026-11-23** in the real ND-500 control store CONT-STORE-10611 (our disassembly of it in the
   ND500UC repository, `docs/MC/CONT-STORE-10611.md`; entry of `F AXI` 225B, of `D AXI` 226B, as the
   RetroCore opcode map gives them): `F AXI` jumps to 1553B and works in DOUBLE all the way. n = 0
   gives 1.0 (1614B), a = 0 gives 0 (1613B); otherwise it squares and multiplies with the FPU's double
   multiply (`DOUBLE EX,MUL` at 1565B and 1571B, bit 0 of n tested with `AND BM#0`, n shifted with
   `EX,SHL`); a negative n takes the divide sequence 1604B to 1610B (`ARMULA`, `BRMULP`, `APIMULA`,
   `PPIMULP`, `APIMUL`: the table reciprocal of NEC-01's DIVIDE); the end is `EX?20` at 1603B, the
   FPU's double-to-single convert with rounding, the same step as `D FCONR` (item 5). So the F result
   needs two things the host does not know: the rounding of the FPU's double multiply (NEC-01 page 69
   breaks off at "In multiplications, some...") and item 5. The delayed conditions of 1575B to 1602B
   (Micro Program Guide 9.2) were not worked through word by word. Still refused by name on the host.
   **nd500x changed 2026-11-23** (owner's order): its `AXI` used a host `pow()` on host doubles and a
   host float cast; it now runs the loop above (reciprocal first for a negative n, then square and
   multiply in double with the same `nd500_fx_mul` / `nd500_fx_div` its `D MUL` / `D DIV` use, then
   the convert of item 5; the last, unused square is not formed). The multiply rounding question
   stays open for nd500x as for the host. `T1704` prints `3 ** 2: 9.000` as before.
   **Built on the host 2026-11-29 for the cases the manual settles** (`planc_f_axi` in
   `src/planc/runtime/planc_real.c`, unit `host_unit_real` `test_power`): n = 0 gives one, r = 0 with n above 0
   gives zero, and an exact power gives that power: the significand of r without its low zero bits,
   raised to |n|, fits the 23 bits of the single (for n below 0, r is a power of two). Then every
   partial product of any order is exact, nothing is rounded, and no algorithm can give another
   value; the range is checked for the largest square any order forms. `T1704` passes `tutorial_host`
   and is off `HOST-OPEN`. Every other case stops the program by name at run time: a power that needs
   rounding (RX01's `3 ** -2`, so RX01 stays out of `e2e_host`), r = 0 with n below 0 (IOV, not
   carried on the host), a square out of range.
   **Built on the host 2026-12-11 for `**` on a REAL8, the same cases** (`planc_d_axi`, the same
   code as `planc_f_axi` in `src/planc/runtime/planc_real.c` with the 55 significant bits of the double):
   ND-05.009.4 12.1 gives `Fn AXI` and `Dn AXI` one text, so n = 0 gives one, r = 0 with n above 0
   zero, and an exact power that power; every other case stops the program by name at run time.
   Under -DPLANC_REAL_IEEE (the PC float, owner 2026-12-04) `planc_d_axi` squares in the PC's
   double, as `planc_f_axi` does there. Tests: `host_unit_real` `test_power_double`,
   `host_unit_real_ieee`, `e2e_host` `RD59` (refused before). `R8X01` stays out of `e2e_host`:
   its last line `3 ** -2` needs rounding and stops; `RD63` takes `0 ** -1` (IOV) and stops.
   **Not settled, so still stopped by name (host default ND-exact, owner 2026-12-04):** a power
   that needs rounding, on a REAL or a REAL8. Neither ND-60.117.5 chapter 5 nor ND-05.009.4 12.1
   gives the order of the products or the rounding of the steps (checked again 2026-12-11).
   **Checked 2026-11-29** (`docs/measurements/power-and-moncalls-2026-11-29.md`, probes RX30, RX31):
   PLANC-500 G makes `**` on a REAL or REAL8 one `F AXI` / `D AXI` instruction in line, no library
   call, so there is no library routine whose steps could be ported. The values nd500x printed for
   `3 ** -2`, `1.1 ** 7`, `0.3 ** 5` are written down there; they are nd500x's own `AXI`, not
   evidence. Stays stopped by name until the algorithm is known from a source other than the
   emulator.
   **Checked against the PLANC manual 2026-12-11 (the host rule):** ND-60.117.5 chapter 5 says only
   that `**` takes an integer or real first operand and an integer second one; it gives no value,
   no order of multiplication and no rounding. ND-05.009.4 12.1 (`AXI`) gives no algorithm either.
   So the PLANC manual is silent and what PLANC-500 G does is one `F AXI` / `D AXI` in hardware,
   known only through nd500x: the cases that need rounding stay stopped by name, `**` on a REAL8
   was refused then (built for the exact cases later the same day, above).
   **Re-checked against ND-05.009.4 only, 2026-11-23 (owner: the microcode is not evidence; the
   behaviour is kept).** The manual supports: n = 0 gives one (12.1: an exponent of zero gives one); a = 0 with a negative n gives IOV and the largest number (12.1); an overflow stores the
   largest value with the sign of the result (6.5.1 FO); the result is rounded by the 7.2.7 rule. NOT
   in the manual, so OPEN: the square-and-multiply loop, working in double for an F operand, the
   reciprocal first for a negative n, and one rounding to single at the end - the manual gives no
   algorithm for AXI, so the last bit of `F AXI` for a large n is not settled by it. The comments in
   nd500x `src/cpu/instructions/ARITHMETIC/Axi.c` and RetroCore `Instructions/ARITHMETIC/Axi.cs` now
   say this instead of citing the control store as proof. `D FCONR` (item 5) is fully covered by
   15.3 (the result is rounded) and the 7.2.7 rule.
3. **INPUT of a REAL: what is left** (`#INRE`, ported 2026-11-21 to
   `src/planc/runtime/planc_real_in.c` from the domain of probe RX03, U 0542 and 07A6 to 09AB with the inner
   routines 0587 to 07A2 and 094A, and 0E12, 0E73, 0F3A, 0F55; tested by `host_unit_real` and by
   `e2e_host` `RX03`, `RX05`, `RX20` to `RX23` (`RX04` is refused as `RA03`), `tutorial_host` `ch17/T1705`).
   **Built 2026-12-11: a number typed without a point is the whole number.** On the ND-500 the
   routine then takes the digits after the point from `B.114B` (U 08E1, B.4CB of the frame of
   U 07A6, at R + 210B of the caller), a word only the point sets (U 08CA), so the value depends on
   what an earlier routine left there. The host takes no digits after the point. Source: the
   examples of ND-60.117.5 9.2.3 and 9.2.4 (`33` with `F10.3` and with `E10.3` is 33.0,
   `987654E-3` with `E10.3` is 987.654). The text of 9.2.3 says the other thing (the last d digits typed
   are taken as the part after the point); the examples were taken because PLANC-500 G
   does the same: probe RX23 (`33`, `-12`, `7` with F10.3, `987654E-3`, `33`, `1E3` with E10.3,
   the first read before any OUTPUT) printed the whole numbers under nd500x on 2026-12-11, and
   `#INRE` never uses the `d` of `Fw.d`. RX23 is in `e2e_host` (it stopped by name before the
   change). Still open, and not done by the host as the manual says: the examples `1.2` with
   `F5.0` = 1.0 and `3.2543` with `F10.3` = 3.254 cut the digits to `d`; `#INRE`, and so the host,
   does not (RX20: `12.5` with `F12.2` is 12.5, `3.14159265` is 3.14159265); not measured with a
   `d` smaller than the digits typed, not changed. Also not reached by any line, and stopping by
   name: a carry or overflow out of the high word in U 0F3A (the unknown bit 3 of the status
   register, as item 6). The register F1 is taken as the high word of D1 for `F1 NEG` at U 092A,
   as `F1 ABS` in `#UTRE`.
4. **A REAL that does not fit the INTEGER** (`r CONVERT INTEGER` with 40000.0 into INTEGER2, or 1.0E10
   into INTEGER4): the manual says only that integer overflow can follow and names no value (15.2). nd500x
   leaves the low bits for a small excess and the largest or smallest word for a large one (the
   rows are in `tests/host/real_rows_c.inc` and are counted, not compared); the host stops with
   a message (`planc_f_to_int`).
5. **`D FCONR`** (the rounding conversion from a double to a single): nd500x rounds one bit low,
   at the bit after the 24th significant bit as an IEEE float would, where 7.2.7 rounds at the bit
   after the 23rd. 26 of 120 measured rows differ. `planc_fx_to_float` follows the manual. Since
   2026-11-21 a compiled host program calls it (`planc_d_to_f`, the `D FCONR` in front of every
   OUTPUT of a REAL8), and two tutorial programs show the difference: `ch16/T1601` (1.0E-3, bits 24
   and 25 of the mantissa are 0 and 1, the rest not zero: by 7.2.7 the word is cut, the host prints
   `9.999999E-04`, the nd500x run printed `1.000000E-03`) and `ch17/T1708` (1/3, the same bit
   pattern: host `0.3333333135`, nd500x `0.3333333731`, one unit of the last place higher). Both are
   in `tests/tutorial/HOST-OPEN`. Which of the two a real ND-500 gives is not known: the microcode of
   `D FCONR` was not read, and agreeing with nd500x is not proof. **Read 2026-11-23: there is no
   `D FCONR` microcode to read.** Its entry in CONT-STORE-10611 (441B, then 2766B to 2773B) fetches the
   double and hands it to the FPU in one word (2767B, `TYP,F DOUBLE EX?20` = `EX,DTOFR`, "double to
   single convert with rounding", Micro Program Guide ND-05.012.01 lines 465 and 504), then stores
   `XRESM`. The rounding is done by FPU hardware. The only text on it, the ND-500 course NEC-01 page 69:
   "Rounding is performed in accordance with the IEEE proposed standard for Floating Point Arithmetic
   concerning addition, subtraction and conversion instructions." Round to nearest at the bit after the
   last bit kept is what 7.2.7 and the host do, not what nd500x does; the course does not show the FPU's
   data path bit by bit, so this supports the host, it does not prove it. To close for good: the FPU
   board's drawings (the rounding logic of `EX,DTOFR`), or a run on a real ND-500.
   **nd500x fixed 2026-11-23** (owner's decision: follow 7.2.7 and NEC-01 page 69). The old code went
   through a host double (53 of the 55 significant bits) and a host float (rounds at the 24th bit,
   then cut to 23), so it was not simply one bit low: 1/3, whose bit after the 23rd is 0, came out
   rounded UP (0x3FD55556). nd500x now rounds once by 7.2.7 (`nd500_fx_d_to_f`; unit test
   `test/test_fconr_axi.c` in nd500x, 11 of 52 checks fail on the old code, all pass on the new).
   Recorded again with the oracle scripts: `ch16/T1601.out` (`1.000000E-03` -> `9.999999E-04`),
   `ch17/T1708.out` (`p15: 0.3333333731` -> `0.3333333135`), `ch17/T1704.out` (the two REAL8 lines,
   `0.333333373069763183` -> `0.333333313465118408` and `3.33333373069763E-01` ->
   `3.33333313465118E-01`). No other golden of `tests/oracle` or `tests/tutorial` changed by this.
   T1601 and T1708 left `tests/tutorial/HOST-OPEN`.
6. **In `#UTRE` two places were not reached by any value and stop the program by name:** a 64-bit
   shift of 32 bits or more (U 0B84; it goes through `W SHL x,0x20`, a shift by the size of the
   operand, an illegal operand value in the manual), and a carry out of the high word of the
   multiply by ten (U 0C34 tests bit 3 of the status register, which Table 7 of the manual does
   not name). The routine also treats the 64-bit negate by the plain two's complement; the carry
   flag it relies on (U 0C12, `W4 SUBC`) was not checked, since only a high word with its top bit
   set takes that way and none was seen.
7. **The word behind the REAL.** `#UTRE` moves eight bytes where the program stored four
   (real-compiler-faults.md 1.34). The host reads the host frame there. It is equal to nd500x in
   every probe so far; a program that uses its stack differently may leave another word, and the
   13th to 18th digits then differ. Same question as H15's "frame word behind the operands"
   (T1406). Not measured.
8. **`NEG` and `ABS` of a minus zero** (an exponent field of 0 with the sign bit set): the manual
   says such a word is exactly zero (7.2.5); `planc_fx_neg` and `planc_fx_abs` give plain zero.
   Not measured on nd500x.
9. **`RA03`** (a REAL array element as a WRITE argument) is refused as every type is
   (`docs/host/design.md` 8); it is not in `e2e_host`.

### H17 - A routine without RET (CS08): the host stops where the real program runs into the next routine

PLANC-500 G writes no RET for an ENDROUTINE behind a CASE whose groups all return, also with no ELSE
group (card R4, `docs/be-nd500/byte-differences.md` 29). A value with no group jumps through the CASE
table to the label behind the CASE - which is the ENTS of the routine behind it in the object. A trace of
the real domain of `CS08` under nd500x (2026-10-14; `f(0)`: `BY COMP2 x,limit; BY1 := x; JUMPG
table(R1)` to 0800004C, the ENTS of `g`) shows that ENTS, reached by a jump and not by a CALL, TRAPS
(data 0), and the program ends after printing `1`. That is the emulator's behaviour; what a real ND-500
does at an ENTS that no CALL prepared was not measured (it needs the microcode of ENTS or a real
machine). So the host does not copy it: the C back end writes `planc_stop` with a message at that place
(`src/planc/be-c/emit_c.c`, `end_unreached`), and a host program that gets there stops by name with status 3.
`CS08` is not in `e2e_host` for that reason (its real `.out` is what nd500x printed before the trap).
Open: the real machine's behaviour (PLAN.md B, the second lane).

### H18 - Reads that SINTRAN III traps go through under nd500x; and the compiler stops in a monitor call on DCL31

**Closed 2026-12-12 (owner 2026-12-12).** A PLANC language rule: reserved words are not valid variable
names. `DCL31` breaks that rule, and how PLANC-500 G behaves after that (it gives no error and loops) is not
a compiler fault. Evidence in `docs/real-compiler-faults.md` 4.3; the evidence below is kept as written.

Measured 2026-10-14 on lane 2 (SINTRAN III on nd100x with its ND-5000;
`docs/measurements/lane2-2026-10-14.md` section 2). Six programs - BE19, BE41, BE42, CS09,
ND01, PKA01 - and the compiler on DCL06 stop with `PROTECT VIOLATION`, trap 36, a data read
in segment 0 (logical address 0, 4B, 44B or 3160B). Under nd500x the same reads give a value
and the program goes on, so the lane-1 outputs of these probes after that point (`NAME.out`)
and the 8 last messages of `DCL06.diag` are nd500x results. Our programs match those outputs
under nd500x and on the host, which traps on nothing there either. **Open:** read for each
probe which instruction reads and through what (a pointer that is 0?), then decide with the
owner what the expected output of these probes is and whether the host should stop there too.

Read 2026-10-14: each probe traced under nd500x (`nd500x --dom NAME.DOM --run
--trace-file`) at the program address where it traps under SINTRAN III; for BE19 the
registers at the trap were also read in the ND-500 monitor under SINTRAN III
(`PLACE-DOMAIN BE19`, `RUN`, `LOOK-AT-REGISTER`: L 1000001522B, I1 0, I2 4, I3 4).

| probe | trap at | what reads segment 0 | entry |
|---|---|---|---|
| BE19, BE41, BE42 | `#REMV` (0959H, 0622H, 04DDH) | `NIL REMOVE list`: the library reads and clears address 4 | `real-compiler-faults.md` 3.8a |
| ND01 | 07ADH, behind `#DISPOSE` | `NEW node` without a heap: the library reads address 4 | `real-compiler-faults.md` 3.8b |
| CS09 | 00B9H, its own code | the CASE fault: `JUMPG table(R2)` with R2 = 257 | `real-compiler-faults.md` 1.4 |
| PKA01 | 04C5H, PLANC-LIB | `BY2 := IND(B.24B)(R1)` with the pointer 00000670H: an nd500x CPU fault cleared its segment byte (below) | fixed in nd500x |

So in five of the six the program (or the library for it) reads outside the domain (in PKA01
an nd500x fault made the pointer, see below), and
**nd500x lets reads and writes to segment 0 go through** (PKA01 shows it reads there what
segment 1 holds) where SINTRAN III stops the program:
an nd500x fault, for its own list. BE19 run with `PLACE-DOMAIN` and `RUN` prints everything
lane 1 prints but the last `-1` before it traps (under `ND BE19` the line in progress is lost
at the trap). PKA01 and the compiler's trap on DCL06 are not explained yet.

**Fixed 2026-10-15 (owner: stop like SINTRAN III; fix nd500x by the CPU documentation).**
nd500x's DOM loader gave every domain with an unused segment 0 a data capability for segment
1's data ("FORTRAN-500 compatibility", `src/ndlib/ndlib_dom_loader.c`), and its MMU mapped a
zero capability one to one onto physical memory. Both are gone for domain runs: a zero
capability is a protect violation, as ND-ND5000-08 page 3 gives it (the one-to-one mapping
stays for a flat-loaded image and for a bare machine with no capability at all; nd500x's own
test `rphs_wphs` now sets up the MMU for its segment 0 before it loads code; 44 of 44 nd500x
tests pass; nd500x commit `d3a66c8`, not pushed). Under the fixed nd500x the six
probes stop where SINTRAN III stops them and print the same; their `.out` files and those of
`MK02` and the tutorial program `ch12/T1208` (removing NIL: chapter 12 corrected) were
measured again. The oracle harness and `e2e_nd500` keep nd500x's own messages (`[MMU] TRAP`,
`[STOP]`) out of the program's output; the summary says `run: trapped`. The host stops on a
read or write below `PLANC_FIRST_DATA` with PROTECT VIOLATION, exit status 4
(`src/planc/runtime/planc_rt.h`); `e2e_host` takes that status as the program's end. Left open then:
why PKA01's pointer has no segment number (explained below), and the compiler's trap on DCL06.

PKA01 (2026-10-15), **explained and fixed: an nd500x CPU fault, so it was on both lanes.** The
word at data 08000674H (the address 08000670H in the descriptor the call copies with
`BY BMOVE $08000674,R.24B,14B`) became 00000670H at step 931 (nd500x debugger, `step N` + `m`):
the program's own `W BICONV B.14H,$08000658H(I3)` at 08000175H (bytes `FD 53 45 E2 08 00 06 58`),
I3 = 7. ND-05.009.4 15.2 gives `t1 t2CONV <source/r/t1>,<dest/w/t2>`, so the destination is a BI
and the index counts bits: bit 0 of byte 08000658H. nd500x addressed every operand at the
prefix type (W), so it wrote a whole byte at 08000658H + 7 * 4 = 08000674H. nd100x builds its
ND-5000 from the nd500x sources, so SINTRAN III on lane 2 met the same fault. Fixed in nd500x
(commit `fef4925`, not pushed: each operand of the 30 CONV opcodes at its own type, BICONV writes
one bit, F post-index steps 4 bytes; commit `b9eaf72`: the shift counts, bit numbers and counts of
SHL, SHR, GETBI, PUTBI, CLEBI, SETBI, GETBF, PUTBF, AXI, SMOVN, SFILLN and POLY likewise; nd500x
test `conv_operand_types`). PKA01 now runs to its end on lane 1 and on lane 2 (nd100x built with
the fixed nd500x) and prints the same on both; `PKA01.out` is that output. Not a fault of
PLANC-500 G. The REAL objects of LEX46 and GEN01 are byte for byte the same under the fixed
nd500x, so this is not the cause of B3.

DCL06 under the fixed nd500x (2026-10-15): the compiler makes the same read as under SINTRAN III,
data address 24H = 44B of segment 0, and nd500x reports it (`[MMU] TRAP: No data capability`),
but then goes on: four more traps in segment 2 (10811A08H, 10811A03H) and the 8 messages after
the first. SINTRAN III stops the compiler at the first.

Read further (2026-10-15): the compiler enables its own traps - `OTE1:= B.72B`, `OTE2:= B.76B`
at 08021870H (nd500x trace), OTE = 0000001F:D8000000 at the first PV; the domain header holds
OTE = MTE = CTE = 0, TEMM2 = 1FH, TEMM1 = FFFFFA00H, and SINTRAN III loads these (LOOK-AT-REGISTER
on lane 2: TEMM1 37777775000B, TEMM2 37B). TEMM2 1FH lets the compiler enable trap 36 (PV).
On lane 2, compiling DCL06 as SYSTEM gives the same 9 messages as lane 1, both with
`PLACE-DOMAIN PLANC-500-G00` + `RUN` in the ND-500 monitor and with `@ND PLANC-500-G00`; with
`@ND` SINTRAN III then reports a PROTECT VIOLATION at logical address 2 40215003B (10811A03H,
segment 2), an address where nd500x hands the trap to the compiler's handler and goes on. The
first-pass result (1 message, PV at 44B) came from the work user LANE2. Open: why the work user
differs, and whether the second trap is one inside the trap handler (OTE is cleared there,
ND-05.009.4 6.4) that nd500x delivers where the machine propagates it. The messages are the same.

The read of 44B (2026-10-15, nd500x trace of the compile as GUEST, `TRACEF` of the oracle
script): at 0800CADB (`nd500/planc-500-g00.asm`) the compiler does `R:= B.30H`, `R:= R.14H`,
`W COMP2 R.24H,W2` on the record P = 08011608H that the routine at 0800CAC0 gets as its
parameter. Bit 0 of byte 9 of P is 1, which makes the routine follow the word at P + 14H; that
word is 0, so `R.24H` is address 24H of segment 0. Both values are already so in the domain file
(`PLANC-500-G00:DOM`, data offset 11608H: `00000000 10000A01 00010000 00000000 00000000 00000000`),
and P lies in the table the compiler walks at start-up (trace line 113, records of 14H bytes from
0801161CH). Not found yet: whether anything is meant to fill P + 14H before this point, and
which part of the source leads here (DCL06's `{1,2,3}` is read as `[`: the messages say
ILLEGAL SYNTAX "[" and the empty name). Not settled either: is this the real compiler's own NIL
or an nd500x CPU fault that changed what the compiler does before it (as in PKA01 above)? Lanes
1 and 2 run the same CPU code, so only another CPU can tell (the RetroCore ND-5000 that runs
the real microcode - also the open step of B3). And the work user matters: as SYSTEM on lane 2
the compiler printed all 9 messages and the PV SINTRAN III reported was at 10811A03H, not 44B.
Seen on the way: with `--trace-file` the same compile under nd500x prints one warning fewer
after the trap (8 instead of 9; two runs without the trace both give the committed
`DCL06.diag`). Tracing should not change what a program does; not looked into.

DCL31: in the first lane-2 pass the compiler printed the warnings of lines 3 to 10 and then
nothing for 600 s; ESCAPE gave `N500 USER BREAK WHEN EXECUTING MONITOR CALL AT: 1 411545B`,
the return address of monitor call 120B WriteToFile (`nd500/planc-500-g00.asm` 08021359).
Run on its own on 2026-10-15 it did not wait: the compiler ended without a summary after the
same 8 warnings, and the fixed nd500x (below) now ends it there too - the old nd500x went on to
line 39 (`real-compiler-faults.md` 4.3; `DCL31.diag` measured again). Why that one run waited
in WriteToFile is not known; it did not come back.

**Corrected 2026-12-12 (sintranx PLAN.md P4): DCL31 loops on both lanes; the lanes do not differ.** Read in
`oracle-out/DCL31` (lane 1, `planc500-oracle.sh` on nd500x, 2026-11-23): `compile.log` shows the 8 warnings and no
summary line, and `DCL31.LIST` (954,368 bytes) holds line 10's pair `(ADI,4) DATA (#DCLC)+2264B` /
`(FMO,4 #DCLC-2264B)` 7,626 times, the address 2264B lower each round - the same listing without end that lane 2
writes. The run was ended by the script's timeout (`ORACLE_TIMEOUT`, 300 s by default), not by the compiler; its
stderr has 15,253 `[MMU] TRAP: No data capability` lines for segment 0, address 6. So "lane 1 ends the compiler
after the same 8 warnings" (above and below) was a misreading of the console. `DCL31.diag` (the 8 warnings)
stands. Open: an ND-500 CPU fault both lanes share (lane 2 runs the nd500x CPU too), or does the real compiler
loop on DCL31? Only another CPU or the compiler's code can tell.

**Read 2026-12-12 (round 8, nd500x d8ec053, its new trap trace `--trap-trace <file>`, ini `trap-trace`,
`ND500X_TRAPTRACE`):** the loop is the compiler's own code; no CPU fault found on the path that makes it. Not
closed: the instructions of the compile before that path were not all checked. Measured with `planc500-oracle.sh`
on DCL31 (40 s: 17,961 protect violations, trap 36; 3,595 trap 25; 372 trap 16 from CHAIN):
- Every protect violation goes to the compiler's own handler (08021A4BH) and back through its RETT (08021A5CH)
  to the trapping P, which then runs on. The handler puts the data pointer into segment 1 (R 00000001H before
  the trap, 08000000H after it, 0801329CH) - the compiler's own repair of a pointer with no segment number.
- The loop's five reads (P 0801327EH, 0801329CH, 080132FBH, 0801337BH, 08013380H, about 3,590 times each)
  are a walk along word +20H of what the routine takes to be declaration records. Its first record is
  0801480AH, an 18H-byte entry of the compiler's built-in name table (in `PLANC-500-G00:DOM`'s data: `ASSERTFALS`
  at +0AH; the next entry, 08014822H, holds `RANGEERROR`). Its word +20H is the next entry's word +08H, which
  the compiler's `W2 PUTBI R.10B,21B` (08005268H) had set to 00015241H. That flag word is read as a pointer
  into segment 0 (15241H, 15246H): the first protect violation; from then on the repaired pointers lead the
  walk on without end, and the listing repeats line 10's pair.
- 0801480AH comes from the compiler's name lookup (0800BDC3H-0800BE03H: compares the name words at +0AH with
  the key at 08011612H), stored at 0800BF97H and passed down to the walk. DCL31 declares INTEGER1 variables
  named after reserved words (ASSERTFALSE, RANGEERROR, ...): the lookup finds the built-in entry.
- Checked against ND-05.009.4: the protect violation (a zero data capability for segment 0, as in the fix above
  and as SINTRAN III gives it on lane 2), PUTBI (10.28: bit 0 of Rn into bit 17 of the word at R+8), DIV4 (11.14:
  quotient to `<c>`, remainder to Rn; the routine's answer 0 at 0800CF20H is the remainder of 4B4H / 1), CHAIN
  (15.7: a zero link stops the walk, sets K and is an IOV condition - the 372 trap-16 lines). All as nd500x does.
- The write watches (`ND500X_VWATCH`, `ND500X_PWATCH`) show no other write to the words read.
**Read 2026-12-12 (round 9, nd500x 14328e3, trace filtered through a pipe to 08006A00H-08006E00H,
0800BD00H-0800C000H, 08013202H-08013400H and the trap handler): ready to close as a real-compiler fault, owner to
confirm.** Full evidence in `real-compiler-faults.md` 4.3. In short: the declaration reader passes the entry the
lookup found to 08013202H (call at 08006C02H) for every redeclared predeclared word, and that routine walks word
+20H of it as a chain of records. Two corrections to round 8: the loop is in the BYTES call (line 10), not the
ASSERTFALS one (the ASSERTFALS and BITS calls end); and 00015241H is already in the domain file at 0801482AH (the
halfword 0001 and "RA" of the RANGEERROR entry), not a value PUTBI made. The bad pointers 1 and 15241H are both
turned into 08000000H by the compiler's own trap handler (08003B10H-08003B16H: saved R := segment of saved B, in
the register block at THA + 114H as ND-05.009.4 figures 19 and 41 give it), and the list code at
08013384H-0801338BH writes into 08000000H, so the walk alternates between the two without end. All instructions
on this path checked against ND-05.009.4 as nd500x runs them; the compile before 08006BB2H was not checked
instruction by instruction.

**State 2026-12-10 (sintranx PLAN.md P4).** The segment-0 fix (nd500x d3a66c8) and the operand-type fixes behind PKA01
(fef4925, b9eaf72) are on nd500x main. Measured again with nd500x main and nd100x as built on 2026-12-10:

- DCL06, lane 1 (`planc500-oracle.sh`) and lane 2 (`lane2-probes.sh`, work user LANE2, private pack copy): both print
  the 9 messages of `DCL06.diag`, and both end the compiler without its summary; SINTRAN III reports no PROTECT
  VIOLATION. With `ND500X_PRIVDBG=1` both lanes hand the same 9 protect violations (trap 36) to the compiler's handler
  08021A4BH (THA 080D91AEH): the read of 24H in segment 0, then 10811A08H (3), 10811A03H, 10811A07H, 10811A03H (3) in
  segment 2 (the addresses are nd500x's `[MMU] TRAP` lines on lane 1); every one with `in_trap_handler` 0, so each
  came after the handler before it had returned, none inside a handler. The two lane-2 differences of 2026-10-15
  (1 message as LANE2; a PV at 10811A03H as SYSTEM) do not come with today's emulators; not run as SYSTEM again.
  `DCL06.diag` stands. With `--trace-file` (TRACEF) lane 1 now prints the 9 messages too (not 8), but three of them
  with one leading space fewer; tracing should not change the output; not looked into.
- DCL31, lane 2 (work user LANE2): the compiler printed the warnings of lines 3 to 10 and then nothing for the
  script's 600 s - the wait of the first lane-2 pass, now seen a second time. Lane 1 ends the compiler after the same
  8 warnings. The script then typed ESCAPE: `N500 USER BREAK WHEN EXECUTING MONITOR CALL AT:  1    411545B`, the same
  address as in the first pass, the return of monitor call 120B WriteToFile. Which lane does what a real machine does
  is not known: on lane 2 the call goes through SINTRAN III and the ND-100/ND-5000 interface of nd100x, on lane 1
  through ndmonlib. Still open.

### H19 - Output to a logical device other than the terminal: nd500x and the host print it on the console

GEN24's last statement `OUTPUT(a,'I8',a)` with `a` = 5 printed `       5` under nd500x and
nothing under SINTRAN III (lane 2, 2026-10-14; the program ended normally). ndmonlib makes
every logical device from 0 to 77B the one console (`docs/host/ndmonlib-review.md` D5), in
nd500x and in the host runtime alike. What SINTRAN III does with the bytes (another device,
an error the library ignores) was not read. Open: measure it with a probe that looks at the
error code, then make ndmonlib follow it.

**Measured 2026-10-15** (lane 2; probes DEV501, DEV502, kept in
`docs/measurements/lane2-2026-10-14.md` section 3). Logical device 5 is line printer 1
(Monitor Calls appendix B). OutByte of one byte from a background program on the console,
with a handler printing ERRCODE:

| device | appendix B | SINTRAN III |
|---|---|---|
| 1 | own terminal | printed |
| 2 | error device | printed on the console |
| 3 | paper tape punch 1 | error 5, "Device not reserved" |
| 5 | line printer 1 | error 83 (123B), "Not open for sequential write" |
| 7B | terminal 17 | error 5 |
| 11B | terminal 2 | error 83 |
| 15B | line printer 2 | error 83 |
| 42B | terminal 3 | error 83 |

`OUTPUT(5,...)` gives ERRCODE 83 to a handler too; with no handler (GEN24) nothing is printed
and the program ends normally.

What decides 5 or 83 (probe DEV503, lane 2): ReserveResource (122B) of the output part, wait
flag 1, then OutByte. Devices 3 and 7B: status 0 (now reserved by the program), OutByte without
error. Devices 5 and 11B: status -1, "already reserved", OutByte error 83. So: a device not
reserved by anybody gives 5 "Device not reserved" (Monitor Calls error table; System
Supervisor 14271: "a device that has to be reserved before use"); a device reserved by another
program (the line printer by the spooling program, a terminal by its own process) gives 83
(123B); a device the program reserved takes the byte. Logical device numbers 0-77B are
character devices, an index into SINTRAN's logical number table (Monitor Calls appendix B;
System Documentation 3924). Which devices are reserved by another program depends on the
running system (spooling started, terminals logged in), not on the number.

**Built (ndmonlib `c8052ad`, in nd500x and the host runtime):** OutByte to a character device
3-77B that the program has not reserved is error 5 "Device not reserved"; one the program
reserved stops the program with a message naming the device, as no such device exists in
nd500x or on the host. 0, 1 and 2 stay on the console (0 not measured). Nothing else holds
devices there, so error 83 does not occur. GEN24 measured again on lane 1: its last OUTPUT
prints nothing, as on lane 2. Other output calls with a logical device (22B, 24B, 504B) were
not measured and are unchanged.

**Closed 2026-12-10 (sintranx PLAN.md P4).** Read in ndmonlib first: since 2026-12-02 a number with no device (5, 11B,
42B and every other number missing from the pack's table) gives each call's measured code and another terminal gives
5 or 1003B (probes MONTN, GTNA, `docs/measurements/terminal-numbers-2026-12-02.md`); 2B of 0 is ndmonlib M13. Left
were 22B, 24B, 162B and 504B on device 3 (paper tape punch 1, on the pack the one character device below 100B that is
no terminal) and on device 0: they wrote the bytes on the console. Measured on lane 2 (probes
`tools/image/nd500-probes/DEV504.PLNC`, `DEV505.PLNC`, `docs/measurements/output-devices-0-3-lane2-2026-12-10.md`):
device 3 not reserved, all five calls ERRCODE 5; reserved by the program (122B), 2B, 162B and 504B return normally and
22B, 24B give 240B; device 0, all five return normally and print nothing, before and after 122B of 0 (status -1).
Built in ndmonlib e9571ec (device 3) and ccb4122 (device 0), test `calling` (`test_plain_device`, `test_device_0`;
13 checks failed before), both YAML copies (NDInsight 477a8b6, cceabd5). Where SINTRAN III takes bytes for device 3
the program stops by name: the emulators have no punch. Stopped by name as not measured: an ND-100 program on device 3
(22B, 24B, 162B, 504B) and 22B, 24B on device 0; device 3 reserved by another program; DVIO 511B on device 3.
Output to a logical device other than the own terminal and the error device is no longer printed on the console.

### H16 - Reading past the end of the input: the host gives the end of a file; IN01 and IN02 rest on an nd500x fault

**Host settled (owner, 2026-10-14, PLAN.md Q22).** A terminal waits; standard input that has
ended (a pipe, a file) gives InByte's error return with Standard Error Code 3, end of file - what
SINTRAN III does at the end of a file. Measured with probe EOF01 under SINTRAN III on nd100x with
its ND-5000; the host now prints the same (`docs/measurements/end-of-input-2026-10-14.md`;
`src/planc/runtime/planc_mon_ndmon.c` `con_available`/`con_read`; test `host_unit_mon`,
`test_end_of_input`). Until then the host ended the program by name.

**IN01 and IN02 settled 2026-10-15.** Their first lane-1 outputs (`0` and `41`) came from
nd500x giving the byte 0, without an error, when the input had ended (ndmonlib's
`mon_1B_InByte`, "Return 0 on EOF"). ndmonlib is fixed (`e99c7f9`) and nd500x is rebuilt with
it: IN01 still prints `0`, IN02 now prints nothing (its routine ends at the INPUT that meets
the end), EOF01 under nd500x prints exactly its lane-2 output. Both are in `e2e_host` now.

### H14 - On Windows, a host test program that never ends hangs `e2e_host` and `tutorial_host`

On 2026-10-14 the tutorial program `ch12/T1207` ran without end on the host (the C back end
called the ROUTINEERROR handler behind `#NEW`, fixed the same day) and wrote 14 GB of output
until it was killed by hand. `tests/host/e2e_host.c` now runs each program with
`ulimit -f 20480; timeout 60` on POSIX, so such a program fails by name. The Windows shell
(`cmd /c`) has neither; there a program that never ends still hangs the test. Open: run the
program through `CreateProcess` with a job object (time and output limit) on Windows.

### H12 - `e2e_chat_host` fails when the machine is busy: the join answer is read in two polls

**Correction, 2026-10-13, measured on a machine with load average 0.00 (no other agent
running):** the "busy machine" explanation below is incomplete. The shared build folder
`build/` (on the Windows drive, seen from WSL under `/mnt/<drive>/`) fails 3 of 3 with tokens real 1410, host 1413,
first difference at token 960, while a clean build of the SAME source in the WSL home
(ext4) passes 3 of 3 (1410 / 1408). The generated C of the chat programs is byte for byte the
same in both. So the failure also depends on where the test runs (the file system under the
work folder, or a leftover in it), not only on other load. Cause not found. Open.

2026-10-12. Open. Not a compiler change. The test passed 9 of 9 on an idle machine, in three
Debug `-fsanitize=address,undefined` builds (commit d54cbb6 in its own worktree, the working
tree in its own build directory), and failed on the shared tree every time while other
sessions were building. The generated C of the chat client and server (`CHAT`, `CHATARR`,
`CHATLIB`, `CHATSV`) of the shared build is byte for byte the one of the working tree
(`cmp`), so the front end and the lowering are not the cause. With 40 busy loops started on
the 20 cores, the same binary that passes idle failed 2 of 5 runs, with the exact failure of
the shared tree: tokens real 1410, host 1413, first difference at token 960.

What the host stream holds there (decoded with `tools/host/screen-diff.py`): the client draws
the frame with `0 here` in row 2, then one pass that redraws the input row and the status row
(`ESC[22;2H` `>` `ESC[22;4H` `ESC[23;2H` blanks `ESC[23;3H` `[1 LOBBY]`), then the redraw of
row 2 with the new count. A failing run has that pass twice (extra `ESC[22;4H`
`ESC[23;2H` blanks `ESC[23;3H` `[1 LOBBY]` before `ESC[2;2H`). In `CHAT.PLNC` the only way to
reach `drawStatus` and `drawInput` with no key typed is the branch `lastDrainCount > 0`, so
a second drain pass saw a message. That the join answer comes as two XMSG messages that the
client sometimes reads in one poll and sometimes in two is an inference from this, not a
measurement: no trace of the messages was taken. The client polls every 1/50 s
(`sleepShort`, 267B in `src/planc/runtime/planc_monx.c`); when the server's second message is later
than one poll, the extra pass appears. The real machine has the same race; its four captured
runs happened to read both messages in one poll.

Not changed: the stream comparison is exact and is not loosened (no tolerance), and the
cause sits in the timing of the XMSG messages (owner hold: no XMSG development) and in the
client's poll. To close: trace the messages the server sends for one join (`xmsg_net` level),
confirm the two messages, then decide where the order is made fixed. Until then run
`e2e_chat_host` on a machine with no other builds running.

### H20 - e2e_chat_host fails now and then (closed 2026-10-19)

**Closed 2026-10-19.** The cause was found by a trace and is the one H12 guessed: the client
reads the server's welcome, its handler sends a member list request (type 0xB) to the server,
and the client's `drainPort` polls again at once. When that poll reached the message system
daemon (`ndxmsgd`) about 0.3 ms before the server's answer, the poll was answered "empty", the
client read the answer one pass later and drew the screen a second time. The real stream, and
most host runs, read both messages in one pass and draw once. Failing rate before the fix:
1 of 5, 1 of 25, 6 of 50 alone, and 7 of 40 under 24 CPU burners.

The fix is in the daemon and its kernel (`src/planc/runtime/ndlibxmsg/xmsg_kernel.c`, `xmsg_server.c`),
and it uses no delay and no retry. A message to a NAMED port of another program is a request to
a service; the kernel keeps who is owed what (`xmk_owed_by`). A message is settled when the
service has taken it and comes back to any receive, when the service waits in a blocking
receive, or when the service is gone. A receive without XFWTF on an empty port, from a program
that is still owed, is held by the daemon and answered when a message comes to that port, or
when everything it is owed is settled. Nothing measures time. A message to a plain port (an
answer, a broadcast) is not tracked: its receiver may wait on its keyboard before it receives
again, and holding the sender for that stopped the chat server for 0.8 s in a first try. Two
programs that hold a poll for each other are not counted against each other, so they cannot
wait for ever.

Proof: `e2e_chat_host` 100 of 100 alone and 100 of 100 under 24 CPU burners with `ctest -j3` of
the other tests running; the comparison in `tests/host/e2e_chat_host.c` is the same exact one.
Unit tests: `test_owed` and `test_hold` in `tests/host/test_xmsg.c`.

Known limit: a program that sent a request to a service
that is alive but never receives again (blocked on something else) has its no-wait polls held
until that service receives or goes. The chat server receives in a loop. To close if a
program needs it: a bound that is not a delay (for example the service's wait state), measured
first.

## nd100 - the ND-100 back end, the BRF converter and the layout for the ND-100

The gate is the ctest target `e2e_nd100` (`src/planc/be-nd100/tests/e2e_nd100.c`): it has a list of
probes whose object and program file must be the real PLANC-100 F's byte for byte, and an
open list. Every probe on the open list is named here. Design and evidence:
`docs/be-nd100/design.md`, `emitter-patterns.md`, `brf-decoded.md`.

### D1 - Probes with routines were not the real compiler's bytes (closed, one cause each)

**Closed 2026-10-12.** BE01, BE02, BE03, BE04, GEN05, N100E, N100F, N100H and N100I are the
real compiler's object and program file byte for byte and stand on the `must` list of
`e2e_nd100`. Each cause was measured with designed probes (RL.., RX.., RZ01, RC.., PR..,
PE.., PT10: `docs/be-nd100/byte-rules.md` 1.9 to 1.13, 2.7) and built into the one register
memory of `src/planc/be-nd100/emit100_regs.inc`. The causes, and the probes each one held open:

| cause | probes | rule |
|---|---|---|
| D1a - a parameter, value word or local is remembered in A and T like a data-element of the module (`STA ,B x` then no `LDA ,B x`; the in-value at the entry) | all nine | 1.9 |
| D1b - `+`, `*` and a relation with the right side in A, for words of the frame | BE01, BE03, N100E, N100F, N100I | 1.3, 1.4, 1.9 |
| D1c - X keeps FREES from one statement to the next, joined at a label, lost at a call and at a store into FREES | BE02, GEN05, N100F, N100H | 1.12 |
| D1d - a RETURN without a value leaves A known behind it; one with a value does not | BE04, GEN05 (BE01, N100E the other way) | 1.9 |
| D1e - `STZ` keeps A, and the data-element last set to 0 is stored with `STZ` | N100I | 1.11 |
| D1f - a store through X makes A forget (without it D1a would have broken the second argument of a call) | BE02 | 1.9 |
| D1g - where the lists stand: no cause of its own, they fell into place when the code in front had the real length | BE02, N100E, N100F, N100H | 2.7 |

Nothing of this changes what a program computes: every rule only leaves out a load whose
value is already in the register, or takes the operand from the register that holds it.

### D2 - Routines on the ND-100: what is built, what is measured and not built

**Done (2026-10-12):** the frame is a matter of the machine (`src/planc/fe/lower.c`, "THE FRAME
PER MACHINE"; the frame columns of the table in `src/planc/fe/layout.inc`), and the ND-100 back
end compiles routines with `5ENTR` / `5LEAV`, one-word value, WRITE and READ WRITE
parameters, the in-value, the out-value, RETURN, ERRETURN, one-word locals and calls
anywhere in an expression (`src/planc/be-nd100/emit100_routines.inc`; every sequence with its
listing lines in `docs/be-nd100/routine-patterns.md`). N100G is the real object word for
word; nine more probes with routines run right and are open under D1.

**Round twelve (probes EN1 to EN7, `tests/oracle100`, `genp13.py`):** a parameter, in-value,
out-value and local of TWO words (INTEGER4) are built (D20): EN4, EN5 and EN6 are the real
object; a wider value than two words (REAL) is refused everywhere (B3); a routine written
behind the main program is BUILT (EN1, EN7).

**Round thirteen (probes NA1 to NAP, NS1 to NS3, NP1 to NP8, NI1 to NI4, `genp14.py`):**
- **A routine inside a routine: BUILT, 19 probes the real object and program file** (NA1 to
  NA9, NAA to NAE, NAG, NAM to NAP; `routine-patterns.md` section 10). The inner routine is a
  local subroutine in FRONT of the outer one (and in front of the eight zero words in the main
  program), `COPY SL DX ; STX ,B t` ... `LDX ,B t ; JMP ,X 1`, parameters and locals in the
  outer frame, arguments written with `STA ,B`, a call inside it ends in `JMP I ,B t`, and the
  waiting words of an inner routine are never given back - everything declared behind it
  moves up by them (`em->shift`; `ir_routine.frame_size` is set for a nested routine on the
  ND-100 for it). `emit_sub` and `emit_subs` in `emit100_routines.inc`. **Built 2026-12-11
  (E10 rest, probes EZ1 to EZ4, EZ6, EZ8, EZ9 in `tests/oracle100`, in the `e2e_nd100` must
  list, object and program file equal):** a 32-bit in-value of the inner routine (EZ1: the pair
  stored with `STD ,B -170` at the entry); a 32-bit WRITE parameter whose argument is a
  data-element (EZ2: nothing in front of the call, `LDD ,B -170 ; STD I l` behind it); a text
  as its parameter (EZ3: `SAA 2 ; SWAP CLD SA DD ; LDT * ; STF ,B -170`); ERRETURN inside the
  inner routine (EZ4: the value in A, then `JMP I ,B -171` through the return word to the
  caller's own `JPL I (5ERET`; the front end takes it on the ND-100 one level deep only,
  `lower_erreturn_statement` in `lower.c`; A stays known over a label inside the inner
  routine, `label_only_from_before` in `emit100_regs.inc`); a handler (EZ6), a local array
  declared in front of the inner routine (EZ8) and the value of a store into BYTES (EZ9) in the
  routine round it - the ordinary code. **Still refused, each by name, measured:** MONITOR_CALL
  inside the inner routine (EZ5: the real object calls `5MON_P`, which the PLANC-1BANK library
  on the oracle pack does not have - the real program does not load, no `.out`); a FOR over a
  list in the routine round it (EZ7, real output 30; a FOR over a list is refused everywhere on
  the ND-100). **Built 2026-12-12 (EZD, EZE, EZF, EZH, in the `e2e_nd100` must list, object and
  program file equal):** a FOR over a list of values in the main program, with an INTEGER of the
  module as the control variable, with an INTEGER of the module or a local plus a constant as an
  item, and nested in the body of another (the inner word the next free one; `emit100_on.inc`).
  **Built 2026-12-12 (EZG, EZI, EZJ, EZK, in the `e2e_nd100` must list, object and program file
  equal):** a range in the list - the code of a FOR over a range with the JPL to the body as its
  body (`SKP DT GRE SA` first test, `COPY AD1 SX DA` step; `for_value_ok` in `emit100_on.inc`):
  a constant to a parameter, last (EZG, output 13); two constants first with a value behind
  (EZI, 18); two ranges with an INTEGER of the module as control variable (EZJ, 21); a local to
  a parameter behind a value, the range empty (EZK, 4). **Built 2026-12-13 (EZL to EZP, in the
  `e2e_nd100` must list, object and program file equal; real PLANC-100 F through
  `tools/oracle/planc100-oracle.sh`):** a value that waits in a word of the stack element inside
  the body takes the first free word behind the body's return word (EZM: return word -170,
  `i + 3` and `y - 4` in -167 and -166, output 16; EZN, 14; the old refusal in `on_wait_check`
  is gone); a range in the list from an INTEGER of the module (EZO `1,m:n+1`, output 19) and a
  high end worked out into a word of the frame (EZO -170, EZP `2:m-1,10` -172, output 24), the
  return word taken behind it at the body (EZO -167, EZP -171: the front end lays the word out
  at the body for the ND-100, `for_over_list` in `src/planc/fe/lower.c`). Found with the tutorial
  program T0604 (EZL is its shape, output "91 can be divided by 7 / 97 is a prime"): with the
  EXITWHILE group written in FRONT of the EXITFOR group both real compilers write the groups in
  the order of the source - a jump behind the loop to the EXITFOR group, the EXITWHILE group, a
  jump to the end, the EXITFOR group, and the empty-range test straight to the EXITFOR group
  (PLANC-100 F EZL 533, 551, 620; PLANC-500 G `tests/oracle/exp/QF11` 47B-71B, measured the same
  day); ours always put the EXITFOR group first (`for_exit_groups` in `lower.c`). Built for a
  FOR over one range; for a list, an array, a linked list or a pointer that order is refused by
  name (not measured). Also from EZL: `COPY SD DA` leaves T as it was and the step of a FOR
  takes X from T when T holds the control variable (`COPY ST DX`, `loop_step`). QF11 is not in
  `tests/bytes/MATCH`; our ND-500 code for it now has G's order (read by hand, not byte-checked).
  **Built 2026-12-13 (EZQ to EZU, EYA to EYO in `tests/oracle100`, goldens in
  `tests/nd100-golden`, in the `e2e_nd100` must list, object and program file equal to real
  PLANC-100 F, `tools/oracle/planc100-oracle.sh --batch`):** a range end that is an INTEGER of
  the module alone, `LDT I m` in each test (EZQ main, output 30; EZT routine, 44); a high end
  the sum of two of them, `LDA I m ; ADD I k ; STA ,B -172 ; COPY SA DT` and the low end loaded
  again (EZU, 24); a high end that is a call with no parameters, `JPL I f ; JPL I (5ERET ; STA
  ,B -172 ; COPY SA DT` (EYB, 16); items an INTEGER of the module plus a constant and a
  parameter minus one, `LDA I x ; AAA 2`, `LDA ,B -172 ; AAA -1` (EZR, 17), a parameter times a
  constant, `MPY` to the constant's word (EZS, 16), two INTEGERs of the module multiplied and
  subtracted (EYE, 8); the control variable as an item of its own list: no store at all, only
  the `JPL` (EYD a parameter, 13; EYF a local, 13; EYG an INTEGER of the module, 2;
  `for_self_item` in `emit100.c`) - before this our compiler wrote `LDA ,B -172 ; STA ,B -172`
  there for a parameter, a wrong object that printed the right number; the EXITWHILE group in
  front of the EXITFOR group in a FOR over a list: the jump behind the last value goes
  straight to the EXITFOR group, the jump behind the body is still written (EYA 511 `JMP * 15`
  to 526, 521 `JMP * 5`; output 100; ND-100 only, `for_over_list` in `lower.c`); a FOR over a
  list in a routine inside a routine, its body word the first free word behind the inner
  routine's words (EYC: return word -170, body word -167, output 7; `hid_elsewhere` in
  `emit100_on.inc`, `pool_base` in `emit_sub`); a FOR limit (EYI `1:n+1` into -166, 15) and a
  CASE selector (EYJ `n + 1` into -167, 25, with the real compiler's warning OUT OF RANGE) in the
  routine round an inner routine, the first free word behind the inner routine's words;
  ERRETURN two levels deep (EYK: the innermost `JMP I ,B -167` comes back at the middle
  routine's `JMP I ,B -171` behind its call, then at the outer `JPL I (5ERET`; prints 2 and
  then NO ROUTINEERROR HANDLER); ON ... ENDON in the body of a FOR over a list, its word -167
  behind the body word -170, in force behind the ENDFOR too (EYH 107; EYL 1207, the call
  behind the ENDFOR has `JPL * -24` to the handler); a 32-bit READ WRITE parameter of an inner
  routine whose argument is a data-element, `LDD I l ; STD ,B -170` in front and `LDD ,B -170 ;
  STD I l` behind (EYM of the module, 70007; EYN a local round it, 170002); a 32-bit WRITE
  parameter of an inner routine whose argument is an element with a constant index, `LDD ,B
  -170 ; SAX 4 ; STD ,X I la` (EYO, 70002; `back_store` in `emit100_back.inc`).
  **Built 2026-12-13, later (EXA to EXJ in `tests/oracle100`, goldens in `tests/nd100-golden`,
  in the `e2e_nd100` must list, object and program file equal to real PLANC-100 F, shell lane
  of `tools/oracle/planc100-oracle.sh --batch`, 0 DIAGNOSTICS each):** a range whose high end
  is a product, two INTEGERs of the module (EXA `1:m * k`, 30) or a parameter times a constant
  (EXB `1:n * 2`, 30); a high end that is a call with one argument, a constant (EXC `1:f(2)`,
  16) or a parameter of the routine (EXD `1:f(n)`, 16) (`for_call_args_ok` in
  `emit100_on.inc`); RETURN with no value in the body of a FOR over a list in a routine inside
  a routine: the inner routine's own end `LDX ,B -171 ; JMP ,X 1` straight out of the body
  (EXE 504-505, prints 3 and 119). **Found with EXE:** PLANC-100 F keeps A over a label inside
  such a body (`ADD I y` with i still in A, 506); ours forgot every register at every label of
  a routine with a FOR over a list. `label_only_from_before` (`emit100_regs.inc`) now gives the
  rule up only for the body's own label. ERRETURN three levels deep (EXF, prints 2 and then NO
  ROUTINEERROR HANDLER, as EYK; `lower_erreturn_statement`, ND-100 only); a 32-bit WRITE
  parameter of an inner routine whose argument is `la(j)`, j an INTEGER of the module (EXG:
  `LDA I j ; SHA 1 ; STA ,B -166 ; LDD ,B -170 ; LDX ,B -166 ; STD ,X I la`, 70002) or a
  component of a record of the module (EXH: `LDD ,B -170 ; LDX (r) ; STD ,X 1`, 70002); the
  same as READ WRITE parameters, the value in front of the call `LDA I j ; SHA 1 ; COPY SA DX ;
  LDD ,X I la ; STD ,B -170` (EXI, 70007; the word behind it -164, behind the inner routine's
  own word -166) and `LDX (r) ; LDD ,X 1 ; STD ,B -170` (EXJ, 70007).
  Refused, not measured: a range end or item of another worked-out form (a call with an
  argument other than a constant or a 16-bit local or parameter, a 32-bit value), a control
  variable that is not a 16-bit local, parameter or INTEGER of the module, a set in the list
  (T9); a FOR over a list in an inner routine with anything of the frame laid out behind that
  inner routine; RETURN with a value inside the body of a FOR over a list in an inner routine;
  the EXITWHILE group first in a FOR over an array, a linked list or a pointer, or over a list
  on the ND-500; ON ... ENDON in such a body on the ND-500; ERRETURN four or more levels deep;
  a 32-bit WRITE or READ WRITE argument of an inner routine that is an element with an index
  other than a constant or an INTEGER of the module, a component of a record other than one of
  the module, or copied back in front of another parameter. Taken, not measured: an array
  declared behind the inner routine. **Built
  2026-11-29 (NR4, in `e2e_nd100`, object and program file equal):** a routine inside a routine
  inside a routine, the innermost code first, each a local subroutine of the outermost frame
  (`emit_sub` in `src/planc/be-nd100/emit100_routines.inc`). **Round fourteen (2026-10-19, E10):
  BUILT, the real object, probes NR1 to NR3 and NR5 to NR9:** an array or BYTES parameter, an
  INTEGER4 parameter and out-value, the outer routine called from the inner one
  (`docs/measurements/pointer-calls-nd100-2026-10-19.md` section 2); that call had been
  written as a jump to a label the inner code does not have (a fault of ours, closed). **A PLANC-100 F defect, not
  copied:** an inner routine that calls ITSELF never ends in the real program - the return
  address is one word of the frame and the second call writes over it (probe `m + inner(m
  - 1)`, no `.out`, on no list).
- **INISTACK in a routine: BUILT** (NI1 to NI4 the real object): `5INIT`, the five words of
  the main program, the parameters and the value word copied from the caller's element, an
  in-value kept in word 4 of the head meanwhile. The error for an array declared in the
  routine is `INVALID ARRAY FOR INISTACK INVOCATION "OWN"` in both real compilers and now in
  ours (`check_inistack` in `parse.c`; `tests/oracle/dcl/INI10`).
- **A call through a routine pointer: BUILT for a routine without an out-value** (NP1, NP3,
  NP8, the real object; `IND(vp)` with no parameter list is read as the call on the ND-100
  only). **The value of such a call is refused: PLANC-100 F writes wrong code for it, see
  D44.** Round fourteen (E10): a pointer that is a local or a parameter is measured and was
  right (NQ1 to NQ7, with and without parameters); a pointer call with an in-value is wrong
  code of the real compiler (the in-value is never loaded, NQA, `real-compiler-faults.md`
  1.28) and stays refused by name (`docs/measurements/pointer-calls-nd100-2026-10-19.md`).
- **STANDARD routines: BUILT (round fourteen, 2026-10-19, E9; 33 probes NS1 to NSZ, the real
  object and program, `docs/measurements/standard-routines-nd100-2026-10-19.md`,
  `routine-patterns.md` section 13).** Constants and values, locals, parameters, parameters
  passed on, elements (constant and worked-out index), record components, whole records, whole
  arrays and BYTES, INTEGER4, a call in an argument. **Still refused, each by name:** an
  in-value on a STANDARD routine, a handler in force at the call, a STANDARD routine or call
  inside a routine inside a routine, a pointer call to a STANDARD routine, INISTACK in a
  STANDARD routine, a part of an array as an argument, an index that is not a data-element or
  a data-element plus a constant, an element of a BYTES array or of an array of records, a
  local array as an argument. Not verified: any of those on the real compiler.

**Still refused, each with its own message:**
- ON ROUTINEERROR handlers inside a routine inside a routine (above) and a pointer call of the
  kinds above;
- record, array, BYTES and BOOLEAN parameters and values are built since 2026-10-12
  (`emit100_rec.inc` D15, `emit100_data.inc` D13).

`lower.c` still has ND-500 sizes written into it outside the frame: the 4-byte index of
an array element (the ND-100 back end takes the widening off again, `index_16` in
`emit100_data.inc`), the 4-byte BOOLEANs the set operators make, the 12 bytes and 4-byte
words of an array POINTER (`desc_word`, `lower_desc_store`). The set and pointer ones are
reached only by constructs that are refused for the ND-100 and have to be made a matter
of the table when those are built. Made a matter of the table 2026-10-12: the BOOLEAN of
a relation and of NOT (`bool_size`), the size of an array element (`elem_scalar_of`), the
words of a descriptor parameter (`index_bound`, `frame_desc`). Made a matter of the table in
round thirteen: the size of the word for the return address of a routine inside a routine
(2 bytes on the ND-100).

### D3 - Eight zero words in front of the main program, use not known

Every object of PLANC-100 F has an `AFL 10` group in front of its MAIN group. The back end
writes eight zero words there because the real compiler does. 2026-10-19 (E13, 
`docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md`): the loaded `:PROG` of HELLO was disassembled; the words lie at 463B to 472B, MAIN at 473B,
`SAX 0 ; JPL I` reaches `5INIT` (1476B) and the three words behind the call are its parameters. In the lines of `5INIT` read (1476B to 1640B, skimmed) no
displacement from L reaches the eight words; the rest of `5INIT` and the other library routines were not read. **Still open: what uses them.**
Earlier (round thirteen) the library unit was read from a dump of `brfdump` without applying its `AFR` groups and was not readable.

### D4 - Type rules that depend on a size, for the ND-100 (measured in round twelve)

With `--target 100` the front end takes the ND-100 sizes for "the same type" between two
integer types and for the FORCE warning (`same_type` in `src/planc/fe/types.inc`, `force_size` in
`src/planc/fe/parse.c`): INTEGER and INTEGER2 are then the same size. **Measured on PLANC-100 F
(probes TY00 to TY13, `tests/oracle100`, `genp13.py`): 14 lines - assignments between INTEGER,
INTEGER1, INTEGER2 and INTEGER4 in both directions, INTEGER, INTEGER1 and INTEGER4 variables as an
INTEGER WRITE parameter, INTEGER and INTEGER1 as an INTEGER2 WRITE parameter, `i + h`, `b + b` -
every one compiles with 0 diagnostics, no warning either.** Our front end for `--target 100` says
nothing for 13 of them too. The 14th, **TY09 (`setw(l)`, an INTEGER4 variable as an INTEGER WRITE
parameter), was refused by the ND-100 side and is built now (round twelve):** the real object has
no load in front of the call and copies the word back widened, `LDX ,B -176 ; LDA ,X 6 ; SAD SHR 20
; STD I l` (an INTEGER2 argument is `LDA ,X 6 ; STA I h`, TY07). `lower_call_to` in `lower.c` takes it
for `data_layout == 100` (WRITE, a data-element of the module or of the routine), and the call
(`emit100_routines.inc`) writes the widening. Not measured: READ WRITE with an INTEGER4 argument, an
INTEGER4 element as the argument. The ND-500 answers are unchanged.

### D5 - `SAD SHR 20` is written as a data word

The real compiler's word is 154760B; nd100-as writes `sad shr 16` as 154660B (six bits of
the count). The back end writes `.word 0154760`. Whether the two words do the same on a
real machine is not measured (`docs/be-nd100/design.md` 4.3). Waits for a decision.

### D6 - nd100-as: `cm2` is not the real CM2

`copy cm2 sa da` assembles to 147355B; the real `COPY CM2 SA DA` is 146755B. The back end
writes `copy cm1 ad1 sa da`, which is 146755B. The fault is in the assembler (the nd100-as
repository), not fixed there.

### D7 - Found from the ND-100 side: the ND-500 back end wrote a GO at the end of an IF without ELSE (closed, round twelve)

Neither real compiler writes a jump at the end of the last group of an IF that has no ELSE or
behind the loop of a FOR without EXITWHILE (PLANC-500 G: `docs/be-nd500/code-patterns.md` 6.1,
probe GEN15 lines 6-8; PLANC-100 F: `tests/oracle100` BE04, listing 462-465, N100I 541-542).
The front end made that jump and marked it `slot = 1`; both back ends left it out. **Closed
2026-10-12 (ND-100 worker, round twelve):** `lower.c` no longer makes the jump (the IF: `i + 2 <
n->nkids`; the FOR: only with an EXITWHILE group), `ir.h` says so at `IRS_JUMP`, and the ND-100
back end lost its two `slot == 1` tests. The ND-500 back end needs the two labels in a row to
tell the second what the registers hold (it did that with the jump's note; the ND-500 worker's
`IRS_LABEL` case in `regs.inc` now does it). The C back end for the host writes `goto` for every
IRS_JUMP and had no mark: it writes one `goto` less in each case, which changes nothing the
program does (the host gate `e2e_host` was NOT run after this change). What is left, in the ND-500 file and not touched by the ND-100 worker: the
`if (s->slot == 1)` branch of `IRS_JUMP` in `src/planc/be-nd500/regs.inc` can never be taken now.

### D8 - The both-sides-wait form of `-` and `/` was the other way round (fixed)

Found and fixed 2026-10-12. `(g + 1) - (h - 2)` and `(h + 1) / (n - 1)`: the real
compiler works out the LEFT side first, keeps it in one frame word, works out the right
side into a second, then loads the left and subtracts or divides (N100E 1404-1413,
1431-1442). Ours worked out the right side first and used one word. The program printed
the same; the object could never have matched. `both_wait` in
`src/planc/be-nd100/emit100_routines.inc`.

### D9 - The list rule of the ND-100 back end: corners (closed 2026-10-19)

**2026-10-19 (E13): both corners are measured and nothing is open in this entry.** A word left out of a list counts in the first count
(D11, closed; the jump form is D43 item 1, EA and EB) and the address of a BYTES data-element used by two OUTPUT statements (EJ1, EJ2) are the real
object; `docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md` section 4. The text below is what the entry said.

Three of the five corners are measured and built (2026-10-12, `docs/be-nd100/byte-rules.md`
2.7): a jump whose target is exactly 127 words on with a list in between (PT10); a list
that held only the word of a jump that turned out short - it is `JMP * 1`, no longer
refused (PE1); a single `JPL I` 122 or 123 words past the oldest thing on the list, and
the end of the routine at 124 (RL06). **Still not measured** (section 2.6 there): whether
a word left out of a list still counts when the next instruction measures the 127 words
back - `D11` below is a case of that family (round twelve found one more: the word of a jump
that uses an older word, EA09, `byte-rules.md` 7.1); and the address of one BYTES data-element
used by two `OUTPUT` statements - **measured in round twelve: EJ1 and EJ2 are the real object
as ours writes it**, no change of the code. Four rules are still "fits N probes, mechanism not
found" (1.3, 1.4, 2.3, and 1.9 for RETURN): the real compiler's code generator was looked
for in `PLANC-100-F00:PROG` and not found (section 4 there says what was established and
where to go on).

### D10 - `c + c`: the real compiler writes RADD SA DA (closed)

**Closed 2026-10-12.** `v + v` is the value of v and `RADD SA DA`, `v - v` `RSUB SA DA`,
with or without v known to be in A, for a data-element of the module and for a word of the
frame (probes RG09, RC01; `docs/be-nd100/byte-rules.md` 1.3). The operand that T holds is
taken from T in the same way (`RADD ST DA`, `RSUB ST DA`, `COPY AD1 ST DA`; RC02, 1.10).
Built in `binary` and `reg_operand` (`src/planc/be-nd100/emit100.c`). RG09 is on `must_object`.

### D11 - An instruction takes an older address word than the one its list wrote (closed)

**Closed 2026-10-13.** The real compiler decides what goes on a list with the addresses
of its first count and aims its instructions with the addresses that are written. Two
rules, both in `src/planc/be-nd100/emit100_regs.inc`: an instruction that put a new word on
the list takes the OLD word after all when that is at most 127 words back in the written
addresses (`pool_aim`), and in the first count a word of a call that was left out of a
list still takes its place, so the way to an older word is that much longer there
(`pool_first`, P2; `pass1.ghosts`). Measured with the designed probe EL6 (a second word
for `r` on the list at 2060 although `LDA I r` at 2036 takes the word 127 back) against
N100A (the same instruction in the first list of a program: no second word);
`docs/be-nd100/pair-patterns.md` section 9. DB3 is the real object and program file and
stands on the `must` list; the chat source CHATARR had the same case at listing 2623.
Not measured: whether a JUMP that spans such left-out words is counted the same way in
the first pass (the rule P4 was left as it is). What the entry said while it was open:

**Probe on the open list:** DB3 (`tests/oracle100`; it runs and prints the right text, one
word of the object differs). `c < 3 =: p` at listing 1063 is `STA I * - 172` in the real
object: it takes the word `LR 461` written at 671, 122 words back. The real compiler also
wrote a second `LR 461` at 1102, in the list behind the instruction, and nothing uses it.
Ours writes the same two words and aims the instruction at the second (`STA I * 17`).
Nine jumps on A (JAZ, JAF) stand between 671 and 1063. A cause that fits and is not
proven: with the two-word forms of those jumps the old word is 131 words back, so a new
word went on the list; with the short forms it is in reach, and the instruction was aimed
at it afterwards. One probe is not a rule, so nothing was built
(`docs/be-nd100/data-patterns.md` 1.9). How to close it: probes that put a data-element's
address word 128 to 135 words back with one to eight short jumps between, then the rule
in `pool_first` / `pool_last` of `src/planc/be-nd100/emit100_regs.inc`.

### D12 - `c / c` with c in A: PLANC-100 F divides by 0 (FIXED 2026-11-29: ours copies it)

**Fixed 2026-11-29** under the rule "copy the real compiler": `binary_div` in
`src/planc/be-nd100/emit100.c` takes the divisor from A (`COPY SA DT`) behind `SAD SHR 20` when A
was known to hold it before the widening. Probe RC04 (new) shows the rule is not only behind a
store: with c loaded just before, `c / c` prints 0 and `c MOD c` 300; after `7 =: b ; b =: c`
`c MOD c` prints 7. RC03 and RC04 are now in the lists of `e2e_nd100` that must match, objects
and output; `real-compiler-faults.md` 1.18. The entry as it was:

**A written difference, open for good. Probe RC03** (`open_object` of `e2e_nd100`).
`300 =: b ; b =: c ; c / c =: d` prints 0 when compiled by PLANC-100 F and 1 when compiled
by ours. The real code is `LDA I b ; STA I c ; SAD SHR 20 ; COPY SA DT ; RDIV ST` (RC03
501-504): its register memory says A holds c, so it takes the divisor from A - after `SAD
SHR 20` has made A the sign of the dividend. The division is by 0, and a division by 0
gives 0 on the ND-100 (`docs/be-nd100/nd100-vs-nd500.md`). The manual gives `c / c` the
value 1, so ours loads the divisor (`LDT I c`) and the object can never match. The test
fails if it starts to match; with `E2E100_LOAD_ALL` it runs our program and compares what
it prints with `tests/oracle100/RC03.manual`. This is the only case found where the real
compiler's memory changes a result (`docs/be-nd100/byte-rules.md` 1.10).

### D13 - Arrays on the ND-100: what is measured and not built

Built and in the gate (2026-10-12; `src/planc/be-nd100/emit100_data.inc`,
`docs/be-nd100/data-patterns.md` section 2): elements of INTEGER arrays and of BYTES of
the module, with every measured form of index; array and BYTES parameters with their
three-word descriptors; texts as BYTES arguments; MININDEX and MAXINDEX of a parameter.
Probes DA1, DA2, DA3, DA4, DA7 and DA8 are the real compiler's object and program file.

**Refused, each with its own message:**
- **An array declared inside a routine or in the main program: BUILT 2026-10-12 (round
  ten).** One frame word per array, the elements behind every word the routine takes, the
  entry code `COPY SB DA ; AAA n ; STA ,B word` with the arrays in the order of the real
  compiler's name table (a hash of the first and third character of the name; probes LV1 to
  LVV, `docs/be-nd100/data-patterns.md` 2.15). `src/planc/fe/lower.c` (`lower_local_array_100`,
  `F_PTR`), `src/planc/ir/ir.h` (`ir_local_array`), `src/planc/be-nd100/emit100_arrays.inc`.
  **Arrays of 32-bit elements: built 2026-10-19** (E7; probes LX1, LX2, LX6 to LX9, LXA, the
  real object; `docs/measurements/local-arrays-32bit-nd100-2026-10-19.md`), also two
  dimensions, also at the module level. Still
  refused: arrays of records (LX3, LX5: measured, not built), BYTES with a negative lowest index, a
  start value (the real compiler refuses it too: `INITIAL VALUE ILLEGAL HERE`, probe LVS), a
  32-bit in-value in such a routine, a whole two-dimensional array as an argument.
- **BYTES whose lowest index is odd: built 2026-10-13** for data-elements of the module
  with a lowest index above 0, with one and with two dimensions (probes DA6 and DA10 on
  the `must` list; `docs/be-nd100/place-patterns.md` section 1). PLANC-100 F leaves an
  unused byte in front: `b1(1:4)` is three words and `b6(1:3) := 'xyz'` is 000170B
  074572B. The front end gives the data-element that byte and starts its start value
  behind it (`fe_bytes_pad` in `src/planc/fe/layout.inc`, used by `place` and by `lower_data`
  in `lower.c`; the ND-100 layout only - the ND-500 text and the host C text of all 1738
  outputs of probes, corpus and chat sources are the same with and without it), the
  back end takes the word index 0 lies in (`bytes_index0` in `emit100_data.inc`).
  **BYTES with a NEGATIVE lowest index, odd or even: built in round thirteen** (probes NB1,
  NB2, NB3 with a start value, NB6 with two: the real object; `SAX -3 ; LDT * ; SBYT`). The
  real compiler compiles such a BYTES with a warning, `NEGATIVE BOUND ILLEGAL "NB"` (not for
  an INTEGER ARRAY); ours gives the same warning for the ND-100 (`parse.c`; `tests/oracle100-fe`
  NB1). **Built in round fourteen (probes NB4 and NB5, the real object, on the `must` list; sweep 419 the same):**
  such a BYTES as an argument (`f(p1)` with p1(-1:6): `emit100_data.inc` desc_arg) and `OUTPUT(1,'A10',p5)` of one that
  has a start value (`emit100.c`, OUTPUT of BYTES). Not measured: such BYTES as a component of a record or declared in a
  routine. **The real program is wrong there, and ours is the same:** PLANC-100 F calls the
  negative bound ILLEGAL (the warning) and lays the BYTES out from index 0, so an element with
  a negative index lies BEFORE the data - NB1 writes `A` and `B` into the words in front of
  its BYTES and reads them back; NB3 prints a byte that is not its own (12 in the real run,
  another number in another session: it is on no list of the gate, its object is the real one).
  Built because the compiler warns, so a program with it is already wrong by the manual; the
  object matches, the meaning does not exist.
- **Arrays of records**: built 2026-10-18 for the module (E1, D15; probes DRA1 to DRA5,
  DRB1, DRB2, DRC1 to DRC3; `docs/measurements/record-arrays-nd100-2026-10-18.md`).
  **Arrays inside records**: built 2026-10-19 for a record of the module (E2, D15). Arrays of
  INTEGER1, INTEGER2, BOOLEAN and pointers, and two dimensions, are built since
  2026-10-12 (probe DM1; `docs/be-nd100/record-patterns.md` section 2). Arrays of REAL
  and of array pointers: not measured, 0 in the element row of the table in `layout.inc`.
- **A BYTES element as the right side of an operator while A is in use** (`x * 2 +
  s(i)`): built 2026-10-13 for `+` (DA5 513-516: `LDT base ; STA ,B t ; LBYT ; ADD ,B t`;
  the chat library module, D21); the other operators were not measured and go the old
  way.
- **A store into an element, every order of value and index: built 2026-10-13**
  (`elem_store` in `emit100_data.inc`; `docs/be-nd100/store-patterns.md`; probes EL3 and
  EL4 on the `must` list, EL2's orders too): the constant 0 with an index that has to
  be worked out, a constant, a data-element, a worked-out value or another element with
  any index - one rule, each part described first and what stands in A or X saved with
  `STA` / `STX` when something else needs the register. **Still refused:** a call or a
  store in the value; an element whose index is "data-element + or - a constant" stored
  into an element whose index needs A (`sb(i - 1) =: sa(i * 5)`) - that last one is
  built since 2026-10-13 (probe ELB on the `must` list; `place-patterns.md` section 3).
- **A part of an array `name(lo:hi)` as an argument**, array pointers,
  `ARRAY-INDEX-CHECK` (the compiler option; without it nothing is checked, probe DA4).
  IMPORT and EXPORT of arrays are built since 2026-10-12 (`emit100_mod.inc`; the entry
  of an exported array is the address of its index 0, `module-patterns.md` 2). Since
  2026-10-13 also for an exported array of INTEGER4 and for BYTES with an odd distance
  to index 0, of one and of two dimensions (probe MX1 + MX2 on the `must` list;
  `place-patterns.md` section 2); an exported array of RECORDS whose lowest index is not
  0 is refused, not measured.

### D14 - X as an index is not remembered from one use to the next (closed)

**Closed 2026-10-12.** X is remembered as "holds the data-element i" from its load to
anything that may change X or i (`src/planc/be-nd100/emit100_idx.inc`; `index_to_x` in
`emit100_data.inc` and the end of a FOR, `loop_step`, ask it). DA9 is the real compiler's
object and program file and stands on the `must` list with the new probes EL1 (the end of
a FOR, a store into the index, a call, an IF) and EM2. What gives the memory up was
measured there (`docs/be-nd100/data-patterns.md` 2.10): a store into the data-element, a
call, `AAX`, a label of a loop; not a store into an array element, not an IF. Two
register forms came with it: `v + 1` with v in X is `COPY AD1 SX DA`, and `element + v`
with v in A is `ADD ,X I`. What was written when it was open:

The real compiler knows that X holds a data-element
after `LDX I i` (or `COPY SA DX`) and writes no second load: `ia(j) =: iz(i) ; iz(i) + 1
=: iz(i)` has one `LDX I i` for three uses, over a store through X (DA9 525-531); `#B =:
s(i) ; s(i + 1) =: x` goes on with `AAX 1` (551-554). Ours loads X for every element
(`index_to_x` in `emit100_data.inc`), so the object is longer and the program prints the
same. What the memory of X as an index is given up by was not measured (a call, a store
into `i`, `AAX` - after `AAX 1` X is no longer `i`); the register memory of
`emit100_regs.inc` knows X only as "holds FREES". How to close it: probes like the RX
ones of `docs/be-nd100/byte-rules.md` for an index, then one more thing X is known to
hold beside FREES.

### D15 - Records and pointers on the ND-100: what is measured and not built

Built and in the gate (2026-10-12; `src/planc/be-nd100/emit100_rec.inc`,
`docs/be-nd100/record-patterns.md`): components of a record of the module, behind a
pointer and behind a record parameter, with X remembered; ADDR, IND, NIL; record
parameters, in-values and out-values; a record that is a local; a record stored into a
record in the shapes of section 1.7 of the document; arrays of INTEGER1, INTEGER2,
BOOLEAN and pointers; two dimensions; FORCE between a pointer and an INTEGER; the address
of an array element with a constant index (**index 0 of a word array of the module with
lowest index 0, built 2026-12-09:** the address word alone, no `AAA 0` - `ADDR(ia(0))` and a
MONITOR_CALL parameter `tb(0)`, probes CA1 and CA2 in `e2e_nd100`, the real object and program
file; a lowest index other than 0, a local or parameter array: not measured, refused). Probes DR1, DR2, DR3, DR5, DR6, DR7, DM1 and
DF1 are the real compiler's object and program file.

**Built 2026-12-23 (`rec_copy_velem` in `emit100_rec.inc`; `oracle100/SW01`, tutorial T1402,
both in `e2e_nd100`, object and program file equal):** a whole record stored into or out of an
element of an array of records of the module whose index is worked out. The index times the words
of a record goes into a word of the stack element, the source is loaded, then `LDX ,B t ; STD ,X I
base` (one word: `LDA I s ; LDX I i ; STA ,X I base`; four words: the element's address into the
word and the loop of section 1.7 with `STA ,X I ,B t`); an element as the source of two or three
words is `COPY SA DX ; LDD ,X I base`; two such elements go through two words. An IMPORTed record
of up to three words is a source (or target) as a record of the module, through its REF word.
Still refused by name: an element as the source of one word or of four or more, a loop from an
IMPORTed record, an array of records declared in a routine with a worked-out index.

**Refused, each with its own message:**
- **An array inside a record, BYTES inside a record**: built 2026-10-19 for a record that
  is a data-element of the module (E2; probes DR4, DRD1, DRD2, DRD5 to DRD10;
  `docs/measurements/record-inner-arrays-nd100-2026-10-19.md`), and the same day behind a
  pointer, as a record parameter, in a local record and in an element of an array of
  records (E2b; DRD3, DRD4, DRP1 to DRP6, DRQ2 to DRQ4, DRT1;
  `docs/measurements/record-inner-arrays-behind-addresses-nd100-2026-10-19.md`), with a text
  moved into or OUTPUT of such BYTES (not in an element whose index is worked out).
  **Built 2026-11-29 (DRQ1, in `e2e_nd100`, object and program file equal):** in an element
  whose index is worked out, a data-element of the module as the index inside the record, for
  a word load and a BYTES store (the real compiler loads the inner index twice,
  `real-compiler-faults.md` 2.29), and a word of one such element stored into another; and
  (DRT2) a text moved into the whole BYTES of such an element and OUTPUT of them: the product
  of the index and the words of a record first, into a word of the stack element (for the move
  before the source is described), then `LDT * ; LDX ,B t ; RADD SX DT ; AAT k`.
  **Still refused, each by name:** in such an element, a word store and a BYTES load with a
  data-element as the inner index (not measured); an element of the array of records worked out as an
  operand of an operator whose left side is not a data-element; a record of one word with an
  array in it; an array inside a record that is behind an address worked out (a call); a
  record inside a record behind an address or in a routine; OUTPUT of BYTES inside a record
  with a lowest index other than 0; an index of a word element inside a record that is worked
  out in A, or is an element (`b1.bi(i * 2)`: not measured); an element stored into an
  element when only one of the two indexes is `i +/- c`; a word element on the left of a
  relation whose right side is in A; a component more than 127 words into the record. **Not
  verified:** whether A is kept behind a store of a data-element for the store after it in an
  element with a constant index (DRQ2 shows it is not for an operand).- **An array of records** is built (E1, 2026-10-18). **Still refused, each by name:**
  an array of records that is a local or a parameter; a record of the array inside
  another record; the address for index 0 in `ADDR(ra(0))` and in a whole-element copy
  (`AAA 0` / `SAX 0` not measured; a component of element 0 is built, it writes no `AAX`,
  DRB2); a constant index more than 127 words from the address for index 0; a record of 16
  words or more that is a power of two (the shift is measured for 2, 4 and 8 only); a
  one-word record with an index that is worked out and no data-element, for a value, a
  store or `ADDR`; a store of a value that is not a constant, a data-element, a
  component reached without A, or a sum, difference or product; a whole element stored
  into an element with a worked-out index, or a whole element of four words or more;
  **a component of an element with a worked-out index as the RIGHT operand of an
  operator when the left operand is not a constant or a data-element** (DRB3: the real
  compiler works the right index out first and saves it, then loads the left operand and
  takes T back with `RADD ST DX` - measured, not built).
- **A text moved into BYTES**: built 2026-10-12 for a text or BYTES of the module into
  BYTES of the module (`src/planc/be-nd100/emit100_move.inc`, `docs/be-nd100/move-patterns.md`,
  probe TM1 on the `must` list): the library routine `5MOVE` with the two descriptors
  and the pair (1, 1) in A and D. The pair: A is the number of bytes in one element (2
  for an INTEGER array, probe TM3), D was 1 in every case measured and its meaning is
  not known. Still refused: into BYTES inside a record (`'abcde' =: b1.bs`, the front
  end: `a store of a whole array or of text`), and D19.
- **A record stored into a record in a pairing no probe had:** four words or more
  between two locals, between a parameter and a record of the module, between two
  pointers, or from the record a routine gave back; six words or more with a parameter
  or a local; more than 128 words.
- **The address of an array element whose index is no constant, index 0 of a word
  array, the address of a component behind a pointer**; a store through an address that
  has to be worked out in A.
- **A component more than 127 words into its record** (the displacement of `,X` ends
  there; what PLANC-100 writes then is not measured).
- **`RECORD PACKED`** for the ND-100 (A2), a record with an INTEGER4 component as a
  32-bit value (32-bit arithmetic is not built).

**Not measured, and written the careful way:** X is not taken as known over the label of
a loop (`rec_x_holds`); whether PLANC-100 keeps it there was not probed. If it does, such
a program is one `LDX` longer than the real one and prints the same.

### D16 - `IND(p).component` is refused by the front end; PLANC-100 F takes it (closed, round thirteen)

`IND(rp).cb` is `(IND(rp)).cb` in PLANC-100 F and in PLANC-500 G alike; `IND(r).pc` with `r`
a record (not a pointer) is the error `ILLEGAL DATA TYPE "ONE"` in both - it is NOT
`IND(r.pc)` (probes IP1, DP2, DP3; DP2 and DP3 run on both compilers and print the same
text). `IND r.pc` without brackets stays `IND(r.pc)`. Fixed in `src/planc/fe/parse.c` (the operand
of IND is read alone when a bracket follows it) and `src/planc/fe/types.inc` (a record type is
named in the message: `ty->name` for a named record). `tests/oracle/dcl/IND01` to `IND03`
are on the manifest of the message texts, 518 probes match word for word. The unit suite is
162 of 162, `bytes_nd500` and `e2e_host` are unchanged. The ND-100 back end builds
`IND(rp).cb` and the component of what a pointer COMPONENT points at (`r.pc.v`, `rp.pc.v`,
`x =: rp.pc.v`, `IND(r.pc).v`: DP2 to DP8, the real object; `record-patterns.md` section 5).

### D17 - A component or ADDR of an IMPORTED record (closed 2026-10-19)

`IMPORT (rt : rec1)` with `7 =: rec1.cb`, `rec1.cb + 1 =: rec1.cc`, `ADDR(rec1) =: ptr`,
`ptr.cb =: k` and `ADDR(xv) =: ip` for an imported INTEGER compile in PLANC-100 F with
the code of a record of the module and a REF group at the word of the list
(`docs/be-nd100/module-patterns.md` 4.3). The front end already passed them (checked
2026-10-19); the ND-100 back end refused the imported variable in `rec_comp` and
`rec_addr_eval` (`emit100_rec.inc`). Both refusals are gone: probe MR1 with its exporting
module MR2 is the real object and program file (`must` list of `e2e_nd100`, the program
"MR1+MR2"; `docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md` section 1). Not
measured, so still refused: a whole imported record as the source or target of a record
store (`rec_side`), an imported array of records, an imported BYTES inside a record
(`reca_is_word_elem`, `reca_is_bytes_elem`), and PLANC-500 G on the same import.

### D18 - `IMPORT` of an array without bounds (closed 2026-10-19)

`IMPORT (INTEGER ARRAY : xia)` is `*** ERROR   - ARRAY BOUNDS MISSING "XIA"` in PLANC-100
F (probe BE34 of `tests/oracle100-fe`, its `.diag`; measured a second time 2026-10-12, and on
the corpus program SPLITB itself on 2026-10-19: the same message on its line 26). So PLANC-100 F
and PLANC-500 G agree and SPLITB is in error for both. The front end gives the message for
every target now (`src/planc/fe/parse.c`), BE34 is in `tests/oracle100-fe/MANIFEST`, and
`tests/unit/test_corpus.c` expects exactly that one message on line 26 for the ND-100.

### D19 - A text or BYTES moved into a BYTES parameter (built 2026-10-19; two forms left)

Built (`docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md` section 3; all the
real object word for word and the same output): a text into a `BYTES WRITE` parameter, a
BYTES parameter as the source or the target of a move, one WRITE parameter into another
(TM2, TM11 to TM17: the three words of the parameter go into the new stack element with
`LDF ,B d ; STF ,X k`), a whole INTEGER array stored into another, also as a parameter
(TM3, TM18, TM19: the pair for `5MOVE` is (2, 1)). A parameter that is not WRITE as the
target is `ILLEGAL DATA TYPE "<name>"` in both real compilers for a BYTES parameter (TM10,
TM20, TM22, TM23, XB03) and in PLANC-100 F for an INTEGER ARRAY parameter (TM21; not
measured on PLANC-500 G, so not given there): the message probes are in
`tests/oracle100-fe/MANIFEST`. **Still refused, by name:** one value into a `BYTES WRITE`
parameter (TM24: the real compiler takes it and prints `BBBBBB`, ours refuses "a store of a
BOOLEAN into BYTES, or of a value into a BYTES parameter"), and a text into a part of a
BYTES parameter (`g4 =: p(1:2)`, TM25: the real compiler takes it; ours refuses "a store
of a whole array or of text"). The ND-500 still refuses a BYTES parameter as a move source
or target.

### D20 - 32-bit values (INTEGER4) on the ND-100: built; what is left is refused

**Built 2026-10-13** in `src/planc/be-nd100/emit100_long.inc` (rules and evidence at each
function; the catalogue with listing lines is `docs/be-nd100/long-patterns.md`): load,
store, constants, `+`, `-`, the minus, the six relations (as a condition and as a value),
`*`, `/` and MOD through the library routines `5IMU`, `5IDV`, `5IMOD` with the registers
and the parameter PLANC-100 F gives them, conversion to and from 16 bits, INTEGER4
parameters, in-values, out-values, locals and WRITE parameters, elements of INTEGER4
arrays (of the module and as a parameter), record components and components behind a
pointer, OUTPUT of an INTEGER4, a wide RANGE, values that are never negative, and what
the real compiler remembers of the pair A,D. Probes LA, LB, LC, LD, LE, LF, LG, LH, LJ,
LK, LN, LQ, LR, LT, LU, N100J and BE06 are the real compiler's object and program file
(`must` list of `e2e_nd100`); the 37 probes QA.. QG and QP1.. QP4 settle where the
lists of address words stand and are on `must_object`.

**Found on the way and built** (each a rule block in the code):
- the words for values that wait are taken by size (`slot_get` in `emit100.c`);
- a constant pair takes two words of a list, which moves the list one word forward
  (`pool_oldest` in `emit100_regs.inc`; QP1 to QP4);
- in front of a relation between 32-bit values the limit of a list is 119 (QA.. QG);
- a jump whose label stands where a list is written gets no word in that list (LD) -
  this did NOT close D11 (DB3 still takes the other of two words);
- the 16-bit division and MOD: the dividend alone decides between `SWAP CLD SA DD` and
  `SAD SHR 20`, and MOD of values that are never negative is built (LU);
- a FOR limit `MAXINDEX(arr,1)` is kept in a word of its own (LK; the front end's mark,
  `src/planc/fe/lower.c`);
- `a4 / 0` is 3 because the real library routine has no test for a divisor of 0
  (`long-patterns.md` 13) - ours calls the same routine and prints the same.

**Still refused, each with its own message, because PLANC-100 F was not measured for it:**
- **NOT, SHIFT, ABS and `**` (16 and 32 bits) are built since 2026-10-18**
  (`emit100_shift.inc`; 184 probes `XA` to `XZ`, 181 the real object word for word;
  `docs/measurements/shift-abs-pow-2026-10-18.md`). **Closed 2026-10-19**
  (`docs/measurements/d20-rest-nd100-2026-10-19.md`): `**` of an element whose index is
  worked out (XXA3, XQ01 to XQ26, all the real object), and the message `INVALID PARAMETER
  LIST "R4"` for `r4(NOT a4, i)` (XX6, XX61, XN03 to XN44: a front-end rule of both
  compilers, the comma goes on the operand of NOT, AND, OR and XOR; 26 probes in
  `tests/oracle100-fe/MANIFEST`). What is left of them: SHIFT of a BYTES element or a
  record component by a count that is worked out (not measured). Two probes of that
  series differ and are on no list: XN36 (`ia(NOT 1, 1)`: the real compiler gives no
  message, ours MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION) and XN21 (`r2(ABS a4 + 0,
  j)`: a 32-bit value for an INTEGER parameter, the real compiler takes it, ours refuses
  with "a parameter that is not one word"). `++` and `--` of a place
  as a statement and as a value: see the next bullet.
- **`++` and `--` (2026-10-19, XI01 to XI23):** as a statement and as the value of a store,
  of a one-word or 32-bit data-element or word of the frame, built (the real object);
  `++ a4 + 1 =: c4`, `b4 + ++ a4 =: c4` and `OUTPUT` of a 32-bit `++` too. Refused by name:
  `++` of an element or a component (the real compiler works out the ADDRESS first:
  `real-compiler-faults.md` 2.27; XI12, XI17 to XI20), `++` inside an index (XI10), two in
  one expression (XI13), in a relation (XI07), in `+` with a 16-bit left side (XI09, XI23),
  of an element of a 32-bit array as a value (XI11). **AND, OR and XOR on 32-bit
  values are built since round nine** (`long_bitop` in `emit100_long.inc`; probes LW1 and
  LW2 are the real object and program file; `IF (termType AND bitVdu) = 0` and
  `termType AND 255 =: termKind` of KEYPROB and CHATUI): the left side into L,T, the right
  side into A,D (a constant as a PAIR, small or not), `RAND` / `RORA` / `REXO` with `ST DD`
  and `SL DA`. Not measured, so not written: a constant on the LEFT of something that
  is worked out, and a small constant through `SAT` / `COPY DL` the way `+` has it;
- a component behind an address that is worked out; an element
  of a 32-bit array with two dimensions, of an array declared in a routine (D13), or
  with a constant index beyond 63;
- division and MOD the front end marks "without sign" in 32 bits;
- **A 32-bit FOR variable is built since 2026-10-18** (`docs/measurements/for32-write-bytes-2026-10-18.md`;
  probes XF01 to XF23 the real object; `long_loop_step`, `long_incr` in `emit100_long.inc`,
  `lower_for_range` in `src/planc/fe/lower.c`): a constant or a 32-bit data-element as limit,
  REVERSE, a local, the start value widened; a plain 16-bit data-element as limit counting
  up (add in place, then compare); a 16-bit variable with a 32-bit data-element as limit.
  **Closed 2026-10-19** (XF20, XG01 to XG14, all the real object): a 16-bit limit that is
  worked out or an element goes into a word of 16 bits and is widened at every compare, a
  32-bit limit that is worked out into a pair, REVERSE down to a plain or worked-out
  16-bit limit. **Still refused** (the front end, by name): a limit that is a record
  component, a call, or another kind of value (not measured).
- **A WRITE parameter that is an array element or a record component is built since
  2026-10-18** (`emit100_back.inc`; XW01 to XW18 and LS, all the real object), also of 32
  bits: constant index, data-element index, "data-element + constant", a doubled index of
  a 32-bit array that needs A, a BYTES element at the end, an element of an array
  parameter, a component of a record of the module; the strange word that the real
  compiler stores behind an element or a component when another parameter is copied back
  after it is built (`real-compiler-faults.md` 2.17). **Still refused:** an index of a
  16-bit element that needs A, a BYTES element before another parameter, a component behind
  an address that is worked out; a BYTES element as an INTEGER WRITE parameter is refused
  by the front end (XW16: the real compiler takes it).

### D21 - The first real program compared: the chat library module (closed)

**Closed 2026-10-13.** `CHATLIB.PLNC` of the chat system (the NDInsight repository,
`SINTRAN/XMSG/SINTRAN-CHAT`; 777 lines, a module without a main program with 63 exported
names) compiled by ours is the real PLANC-100 F's object word for word: 1232 words. The
source and the real object are in `tests/oracle100` and `tests/nd100-golden`, and the
gate `e2e_nd100` compares them (`object_only`: a module without a main program is not
loaded). The differences, in the order they were found, each a rule block in the code:
- a word of the frame that T holds is loaded with `COPY ST DA`; X is kept over `LDF ,B`
  (probe RL07; round four);
- **a multiplication by a power of two is a shift**: `a * c` with the constant on the
  right and c from 2 to 16384 is `SHA n`; `a * 1` is a and nothing more; 32768, negative
  constants, 3 and 0 are `MPY`; a constant on the left is `MPY I`; a division by a
  power of two is never a shift (probes SH1, SH2 on the `must` list; `binary` in
  `src/planc/be-nd100/emit100.c`). Not measured: whether `SHA` and `MPY` give the same word
  where the product does not fit 16 bits - ours writes what the real compiler writes,
  and the two probes print what the real programs print;
- **`value + BYTES element`**: the value goes into its word of the stack element only in
  front of the `LBYT`, behind the index into X and the base into T (`buf(1) * 256 +
  buf(2)` is ... `SHA 10 ; SAX 2 ; LDT ,B -172 ; STA ,B -166 ; LBYT ; ADD ,B -166`;
  `bytes_operand` / `add_bytes_elem` in `emit100_data.inc`). This is the "BYTES element
  as the right side of an operator while A is in use" of D13, built for `+`.

### D22 - Arithmetic between constants for the ND-100 (closed)

**Closed 2026-10-13.** PLANC-100 F was measured with the probes `tests/oracle100` KG1 to
KGJ (made by `tools/oracle/genkg100.py`; every value in
`docs/be-nd100/const-patterns.md`): it works every part between constants out when it
compiles, in 32 bits, and gives no message for anything. `+ - *`, the word operators,
the minus, ABS and the relations give what PLANC-500 G gives; four operators do not and
are worked out per machine in `src/planc/fe/fold100.inc` (`fold_constants` in
`src/planc/fe/lower.c` calls it for the ND-100 layout): a division is what the compiler's own
copy of the library routine `5IDV` gives (`7 / 0` is 1, `2147483647 / 0` is 65535), MOD
is `a - (a / b) * b` (`7 MOD 0` is 7), the exponent of `**` is 16 bits, the count of
SHIFT 6 bits. Seventeen of the probes are the real object and stand on `must_object` of
`e2e_nd100`, KGJ too since 2026-11-29 (D25); KGF is on no list (the real compiler
never finishes on it). The ND-500 text and the host C text of every probe, corpus
program and chat source are the same with and without the change (1694 outputs
compared on one snapshot). The chat sources CHATKT and CHATTST no longer stop here.
What the entry said while it was open:

`fold_constants` in `src/planc/fe/lower.c` works `65 + (299 MOD 26)`, `8 + 300` and `2**14`
out when it compiles - for the ND-500 sizes only, where PLANC-500 G was measured. With
`--target 100` the operands stay constants of four bytes with an operator between them,
and the ND-100 back end then refuses: `a parameter that is not one word` (the chat
source CHATTST, `check('...', bigBuf(8 + 300), 65 + (299 MOD 26))`), `arithmetic on
32-bit values` (CHATKT, `2**XFSEC =: sendFlags`), `an index of two constants` (A16).
What PLANC-100 F writes for such an expression - whether it works it out, and in 16 or
in 32 bits - was not measured; only the minus of a constant was (it is taken at compile
time: `-1 =: c4` is the pair 177777B 177777B, `tests/oracle100` LA 1126). How to close
it: one probe with `+ - * / MOD ** SHIFT AND OR` between constants as a value, an index
and an argument, printed so that the width shows (`40000 + 40000`, `300 * 300`); then
`fold_constants` for the ND-100 layout with the measured width.

### D23 - What stops the chat sources on the ND-100 after 32-bit values (2026-10-13)

**State after round nine (2026-10-13).** The real objects of all twelve sources are in
`tests/nd100-golden`. **Nine are the real PLANC-100 F object word for word**: CHATLIB,
CHATARR, CHATKT, CHATVT (`object_only`), and since round nine CHATSV (server), CHATMON,
CHATTST, CHATUI and KEYPROB, which stand in the gate's `must` list: loaded by the real
BRF-LINKER as their build files load them (`%norun`: not started) and their program files
equal the real ones - header and every word up to the upper address (CHATSV also the whole
file, md5 041d50be...). The first refusal of each other one (the "source line" counts the
lines of the `$INCLUDE` files too):

| source | where it stands | entry |
|---|---|---|
| CHAT (client) | refused: an array declared inside a routine (`BYTES : scratch(0:3)` of the routine that writes a number, its line 2465 in the source) | D13 |
| CHATCTST | refused: BYTES declared in the main program as an argument | D13 |
| CHATXMS | a fragment; the real compiler refuses it too | - |

(CHAT was NOT compiled further than that refusal: what stands behind the local array is
not known.)

The `(PARITY ERRORS)` in the summary of CHAT, CHATUI and KEYPROB comes from the pack's
`(SYSTEM)SCREEN:SYMB`, which has no parity bits at all (926 bytes, 606 of odd parity;
`XMP-B02:DEFS` and `:IMPT` have even parity throughout). With the file given even parity
on a pack copy, KEYPROB compiles with no parity note and its object is the same, byte for
byte (measured 2026-10-13).

### D24 - CHATARR: compiles, 5720 words against the real 5724 (closed)

**Closed 2026-10-13: CHATARR is the real PLANC-100 F object word for word, 5724 words,
and stands on the gate's list** (`object_only` of `e2e_nd100`; the real object is
`tests/nd100-golden/CHATARR.BRF`, made through the oracle with the chat client's own
load: CHAT, CHATARR, CHATLIB and the libraries of `CHATCC:MODE`). The two causes left:
- a relation or an operator with an array element as an operand: both operands are
  DESCRIBED first and what stands in A or X is saved only when something else needs the
  register (`src/planc/be-nd100/emit100_pair.inc`; `docs/be-nd100/pair-patterns.md`; probes
  EL5 to EL9 on the `must` list, made by `tools/oracle/probes100/genp8.py`);
- which of two written address words an instruction takes (D11, closed).
What the entry said while it was open:

`CHATARR.PLNC` of the chat system (1069 lines with its includes counted; a module
without a main program) compiles with `planc --target 100` since 32-bit values are
built, and the real PLANC-100 F compiles it with 0 diagnostics (measured 2026-10-13; the
real object is not in the repository: the source imports from four other modules and
was run through the oracle alone, which gives the object and a failed load). Compared
as loaded images: ours 5720 words, the real one 5724. It is on no list of the gate.
- **The first difference, at listing address 20:** the highest index 255 of a BYTES
  argument (`inBuf(0:255)`, `LDA * ; SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X 6`).
  Ours writes a word with 255 into the list for every such argument (three in the first
  list); the real list has fewer words there - it does not give each use a word of its
  own, as it does for a constant of a statement (probe PL01: the constant 300 twice).
  Not measured: by what the real compiler shares such a word (the array, the number).
- **Seen behind it, not analysed:** at 1466 the real code saves an index with `STX ,B
  -162` and takes it back with `LDX ,B -162` (the EL2 pattern of D13, measured and not
  built) where ours works the index out again.
**Both closed 2026-10-13; 5722 words now against the real 5724.** The highest index of
an array argument has one word of a list per ARRAY, not per use and not per number
(probes PW1, PW2 on `must_object`; `bound_word` in `src/planc/be-nd100/emit100.c`). The store
with a saved index is the rule of `elem_store` (D13; probes EL3, EL4).
- **The next difference, at listing address 1732, measured and not built:** a relation
  between two BYTES elements, `IF inBuf(textAt + i - 1) >< myName(i - 1)`. The real
  code describes both sides first - `LDA ,B ; ADD ,B ; AAA - 1` (the left index, in A),
  `LDX ,B ; AAX - 1` (the right index, in X) - then `STX ,B t ; COPY SA DX ; LDT * ; LBYT`
  (the left byte), `LDX ,B t ; LDT * ; STA ,B t ; LBYT ; COPY SA DT ; LDA ,B t ; SKP DA UEQ
  ST` (1732-1751). Ours works the left side out, saves it and then works out the right:
  the same result, two words shorter. It is the model of `elem_store` for the operands
  of a relation (and of `+`, where D21 built one corner of it); how to go on: a probe
  with relations and `+ - *` between two elements in the index forms of EL3, then a
  described operand for 16-bit values in `cond_jump` and `binary` of `emit100.c`.
CHATARR is on no list of the gate until it matches.

### D25 - A division between constants where PLANC-100 F is wrong (FIXED 2026-11-29: ours runs its routine)

**Fixed 2026-11-29** under the rule "copy the real compiler". `fold100_div` in `src/planc/fe/fold100.inc`
runs the real `5IDV` (file words 3607B to 3770B of `tests/nd100-golden/LH.PROG`) instruction by
instruction with 16-bit words: the RDIV way, its three-step redo on an overflow, and the
shift-and-subtract loop, which a divisor of 0 takes too (the old `fold100_div_zero` is that loop).
KGJ is the real object and prints the real values (-1, -1, -65536, -1, 1, -2147418112); it is on
`must_object` of `e2e_nd100` and `tests/oracle100/KGJ.manual` is gone. KG1, KG2, KG3, KGA, KGD,
KGH stay the real objects. `real-compiler-faults.md` 1.20. **Two parts stay open:**
- What `RDIV` leaves in A and D on an overflow: ND-06.014 page 3-46 sets Z and leaves A and D blank
  in its table (checked on the scan), the ND-110 manual ND-06.029 gives "-". The routine uses them in
  one case only, the first RDIV of the redo for -2147483648 / 1 and / -1. Ours keeps the low 16 bits
  of the quotient and the remainder; that gives the measured -2147483648 for both (KGA, KGD), but it
  is taken from those two measurements, not from the manual. To close: the microprogram of the
  ND-100 divide, or a probe that makes RDIV overflow with other values (only possible at run time,
  through `5IDV` of a compiled program, which runs on nd100x, an emulator).
- A divisor of -2147483648: the real compiler never finishes (KGF); ours gives the quotient, 0 or 1.
  PLANC-500 G (measured 2026-11-30 on nd500x, the emulator) gives the quotient and finishes: 7 / -2147483648 is 0, -2147483648 / -2147483648 is 1, -7 / -2147483648 is 0, 7 MOD -2147483648 is 7, all worked out while compiling (`W STZ`, `W SET1`, `W MOVE 7B`), 0 diagnostics, printed 0 1 0 7. Ours was not run on these four lines. Whether ours should copy the PLANC-100 F loop is the owner's decision; ours is not changed. `real-compiler-faults.md` 4.8.

The entry as it was:

**A written difference until 2026-11-29. Probe KGJ.**
PLANC-100 F works a division between constants out with its own copy of the library
routine `5IDV` (D22). For the dividend -2147483648 and a divisor of 32768 or more in
size that routine does not give the quotient: `(-2147483647 - 1) / 65536` is -1,
`/ 32768` -1, `/ (-32768)` -65536, `/ 65535` -1, `/ (-65536)` 1, and `(-2147483647 - 1)
MOD 65536` is -2147418112 (KGJ, measured). The manual gives a division its quotient (RM
6288), so ours gives -32768, -65536, 65536, -32768, 32768 and 0 (`fold100_div` in
`src/planc/fe/fold100.inc`) and the object can never match. **A divisor of -2147483648** makes
the real compiler never finish (probe KGF, on no list: the loop at 3331B of `5IDV`
does not end); ours gives the quotient, 0 or 1. The same routine runs in every compiled
program, where ours calls it like the real compiler does: there the results are the
real ones, wrong or not. Which pairs go wrong was read from the routine's code and
measured for the six lines of KGJ only. A divisor of 0 is no part of this entry: the
manual gives it no value, and ours gives what the routine gives (D22).

**Looked at again 2026-11-29 (still open).** Under the rule "copy the real compiler" ours should
give the routine's values, and the way to do it is to run the routine itself, word by word, not
to put the six wrong answers in a table. The code was read: `tests/nd100-golden/LH.PROG` is
byte-swapped, and `5IDV` stands at file word 3607B (the linked address plus 400B) to 3770B.
Entry: the dividend in A,D is kept at `,B -170`/`-167`, the divisor at `-172`/`-171`.
A divisor from -32768 to 32767 (3613-3627) goes to `RDIV ST` with the Z bit cleared first;
when Z is set behind it (the quotient did not fit) the division is made again in three steps
(3640-3702: the signs taken off, two `RDIV ST` on the halves, the sign put back with `BSKP ONE
SSK`). Every other divisor goes to the shift-and-subtract loop (3703-3770), which
`fold100_div_zero` already runs for a divisor of 0. So `-2147483648 / (-32768)` takes the FIRST
way (its result comes from the three-step redo), which the old text above did not say. **To
close:** write both ways in `fold100.inc` with 16-bit words as `fold100_div_zero` does,
including what `RDIV ST` leaves in A, D and Z on an overflow (from the ND-100 manual,
ND-06.014, not from an emulator), check them against KG1, KGA, KGD, KGH and KGJ, and move KGJ to
the list that must match.

### D26 - A division by a BYTES element whose dividend "can be had again": PLANC-100 F divides another number (FIXED 2026-11-29: ours copies it)

**Fixed 2026-11-29** under the rule "copy the real compiler": `pair_arith` in
`src/planc/be-nd100/emit100_pair.inc` loads the dividend again behind the `LBYT`, and a constant
dividend is widened with `SAD SHR 20` (ELA 716-717, `binary` in `emit100.c`). ELA is the real
object word for word and prints what the real program prints; it is in the list of `e2e_nd100`
that must match. `real-compiler-faults.md` 1.19. The entry as it was:

**A written difference, open for good. Probe ELA** (`open_object` of `e2e_nd100`; with
`E2E100_LOAD_ALL` our program is run and must print `tests/oracle100/ELA.manual`).
`70 =: x ; x / sb(i)` with `sb(i)` 67 prints 3 when compiled by PLANC-100 F, and 1 when
compiled by ours. The real code is `LDA I x ; SAD SHR 20 ; LDX I i ; LDT * ; LBYT ; COPY SA
DT ; LDA I x ; RDIV ST` (ELA 641-650): the divisor is a BYTES element, whose `LBYT` needs
A, and behind it the real compiler loads the left operand again - as it rightly does for
a relation or a subtraction - although `SAD SHR 20` had made A the high word of the
dividend. The division is then of `x * 65536 + x`. The same for a constant (`100 /
sb(i)` prints 33), for MOD (`x MOD sb(i - 1)` prints 70 for 70 MOD 66) and for a value
that already lies in a word of the stack element (`(x + 1) / sb(i + j)`: `LDA ,B t` behind
the `LBYT`, where the number printed happens to be the quotient). The manual gives a
division its quotient (RM 6288), so ours keeps the widened A in a word (`STA ,B t ; LBYT ;
COPY SA DT ; LDA ,B t`), the code PLANC-100 F itself writes when the dividend is a value
that was just worked out (`(x + 1) / sb(i)`, probe EL8). It is the family of D12: the
real compiler takes "A holds the operand" for true behind an instruction that changed A.
`docs/be-nd100/pair-patterns.md` section 8; `pair_arith` in
`src/planc/be-nd100/emit100_pair.inc`.

### D27 - ON ROUTINEERROR handlers on the ND-100 (closed)

**Closed 2026-10-13: built in `src/planc/be-nd100/emit100_on.inc`**, every sequence with its
listing lines in `docs/be-nd100/handler-patterns.md` section 1. Probes HN1, HN2, HN3,
HN4, HN5 and HN8 (`tests/oracle100`, made by `tools/oracle/probes100/genp10.py` and
`genp11.py`) are the real PLANC-100 F object and program file and stand on the `must`
list of `e2e_nd100`. What was measured before it was built, one thing per routine:
- the handler is code in line with a jump round it; its entry is `COPY SL DX ; STX ,B d ;
  STA ,B -173`, ENDON `JMP I ,B d`, and the word behind every call it is in force for is
  `JPL` to it - behind a routine, 5UTI4, 5UTBY, 5UTBO, 5IMU, 5IDV, 5IMOD and 5MON_P, but
  NOT behind 5MOVE, which keeps `JPL I (5ERET` (HN3);
- which handler is in force where goes by the text alone, and a call inside a LATER
  handler has the EARLIER one in force, as on the ND-500 (HN2; D29 below);
- nothing is known of any register behind the jump round a handler; at the entry A is
  known to hold ERRCODE (HN4);
- a handler's word is the first free single word of the stack element at its ON, among
  the words for waiting values - which is not always the word the front end numbers for
  it, so the back end gives every word the front end made its place itself (HN4, HN7,
  HN8; D35);
- a handler more than 128 words in front of its call is reached through a word with
  its address (HN5).
**Measured and not built, each refused:** a value that waits inside a handler (D32), ON
OVERFLOW and ON ASSERTFALSE (D31), RETURN and ERRETURN inside a handler (the front end
refuses both for every target; PLANC-100 F writes the ordinary calls of 5LEAV and 5ERET
and the `JMP I` behind them: probe HN6, `handler-patterns.md` 1.7).

### D28 - MONITOR_CALL on the ND-100 (closed; what is refused)

**Closed 2026-10-13: built in `src/planc/be-nd100/emit100_mon.inc`**
(`docs/be-nd100/handler-patterns.md` section 2). Probes MC1 and MC2 are the real PLANC-100
F object and program file and stand on the `must` list of `e2e_nd100`, loaded with the
Monitor Call Package in front of the runtime (`"MC1%MON-CALL-1B-A00"`: a program with
libraries of its own). It is the call of `5MON_P` with the address of every operand, the
number first: a constant or a value that is worked out through a word of the stack
element, a data-element of the module by its address word (16 and 32 bits), a parameter
or local by `COPY SB DA ; AAA d`, an element of a word array with a constant index by `LDA
* ; AAA index`, BYTES by the three words of its descriptor; under a handler the word
behind the call is `JPL` to it. A name is looked up in `(SYSTEM)MON-CALL-NAMES-A:DATA`;
without that file PLANC-100 F says `THE MON-CALL-NAMES FILE WAS NOT FOUND` at the line of
the first name, as ours does (measured on a pack copy without the file).
**Still refused, not measured:** a number that is no constant, a 32-bit constant or
value, a BYTES element, an element with an index that is no constant or of a 32-bit
array, a record, an imported data-element, a part of an array, a call inside an operand.

### D29 - A call that fails inside a second handler of a routine: measured on PLANC-100 F (closed)

**Closed 2026-10-13: measured on PLANC-100 F, the rule is the same, and it is on for
the ND-100 layout too.** Probe `tests/oracle100/HN2`: the call inside the first handler
of `first` is followed by `JPL I (5ERET` (listing 514-515), the call inside the second
handler of `second` by `JPL` to the first handler (563-564), and the program prints
20212 - both handlers ran. The branch for the ND-100 layout in `src/planc/fe/lower.c` (`N_ON`)
is gone. What the entry said while it was open:

**State:** switched OFF for the ND-100 layout; for the ND-500 and the host it is built.
**The rule:** inside a later ON ROUTINEERROR handler of a routine the EARLIER handler is
in force, so a call that leaves through its error exit there runs the first handler and
the routine goes on. Measured on PLANC-500 G in round eight of the ND-500 back end
(probe `tests/oracle/be/BE13` line 66: `CALL p; IF -K GO; CALL first handler`) and it is
what the manual says (RM 7549: a condition is caught only by code after the ON - ENDON
group, and of several handlers the nearest one before the place where it happens runs). **Where:** `src/planc/fe/lower.c`, `N_ON` - the
branch is taken for `data_layout != 100` only, so for the ND-100 no handler is in force
inside any handler body, as before round eight. **To be measured on PLANC-100 F:** a
routine with two handlers and a call that fails inside the second one (`BE13` is the
source to start from); handlers are not built for the ND-100 yet (D27), so nothing
compiles differently today - the rule must be settled when D27 is built.

### D30 - The constant 0 beside a value of one or two bytes: measured on PLANC-100 F, switched off is right (closed, round twelve)

**The rule (ND-500 and host, built):** an operation between a value of one or two bytes and the
constant 0 is done as a WORD - `h1 + 0 =: h1` is `H WCONV h1,W1; H1 =: h1`; measured on PLANC-500 G
in round eight of the ND-500 back end (probe `tests/oracle/be/NW03`, routine "zero"); it changes
results - `h1 + 0 + h2` with two INTEGER2 of 30000 is 60000 there, not -5536.
**On the ND-100 (probe `tests/oracle100/NW30`, the lines of NW03 plus `h1 + 0 + h2`, `h1 + h2` and
`0 + h1 + h2` with 30000 into an INTEGER4): PLANC-100 F prints -5536 three times.** Every simple value
is a word (INTEGER2 is 16 bits like INTEGER), so there is nothing to widen; the rule stays OFF for
`data_layout == 100` (`src/planc/fe/lower.c`, `binary`), and our object for the whole of NW30 (the
zero routine, the named constants) is the real object (`e2e_nd100`, `must`). Not measured on either
compiler: AND, XOR, `/` and MOD with 0.

### D31 - ON OVERFLOW on the ND-100: built for the measured forms; the rest is refused by name

**Built in round thirteen:** `ON ASSERTFALSE` and ASSERT with and without a handler (AS1,
AS2: `JPL handler`, `JPL I (5FATA`), RETURN and ERRETURN inside a ROUTINEERROR handler (HR1
to HR3). `ir_stmt.handler` of a handler's `IRS_SUB_ENTRY` tells the back end the kind: 1 an
ASSERTFALSE handler, 2 an OVERFLOW handler (`handler-patterns.md` section 1.8).

**Built 2026-10-19:** ON OVERFLOW. `ovf_after` / `ovf_test` (`emit100_on.inc`) write `BSKP ZRO
SSQ ; JPL handler` behind the instruction of an operator (`BSKP ONE SSZ` first behind a
division). 26 probes OV0 to OVQ, all the real object word for word, on the `must` list of
`e2e_nd100` (`docs/measurements/on-overflow-nd100-2026-10-19.md`).

**Still refused** (`an operator of this form under ON OVERFLOW (not measured)`): an operator whose
last instruction is not ADD, SUB, MPY, AAA, SHA of a product, `RDIV ST` (INTEGER) or `RADD ADC SL
DA` (INTEGER4 + and -): `u + u` (RADD SA DA), `v + 1` with v in T (COPY AD1), an operand in T or
X by another form, a division by a power of two, an INTEGER4 operator with a constant operand,
`++`, and an index that is worked out. Each needs a probe of the real compiler first.

### D13c - The slot of the product in `i * 70000 =: q(i)`: built (2026-10-21)

Arrays of records declared in a routine or the main program (LX3, LX5, LX5M, LXR1) and a
32-bit component of a record that is a local (LXC) were built on 2026-10-19
(`docs/measurements/record-inner-arrays-behind-addresses-nd100-2026-10-19.md` sections 5 and 6).
LX2P and LX2M (`i * 70000 =: q(i)`) are built since 2026-10-21 with 22 more probes `QS01` to
`QS32`, all the real object word for word: the pair that held the left operand of a 32-bit `*`,
`/` or `MOD` stays taken to the end of the statement (`docs/measurements/product-slot-nd100-2026-10-21.md`).
Still refused, by name: `ADDR` of an element of such an array, a whole element copy, two
dimensions, a record array that is a parameter. QS11, QS12 and QS29 (a 32-bit product stored
into an INTEGER or INTEGER2 element) and the product in an `IF`, an `OUTPUT` number and a call
argument (QS40 to QS50) are built since 2026-10-21, all the real object word for word (section
"Round two" of the measurement document). Not measured, so still refused or as it was: an INTEGER
element target whose index is worked out (needs A) behind a 32-bit product; a left operand that
is a sum or another call inside an argument that is not the first.

### D32 - A value that waits inside a handler: PLANC-100 F writes over the statement it cut into; ours refuses

**Measured, not built; refused** (`on_wait_check` in `src/planc/be-nd100/emit100_on.inc`: `a
value that has to wait in a word of the stack element inside a handler`). Probe
`tests/oracle100/HN7`, routine `share`, on no list of the gate. The body of a handler
takes the same words for waiting values as the statements round it: the handler's `(g +
3) - (h - 4)` keeps its values in -170 and -167, and so does `(g + 1) - mayfail(p)` behind
it. When the call fails while `g + 1` waits in -170 the handler writes `g + 3` over it,
and the probe prints 16 where 11 - (-3) is 14. The manual makes a handler a group of
statements that runs when a call fails (RM section 6.8); nothing there lets it change a
value another statement is working out, so this is a fault of the real compiler and
ours does not copy it. What it should be instead - words of the handler's own - is not
built; no handler of the chat sources needs a waiting value. If one is built it is a
written difference like D12, with the exact places stated.

### D33 - AND, OR, XOR between 16-bit values: built; what is refused

**Built 2026-10-13** in `src/planc/be-nd100/emit100_bits.inc` (`handler-patterns.md` section
3; probes WO1 and WO2 on the `must` list): the operand of AND and ORA in memory, a
constant always through a word of a list, XOR through T and `REXO ST DA`.
**Built 2026-10-18** (`docs/measurements/and-or-xor-2026-10-18.md`; WO3 and XO01 to XO72,
all the real object word for word): an array element or a BYTES element as an operand (the
"described first" order of `emit100_pair.inc` with AND / ORA, and XOR through T), XOR with a
worked-out right side beside a constant or a data-element, the right operand known to be
in A (`AND I a`, `LDT I a`), a call as a whole operand, and NOT of a 16-bit value (D20).
The `STT ,B t` that the real compiler writes behind an element in T used as an argument
or in a condition is built (`pair_t_wait`; `real-compiler-faults.md` 2.16). **Still refused:**
- a store inside an operand, and a call inside a bigger operand or beside an element
  (the order is not measured); **built 2026-12-09:** a call inside a bigger operand beside a
  constant or a data-element of the module - the operand with the call worked out into A, then
  `AND *`, `ORA I y`, `LDT * ; REXO ST DA` (probes CB1 to CB8 in `e2e_nd100`, the real object
  and program file; "(f(6) SHIFT -8) AND 377B" of the screen library). Still refused: a local
  or parameter as the other operand, a call inside both operands (not measured);
- a relation with an element on the right and a BYTES element as divisor probably wait in
  T the way an element XOR and a division by a word element do; not measured, ours
  writes no `STT` there;
- every word operator on 32-bit values is built (D20, `long_bitop`).

### D34 - A value stored into a whole BYTES on the ND-100: built for one shape

**Built 2026-10-13** (`src/planc/be-nd100/emit100_fill.inc`; the front end works a value that
is more than a constant or a data-element out into a word of its own for the ND-100
layout, `IRH_FILL_VALUE` in `src/planc/ir/ir.h`; `handler-patterns.md` section 4; probes FI1 to
FI4 on the `must` list). PLANC-100 F writes a loop in line over the indexes.
**Built 2026-10-18** (`docs/measurements/for32-write-bytes-2026-10-18.md`; XB01 to XB24, all
the real object): a lowest index other than 0 (the counter starts with `SAA lo`), a
highest index above 127 (`LDT *`), a constant outside -128 to 127 (`LDA *`; 0 is written
after the base), a 32-bit value (its low word first; a worked-out one first into a pair of
its own). **Built 2026-10-19** (XB04, XB40 to XB56, the real object): a BYTES declared in a
routine or in the main program, also OUTPUT of one as a text (`LDT ,B word` in place of
`LDT *`). **Refused:** a BYTES parameter (the real compiler says `ILLEGAL DATA TYPE "S"`,
XB03: ours refuses by name in the front end), a constant beyond 16 bits. **Not understood:** the loop takes two
words while it lasts, the counter and one behind it that no instruction names (the count
word is 2 for a program whose only such statement is `72 =: one`, probe FI2); ours takes
and gives back the same two so that the count word is the real one.

### D35 - A word the front end made behind a pair or a descriptor that waited: refused

PLANC-100 F takes the word of a handler, the limit of a FOR and the value of a store into
BYTES from the same list as the words for waiting values: the first free SINGLE word, or
a new one behind all (probes HN4, HN7, HN8; `on_take` in `emit100_on.inc`). **Measured
2026-10-18:** a free PAIR in front of the first free single word does not change that: the
single word is a new one behind the pair, `(a4 + b4) - c4 =: c4` followed by a FOR whose
limit is worked out (XB30 to XB33, the real object word for word); a hidden word of TWO
words (the pair the front end makes for a 32-bit value stored into a whole BYTES, XB21)
takes the first free pair or a new pair behind all (`on_take`, built; the case with a free
single word in front of a free pair was not measured). **Not measured, refused or
guessed:** a hidden pair for anything but that store (a 32-bit FOR limit that is worked
out is refused by the front end); a word of the frame the front end makes and puts on no
list (`frame_alloc` without `note_hidden` in `src/planc/fe/lower.c`) behind a listed one has no
place: its first use is refused.

### D36 - Which word of 5LEAV an early RETURN takes when two are in reach (closed, round nine)

**Closed 2026-10-13: the chat server is the real PLANC-100 F object word for word (44201
words) and its program file, loaded by the real BRF-LINKER with `CHATLIB` and the
libraries of `CHATSV:MODE`, is the real one (`CHATSV.PROG`, md5
041d50be7f2e72b3fa5520e674c35abb); probe PQ2 and the server stand on the `must` list of
`e2e_nd100`.** The cause of the first difference was NOT the skip in front of a list but how
a distance is counted: the real compiler decides which lists exist and where they stand in
the code BEFORE comparisons with 0 and jump words are made short, and decides who reaches
a word in the code AS IT IS WRITTEN. Eleven things were found while the object was read in
order (each a rule block in the code, with its evidence):
1. **The last list of a routine holds the word of a call that reaches it in the written
   addresses** (`pool_write`, P8 in `emit100_regs.inc`): the early `hdev(t) RETURN` of
   `histOpen` is 126 words from the last list as written, 128 in the first count. Words
   already known to be taken away (the skip of a jump on A that turned out short, a word of
   a jump that turned out short) are counted gone: `pool_note_removed`, `pool_compact`.
2. **Whether a CALL needs a word of its own is settled when the list is written**, with
   those distances: a call that reaches an older word of the same routine needs none
   (`item.older`, aimed by `pool_aim` as for a data-element). Before, it was settled at the
   call, in the first count (`JPL I (5ERET` 126 words behind its word as written: real
   object at 32037; `JPL I` 127 behind: 40162). The address of a data-element keeps the
   first count (DB3 needs it).
3. **Two jumps to one label share one word while it is on the list** (P4a; real object at
   42634 and 42637): `JMP I` and `JMP I` through ONE word. The word is taken away only when
   every jump that has it turned out short.
4. **COPY SX DA leaves A known to hold the data-element it loaded** (real object 23213).
5. **STZ ,X I keeps A, as STA ,X I does** (real object 23357).
6. **`JPL I (5LEAV` and `(5QUIT` leave what X holds as it was**, as they leave A
   (`rec_leave_call`; real object 26313).
7. **A label behind a jump that is always taken has what X held at the jumps that lead to
   it**, also when X was loaded again, with the same index, after the first of those jumps
   was written (`rec_scan` in `emit100_rec.inc`, with every load of X kept in `em->xl`;
   real object 33235). It is the finding of PLANC-500 G ("a label right behind an
   unconditional jump takes the record whole") on the ND-100.
8. **A constant the source NAMES has one word of a list for all its uses**; a number a word
   of its own every time (probes CP2 and CP1; `named_word`; the real server compares
   `returnStatus = XMXENTM` five times through one word).
9. `4 + w` with w worked out is `AAA 4` (a small constant on the left), not `ADD` through a
   word.
10. `MAXINDEX(buf,1) - 3` etc. are worked out by PLANC-100 F too (see D37).
11. `brfdump` stopped printing in the middle of a big object (a fixed 64 KB buffer for the
    unit, and a fixed line for a group of many words: a 12968-word `LNF` of the chat user
    interface was cut at 4678 words). Both are growing buffers now; the helper scripts of
    the earlier rounds (`lst.py`, `imgcmp.py`) read `brfdump` and are right again.
Not measured, so not widened: the end-of-routine rule is measured for calls; whether the
first-count rule for the address of a data-element has a corner like it is not known
(D38).

### D37 - CHATMON and CHATTST (closed, round nine)

**Closed 2026-10-13: both are the real object word for word (CHATMON 10317 words, CHATTST
21723) and their program files are the real ones** (header and every word up to the upper
address; `must` list of `e2e_nd100`, loaded and not started). What was found:
- **A call as the whole LEFT operand against an element of a BYTES parameter goes by the
  rule of `emit100_pair.inc`**: the right operand is described first, A is saved in a word
  only in front of the `LBYT` (`upper(lineBuf(ti)) >< word(ki)`: `LDX ,B ; LDT ,B ; STA ,B ;
  LBYT`; probe CE1). Only a call that is the whole left operand, only `><` and `=`
  measured.
- **`MAXINDEX(buf,1) - 3` of an array of the module is a constant** for PLANC-100 F, as for
  PLANC-500 G (probe FM1; `fold_measured` in `src/planc/fe/lower.c` no longer leaves the ND-100
  out).
- **The two labels of a relation as a value are joined like the label of an IF**: what X
  holds on both ways is known behind them (`checkB('...', a = b, TRUE)`: no second `LDX ,B
  -176`).
- **The out-value of a call that was saved in a word because FREES had to be restored
  waits in that word**: no load back and store again, and a right operand that is such a
  call is taken from its word (`LDA t1 ; LDT t2 ; SKP`) - `call_routine` with `used == 2`;
  probe CC1. After the restore A holds FREES: the next `frees_add` makes no load.

### D38 - Round nine: what was built from the chat programs and measured with one program only

Each of these is built because a real chat object needs it and written with its evidence;
the probes named settle the first three, the others have only the chat object as evidence
and say so in their rule block:
- **Named constants** (D36 item 8; CP1, CP2): LDA, LDT and ADD of a named constant take its
  one word. T and A are known to hold a named constant behind `SAT` / `SAA` / `LDT` of it
  (`named_tvar`): the second compare has no `LDT`, a later load is `COPY ST DA`, `x - k` is
  `RSUB ST DA` (CHATUI at 31647, 31756, 31776, 32433). Measured in round ten (DK1, DK2, DK3, all the real object): a named
  constant as an index into X, a start value, a store and a monitor call operand, and
  AND / OR with a named constant on the left of a 32-bit value need nothing more.
- **AND, OR, XOR between 32-bit values** (D20; LW1, LW2).
- **An empty text as an argument** has the bounds 0 and -1 (ET1; MAXINDEX('') is -1).
- A call as the left operand of a relation: `=` and `><` with a BYTES element on the right
  only (CE1; CHATMON). **Round twelve (2026-10-12): measured with the other operators.** EG1 to
  EG8 (`IF wnt(k) < bs(i)`, `= p(i)`, `>= bs(i)`, `wnt(k) - p(i)`, `- bs(i)`, `/ p(i + 1)`, `+ p(i)`,
  `* bs(i)`) are the real object as ours writes it, with no change of the code; the probes stay
  as evidence in `tests/oracle100` (not on the gate).
- **Round twelve, the distance of the ADDRESS of a data-element (EH00 to EH29):** `a + 1 =: b`, three
  `IF c = 0` (two words each in the first count), T words of filler and `a + 1 =: b` again, T = 226
  to 255. Ours is the real object at all 30; the scan was NOT shown to cross the edge (the last
  `LDA I a` reads `* - 174` or `* - 177` in the real objects of EH05 to EH29 and the lists in front
  of it are the same), so this point is open: it wants a family in which the use moves one word at
  a time across 127 and 128 with the word known to be in the first list (like EA, EK).
- `COPY SA DD` changes D alone: X is kept over it (CHATUI at 32600).
- The rule that a call needing a word is counted in the written addresses was measured
  where the call is the last in the routine (PQ2) and in the middle of the chat server.
  Round ten (2026-10-12): the probes DH56 / DH57 put a call exactly 127 and 128 words in
  front of its word with statements of two words each, DI18 / DI19 with comparisons with 0,
  which the first count takes as two words and the written addresses as fewer. The real
  object gets one list more at DH57 and at DI19; ours is the real object on both sides of
  both. This point is closed.

### D13 (round ten): arrays declared in a routine - closed

Built and measured in round ten, see D13 above and `docs/be-nd100/data-patterns.md` 2.6 and
2.15. CHATCTST (twelve BYTES in the main program, as arguments, and `'text' =: bytes`) is the
real object word for word. CHAT compiles now; its five places that differ are D42. What is
left of this entry: the refused forms named in D13 above.

### D39 - The end of a FOR behind a store through the pointer word of an array in a routine (closed)

Closed in round eleven. The real compiler never forgets the CONTROL VARIABLE OF A FOR over a
store through X into an element of an array of the routine (`STA ,X I ,B q`), where any
other variable is loaded again: the property of the variable for the whole module, found by
the probes DQ1 to DQ14 (the loop around the store, an outer one, one that has ended, one
LATER in the routine, one of another routine in front of or behind it). So the step of "FOR i
IN 0:n DO i =: q(0) ENDFOR" is `COPY SA DX` (LVT), and behind the end of a FOR the control
variable is loaded again (DQ13, DQ14). LVU, the same loop with module arrays, differed in the
frame by one word for a second reason: "p(1) + (p(2) * q(3) + inc1(p(3))) + s" works the value
with the call out FIRST and adds the element last. `ctl_var` and `loop_step`
(`emit100_regs.inc`, `emit100_routines.inc`), `pair_wanted` (`emit100_pair.inc`);
`docs/be-nd100/byte-rules.md` 6.6, 6.7. DQ1 to DQ14, LVT, LVU, LVV are probes of the gate. What
was not measured is D43.

### D40 - OUTPUT of a part of BYTES with a variable index (closed)

Closed in round eleven: `OUTPUT(1,'A1',lineb(k:k))` (probe LA1, the chat client's `putNum`) is made
as the part of an array as an argument (`emit100_part.inc`) and written at X + 10B; the object
and the program file are the real ones (`docs/be-nd100/byte-rules.md` 6.8). LA1 is a probe of
the gate. Not measured: a part with two different bounds (`b(k:k + 1)`), and a part of a BYTES
parameter as the text of OUTPUT.

### D41 - CASE on the ND-100: built for the measured kinds, refused for the rest

PLANC-100 F writes a CASE as one jump through a table (`docs/be-nd100/case-patterns.md`;
probes CSA to CSF are the real object and program file). Built: a selector that is a range or
an enumeration and a place of one word, with an ELSE group. **Round twelve (2026-10-12):**
a CASE on an ENUMERATION with a group for every value and no ELSE (the real compiler accepts it),
for a parameter or local (ES2) and for a data-element of the module (ES1: `COPY SA DX` when A holds
it, else `LDX I`): the real object. Behind it A is known when every group left the same thing
in it (ES2: `r RETURN` is `JPL I (5LEAV` with no load), because nothing jumps to the ELSE label
(`emit100_case.inc`, `lower.c` `lower_case`). **Round fourteen (2026-10-19, E11):** a selector
that is worked out - a record component, an array element, the value of a call, a value behind
a pointer - for a range and for an enumeration: the value is stored into a new word of the
frame that is never given back, and the jump follows with it in A (probes CW1 to CW5, CW8,
CW9, CWA to CWD, the real object and program;
`docs/be-nd100/case-patterns.md` section 4). **Round fifteen (2026-10-21, E11):** a selector of type INTEGER - a plain
INTEGER or INTEGER2, a component, an element, a call, any expression of them (`k + 1`, `n MOD 4`,
`k - 1`, `- k`) - and a constant selector: the real compiler warns `OUT OF RANGE` (not for a
constant from 128 to 255) and WRITES the object, which runs; the oracle script only stops after
a warning, so the objects were loaded from the BRF. A compare with 255, a table of 256 words,
signed (`GRE` and `JAN`) or by magnitude (`MGRE`) by what is in the expression
(probes CW6, CW7, CX1 to CX9, CY1 to CYT, CZ1 to CZM, CU1 to CUF, CV1 to CV8, ES3;
`docs/be-nd100/case-patterns.md` sections 5 and 6; `docs/measurements/case-integer-nd100-2026-10-21.md`;
`docs/real-compiler-faults.md` 2.37). **Built 2026-11-29:** `k - 0` (CZ1, the real object: no subtraction is written and the
selector keeps the sign rule of `k`, so a range from 0 compares by magnitude; a `- 0` beside another
operand was not measured). **Still open, refused by name:** `ABS`, `SHIFT`, `XOR`, `**` or a `BYTE`, `INTEGER1`,
`INTEGER4` inside the selector; a range type from 2 up or above 255 as a plain selector; a
range of values (`INCASE 250:300`) that goes outside 0 to 255 in a CASE of this kind; a
constant selector of an enumeration. A CASE with no ELSE and an INTEGER selector is an error of
the real compiler (254 times `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS`, CX3),
no object. Refused with a message that names this entry: a CASE over a range without ELSE (the
real compiler asks for ELSE or all values, BE09), 32-bit selectors, values outside the type of a
range. Before round ten the ND-100
back end wrote a chain of compares for a CASE: correct code, never the real bytes; no probe had one.

### D42 - CHAT, the chat client: five places differed (closed)

Closed in round eleven. CHAT is the real PLANC-100 F object (25 968 words), and loaded with
CHATARR and CHATLIB by the real BRF-LINKER it is the real `CHAT:PROG` (md5 5819a6d0..., 108 544
bytes; the gate probe `CHAT+CHATARR+CHATLIB%...%norun`). The causes, each found by reading the
real object in order (`docs/be-nd100/byte-rules.md` section 6):
1. a jump to a label whose word was written in an EARLIER list uses that word while it is in
   reach (the nine INCASE groups of `showStatus`; 6.1);
2. a relation with the right side in A and an element on the left: `COPY SA DT` first, and
   `LDA ,X I` keeps T (6.3);
3. X holds an index behind a label that only the jump from the load reaches, with a loop and
   another load of X in between (6.4);
4. an index that waits in X is saved before the way into X of the next index is chosen (6.5);
5. the list words that stood one place off behind the first place; and the calls of the
   handler in the main program (62241 to 62432) chose their words by a rule of their own, where
   the real compiler uses the rule of a call (6.2).
Edges not measured: D43.

### D43 - Round eleven: edges of the new rules that no probe has reached (round twelve: measured; what is left is listed)

Each rule below was built from one real object (`CHAT`) or the probes named; the edge is written
in the head comment of its code as LIMIT. Round twelve (ND-100 worker, 2026-10-12) ran one family
of probes on PLANC-100 F for each (`tools/oracle/probes100/genp13.py`, 189 probes; the real
objects of the edges are in `tests/nd100-golden` and on the `must_object` list of `e2e_nd100`),
and each result is a section of `docs/be-nd100/byte-rules.md` 7. Closed, in the numbering of the
old list:
1. P4b, the reach: 127 words, counted in the first addresses (EA00 to EA19, EB00 to EB27); the
   jump that uses the older word still puts a word of its own on the list, which counts for where
   the list stands and is not written (a "ghost"). Built (`emit100_regs.inc`, entry flag
   `ghost`). byte-rules 7.1.
2. The word of a far jump back (the call of a handler): the reach is 127 words back (EK00 to
   EK100, EO1 to EO4: `JPL I * - 177` at 127, a new word at 128), ours was the real object at all
   105 values with no change of the code. byte-rules 7.6.
3. `ctl_var`: `STA ,X 6` (EC1), `STZ ,X I ,B` (EC2) and the end of a loop behind a plain store
   (EC3, EC4) behave as for any variable except the one measured case, an IMPORTed control
   variable (EC6, EC7) is the same as a variable of the module, and X is loaded again behind
   the end of a loop (EC5). All the real objects are the ones ours already wrote.
4. The step of a FOR with A known in another way (EC3, EC4): the same.
5. `pair_wanted` with a call in the right operand: every operator and the relations with a word
   element on the left (ED1 to ED5) and with a BYTES element (ED6 to EDA): built, one rule for
   all (`emit100_pair.inc`). byte-rules 7.2.
6. OUTPUT of a part with two bounds and of a part of a BYTES parameter (EE1 to EE5): the real
   objects are the ones ours wrote.
7. A relation with the right side in A and a BYTES element on the left (EF1 to EF3, EF6, EF7)
   and a word element with an index "data-element plus a constant" (EF4): built
   (`rel_left_elem`, `emit100_data.inc`); a BYTES element of the routine (EF5) goes as before.
**2026-12-11 update, the three array forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
**2026-12-11 update, five more forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 7):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
- ABS of a literal 0 or above is the literal itself (RM64; `lower.c` `abs_real_const_100`);
- a literal as the base of `**` with a data-element as the exponent (RM65; `pow_lit_base`);
- a constant-index element beside a worked-out one under `* - /` and in an array of the module (RQ11,
  RQ12; `real_const_and_worked`, also from `real_ordered`);
- an operation with a `**` as the left operand of another (RP12 `(h ** 2 + h) * h`; `wide_part`);
- OUTPUT of `h ** 2` (RP13; `statement_output_real`).
- `**` beside a data-element in each of the six relations, on either side (RP14 to RP20: both sides to the
  four-word form, 5DCMP, the test on A as for a comparison with 0; `real_pow_relation`);
- an operation with a `**` as the right operand of another (RP21 `h * (h ** 2 + h)`, a data-element on the
  left; `wide_part`).
- a REAL array of two dimensions declared in a routine (RQ09 `lm(0:2,0:3)`, RQ14 `lm(1:3,1:4)`): the frame
  word of RQ04, the elements as those of the module's (RQ03) with `,B -172` for the address word (`lower.c`
  `lower_local`; `emit100_real.inc` `real_is_elem`);
- a REAL array of two dimensions as a parameter (RQ10, RQ13, RQ15, RQ16): six words, address for (0,0),
  lowest and highest first index, length of a row, lowest and highest second index; an index is `LDA ,B
  -167` (the length) times the first index, plus the second (`lower.c` `array2_param_element`,
  `lay_out_parameters`, `desc_array_index`, `real2_index_ok_100`; `emit100_data.inc` `desc2_arg`;
  `emit100_routines.inc` the argument check; `emit100_real.inc` `real_store_elem` for a literal stored).
Still refused, not measured, for the parameter: an index that is not a constant 0 to 3 or a 16-bit INTEGER
of the module; MININDEX / MAXINDEX of it; a REAL array of two dimensions declared in a routine, imported, or
a parameter passed on as the argument; a bound or a length beyond -128 to 127; an INTEGER or BYTES array of
two dimensions as a parameter on the ND-100. Still refused, not measured: `**` in a relation beside anything but a data-element, or two `**`; an
operation with such an operation on the right and anything but a data-element on the left; a constant-index and a worked-out element of two arrays or of two dimensions; OUTPUT of a
`**` with another base or exponent; `**` of a literal with exponent 0, a local or a worked-out exponent.

**2026-12-11 update, the three array forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
- a REAL array of two dimensions of the module (RQ03 `rm(0:2,0:3)`, RQ08 `rm(1:3,0:2)`): the index as for an
  INTEGER element (`LDA I i ; SHA 2 ; ADD I j`), then `MPY * 3`; two constants are worked out (`SAX 22`)
  (`emit100_real.inc` `real_is_elem`, `real_two_dims_const`, `real_elem_prep`);
- a REAL array declared in a routine (RQ04 `la(0:3)`, RQ06 `la(1:4)`): one frame word for the address of index
  0, three words to an element (`lower.c` `lower_local`); its elements as those of a parameter;
- a REAL array as a parameter with an index that is worked out (RQ05, RQ07), and an element with a constant
  index `+` one with a worked-out index (`v(1) + v(n)`: the worked-out index first; `real_const_and_worked`).
Refused by name, not measured: a REAL array of two dimensions in a routine or as a parameter; `*` (or any
operation but `+`) of a constant-index element and a worked-out one, and the same `+` in an array of the module.
Before: the three probes were refused by our compiler ("a store into this kind of REAL place", "this kind of
data-element declared inside a routine", "a call or a store inside a REAL expression").

**2026-12-11 update (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):** built, all on the
`must` list of `e2e_nd100`, the real object and program file byte for byte:
- `+ - /` beside a `**` and two `**` as the whole value stored (RP08, RP09, RP10, RP11): the four-word
  form of RP06 with 5DADD, 5DSUB, 5DDIV (`emit100_real.inc` `real_wide_op`, which replaces `real_wide_mul`).
- ABS of a negative literal is folded, bit 15 of word 0 cleared (RM62; `lower.c` `abs_real_const_100`).
- A literal as the base of `**` with a constant exponent other than 0 (RM63): not folded; its four words go
  from the list into a slot with two LDD, then 5DXI (`emit100_real.inc` `pow_lit_base`).
Measured, not built (refused by name, probes kept without a list entry): a REAL array of two dimensions
(RQ03, `REAL ARRAY ARRAY`), local to a routine (RQ04), as a parameter (RQ05); their real code is in section 6 (built since: the update above).
Still refused, not measured: a `**` deeper in an expression; `**` of a literal with another exponent; ABS of
a literal that is 0 or above; a fold beyond the exponent range; a division by a zero literal; `++`/`--`.

- a REAL array of two dimensions of the module (RQ03 `rm(0:2,0:3)`, RQ08 `rm(1:3,0:2)`): the index as for an
  INTEGER element (`LDA I i ; SHA 2 ; ADD I j`), then `MPY * 3`; two constants are worked out (`SAX 22`)
  (`emit100_real.inc` `real_is_elem`, `real_two_dims_const`, `real_elem_prep`);
- a REAL array declared in a routine (RQ04 `la(0:3)`, RQ06 `la(1:4)`): one frame word for the address of index
  0, three words to an element (`lower.c` `lower_local`); its elements as those of a parameter;
- a REAL array as a parameter with an index that is worked out (RQ05, RQ07), and an element with a constant
  index `+` one with a worked-out index (`v(1) + v(n)`: the worked-out index first; `real_const_and_worked`).
Refused by name, not measured: a REAL array of two dimensions in a routine or as a parameter; `*` (or any
operation but `+`) of a constant-index element and a worked-out one, and the same `+` in an array of the module.
Before: the three probes were refused by our compiler ("a store into this kind of REAL place", "this kind of
data-element declared inside a routine", "a call or a store inside a REAL expression").

**2026-12-11 update (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):** built, all on the
`must` list of `e2e_nd100`, the real object and program file byte for byte:
- `+ - /` beside a `**` and two `**` as the whole value stored (RP08, RP09, RP10, RP11): the four-word
  form of RP06 with 5DADD, 5DSUB, 5DDIV (`emit100_real.inc` `real_wide_op`, which replaces `real_wide_mul`).
- ABS of a negative literal is folded, bit 15 of word 0 cleared (RM62; `lower.c` `abs_real_const_100`).
- A literal as the base of `**` with a constant exponent other than 0 (RM63): not folded; its four words go
  from the list into a slot with two LDD, then 5DXI (`emit100_real.inc` `pow_lit_base`).
Measured, not built (refused by name, probes kept without a list entry): a REAL array of two dimensions
(RQ03, `REAL ARRAY ARRAY`), local to a routine (RQ04), as a parameter (RQ05); their real code is in section 6 (built since: the update above).
Still refused, not measured: a `**` deeper in an expression; `**` of a literal with another exponent; ABS of
a literal that is 0 or above; a fold beyond the exponent range; a division by a zero literal; `++`/`--`.

   byte-rules 7.3.
**Measured 2026-10-19 (E13, `docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md`
section 4), all the real object:** (a) a third jump to one label whose oldest word is out of reach
(EP00 to EP19, `tools/oracle/probes100/genp16.py`); (b) the far jump back of a handler call with
two comparisons with 0 between the calls (EM00 to EM11); (d) a pair or a word stored through X
beside a control variable and T behind the end of a loop (EQ01 to EQ12; the 32-bit control
variable is built, XF and XG probes). Not shown for (a) and (b): that the edge of the reach
lies inside the range tried (the objects are equal over all of it). **Named, not measured:**
(c) a plain loop jump back that is too long when an earlier far jump back to the same label
exists: no source construct makes both.

### D44 - The value of a call through a routine pointer: PLANC-100 F writes wrong code; ours refuses

**2026-12-23 update, copied (real-compiler-faults.md 1.21):** measured again with new probes
tests/oracle100 NV01 to NV08. F's rule, the same in every measured store: the statement is worked
out with the argument in place of the call, constants folded (`IND(fp)(3) * 5 =: g` is `SAA 17 ;
STA I g`), then `LDX ,B -176 ; STA ,X 6 ; LDX ptr ; JPL ,X 0 ; JPL I (5ERET` with what the store
left in A. Ours copies that (lower.c `ptr_value_store100`, ir.h `arg_in_a`) for one value parameter
of one word, an out-value of one word and a one-word place, the call alone or the left operand of
one operator: NP2, NP4, NP5, NP7, NQ8, NV01, NV02, NV08 equal to F's object and program file. As
the whole argument of a call or the number of OUTPUT F's value is right and ours writes the
ordinary call (`call_prelim`, `ptr_arg`): NP6, NV04, NV05, T1204 equal. All twelve on the `must`
list of e2e_nd100. **Still open:** two parameters as a stored value (NV07: right in F, `IND(fq)(3,
4) =: g` prints 7; one probe, refused); a stored 0 (STZ leaves A: not measured); every other place
(a condition: F's ILLEGAL DATA TYPE, NV03; the right operand: F's warning, NV06; deeper in an
expression, an in-value: not measured).

Probes NP2, NP4, NP5, NP7 (`tests/oracle100`, round thirteen). With `fp` a pointer to `ROUTINE
VOID,INTEGER (INTEGER)` that doubles: `IND(fp)(21) =: g` prints 21 (the manual: 42),
`IND(fp)(21) + 1 =: g` prints 22 (43), `IND(fp)(h) =: g` with h = 4 prints 4 (8), and
`IND(q)(3) + 1 =: g` in a routine prints 4 (7). The real code is `SAA 26 ; STA I g ; LDX ,B
-176 ; STA ,X 6 ; LDX I fp ; JPL ,X 0 ; JPL I (5ERET`: the statement is worked out with the
ARGUMENT in place of the call, and the call is made behind it with whatever A holds, its
value thrown away. A pointer call that is an argument of another call is right (NP6 prints
10). Ours refuses the value of a pointer call by this name (`call_routine`); the pointer
call as a statement (NP1, NP3, NP8) is the real object. To follow the manual would write
code that no probe has: it is not built. **Named 2026-10-19 (E13), not built:** to copy
the real code the whole statement is rewritten (the call moves behind it and its argument
is whatever the statement left in A), and only these four statements were measured; a pointer
call in a condition, in an index or with an in-value has no probe. It stays refused by name
in `call_routine`. To close it: probe those shapes first.

### D45 - REAL on the ND-100: first slice built; what is refused, and two doubts about the library

**2026-12-24 update, the REAL rows of the gap page (gap page, moves of 2026-12-24 third round):** a literal is now
worked out as PLANC-100 F does it, step by step in the four-word form (`realnum100.c` `lit_wide`; real-compiler-faults.md
1.39). That covers the ends of the range (RK03, RK04: net exponent below -76 gives zero, a value from 2^255 up has its
exponent field wrapped), digits of more than 55 bits (RM11: cut), and powers of ten above 10^23 (RM44, RM42 and its
folds). RK03, RK04, RK06 to RK09, RW01 to RW07, RM11, RM42 and RM44 are equal to F's objects and on the `must` list.
Still refused by name, not measured: a fold, a REAL8 start value or a REAL8 use of a literal from 2^255 up; a written
exponent beyond 76 (F prints EXPONENT IS TOO LARGE).

**2026-12-13 update, three more forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 11):**
OUTPUT of a `**` with the exponent 0, a literal base (RP36) and a data-element (RP37): `COPY SA DX ; STZ
,X 6` after the move of FREES, not folded; OUTPUT of `dbl(1.5) ** 2`, a call as the whole base (RP38).
All on the must list of `e2e_nd100`, equal byte for byte. Still refused: a call inside a worked-out base
or in the exponent.

**2026-12-12 update, ten more forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 9):** built or
proved, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte: OUTPUT of
`h ** k` with k a local (RP26), of `2.0 ** n` (RP27, no 5RCVD, FREES moved first), of `h ** (n + 1)` (RP28;
`statement_output_real`); a `**` in a relation with a constant-index element (RP29) or a sum (RP30) on its
right (`real_pow_relation`); a `**` on the right of an operation with an element or a sum on the left (RP31,
RP32, already equal); a REAL ARRAY ARRAY parameter with second index 4 or 5 (RQ20), value parameters as
indexes (RQ21, already equal), n + 1 and n - 1 as indexes (RQ22; `lower.c` `real2_index_ok_100`).

**2026-12-11 update, ten more forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 8):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
- a literal beside a `**` in a relation, on either side (RP22: the literal's four words copied with two LDD
  where its address is wanted, `lit_to_slot`); a `**` on both sides (RP23; `real_pow_relation`);
- OUTPUT of `h ** n` (RP24) and of `(h + 1.0) ** 2` (RP25; `statement_output_real`);
- `**` of a literal with the exponent 0 (RM66, `STZ ,X 6`, not folded), a local (RM67) and `n + 1` (RM68;
  `pow_lit_base`);
- MININDEX / MAXINDEX of a REAL ARRAY ARRAY parameter, both dimensions (RQ17; `lower.c` `index_bound`);
- a 16-bit INTEGER local as an index of that parameter (RQ18; `real2_index_ok_100`);
- a constant-index element beside a worked-out one of two arrays of the module (RQ19;
  `real_const_and_worked`).
Still refused, not measured: for the parameter an index that is not a constant 0 to 3 or a 16-bit INTEGER of
the module or the routine; a REAL array of two dimensions declared in a routine, imported, or a parameter
passed on as the argument; a bound or a length beyond -128 to 127; an INTEGER or BYTES array of two dimensions
as a parameter on the ND-100. `**` in a relation beside anything but a data-element, a literal or a `**`; an
operation with a `**` operation on the right and anything but a data-element on the left; a constant-index
and a worked-out element of two arrays not both of the module, or of two dimensions; OUTPUT of a `**` with a
literal base, a call in the base or another exponent; `**` of a literal inside a product with the exponent 0.
(2026-12-13: OUTPUT of a `**` with a literal base and as exponent a local, n + 1 or a constant above 0 built,
RP33-RP35, fold measurement section 10; the exponent 0 in OUTPUT and a call in the base stay refused.)

**2026-12-11 update, five more forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 7):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
- ABS of a literal 0 or above is the literal itself (RM64; `lower.c` `abs_real_const_100`);
- a literal as the base of `**` with a data-element as the exponent (RM65; `pow_lit_base`);
- a constant-index element beside a worked-out one under `* - /` and in an array of the module (RQ11,
  RQ12; `real_const_and_worked`, also from `real_ordered`);
- an operation with a `**` as the left operand of another (RP12 `(h ** 2 + h) * h`; `wide_part`);
- OUTPUT of `h ** 2` (RP13; `statement_output_real`).
- `**` beside a data-element in each of the six relations, on either side (RP14 to RP20: both sides to the
  four-word form, 5DCMP, the test on A as for a comparison with 0; `real_pow_relation`);
- an operation with a `**` as the right operand of another (RP21 `h * (h ** 2 + h)`, a data-element on the
  left; `wide_part`).
- a REAL array of two dimensions declared in a routine (RQ09 `lm(0:2,0:3)`, RQ14 `lm(1:3,1:4)`): the frame
  word of RQ04, the elements as those of the module's (RQ03) with `,B -172` for the address word (`lower.c`
  `lower_local`; `emit100_real.inc` `real_is_elem`);
- a REAL array of two dimensions as a parameter (RQ10, RQ13, RQ15, RQ16): six words, address for (0,0),
  lowest and highest first index, length of a row, lowest and highest second index; an index is `LDA ,B
  -167` (the length) times the first index, plus the second (`lower.c` `array2_param_element`,
  `lay_out_parameters`, `desc_array_index`, `real2_index_ok_100`; `emit100_data.inc` `desc2_arg`;
  `emit100_routines.inc` the argument check; `emit100_real.inc` `real_store_elem` for a literal stored).
Still refused, not measured, for the parameter: an index that is not a constant 0 to 3 or a 16-bit INTEGER
of the module; MININDEX / MAXINDEX of it; a REAL array of two dimensions declared in a routine, imported, or
a parameter passed on as the argument; a bound or a length beyond -128 to 127; an INTEGER or BYTES array of
two dimensions as a parameter on the ND-100. Still refused, not measured: `**` in a relation beside anything but a data-element, or two `**`; an
operation with such an operation on the right and anything but a data-element on the left; a constant-index and a worked-out element of two arrays or of two dimensions; OUTPUT of a
`**` with another base or exponent; `**` of a literal with exponent 0, a local or a worked-out exponent.

**2026-12-11 update, the three array forms (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):**
built, all on the `must` list of `e2e_nd100`, the real object and program file byte for byte:
- a REAL array of two dimensions of the module (RQ03 `rm(0:2,0:3)`, RQ08 `rm(1:3,0:2)`): the index as for an
  INTEGER element (`LDA I i ; SHA 2 ; ADD I j`), then `MPY * 3`; two constants are worked out (`SAX 22`)
  (`emit100_real.inc` `real_is_elem`, `real_two_dims_const`, `real_elem_prep`);
- a REAL array declared in a routine (RQ04 `la(0:3)`, RQ06 `la(1:4)`): one frame word for the address of index
  0, three words to an element (`lower.c` `lower_local`); its elements as those of a parameter;
- a REAL array as a parameter with an index that is worked out (RQ05, RQ07), and an element with a constant
  index `+` one with a worked-out index (`v(1) + v(n)`: the worked-out index first; `real_const_and_worked`).
Refused by name, not measured: a REAL array of two dimensions in a routine or as a parameter; `*` (or any
operation but `+`) of a constant-index element and a worked-out one, and the same `+` in an array of the module.
Before: the three probes were refused by our compiler ("a store into this kind of REAL place", "this kind of
data-element declared inside a routine", "a call or a store inside a REAL expression").

**2026-12-11 update (`docs/measurements/real-nd100-fold-2026-10-21.md` section 6):** built, all on the
`must` list of `e2e_nd100`, the real object and program file byte for byte:
- `+ - /` beside a `**` and two `**` as the whole value stored (RP08, RP09, RP10, RP11): the four-word
  form of RP06 with 5DADD, 5DSUB, 5DDIV (`emit100_real.inc` `real_wide_op`, which replaces `real_wide_mul`).
- ABS of a negative literal is folded, bit 15 of word 0 cleared (RM62; `lower.c` `abs_real_const_100`).
- A literal as the base of `**` with a constant exponent other than 0 (RM63): not folded; its four words go
  from the list into a slot with two LDD, then 5DXI (`emit100_real.inc` `pow_lit_base`).
Measured, not built (refused by name, probes kept without a list entry): a REAL array of two dimensions
(RQ03, `REAL ARRAY ARRAY`), local to a routine (RQ04), as a parameter (RQ05); their real code is in section 6 (built since: the update above).
Still refused, not measured: a `**` deeper in an expression; `**` of a literal with another exponent; ABS of
a literal that is 0 or above; a fold beyond the exponent range; a division by a zero literal; `++`/`--`.

**2026-12-10 update (`docs/measurements/real-nd100-fold-2026-10-21.md` sections 3 to 5):** built, all on the
`must` list of `e2e_nd100`, the real object and program file byte for byte:
- ARITHMETIC ON TWO REAL LITERALS (RM07, RK02, RM60, RM61): folded in the four-word form and cut to three words
  where stored (`src/planc/fe/realnum100.c` `nd100_real_fold`, `nd100_real_cut`; `lower.c` `real_binary`). The `*`
  rounding is derived from 732 measured products (section 5; all in `tests/unit/realnum100_mul_table.inc`, unit
  test `realnum100: the fold of a product ...`): only bits 109 to 48 of the exact product count, rounded to
  nearest with a tie to even at the bit above the last mantissa bit, then normalised with that bit kept when the
  product has its top bit at 108. A fold beside a variable (`g + 2.0 * 3.0`) is the same fold (RM61).
- `**` AS ONE SIDE OF A PRODUCT (RP06, `(h + 1.0) ** 2 * h`, `h * h ** 2`): both sides go to slots of four words,
  the product is 5DMUL, then 5DCVR (`emit100_real.inc` `real_wide_mul`; faults 2.32).
- INPUT of a REAL of the module (RP03) and REAL8 / `REAL PRECISION` (RP04) were already built by later slices
  (`input_real`, BUGS.md B3); they match and are now on the `must` list (RP03's `.out` was made again with the
  real chain: `0.500`, the same text).
Still refused by name: `++`/`--` (fault 1.46); `**` inside an expression other than one side of a product
(`+ - /` beside a `**`, two `**`); a fold beyond the exponent range, `**` and ABS of literals, a division by a
zero literal; a REAL array as a parameter, in a routine or with two dimensions. The fold of a literal times a
power of ten that rounds (`1.0E30`) is still refused; it was not checked against the `*` rule.

**2026-10-21 update (`docs/measurements/real-nd100-fold-2026-10-21.md`):** OUTPUT of a REAL literal is built (RM06, RK01 equal the real
object; the four words are the nearest 55 bits, `nd100_real_wide`); doubt 2 is answered (55 bits, then cut). Literals whose
product with a power of ten rounds, a division above 10^23 and 17-digit numbers of 2^55 or more are refused for OUTPUT. Open: the
`*` rounding of the fold of two literals (RM41, RM51 to RM53 hold the numbers; `+ - /` are derived but not built because every
gate probe with a fold also has a `*`), `**` inside an expression, `++`/`--`, INPUT of a REAL.

**Built 2026-10-19** (`src/planc/be-nd100/emit100_real.inc`, `docs/measurements/real-nd100-2026-10-19.md`;
probes `RF01` to `RF0D`, `RH01`, `RH05`, `RH06`, `RK05`, all on the `must` list of `e2e_nd100`: the
real object and program file, word for word): the 48-bit REAL of PLANC-100 F (three words, T-A-D, the
instructions LDF STF FAD FSB FMU FDV); a REAL data-element of the module and a REAL local of a routine
or of the main program; `+ - * /`, the minus, `ABS`; `=:` and `a =: b =: c`; the six relations in values
and conditions (also under `AND` and `OR`); `CONVERT` from and to a plain 16-bit INTEGER; `OUTPUT` of a
REAL in any format; the start value of a REAL data-element (`REAL : r := 1.5`, `-2.5`, the literal as
the real compiler works it out: `src/planc/fe/realnum100.c`, 169 rows of the real object in
`tests/unit/test_realnum100.c`).

**Built 2026-10-19, second slice, group 1:** a REAL LITERAL in code (`RK01`, `RM01` to `RM05`,
`RM08` on the `must` list; three words in the list of address words, `LDF * d`, `FAD * d`; the
literal stands where a data-element stands in every operand rule; a comparison with `0.0` on the
right looks at the sign word; `0.5 < 1.5` is run; the minus of a literal).

**Built 2026-10-19, second slice, groups 3 and 4:** a REAL ARRAY of the module (`RH03`, `RQ01`,
`RQ02`: element loads, stores, operands, comparisons, with a constant index and an index that is a
data-element; measurement note 2.4) and `g ** n` as the whole value stored (`RP01`, `RP05`; note
2.5). All on the `must` list.

**Built 2026-10-19, second slice, group 2:** REAL parameters, in-values and out-values (`RH02`,
`RN01` to `RN04` on the `must` list: a REAL value, WRITE and READ WRITE parameter, a REAL
in-value, a REAL out-value in any operand place, in a relation and in OUTPUT, the value saved in
three words while WRITE parameters are copied back).
Refused by name: a REAL parameter of a routine inside a routine, a REAL WRITE parameter that is
not a data-element or a local, a REAL argument or in-value with a call in it, a REAL in-value of
a routine with its own INISTACK or with arrays, a routine pointer or STANDARD routine with a REAL
(`real-nd100-2026-10-19.md` 2.3).

**Refused by name, with the real forms kept as probes without a list entry** (`not compiled yet: ...`):
- ARITHMETIC ON TWO REAL LITERALS (`2.0 * 3.0`, `1.0 / 3.0`; RM07, RK02): the real compiler works
  it out at compile time in a wider form and cuts the result to 32 bits; the rounding of the wide
  form is not derivable from the 13 values measured (`real-nd100-2026-10-19.md` 2.2). OUTPUT of a
  REAL LITERAL (RM06, RK01): the compiler makes the four words of 5RCVD itself (a 55-bit form,
  decoded in section 2.2 of the measurement note); the rounding at the 55th bit is not settled.
  Both are refused by name in `lower.c` and `emit100_real.inc`.
- `++` and `--` on a REAL (RP02, RP07): PLANC-100 F adds a number near zero, not 1
  (`real-compiler-faults.md` 1.46); a copy would depend on the word next to the operand in the
  list. `**` inside a larger expression (RP06, faults 2.32). INPUT of a REAL (RP03): the form is
  recorded (measurement note 2.6) but INPUT is not built on the ND-100 for any type
  (`lower_input`). REAL8 and `REAL PRECISION` (RP04): compile in PLANC-100 F, the arithmetic is the
  library (5DADD), not probed further.
- A REAL array as a parameter, in a routine, in a record or with two dimensions; the element
  shapes that RQ01 and RQ02 do not hold (measurement note 2.4); a REAL in a record component,
  `CONVERT` between a REAL and INTEGER1, INTEGER4 or an INTEGER2 range, `CASE` and `FOR` on a
  REAL. Not probed here.
- A literal at the ends of the range (net decimal exponent below -76, or a value from 2^254 up or
  below 2^-249): PLANC-100 F writes zero or loses the exponent there (`real-compiler-faults.md`
  1.37); ours refuses it instead of copying.
- The shapes of the pieces not measured: `a - b` between two REAL places has been measured with b in
  T,A,D (`NEG ; FAD a`) and `a / b` with b in T,A,D (plain `LDF a ; FDV b`, RH06); a REAL local at an odd
  word of the frame and a REAL in a routine inside a routine were not probed.

**Doubt 1 found 2026-10-20: a fault of nd100x, open there, nothing of ours
(`docs/measurements/real-nd100-d45-output-2026-10-20.md`, `real-compiler-faults.md` 1.40).**
`OUTPUT` of a REAL prints `0.000` for 1.0, 2.0, 7.0 and 22/7 and stars for 7/22 under nd100x, and a
garbage exponent in the E format. The library is right. The trace of 5UTRE for 1.0 (about 7000
instructions) was checked instruction by instruction against a model of ND-06.014.2A: one
disagreement. `SAD ZIN` with the count field 040 octal (word 156640, run by `EXR ST`) is a shift of 32
places right (manual 3.2.2.2: the count reaches 31 places left and 32 places right); nd100x masks the count with
`& 0x1F` (`shift_reg`, `shift_double_reg` in `src/cpu/cpu_instr.c`) and does no shift. With A = 115040,
D = 115204, M = 0 the manual gives A = D = 0, M = 1; nd100x leaves A and D. A private copy of nd100x
with `& 0x3F` prints 1.000, 1.500, 2.000, 7.000, 0.100, 3.143, 0.318 and `1.50000E+00` right in RM06,
RF05, RF08, RF0C, RF0D, RH01, RH04, RK01, RN04. The owner of nd100x is told the instruction, the
operands, the expected and the actual result (note section 5); nd100x was not edited. NOT verified on
a real ND-100 or ND-110: the nd100x commit that added the mask names a microcode oracle for it.
**Proof attempt 2026-10-20 (`docs/measurements/nd100-shift-32-proof-2026-10-20.md`):** the "microcode
oracle" of nd100x commit 34d223c is a C# model of the ND-110 (ND110Compile `Cpu.cs` LDLC, the line
`tmplc &= 0x1F; // keep only 5 bit` turns field 040 into a count of 0); no run on a real machine is
cited. The manuals ND-06.031.1 and ND-06.018.01 describe the loop counter as a 6-bit register with a
sign bit (holds -32), the ND-120 circuit source (`CGA_MIC.v`) loads it sign-extended into an 8-bit up/down
counter (-32 = 32 clocks), and the microcode has one path for every count. With the 32-place shift the
trace of 1.0 gives A = D = 0, M = 1 and prints `1.000`; without it, `0.000`. Verdict: the evidence
supports 32 places; it is NOT a measurement on an ND-100 or ND-110. Still open: a real-machine result
(section 7 of the note).
**Circuit simulation 2026-10-20 (note section 8):** the ND-120 Verilog (nd-120 commit d82f7f5a, Verilator,
FF mode) was run with the word 156640 from OPCOM. A:D = 100000/0 and 177777/177777 both end as
000000/000000, which only a 32-place shift gives (156600 leaves its input unchanged; 156641 = 31 places
right and 156637 = 31 places left give the 31-place results). So in the circuit the count 040 shifts 32
places and is not masked to 0. This is the ND-120, not an ND-100 or ND-110; the M bit was not recorded;
the claim that the 5-bit mask is wrong for real ND-100 or ND-110 hardware stays unproven by measurement.
**Done 2026-10-21 (owner: fix it, uncommitted in nd100x):** `shift_reg` and `shift_double_reg` in nd100x
`src/cpu/cpu_instr.c` now mask the right-shift count with `& 0x3F` (32 places for field 040). nd100x: 91 of 91
tests pass. The `.out` of RF05, RF08, RF0C, RF0D, RH01, RH04, RK01, RM06 and RN04 were made again with
that build (they print 1.000, 3.143, 7.000E+00 and so on). The change in nd100x was not committed at first;
it is now nd100x commit `51d2e34` on its `origin/main` (checked 2026-12-05). These `.out` files and `e2e_nd100`
hold only on an nd100x with it. The same 5-bit mask is in RetroCore
`CpuND100.Fetch.cs` (siNumber) with its test `ND110_CompareOpcodes.Shift_CountZero_And_Field040_MatchMicrocode`
and in the ND110Compile oracle `Cpu.cs` LDLC. **Done 2026-10-21 (owner: fix RetroCore too, uncommitted there):**
RetroCore `CpuND100.Fetch.cs` masks with `& 0x3F`, ND110Compile `Cpu.cs` LDLC the same, and the new test
`ND100_MachineTests.ShiftRight32PlacesFieldOctal40` pins SAD ZIN SHR 40 (A = D = 0), SHA SHR 40 and the 31-place control;
it passes with the other 118 tests of that class. `ND110_CompareOpcodes.Shift_CountZero_And_Field040_MatchMicrocode`
needs a running ND110Compile built with the changed line: NOT run.
**Was: to do when nd100x is fixed:** make the `.out` of RF05, RF08, RF0C, RF0D, RH01, RH04, RK01, RM06
and RN04 again with `tools/oracle/run-probes100.sh` (they hold the wrong text now) and let the probes
that print only deterministic lines print all their lines. Tools:
`tools/oracle/nd100-diff/trace-5utre.sh`, `tools/oracle/nd100-diff/trace-model-check.py`.
**Doubt 2, not settled:** the literal routine of PLANC-100 F gives the exact value cut to 32 bits
for 169 literals; how it does that on a machine whose own floating point has 32 bits is not known.


### C12 and C10, round eleven (2026-10-12)

Closed: FOR over a list, the list operators, NEW and DISPOSE, `BE18`, `USE06` (see
`docs/be-nd500/byte-differences.md` section 17). **Open, new:** `BE29` differs only in the frame size (68B against
44B: descriptor words of MONITOR_CALL are never used again by the real compiler); `BE20` has five causes (its line of
`tests/bytes/OPEN`). Calls of STANDARD routines and MONITOR_CALL with a parameter of a form `std_arg_plain` does not
take, a NEW whose size has a call in it and a call through a routine pointer that needs code are still written by the
old code.

### C12, C10 and C8, round twelve (2026-10-12)

Closed: `BE20` (five causes: array pointer stores, NEW count in W1, registers after `ap =: ap2`, the saved index of
`IND(q)(MININDEX(IND(q),1))`), `BE29` (MONITOR_CALL array words are never given back), `BE14`, and the new probes
`AP04`, `AP05`, `TX01`, `TX02`, `TX03` (`docs/be-nd500/byte-differences.md` section 18). `PKR05` is now only its
written difference A18, held to three exact places. **Still open:** `BE11` (only `++` on a packed component, A2),
`BE21`, `BE22`, `SC03` (sets, not started), `PKR06` (index first, then the register of the read), `PKU07`, `GEN22`,
`PL01` (written differences not yet held to places), `:=:` on a component of some bits, and the pieces the old code
still writes: a STANDARD or MONITOR_CALL parameter that `std_arg_plain` does not take, a NEW whose size has a call,
a call through a pointer that needs code, a part of an array with a call in a bound. The old-code fence itself is
NOT removed: those pieces still need it.

### C12, C10, C8 and C13, round thirteen (2026-10-12)

Closed: `BE21`, `BE11`, `SC03`, `PKI01` (new, the `++` / `--` on a component of a RECORD PACKED, A2) and `BE22` but for one
place of the assembler (C16); `GEN22` and `PL01` are written differences held to exact places (C8). See
`docs/be-nd500/byte-differences.md` section 19. **Still open:** `PKR06` (the register of the read of a component of some
bits of an element of an array of records comes after the index; ours has them the other way round - the read goes through
a path of `regs.inc` that was not found in this round), `PKU07` (needs the identity of an enumeration literal in the
intermediate form), `:=:` and `++` / `--` on a component of SOME BITS (A2), and four pieces the old code writes between its
two fences, each now a probe whose output is right and whose bytes are not (line of `tests/bytes/OPEN`):

- `be/OC01` - a STANDARD call with a component through a pointer (`st(rp.f2, g)`): one register differs (W2 against W1,
  the fence clears the stamps); the only difference of the program. Other forms of STANDARD / MONITOR_CALL parameters that
  `std_arg_plain` does not take: no probe yet beyond this one.
- `be/OC02` - NEW of an array whose number of members has a call: the real compiler keeps the call's result in a word and
  adds to it in place; ours copies the lower bound.
- `be/OC03` - a call through a routine pointer that is an element (`IND(tbl(k))(21)`): the real compiler loads the
  parameters first and the pointer into the register behind them; ours works the pointer out first.
- `be/OC04` - a part of an array as a parameter with a call in a bound: the real compiler saves each result and moves it
  into the words of the descriptor.

The fence (`fence()`, `gen_statement_old`, `push_temp`) is NOT removed: these four statements need it, and so does every
statement kind `val_statement` still returns 0 for.

A change outside the ND-500 back end that cost this round time: the ND-100 worker took the jump `slot = 1` out of the front
end (D7) in the same tree; 26 ND-500 probes lost their bytes at once (the label behind the jump had been told the state of
the registers by it). The label in front of the pair now carries `slot = 1` (`ir.h`, `IRS_LABEL`).

### C12, C10 and C8, round fourteen (2026-10-12)

**Closed:** `OC01`, `OC02`, `OC03`, `OC04`, `PKR06`, `PKU07` are the real object (each with its packed real domain), and
the new probes `OD01` to `OD06` (NEW with calls, operations and constants in its bounds) and `OE01` (STANDARD call
parameters). What each rule is: `docs/be-nd500/byte-differences.md` section 20. After the round: 232 of 253 probes are the
real object, 21 open (20 written differences held to exact places, `OE02`), `domains_nd500` 241 real files.

**Probes that found something no earlier probe had:**
- `OD05`: a NEW array's descriptor words are a POOL temporary - the second NEW of a routine takes the same three words as the
  first. Ours kept them for good (frame 12 bytes bigger per NEW) and wrote SET1 / STZ for a bound of 1 or 0 where the real
  compiler writes MOVE.
- `OE01` (first draft): an array passed to a STANDARD routine (`sa(ia)`) makes the REAL program trap
  (`[MMU] TRAP: No data capability`, listing says nothing). Not a fault of ours; the probe has no array parameter for it.

**Still open, by name (`tests/bytes/OPEN`):**
- `be/OE02` - a MONITOR_CALL parameter that is a VALUE WITH A CALL (`MONITOR_CALL(267B, dev, dbl(n))`): the real compiler
  moves FREES up around the inner call because the number of the monitor call already stands in the frame (`W ADD2
  B.10B,34B ... W ADD2 B.10B,-34B`); ours writes the statement with the old code between its two fences. The number added
  is the end of the words taken so far, which is a frame word known only after `frame_rewrite`; the text writes it as a
  number, so it needs a form the rewrite can place. First difference at program 167B.
- `:=:` on a component of some bits (`PKU02`: measured - the real code writes the new value and does NOT exchange: "n keeps its
  value"; ours would follow the manual, so it will be a written difference). Not built; refused by name.
- The addresses `addr_known` does not name: since this round an expression the register memory does not write STOPS THE
  COMPILE (`an expression the register memory does not write`) instead of going through the old expression code. Not one
  probe of `tests/oracle`, no corpus program and no probe of the run lists reached it (`e2e_nd500` 221, `e2e_host` 140).
- THE FENCE IS NOT GONE. `fence()` and `gen_statement_old` still write, between two fences, every statement kind
  `val_statement` returns 0 for. Counted over all 253 probes and the corpus (an env print, taken out again): 71 entries of
  a local subroutine (`IRS_SUB_ENTRY`: the handlers of ON ... ENDON and the body of a FOR over a list), 20 `IRS_SUB_RETURN`,
  20 `IRS_SUB_END`, 8 `OUTPUT` of a text that `val_output` does not take (a BYTES of the frame: BE14, BE33, GEN35, TX01), and
  one STANDARD call with a WRITE parameter that is an element with an index that needs code (OC01 line 28, its bytes are the
  real ones). Gone from it this round: the call of a local subroutine (`IRS_SUB_CALL`, 129 uses; written by `val_statement`
**More built 2026-12-10** (R8N33, R8N36, R8N38, R8N39; B3, real8 measurement section 12): INPUT into a
REAL8 local, a REAL8 WRITE parameter, and w(1), w(i) of a REAL8 ARRAY of the module (`5INRE`, its address at X+12).

  now with the rule HST02 shows: the registers are saved and forgotten and W1 gets NO stamp), the copy of a NEW descriptor
  and `NIL =: ap` (`val_copy`), and the expression fallback `eval_old` (deleted). `push_temp` and `gen` are still used by
  the statements above. These are real mechanisms (what a handler entry does to the tables) that have not been read in the
  real compiler; they are not to be re-labelled "rules" without that.

### C12, C10, C8 and A2, round fifteen (2026-10-12)

**Closed:** `OE02`, `OE03` (new), `PKU02`, `PKU04`, `PKU05` are the real object, each with its packed real domain and a live
line in `tests/ndlink/order/LIST`; `PKU01` is a written difference held to one place (A2). After the round: 237 of 258 probes
are the real object, 21 open (all written differences held to exact places), `domains_nd500` 246 whole real files,
`e2e_nd500` 226 of 226, `ndlink_oracle` 81 of 81 links. `docs/be-nd500/byte-differences.md` section 21 has every rule.
- THE FENCE IS GONE. The five kinds of statement that still used it (the entry of a handler and of a FOR-list body, the
  return and end of a local subroutine, OUTPUT of a frame BYTES, one more) are written by `val_statement` (`val_sub`,
  `val_output`, a constant as a statement writes nothing); `gen_statement_old`, `fence`, `gen` and about 1 300 lines of old
  code are deleted; a statement that `val_statement` does not write stops the compile by name. Counted again over all
  `.PLNC` files of `tests/oracle` and the corpus. The one statement "a STANDARD call with a WRITE element" of round
  fourteen was `pre/MAC25`'s `12 3 =: a` - a bare constant, for which the real compiler writes no code.
- NOT READ AGAIN, and not claimed: what the real routine does at the entry of a local subroutine (the three tables). The old
  behaviour was moved; the listings of `FL01` to `FL03`, `BE16`, `HST02` pin it (21.5).
- `OE02` was misread in round fourteen: the offset of the `ADD2` around the inner call is a plain number, 24B + 4 * (the
  number of the parameter), not a frame word; no marked operand in `frame_rewrite` was needed (21.2).
- `PKU02` is NOT a written difference (A2 above).
- Card T5 (round twenty-one): a FOR variable that is a component of some bits of a record of the module is the real object for a number
  without sign (`PKU05` up, `PKU16` `REVERSE`), an enumeration (`PKU15` up, `PKU18` `REVERSE` to a value above the first), and a number with a
  sign with a constant limit (`PKU14` up, `PKU17` `REVERSE`) or a plain data-element as limit (`PKU19`, read again at every compare as the
  real compiler does - the C15 fence). Each has its packed real domain, a live line in `tests/ndlink/order/LIST` and its place in `e2e_nd500`.
- Card T6 (round twenty-two): `:=:` on a component of some bits is the real object for a local record (`PKU20`), a record behind
  a pointer (`PKU21`), an element of an array of records with a plain index (`PKU22`) and a component of one bit (`PKU23`)
  (`docs/be-nd500/byte-differences.md` 21.7). Each has its packed real domain, a live line in `tests/ndlink/order/LIST` and its
  place in `e2e_nd500`. Still open for those four places: `++` / `--`, a WRITE or READ WRITE parameter, a FOR variable (not
  probed; `packed_incr` stops by name), and `:=:` with a worked-out index of an array of records.
- Not built, by name: the OTHER new uses (`++`, `--`, WRITE and READ WRITE parameter, FOR variable) of a component of some bits in a local record, behind a pointer, in an element of an
  array of records; a FOR variable that is a component with a sign whose limit is worked out (a constant and a plain data-element are built, `PKU14`, `PKU17`, `PKU19`).
- Card T7 (2026-10-13): a MONITOR_CALL value with a call behind an array parameter is the real object (`OE04`, five forms).
  An array (three words of the block) counts as ONE parameter in the number of the `ADD2` pair: 24B + 4 * (the number of the
  parameter) holds unchanged (`docs/be-nd500/byte-differences.md` 21.2). `OE04` has its packed real domain, a live line in
  `tests/ndlink/order/LIST`, its place in `e2e_nd500` and the unit case `be_nd500.monitor_call_array_call`.

### D46 - INPUT on the ND-100: the measured forms built, the rest refused by name (OPEN, 2026-11-21)

**2026-12-13, last (real8 measurement section 21): R8N4W and R8N5A to R8N5C built**, equal in
`e2e_nd100`: a whole REAL8 WRITE parameter into a REAL8 of the module, `LDA ,B x ; STA ,B t` and
the copy loop, the first statement and behind a literal into x (R8N4W lines 6 and 8); with X
holding q behind a literal into q.x, q.x into a REAL8 local with no LDX (R8N5A) and a REAL8 of
the module into q.x with `COPY SX DA` (R8N5B); a REAL8 local into q.x (`LDX ,B q ; LDF ,B l ;
STF ,X w ...`) and a sum into q.x (the sum, `STA ,B t ; LDA ,B q ; AAA w ; STA ,B t2`, the
loop), x at word 0 and 1 (R8N5C). Still refused by name, not measured: a REAL8 local into q.x
when X holds q, other values into q.x, q.x in an operation, a whole REAL8 WRITE parameter into
a local or in an operation.

**2026-12-13: stores of q.x, q a record WRITE parameter (real8 measurement section 19).** Built, equal in
`e2e_nd100`: a literal into q.x at word 1 and on, with X kept as the address of q (R8N4S, R8N4V), and q.x
into a REAL8 of the module (R8N4S, R8N4T, R8N4V). Later the same day (real8 measurement section 20):
the IR marks a component reached through an address (`rec_comp`, `src/planc/ir/ir.h`, set in
`field_place`), so q.x at word 0 is told apart from a whole REAL8 WRITE parameter; built and equal in
`e2e_nd100`: R8N4R and R8N4U (q.x at word 0, a literal into it and it into a REAL8 of the module), R8N4X
(a literal into p.x at word 0 of a record of the module), R8N4Y (q.x into a REAL8 local, words 0 and 1),
R8N4Z (a REAL8 of the module into q.x, words 0 and 1). Still refused by name, not measured: those last
two with X already holding the address of q, other values into q.x at word 0, q.x in an operation;
and a whole REAL8 WRITE parameter into a data-element (R8N4W line 6, measured in section 19).

**2026-12-12, later: o.i.x built.** The IR now carries the nesting (`rec_nested`, `rec_inner`, `src/planc/ir/ir.h`,
`docs/ir.md` section 4); INPUT into and OUTPUT of a REAL8 o.i.x of a record of the module, two levels, both
words above 0, are `LDA (o) ; AAA i ; AAA x` as PLANC-100 F (R8N4H, real8 measurement section 16, equal in
`e2e_nd100`). Still refused by name: other record-inside-record forms and the other uses of o.i.x.
Also built: INPUT into ar(2).x and ar(j).x at word 0, OUTPUT of ar(2).x and ar(1).x at word 0 (R8N4N), OUTPUT
of ar(i).x at word 1 (R8N4O; real8 measurement section 17). OUTPUT of ar(j).x with j a local, at word 1
(R8N4P) and word 0 (R8N4Q), built 2026-12-13 (real8 measurement section 18, equal in `e2e_nd100`).

**More built 2026-12-12** (R8N4C to R8N4M; B3, real8 measurement section 15; objects and program
files equal in `e2e_nd100`): INPUT into a REAL8 w(n) with n a value parameter, w(f(2)) (FREES moved
round the call), w(l) with l an INTEGER4 (`LDD I l ; COPY SD DA ; SHA 2 ...`), ar(2).x, ar(j).x with j
a local, ar(i).x at word 0, r.x at word 0 of a record local (`COPY SB DA ; AAA -172`, no second AAA),
q.x at word 0 behind a parameter word (`LDA ,B -172`), p.x at word 0 of a record of the module
(`LDA (p)`); OUTPUT of q.x at word 1 (`LDA ,B -172 ; AAA 1`), of those at word 0 and of ar(i).x at word
0. **Found:** ours compiled a REAL8 in a record inside a record (o.i.x) with ONE `AAA 2` where PLANC-100
F writes `AAA 1 ; AAA 1` (R8N4H, INPUT and OUTPUT): same address, other object, no message. The IR has
one offset for the component, so the front end now refuses it by name (`field_place`, lower.c); to
build it the IR needs the record nesting (an IR change, not made here). Still refused by name, not
measured: a call index other than a routine with one constant argument, word 0 of ar(k).x or ar(j).x,
OUTPUT of ar(i).x at word 1 and on.

**More built 2026-12-11** (R8N46 to R8N4B; B3, real8 measurement section 14; objects equal in
`e2e_nd100`): INPUT into a REAL8 w(j) with j an INTEGER local, w(i + 1), r.x of a record local
(`COPY SB DA ; AAA -172 ; AAA 1`), q.x of a record WRITE parameter (`LDA ,B -172 ; AAA 1`), ar(i).x of an
array of records of the module, p.y at word 5; OUTPUT of r.x and ar(2).x. Found on the way: ours compiled
q.x WRONG with no message before (the word of the component lost: `LDA ,B -172` alone); every other use of
a REAL8 component behind a parameter word is now refused by name. Still refused by name, not measured: a
component at word 0 of a record local or behind a parameter word, a record inside a record, other index
forms (a parameter, a call, an index of 32 bits), ar(k).x with a constant k for INPUT, OUTPUT of q.x.

**More built 2026-12-10** (R8N33, R8N36, R8N38, R8N39; B3, real8 measurement section 12): INPUT into a
REAL8 local, a REAL8 WRITE parameter, and w(1), w(i) of a REAL8 ARRAY of the module (`5INRE`, its address at X+12).

**More built 2026-11-29 (second part)** (probes NIND, NINE, NINH, in `e2e_nd100` with their typed text;
objects and output equal): a BOOLEAN of the module (`JPL I (5INBO`, then `LDA ,X 12 ; STA I b`: one word,
not two), an INTEGER4 that is a local (`LDD ,X 12 ; STD ,B q`), a REAL that is a local (as for one of the
module, with `LDF ,B g` and `STF ,B g`). A component of a record of the module (NINF) and an index
`i + 1` (NING) are built too: D48.

**More built 2026-11-29** (probes NIN6 to NIN8, in `e2e_nd100` with their typed text; objects and
output equal): INPUT into an element of an INTEGER ARRAY of the module with a constant or a
data-element as the index (`LDX I i ; STA ,X I ia`, `SAX 1 ; STA ,X I ia`), into an INTEGER4 of the
module (`LDD ,X 12 ; STD I q`), and into a REAL8 of the module (`LDA (d) ; STA ,X 12 ; JPL I (5INRE`,
nothing stored behind it). The probe text must hold no blank (the oracle script splits its arguments
on blanks).

**INPUT of a REAL built 2026-11-29** (probes NIN5, NIN9, NINA, NINB, in `e2e_nd100`; objects and
output equal): into a REAL of the module, through a REAL8 in the stack element as for OUTPUT of it,
5INRE, then 5DCVR and `STF I g` (`input_real`). Why NIN5 never came back before: after an INPUT of a
REAL the next INPUT waits for a new line (NINB; `real-compiler-faults.md` 3.19), and the oracle
script typed one line only. `planc100-oracle.sh` now takes `|` in `%in=` as the end of a line.

Built (`src/planc/be-nd100/emit100_input.inc`), the object and program file equal the real PLANC-100 F's and the output is the same
(`e2e_nd100`, probes `tests/oracle100` NIN1 to NIN4; each is run with its own typed text, the field `%in=TEXT` of
`tools/oracle/planc100-oracle.sh`):
- INPUT of a number into a whole 16-bit INTEGER of the module or of the frame: the head of OUTPUT, `JPL I (5INI4`, the
  error word, `STA ,B t` (A, the number of characters read, into the first free word behind the locals, even when it is not
  used), `LDX ,B -176 ; LDD ,X 12 ; COPY SD DA` and the store of the low word.
- INPUT of a text into a whole BYTES of the module (lowest index 0 or not) or of the frame: the BYTES as for OUTPUT, `5INBY`.
- The value of INPUT stored straight into a data-element of the module (`INPUT(...) =: got`, the form of T0407 and T0811).

Refused by name, because no probe measured them (front end `lower_input` or the back end): INPUT into an element, a
component, a part of a BYTES, a parameter, an imported data-element; INPUT of a BOOLEAN, and of a REAL that is not a
data-element of the module; the value of INPUT anywhere but stored into a
data-element of the module (inside an expression, into a local); the value of OUTPUT on the ND-100. To close: a probe per
form through `planc100-oracle.sh` with `%in=`, then the code.

### D47 - OUTPUT / INPUT with a record number of an INTEGER ARRAY (FIXED 2026-11-29)

PLANC-100 F and PLANC-500 G both give `ILLEGAL DATA TYPE "OUTPUT"` and `ILLEGAL DATA TYPE "INPUT"` on the
line of `OUTPUT(f,1,w)` and `INPUT(f,1,w)` when `w` is an INTEGER ARRAY (`tests/oracle100/FO5`, made with
`run-probes100.sh`; `tests/oracle/file/FI12`, the same program, made with `run-probes.sh`). Ours gave no
message: on the ND-100 the lowering refused the form by name, on the ND-500 ours compiled it. Fixed in the
front end (`src/planc/fe/parse.c`, after the check of INPUT into a value parameter), for both machines. FO5 is
compared word for word in `tests/unit/test_diag_text.c`, FI12 through `tests/oracle/MANIFEST`. An array of
another element type (REAL, INTEGER4, a record) was not measured; on the ND-100 the lowering still refuses it
by name.

### D48 - Probes measured 2026-11-29 for E7, E2b and INPUT that ours did not compile (FIXED 2026-11-29)

**Measured 2026-11-29, probe `tests/oracle100/LRA8`:** two routines, each with `prec ARRAY ARRAY :
ra(1:2,1:3)` (one name, one row length). PLANC-100 F gives each routine its own word with the 3 in
that routine's list (`MPY * 47` from 467 and from 550 reach 536 and 617); ours did the same already,
since the words of the list are kept per routine. The same probe has `ra(i,j).ca - ra(i,j).cb`, which
ours refused (nd100 D15); it is built now as the real code 573 to 614 (`rec_velem_pair` with SUB).
LRA8 is in `e2e_nd100`.

Each is in `tests/oracle100` with the real `.diag` and `.out`, and the real object and program are in
`tests/nd100-golden`, so the golden sweep (`tools/oracle/nd100-diff/sweep.sh`) lists every one by name until it is
built.

**Built 2026-11-29** (objects equal, in `e2e_nd100`, output equal; the forms in `real-compiler-faults.md` 2.29 and the
INPUT section):
- **DRU2** `(n + 1) + ar(i).bi(2)` and `(n - 1) * ar(i).bi(2)`. Ours DID load T (`LDT ,B t2` in front of `LDX`); the
  first note here said it did not, which was wrong: the code was right but in another order (the element loaded into A,
  then `ADD ,B t1`), so the sweep said DIFF. Now as the real code: `LDA ,B t1 ; LDT ,B t2 ; LDX * ; RADD ST DX ; AAX 2 ;
  ADD ,X 0` (`reca_velem_binop`, unit test `be_nd100.velem_binop`).
- The forms beside it, probes made for them the same day: **DRU5** (`-` and `/` with the element on the right), **DRU6**
  (the element on the left of `+`, `*`, `-`), **DRU7** (an inner index that is a data-element, a relation, an element
  index `i + 1`). Ours gave DIFF for DRU5 and DRU6 and refused DRU7.
- **DRU1** a word store and a BYTES load with data-elements as both indexes; **DRU3** a record of one word with an array
  in it, loaded with an index that is worked out; **DRU4** an array in a record inside a record behind a pointer (the
  front end gives it as address arithmetic: `rec_ptr_arr`).
- **NINF** INPUT into a component of a record of the module; **NING** INPUT into `ia(i + 1)`.
- **LRA2** a whole element of an array of records in a routine copied: `SAX 2 ; LDD I ,B ,X -170 ; SAX 6 ; STD I ,B ,X
  -170`.

**Built 2026-11-29, second round** (each probe on both machines; ND-500 bytes equal to the real PLANC-500 G object,
`tests/bytes/MATCH` `be/RAR1` to `be/RAR4`, the same output on the host, `e2e_host`; ND-100 objects equal to the real
PLANC-100 F object, `tests/nd100-golden`, in the list of `e2e_nd100`):
- **LRA3 / be RAR1** an array of records with two dimensions in a routine, constant indexes. Cause: `record_elem_where`
  in `src/planc/fe/lower.c` took one dimension only. Fix: the index of two dimensions as for an array of words
  (`dims_index`). The ND-500 has `W2 := 110B; BY RLADDR B.-4B(W2)`, a negative B displacement of five bytes that the
  length table of `src/planc/be-nd500/jumps.c` did not know (nd500-as: `b.-4(r2)` is DD and four bytes); the ND-100 has
  `LDX ,B -170 ; AAX 22 ; STA ,X 1`.
- **LRA4 / be RAR2** an array of records as a parameter, constant indexes. Cause: the heading took a descriptor only for
  an array of scalars, and `is_rladdr` of the ND-500 back end knew no descriptor as the base. Fix: the descriptor of
  three words for an array of records too (`record_array_argument`), the element through its first word: ND-500
  `W2 := 20B; BY RLADDR IND(B.24B)(W2)`.
- **LRA5 / be RAR3** two dimensions with worked-out indexes, in a routine and of the module. ND-100: the index in 16
  bits, `LDA ,B i ; MPY (word) ; ADD ,B j ; SHA 1` (`record_index2_100`); the sum of two such components, and a sum
  plus one (`rec_velem_pair`, `src/planc/be-nd100/emit100_rec.inc`).
- **LRA6 / be RAR4** an array of records as a parameter with worked-out indexes: `a(i).cb + a(i - 1).ca` is both
  indexes into words of the stack element first, then the two loads.
- **LRA7** the length of a row of an array of records with two dimensions is ONE word of the list per array, shared by
  all its uses; a second array of the same length has its own word.

**Still open, refused by name:** an array of records with two dimensions as a parameter; an array of records declared
in a routine on the ND-100 passed as an argument; two such components with another operator than `+`.
- Not measured, refused by name in `reca_velem_binop`: such an element on the left of `/` or of a relation, MOD, a BYTES
  element as an operand, a record of one word as an operand; a store into an array in a record of one word.

### D49 - A two-bank program ($SEPARATE-DATA ON) is refused on the ND-100 (FIXED 2026-11-29)

PLANC-100 F compiles `tests/oracle100/TB1` (`$SEPARATE-DATA ON`), the BRF-LINKER loads it with
`PLANC-2BANK-F00` and it prints the same as its one-bank twin `TB2` (`   7   8  14`). The real object writes
the data in data mode and the code in program mode, each with its own address count
(`docs/measurements/two-bank-nd100-2026-11-29.md`). Ours refuses the command by name in the front end
(`src/planc/fe/directives.inc`); TB1 is in `tests/nd100-golden`, so the golden sweep lists it as REFUSED until it is
built. To close: the program and data mode groups in our BRF path (back end, `aout2brf`, `src/ndtools/brf`), the load
with `PLANC-2BANK-F00` in `e2e_nd100`, then TB1 the real object word for word. TB2 is SAME already.

**Fixed 2026-11-29.** The front end marks the unit (`ir_unit.two_bank`); the ND-100 back end writes the
data-elements and the texts into the assembler's data segment, the code into the text segment, nine zero words in
front of the main program and 1 in the 5INIT block (`real-compiler-faults.md` 2.46), and the stab
`.stabs "two-bank",0x3c,0,0,0`; `aout2brf` then writes DMO and the data, PMO and the code, a text address as LRP and
a data address as LRD; `brf_load_image` loads the two areas apart (`brf_image.dwords`) and `imgcmp.py` does the
same. TB1 and the new probes TB3 (records, a local array, a pointer), TB4 (strings, BYTES parameters), TB5 (a local
BYTES, INTEGER4 data), TB6 (start values, data behind a routine, locals, two routines) are the real objects, and
TB7, the one-bank twin of TB6, too; all are in `e2e_nd100`, loaded with `PLANC-2BANK-F00` in front of the runtime.
ndlink is not in this path: it links ND-500 NRF; the ND-100 program is made by the real BRF-LINKER.
Refused by name, not measured: IMPORT and EXPORT of data in a two-bank program, the table of a CASE there, an AFR
in data mode and an SRL in a two-bank unit in the image loader; a program that makes monitor calls
(`MON-CALL-2BANK`) and one bigger than a bank.

### D50 - An INTEGER4 as the argument of an INTEGER value parameter is refused on the ND-100 (FIXED 2026-11-29)

`tests/oracle100/BE05` line 100, `p(q)` with `INTEGER4 : q` and `ROUTINE VOID,VOID (INTEGER) : p(v)`. PLANC-100 F
takes it without a message and passes the LOW word: right behind `q * b1 =: q` (a call of the library, then `STD I q`) it is
`RADD CLD SD DA ; LDX ,B -176 ; STA ,X 6` (real object words 1312-1314 octal) - A := D, the low word that is still
in D. Ours refuses `a parameter that is not one word` (`emit100_routines.inc`). Not built because ours keeps no
record of what A and D hold after a 32-bit store, and the form with q not in A,D was not measured. To close: a probe
with q loaded from memory, then the rule.

**Fixed 2026-11-29.** Probes `I4P1` to `I4P6` measured the rule (`real-compiler-faults.md` 2.47): the value is made
in A,D as any 32-bit value - the back end's record of what the pair holds (`d_var`) already leaves out the load
behind `STD I q` - then `COPY SD DA` and the one-word store. All six and BE05 are the real objects. Refused by name,
not measured: the same inside a routine inside a routine.

### D51 - Arrays declared in a routine with more than 255 words of elements were refused on the ND-100 (FIXED 2026-12-09)

`src/planc/runtime/screen-planc/VTLIB.PLNC` line 218 (`BYTES : piece(0:2047)` in `dbSend`) was refused with `arrays declared
inside a routine that take more than 255 words`; PLANC-100 F compiles it. The limit was never measured. Probes
`tests/oracle100/LBA` (INTEGER arrays of 255 and 256 words), `LBB` (BYTES of 1024 words beside an INTEGER array of
300, in a routine that calls itself) and `LBC` (BYTES of 255 and 256 words): the real compiler writes the same entry
code as for small arrays - a delta over 127 is `ADD *` of a word of the list (LBA: 377B, 400B; LBB: 1777B) - and only
the count word behind `5ENTR` grows (LBA `AFR 1010,...`, LBB `AFR 2461,...`). The back end (`emit100_arrays.inc`)
now takes them; the three probes are on the `must` list of `e2e_nd100`, byte for byte the real objects and
programs. Refused by name, not measured: more than 32767 words of elements.

### D52 - A call of an ON handler back in reach went through a word on the ND-100 (FIXED 2026-12-10)

Found building ndchat's chat programs (ndchat 1f7d9ff, its working tree) with `planc --target 100`. The real
PLANC-100 F compiles all of them with 0 diagnostics (CHAT 7268 lines, CHATARR 1069, CHATLIB 777, CHATUI 1183,
KEYPROB 219; the `(PARITY ERRORS)` of D23 in the summary). Ours compiled all five; KEYPROB, CHATLIB, CHATARR
and CHATUI were the real objects already (loaded image, `tools/oracle/nd100-diff/imgcmp.py`). CHAT differed at
62724: the real `JPL *-177` (134201B) to the handler at 62525, ours `JPL I` through a word of a list, and the
lists behind it one word apart. Two rules, both in `pool_first` (`src/planc/be-nd100/emit100_regs.inc`):
- the reach of a jump back is counted in the addresses as they are when the words already known to be taken
  away are gone (`pool_compact`, P8), as for a word of a list: in CHAT 135 words back in the first count, 128
  after the 7 words taken away;
- a short call of the handler still puts the handler's word on the list; a later far call uses it and it is
  written there (before: put on the list only at the first far call).

Probes `tests/oracle100/BKR0` to `BKR3` (a handler, 18 short IFs, OUTPUT, 0 to 3 one-word stores, OUTPUT:
the second call of the handler 126, 127, 128 and 129 words back in the counted addresses). With the old back
end all four differ from the real objects; now all four are the real objects and programs, on the `must` list of
`e2e_nd100` (`E2E100_ONLY=BKR0:BKR1:BKR2:BKR3`: 4 of 4). Sweep of every `tests/nd100-golden` object: 1448
the same, 0 different (10 refused, as before). With the change CHAT is the real object too.

Link (real BRF-LINKER-C01 under nd100x, our objects and our `src/planc/runtime/screen-planc/VTLIB.PLNC` built by ours):
KEYPROB, CHATUI and CHAT+CHATARR+CHATLIB load with NO undefined entries when `INTRF1B` is loaded (it holds
BLANKSCREEN, BYTDIS, RESETSCREEN, INTDIS, FRAME, FULLBAR; without it those six are undefined - VTLIB carries
only the VTM part). KEYPROB built that way (ours + VTLIB + INTRF1B + MON-CALL-1B-A00) and the real KEYPROB
(real object + INTRF1B, VTMR, VTMDATA, VTMARR, MON-CALL-1B-A00) were run in one boot, terminal type 103, keys
`abcQ`: the console text is the same byte for byte (`0=97 1=98 2=99 3=81`). CHAT and CHATUI were not run
(XMSG on the ND-100 is not in this work). Note for whoever owns the goldens: `tests/corpus/ndinsight/CHAT.PLNC`
and `CHATUI.PLNC` are older than ndchat's (CHATUI now includes `VTKEY:DEFS`); the gate still builds the old ones.
Now a lasting test: ndchat's current five sources are in `tests/corpus/ndchat` with the real PLANC-100 F
objects in `tests/nd100-golden/ndchat`, and `e2e_nd100` (list `ndchat_object`) fails when ours differ.

The ND-500 (measured 2026-12-10): the real PLANC-500 G under nd500x compiles the same five sources with 0
diagnostics (the same line counts), with ndchat's ND-500 `VTKEY:DEFS` (copied to
`tests/corpus/ndchat/include/500`) and the other include files of `tests/corpus/ndchat/include` put in the
user folder with parity. Ours (`planc`, then `nd500-as -L`) gives the real object for all five, byte for byte
as `bytes_nd500` compares them, with no change to the compiler. The real objects and listings are in
`tests/bytes/golden/ndchat` (a folder of their own: the names are those of the older `tests/corpus/ndinsight`
copies); `bytes_nd500` builds the five from `tests/corpus/ndchat` (`-I include/500`, then `-I include`) and
fails when one differs (checked: one constant changed in CHATLIB's text in a scratch build fails it).

### D53 - A list one word later than the real one in front of the value of a relation (CLOSED 2026-12-10)

**Closed 2026-12-10.** Measured with ten probes `tests/oracle100` VJ115 to VJ124 (`n > 3 =: f`, the
jump behind `SAA 1` 115 to 124 words past the call of 5INIT, the oldest word of the list; PLANC-100 F,
one boot): at 115 to 121 no list stands in front of that jump, at 122, 123 and 124 the list stands in
front of it (`SAA 1 ; JMP (over the list) ; the list ; JMP (end) ; SAA 0`), and never in front of
`SAA 1`. The rule built: in front of that jump the limit is 122, two words less than 124, as for a skip
and its jump (`item.ahead = 2`, `bool_value` in `src/planc/be-nd100/emit100_data.inc`). PKQ1's jump stands at
120 in the final addresses; the limits count in the addresses of the first pass, before the two
shortenings, and with the rule PKQ1 is the real object (its first-pass count was not printed). VJ122 and VJ123 were not the real objects before the change
(failing first); PKQ1 and VJ115 to VJ124 are in `must` of `e2e_nd100`. Not measured: a relation of
32-bit or REAL values as a value (other code, other rules); whether the room asked for is the jump and
the `SAA 0` behind it or something else - the probes do not tell. Measurement:
`docs/measurements/bit-rows-2026-12-10.md` section 4.1.

The text below is the entry as it was opened.

Probe `tests/oracle100/PKQ1` (a row of bits in a packed record, D8 of `docs/PLAN.md`;
`docs/measurements/bit-rows-2026-12-10.md` section 4). Ours runs and prints the real text (`1 1 0 1`) and
every instruction of the program is the real one, but the first list of the main program stands one word
later: the call of 5INIT (listing 666) is `JPL I * 171` in the real object (its word at 1057), ours `JPL I
* 172` (e2e_nd100: "word 665: plain 135172, the other has plain 135171"; all addresses octal).
The real code of `n > 3 =: v.i2(n + 1)` (PKQ1.CODE 1051-1075): `LDA I n ; SAT 3 ; SKP DT LST SA ; JMP
(false) ; SAA 1 ; JMP (over the list) ; the list ; JMP (end) ; SAA 0`. The list goes in FRONT of the `JMP`
that ends the TRUE arm of the relation, at 120 words past the oldest word (the call of 5INIT at 666); there
was no list in front of the `SAA 1` at 119. Ours writes `SAA 1 ; JMP (end) ; JMP (over the list) ; the
list ; SAA 0`: it puts the list in front of the label of the FALSE arm at 121 (`pool_first_limit`,
`src/planc/be-nd100/emit100_regs.inc`, POOL_LIMIT 124). One probe gives only that the limit in front of that
`JMP` is 120 or less, not the rule. To close: probes with that `JMP` 117 to 123 words past the oldest
word, as QA118 to QC119 did for the skips of a relation between 32-bit values. PKQ1 is on the open list
of `e2e_nd100` with this entry.

### D54 - The list after the one in front of the jump behind SAA 1 stands 12 words earlier than the real one (CLOSED 2026-12-11)

**Closed 2026-12-11.** Measured with five probes `tests/oracle100` VK1 to VK5 (PLANC-100 F, one boot):
VJ123 with a local `g` for `f`, so the list stands in front of the jump behind `SAA 1` (real 666, the
list 667-671, `JMP * 2` at 672). VK1: 80 stores into a local behind the relation, and no list at all
until the end of the program - a word for that jump would have given a list with nothing to write
(`JMP * 1`) 124 words on, which ours wrote (1065). VK2 to VK5: `n =: w` behind 0 to 3 of those stores;
the jump of the next list stands 124 words past `STA I w` each time (676/1072, 700/1074, 702/1076,
704/1100). Rule: the jump behind `SAA 1` of a relation as a value puts no word on the list (built:
`item.near` in `bool_value`, `src/planc/be-nd100/emit100_data.inc`, as for the jumps inside a relation of
32-bit values). The jump of an IF whose target came keeps its word (P4, PF01). VK1 to VK5 and PKQB
failed first and are now the real objects, all in `must` of `e2e_nd100`. Not measured: a list between
that jump and `SAA 0`.

The text below is the entry as it was opened.

Probe `tests/oracle100/PKQB` (rows of bits in records, D8; `docs/measurements/bit-rows-2026-12-10.md`
section 5). Ours runs and prints the real text; the first list (in front of the jump behind `SAA 1` of
`n > 3 =: v.i2(n + 1)`, D53) is the real one, but the next list stands 12 words earlier: e2e_nd100 says
"word 1116: plain 050157, the other has plain 050173" (the `LDT *` of the first store behind the
relation; all addresses octal). The real list stands at 1312 in front of a `BLDA 0 DA`, 123 words past
that `LDT` (1117), the oldest word written in it. Ours writes it in front of the `JAZ` of the next IF,
because the short `JMP * 2` behind the first list (real 1102, its target `SAA 0` one word on) is the
first entry of our next list and counts as its oldest (`pool_oldest`, `pool_first_limit`,
`src/planc/be-nd100/emit100_regs.inc`). So in the real compiler that jump does not hold the next list back,
while the jump of an IF whose target came does (PF01, P4 of `pool_write`). One probe does not give the
rule (not counted at all, or counted from a later place). To close: probes with a long program behind
`n > 3 =: f` that has a list in front of its jump, the next list's oldest word moved word by word.
`PKQG` (PKQB without that statement) is the real object in `must`; PKQB is on the open list of
`e2e_nd100` with this entry.

### D55 - `:=:` and NEW on the ND-100: the measured forms built, the rest refused by name (OPEN, 2026-12-23)

`value :=: place` stores the value and its value is the old content (ir.h IRX_CHANGE), not an
exchange. Built (`change_statement`, `change_value` in `src/planc/be-nd100/emit100.c`): a
one-word data-element as the place with a data-element or word element as the value (LDA I old ;
LDT value ; STT I place, also as a value); a word element as the place with a constant, a
data-element or a word element as the value, as a statement (old content into a word of the stack
element, the store, LDA of the word). Probes `oracle100/BE10`, `SW02`, equal to PLANC-100 F.
NEW ... IN an array (5NEW, one word of the stack element taken; behind it JPL I (5ERET also under
a handler, real-compiler-faults.md 2.48) and DISPOSE (5DISPOS): `SW04`, `SW05`, tutorial T1202,
T1207 (`new_value`, `dispose_statement`).
**Built 2026-12-23 (second round), each equal to PLANC-100 F, object and program file, on the
e2e_nd100 list:**
- a value worked out into an element place, as a statement (`j + 1 :=: ia(4)`: the value into a
  word of the stack element, the old content into a second, LDA ; STA ,X I ; LDA; count word 2):
  `oracle100/SW06` (`change_worked`, emit100_data.inc);
- NEW without IN (SAA bytes ; JPL I (5DEMAND ; JPL I (5ERET): it takes ONE word of the stack
  element, given back at once, whatever the size and however many NEWs - count word one more than
  without it for records of 2 and 6 bytes (`SW07`, `SW08`: 4; the same routine with NIL gives 3),
  6 for two NEWs of 4 and 10 bytes with a local (`SW09`), 1 in a main program (`SW10`), tutorial
  `T1210` (copied into oracle100);
- pointers to arrays and BYTES (DBP1): the descriptor is three one-word words on the ND-100 (lower.c
  desc_word now takes the word size from the target, a third of frame_desc; the ND-500 keeps 4).
  `ADDR a =: ap` is the array-argument code and STF I ap; `NIL =: ap` is STZ I ap, the first word
  only (real-compiler-faults.md 2.49); `IND(ap)(c)` LDX I ap ; AAX c ; LDA ,X 0, with a data-element
  RADD SA DX (A holds it) or LDT I i ; ... ; RADD ST DX; stores the same with STA ,X 0; `IND(bq)(c)`
  SAX c ; LDT I bq ; LBYT: `oracle100/SW03`, `DBP1` (ptr_elem_x, desc_ptr_store in emit100_data.inc).
**Still refused, each by name:** an element place used as a value; a place of the frame; NEW of an
array type; NEW without IN under a handler; NEW under a handler in a routine inside a routine;
through an array pointer: an index that is worked out, a BYTES element with an index that is not a
constant, a store into BYTES, the constant 0 stored, an element while another operand waits in A,
a pointer imported, inside a record or in a routine, one pointer stored into another.

### D56 - Tutorial T1209 differs on the ND-100: a record pointer that X holds is loaded again (BUILT 2026-12-24)

**Built 2026-12-24** after eight probes of its own on PLANC-100 F (tests/oracle100 QL01 to QL08, real objects in
tests/nd100-golden): when X holds the value of a one-word pointer data-element of the module because it was just
loaded for a component (a store into it or a load from it), the value of a store statement `q =: place` is COPY SX
DA - into a plain pointer (QL02, QL06, QL08) or a component (QL01, QL03 to QL05); another pointer is LDA I (QL07).
emit100.c `statement_eval`. T1209 and QL01 to QL08 are on the must list of e2e_nd100. Not measured, the general way:
other reads of such a pointer (a relation, an argument, OUTPUT). The entry as it was opened:


T1209 compiles since the linked lists were built (gaps page, "Moves of the round after"), and its
object differs from PLANC-100 F's in ONE place, lines 27-28 `last.link =: q.link ; q =: last.link`:
F writes `LDX I q ; STA ,X 1 ; COPY SX DA ; LDX I last ; STA ,X 1` (real code 1071-1075, X still
holds q after the store into q.link, so q comes from X), ours writes `LDA I q` for the second
statement. The same rule is built for DISPOSE and for INSERT/APPEND/REMOVE (`rec_ptr_in_x`); for
the value of an ordinary store it is not. Seen in this one program only: a probe of its own is
needed before it is built. T1209 is on no e2e list.

### D57 - A component of a record inside a record of the module: F moves X to the inner record first (BUILT for one level, 2026-12-24)

**Built 2026-12-24, one level in a record of the module.** New probes tests/oracle100 RLZ1 to RLZ4 on PLANC-100 F
(0 diagnostics, run): the inner record at word 0 writes no AAX (RLZ1: LDX * ; LDA ,X 0, and LDX * again for the
plain r1.c behind it), at word 3 AAX 3 on both sides of a sum and for a store (RLZ3); X is loaded again for every
use. The front end marks such a component rec_nested with rec_inner (src/planc/fe/lower.c field_place, as for
REAL8 before), the back end writes LDX * ; AAX i ; op ,X k (src/planc/be-nd100/emit100_rec.inc RC_NESTED), one
word or a 32-bit pair (the phase-R program ECHOUD line 93 `0 =: myaddr.sin_addr.in_l1` is LDD * ; LDX * ; AAX 2 ;
STD ,X 0 in F). RLY9, RLY10, RLZ1, RLZ3 are on the must list of e2e_nd100 (seen differing before), ECHOUD on the
object list. **Still refused by name:** deeper nesting (RLZ2: F adds each word on its own, `r1.s.d.p` is LDX * ;
AAX 2 ; AAX 1 ; LDA ,X 0 - the IR holds one inner offset) and a record inside a record behind a pointer (RLZ4:
LDX I rp ; AAX 1 ; LDA ,X 0 - the IR has no mark for it). Both measured, real objects in tests/nd100-golden.

The entry as it was opened:

Found when the record layout was fixed (T5; tests/oracle100 RLY9, RLY10, real objects measured 2026-12-24).
`r1.s.v` with `s` a record component at word 2 of the module record r1 is, in PLANC-100 F, LDX * (the word with
r1's address) ; AAX 2 ; LDA ,X 0, and `r1.s.w` LDX * ; AAX 2 ; LDA ,X 1; the stores `11 =: r2.s.v` are SAA 13 ;
LDX * ; AAX 2 ; STA ,X 0 (RLY9 real code 533-535 for the first; the others in the same listing). A plain component of r1 stays LDA ,X 4.
Ours writes LDX * ; LDA ,X 2 - the same address, other words, so RLY9 and RLY10 run right and differ in the
object. Seen in two programs of one form; the rule for a record at word 0, deeper nesting and a pointer to the
outer record were not measured. Not built; RLY9 and RLY10 are on no e2e list.

## The tutorial programs ours does not compile or run (T numbers), found by the gate `tutorial_nd500` on 2026-10-13

The gate `tutorial_nd500` (card T46; `src/ndtools/ndlink/tests/e2e_nd500.c` in its tutorial mode) puts every program
of `tests/tutorial/MANIFEST` that has a real output through ours for the ND-500 and compares what it prints
with what the real PLANC-500 G's program printed. First run: 174 programs, 131 with a real output, 106
print the same, 25 not. `T1207` was fixed the same day (NEW and DISPOSE do not call the handler in force,
probe `tests/oracle/be/ND01`). The 24 that are left are refused by `planc` by name; each is a line of
`tests/tutorial/OPEN` under one of the entries below, and the gate fails when one of them starts to pass
until its line is taken out. Every one is a construct the real compiler takes: one card each, probe first.

### T1 - The value of OUTPUT and of INPUT is not built (BUILT 2026-10-14 for the ND-500 and the host)

**Built 2026-10-14** from probes `tests/oracle/be/SU02`, `IN01` and `IN02` on PLANC-500 G, which are
the real objects and domains and are in `e2e_nd500`: INPUT is the parameter block of OUTPUT, `CALL
#INI4` or `#INBY`, and for a number the copy back `R := B.10B; W MOVE R.44B,place`; the value of
either is W1 behind the call. The tutorial programs `ch04/T0405`, `ch04/T0407` and `ch08/T0811` pass.
`docs/be-nd500/byte-differences.md` 42; unit case `be_nd500.input_and_io_value`.

**INPUT on the host built 2026-10-14:** `#INI4` and `#INBY` were read from the real library's code in
the domain of `IN01` and written out in `src/planc/runtime/planc_io.c` (each step with its address); `#INBYT`
makes monitor call 1B through ndmonlib. Probe `IN04` measured what a program reads under nd500x when
the harness types a line: the bytes of the line and a carriage return, no line feed. `e2e_host` runs
SU02, IN01 and IN02 with the oracle's standard input (the `input=` line, then `EXIT`); the tutorial
programs `ch04/T0407` and `ch08/T0811` pass in `tutorial_host`. Refused by name, not measured: INPUT into a parameter
(PLANC-500 G refuses an INTEGER value parameter with `ILLEGAL DATA TYPE "INPUT"`, probe `IN03`, and
so does ours since 2026-10-14 - IN03 is in `tests/oracle/MANIFEST`), into an element of an array of
the frame, a place that is not an INTEGER of four bytes; the value anywhere but first in its
statement; the ND-100. **Built 2026-10-18** (PLAN.md D1, probes `be/IN06` to `IN13`, equal to PLANC-500 G):
INPUT into a BYTES parameter, an INTEGER READ WRITE parameter, and an INTEGER or BYTES component of a
record of the frame, behind a pointer, in an element of an array and in a record WRITE parameter.

The entry as it was opened:

Measured 2026-10-13 for OUTPUT (probe `tests/oracle/be/SU02`, kept with its real listing and object, in no
byte or run list because ours does not compile it): `OUTPUT(1,'I',12345) =: n` is the call as for the
statement and then `W1 =: n` - `CALL #UTI4; IF K RET; W1 =: n`. The value is the number of characters
written: the program prints 12345 and 5, abc and 3. INPUT was not probed.

`OUTPUT(1,'I',12345) =: n` (`ch04/T0405`), `INPUT(1,'I8',n) =: got` (`ch04/T0407`), `INPUT(1,'A8',who) =: got`
(`ch08/T0811`): "not compiled yet: this standard routine". The statements without `=:` are built.

### T2, T3, T4 - SUCC and PRED, FOR IN REVERSE over a list, FORCE to an enumeration (ALL THREE BUILT 2026-10-13)

**Built 2026-10-13** from probe `tests/oracle/be/SU01` on PLANC-500 G, which is the real object and domain
and is in `e2e_nd500` and `e2e_host`: SUCC and PRED are the value plus 1 and less 1 through a register,
never in place (`W1 := light; W1 + 1B; W1 =: light`); FORCE of a word to an enumeration type does nothing
to the value (`W MOVE w,c`); a list IN REVERSE keeps the order of its items and counts each range down
(`3 2 1 7 12 11 10` for `1:3, 7, 10:12`). The tutorial programs `ch07/T0708`, `ch07/T0711` and `ch06/T0603`
pass. `docs/be-nd500/byte-differences.md` 39. Not built: the ND-100 (not measured); FORCE of a CONSTANT to
an enumeration (the real compiler warns `ILLEGAL DATA-ELEMENT TO BE CONVERTED`; ours refuses with another
text). The three entries below are as they were opened.

### T2 - The standard routine SUCC is not built

`SUCC light =: light` with `light` of an enumeration type (`ch07/T0708`): "not compiled yet: this standard
routine". PRED was not tried.

### T3 - FOR ... IN REVERSE over a list of values and ranges is not built

`FOR i IN REVERSE 1:3, 7, 10:12 DO` (`ch06/T0603`). The same list without REVERSE is built.

### T4 - FORCE to an enumeration type is not built

`w FORCE colour =: c` (`ch07/T0711`): "not compiled yet: CONVERT or FORCE to or from this type".

### T15 - One row of an array of BYTES as a text is not built (BUILT 2026-10-14)

**Built 2026-10-14** from probes `tests/oracle/be/BR01` (an array of the module) and `BR02` (of the frame) on
PLANC-500 G, which are the real objects and domains and are in `e2e_nd500` and `e2e_host`. The row is a part
of an array whose address for index 0 is the byte element (i, 0): PLANC-500 G builds its descriptor in twelve
bytes of the frame - the index times the row length first, then highest, lowest, `BYn LADDR array(Wi)` - and
uses it for OUTPUT (`BY BMOVE` into the block) and for a text move (`W SUB3; W ADD3; W INCR` into the eight
bytes of the move; a target row's twelve bytes come before the source). The tutorial program `ch08/T0810`
passes. `docs/be-nd500/byte-differences.md` 43; unit case `be_nd500.bytes_row`. **2026-10-18:** a row as a BYTES
parameter of a routine is built too (probes `be/RW01`, `RW02`). Refused by name, not measured: a row on both
sides of one move, a row of an array parameter (PD1), the ND-100.

The entry as it was opened:

`OUTPUT(1,'A',town(i))` with `BYTES ARRAY : town(1:3,1:6)` (`ch08/T0810` line 8): "not compiled yet: this kind
of array or this number of indexes". Found when the start value of that array (T5) was built: the program
now gets as far as this statement. Not measured on the real compiler yet.

### T5 - Start values of four kinds (BUILT 2026-10-13)

**Built 2026-10-13** in the front end (`init_nested` in `src/planc/fe/lower.c`, the ND-500 layout): the image is
filled type by type - an array element by element in the order of the first index, a record component by
component, a row of BYTES from a text. Probe `tests/oracle/dcl/SV01` has all four kinds and is the real
object, data area included; the tutorial programs `ch08/T0802`, `ch09/T0902` and `ch09/T0909` pass
`tutorial_nd500`; `ch08/T0810` gets past its start value and stops at T15. Unit case
`be_nd500.start_values_nested`. Not built: a component of some bits or one declared `= another` inside such
a start value. The text below is the entry as it was opened.

**ND-100, 2026-12-24: the record layout measured and fixed** (tests/oracle100 RLY1 to RLY11, F's data words; the gaps page
section "Moves of 2026-12-24"): every component starts on a word, a record as a component too (ours put it at the
next byte: layout.inc, TY_RECORD); BYTES with lowest index 1 have the unused byte in front, as ours had. Start values
of such records are built for BYTES of one dimension with lowest index 0 or 1 and records inside (lower.c
`init_nested`): SVC, RLY1, RLY3, RLY6 equal F's objects; RLY9, RLY10 differ (D57). T0902 gets past its start value and stops at
OUTPUT of a BYTES component of an array of records (refused by name). Still refused: an array other than BYTES as a
component with a start value, BYTES with another lowest index.

**ND-100, built 2026-12-14** for what PLANC-100 F was measured on (`docs/measurements/real-programs-2026-12-14.md`,
section "start value"): an array of arrays (`tests/oracle100` SVA), an array of records of whole-word components
(SVB), an array of BYTES rows with the unused byte in front (SVD) - objects equal to F's. **Still refused on the
ND-100:** a record component that is not a whole word at a word, or that is an array. Measured (SVC, F's data
words): for `book : b1 := ('PLANC manual', (1986, 5, 17), 310)` F puts the INTEGER2 at byte 14 and each INTEGER1
in a word of its own (words 000120B ... 066000B 003702B 000005B 000021B 000466B); our record layout puts the
INTEGER2 at byte 13. That is a fault of the ND-100 record layout, not of the start value; open.

An array of arrays `INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))` (`ch08/T0802`); an array of BYTES
`BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')` (`ch08/T0810`); a record with a text and a
record inside `book : b1 := ('PLANC manual', (1986, 5, 17), 310)` (`ch09/T0902`); an array of records
`pair ARRAY : pt(1:2) := ((1, 2), (3, 4))` (`ch09/T0909`): "not compiled yet: this kind of start value".

### T6 - A text stored into a BYTES component of a record, and into a part of a BYTES (BUILT 2026-10-13; the unmeasured forms stop by name)

**Built 2026-10-13:** a BYTES that is a component of a record as the target or the source of a text move
and as the text of OUTPUT, for a record of the module, of a routine, behind a pointer, an element of an
array of records and a name inside USING (`'Kari    ' =: p1.pname`, `'Power supply' =: partname`,
`'Anne  ' =: folk(1).hname`). Probe `tests/oracle/be/TM02` is the real object and domain; the tutorial
programs `ch09/T0904` and `ch09/T0907` print what the real programs print; `ch09/T0901` gets past its
text stores and stops at T8. `docs/be-nd500/byte-differences.md` 37. Not measured, refused by name: a
BYTES component of a record that lies inside another record of the module; the ND-100.

**Built 2026-10-13 as well:** a PART of a BYTES of the module with constant bounds as the target and as
the source: `'abracadabra' =: magic(5:15)`, `magic(9:13) =: word`, a part into a part. Real code: `W1 := 5B;
BY2 LADDR magic(W1); W2 =: B.40B; W3 := 17B; W3 + -4B; W3 =: B.34B; IF < GO; W1 CLR; W2 CLR; BY SMOVE
literal,B.34B` - the length is worked out when the program runs, and the descriptor lies in a temporary
of twelve bytes beside eight that stay unused. Probe `tests/oracle/be/TM03` is the real object and domain;
the tutorial program `ch08/T0805` passes. `docs/be-nd500/byte-differences.md` 37.

**Open, stops the compile by name (not measured):** a part whose bounds are not both constants; a part of
a BYTES of a routine, of a BYTES parameter or of a BYTES component.

### T7 - A whole array stored into an array that is not BYTES, and one value into such an array (BUILT 2026-10-13)

**Built 2026-10-13** from probe `tests/oracle/be/WM01` on PLANC-500 G: the machinery of a text move with
the size of an element - `W SMOVE` / `H SMOVE` for `a =: b`, `W2 CLR; W3 := 7B; W3 SFILL descriptor` for
`7 =: a` - the length counted in elements, the lowest index added in bytes. Arrays of words and of
halfwords, of the module (lowest index 0 and 1) and of a routine. `WM01` is the real object and domain and
is in `e2e_nd500`; the tutorial program `ch08/T0806` passes. Unit case `be_nd500.whole_array_store`;
`docs/be-nd500/byte-differences.md` 41. Stops by name, not measured: a value that is no constant stored
into such an array; an array parameter on either side; the ND-100. The entry below is as it was opened.

`a =: b` with both `INTEGER ARRAY` (`ch08/T0806`).

### T8 - Two BYTES, or two records, compared as a whole (BYTES as a value BUILT 2026-10-14; records = and >< BUILT the same day)

**Records, `><`, 2026-10-14:** probe `tests/oracle/be/RQ02` on PLANC-500 G - `a >< b` is the loop of
`a = b` with the result read from K the other way round (the set relation 1), as a value (`CLRK; ..;
IF = GO; SETK; W LOOPI; IF -K GO; W SET1`) and in an IF. The real compiler clears R at the head of
that loop (a label only the LOOPI reaches), so behind it R := B.10B comes again: built in
`setrel_code`. RQ02 is the real object and domain and passes `e2e_nd500` and `e2e_host`. **Built 2026-10-18** (PLAN.md D5): records behind a pointer of
the module, record parameters and elements of arrays of records, as either side (probes `be/RK02` to `RK08`,
equal to PLANC-500 G; `src/planc/fe/lower.c` `record_operand`, `src/planc/be-nd500/regs.inc` `setrel_code`). `<` `>` `<=`
`>=` between records are `ILLEGAL DATA TYPE "<"` in the real compiler (probe `RK01`) and in ours.
**Built 2026-10-21** (PLAN.md D5, `docs/measurements/nd500-d-items-2026-10-18.md`): a pointer that lies in
the frame (`RK09`, `RK15`), a record inside a record of the module, the frame or behind a pointer, also at
offset 0 and as a parameter component (`RK10`, `RK11`, `RK13`, `RK14`, `RK16`, `RK17`, `RK18`), and an
element with a data-element index beside `><` (`RK12`); all equal to PLANC-500 G. **Built 2026-11-28:**
a record inside an ELEMENT of an array of records on the left, a record of the module on the right
(`rb(2).q = a`, `rb(k).q >< a`; probe `RK19`, in `MATCH` and both e2e gates): the address is taken
again at the head of the loop in fixed registers (`W3 := off; BY RLADDR rb(W3); BY2 LADDR R.4B;
W2 =: B.tmp`), the count in W4, the right side in BY2 (`src/planc/be-nd500/regs.inc`, `addr_side_elem`;
faults 2.41). **Built 2026-11-28 (C3):** such a side on the RIGHT with a record of the module on
the left (`a = rb(2).q`, `a >< rb(k).q`; probe `be/RK20`, prints `TF`, in MATCH, `e2e_nd500` and
`e2e_host`): `W2 := count; BY1 := a(W2); W2 := off; BY RLADDR rb(W2); BY4 LADDR R.4B; W4 =: B.tmp;
W3 := count; BY3 := IND(B.tmp)(W3); BY1 COMP BY3`, with a data-element index saved as for RK19
(`src/planc/be-nd500/regs.inc`, `setrel_loop`). **Built 2026-11-30 (C3):** `be/RK21` (such a side on both sides,
prints `TF`: the right address in W4 and BY3, `W3 =: B.tmp`, the count in W2, `BY2 := IND(B.tmp)(W2)`)
and `be/RK22` (beside a record inside a record of the module, prints `FT`: with the element on the left
`R := w; BY3 LADDR R.4B; W3 =: B.tmp; BY2 := IND(B.tmp)(W4)`; with it on the right, after the left
side as RK10, `W3 := B.save; BY RLADDR rb(W3); BY2 LADDR R.4B; W2 =: B.tmp; W2 := B.idx;
BY4 := IND(B.tmp)(W2); BY1 COMP BY4`), equal to PLANC-500 G byte for byte, real domains in
`tests/ndlink/order`, in MATCH and both e2e gates (faults 2.41). **Not measured, refused by name:**
on both sides with a data-element index on the RIGHT; beside a record inside a record of the module
with a NUMBER index on the right; beside any other side; with `< <= > >=` (`ILLEGAL DATA TYPE`,
`RK01`).

**Built 2026-12-22: two BYTES in a condition** (`IF s = 'hello' THEN`, the jump on false): probe
`gen/GEN28` line 14 on PLANC-500 G is `W1 CLR; W2 CLR; BY SCOPA s,text,0B; IF >< GO` past the THEN
part - the value form without its word and its W SET1 (`src/planc/be-nd500/regs.inc`, `val_jump`,
IRX_TEXTREL). GEN28 is equal to G byte for byte and in `tests/bytes/MATCH`. **Not measured, refused
by name:** a jump taken when the relation is TRUE (under OR, or a NOT around it); `><` and `<` in a
condition.

**Built 2026-10-14: two BYTES as a value** (`=`, `><`, `<`; BYTES of the module or of a routine, or a text):
the new node `IRX_TEXTREL` (`src/planc/ir/ir.h`), made by `relation` in `src/planc/fe/lower.c`, written by `val_textrel`
in `src/planc/be-nd500/regs.inc` exactly as measured below. Probe `tests/oracle/be/TR01` is the real object and
domain and is in `e2e_nd500`; the tutorial program `ch08/T0809` passes. Unit case `be_nd500.bytes_relation`.
Still stopping by name: two BYTES in a CONDITION, `<=` `>` `>=`, other sides; the host back end refuses
the node by name. **Built 2026-10-14 as well: two records compared with `=`** (records of the module or of
the frame): the set relation's byte loop over the size of the record (`relation` in `src/planc/fe/lower.c` makes
an `IRX_SETREL`). Probe `tests/oracle/be/RQ01` (records of 16 and 6 bytes, equal and not, of a routine) is
the real object and domain and is in `e2e_nd500`; `ch09/T0901` passes. Unit case `be_nd500.record_relation`.
`><` and other places of records stop by name (not measured).

`OUTPUT(1,'L',p = q)` with `p` and `q` BYTES (`ch08/T0809`), and `IF p1 = p2` with two records
(`ch09/T0901` lines 21 and 23): "not compiled yet: this kind of data-element in an expression".

**Measured 2026-10-13 on PLANC-500 G, not built** (the listings of the two tutorial programs, compiled
into a work folder; no probe of its own yet):
- Two BYTES as a VALUE (`p = q`, `p < q`, `p >< q`, `p = 'apple'`, each in `OUTPUT(1,'L',..)`): a word of
  the frame gets the result. `W STZ B.34B`; the descriptor of each side as for a text move (`W ADD3 address
  for index 0,1B,B.30B; W MOVE 5B,B.24B`, a literal has its descriptor in the data); `W1 CLR; W2 CLR;
  BY SCOPA B.24B,B.40B,0B`; then the jump with the OPPOSITE relation over `W SET1 B.34B` - `IF >< GO` for
  `=`, `IF >= GO` for `<`, `IF = GO` for `><`; then `W1 := B.34B`. The result word is a new word of the
  frame; the first descriptor takes the free eight bytes of an earlier move. The program prints F T T T.
- Two records in a condition (`IF p1 = p2`, records of 16 bytes): a loop over the BYTES of the record -
  `W STZ B.34B; top: W2 := B.34B; BY1 := p1(W2); BY3 := p2(W2); BY1 COMP BY3; IF >< GO not equal;
  W LOOPI B.34B,17B,top`.
- Not measured: two BYTES in a CONDITION (`IF p = q`), `<=` `>` `>=`, BYTES of different lengths, a
  BYTES component or a part as a side, records as a value.

### T9 - FOR over the members of a set that is a data-element is not built (BUILT 2026-10-14)

**IN REVERSE, the same day:** probe `tests/oracle/be/FS02` - PLANC-500 G warns `NOT IMPLEMENTED` at the
FOR and writes the forward loop (prints 1 4 6, 0 3 17 20; `docs/real-compiler-faults.md` 1.25). Ours
does the same: the warning in the front end, REVERSE not read by the lowering. On the way: a constant
member 0 is loaded as a word, `W1 := 0B` (line 22, `0 INSERT s`), where 3 is `BY2 := 3B`
(`bit_operand` in `regs.inc`). FS02 is the real object and domain and is in `e2e_nd500` and `e2e_host`.

**Built 2026-10-14** from probe `tests/oracle/be/FS01` on PLANC-500 G, the real object and domain, in
`e2e_nd500` and `e2e_host`. The control variable runs over every member the set TYPE can hold, from 0: an
enumeration to its last value (`W INCR d; W COMP2 d,6B; IF <<= GO`), a set of numbers to the last bit of its
words (`W LOOPI k,77B` for `INTEGER RANGE (0:40) SET` - so `k` ends at 64, outside its range; listed in
`docs/real-compiler-faults.md`). Each member is tested (`W1 := d; BI TEST set(W1); IF = GO`) and the body, a
local subroutine as for a list, is called for those in the set. Found with it and built: `d CONVERT INTEGER` of
an enumeration value is a LOAD into a register (`W1 := d; W1 =: n`), where an INTEGER is moved as it is (probe
`CV01`). The tutorial program `ch13/T1306` passes. `docs/be-nd500/byte-differences.md` 44; unit case
`be_nd500.for_over_set`. Refused by name, not measured: IN REVERSE, a set of more than eight bytes, the ND-100.

The entry as it was opened:

`FOR d IN free DO` with `free` a set (`ch13/T1306`): "not compiled yet: this kind of data-element in an
expression".

### T10 - A record store with an IMPORTED record on one side was refused (BUILT 2026-10-13; the heading below named the wrong cause)

**Built 2026-10-13.** The store into an element of an array of records was built already
(`W1 := i; W1 * 10B; BY2 LADDR dots(W1); BY BMOVE origin,W2.0B,10B`). What the tutorial program
`ch14/T1402` was refused for is that its `origin` is IMPORTED from another module of the same source: the
front end did not take an imported record as a record at a known place. The real code is the same
instruction with the outside name as its operand (`BY BMOVE ORIGIN,W2.0B,10B`, a DRF group). Fixed in
`record_base` (`src/planc/fe/lower.c`). Probe `tests/oracle/be/RI01` (two modules in one source: an imported
record into an array element, into a record of the module, and a record into it) is the real object and
domain; `T1402` passes. Unit case `be_nd500.imported_record_store`.

`origin =: dots(i)` (`ch14/T1402`): "not compiled yet: a store between records that lie like this".

### T11 - A routine named by an operator: the jump pass did not know its label (FIXED 2026-10-13)

**Fixed 2026-10-13.** The label of a routine of the module never leaves the object, so only its spelling
in our assembler text matters: a character that is no letter, digit or underscore is written `_xHH`
(`+++` is `p__x2B_x2B_x2B`; `own_routine_name` in `src/planc/be-nd500/emit.c`). Probe `tests/oracle/be/OP01` (two
such routines, alone and in a chain) is the real object and domain and is in `e2e_nd500`; the tutorial
program `ch10/T1012` passes. Unit case `be_nd500.operator_named_routine`. Not measured: an EXPORTED routine
named by an operator (what name the real object gives it).

`ROUTINE INTEGER,INTEGER (INTEGER) : +++(k)` and `1 +++ 2 +++ 3 =: n` (`ch10/T1012`): the back end writes
the label `p_+++:` and `src/planc/be-nd500/jumps.c` stops with "the length of this line is not known". The name
needs a form the assembler and the jump pass take; what the real object calls the routine was not looked up.

### T16 - `++` on a pointer added 1 byte, and FOR with a pointer over an array gave it index values: WRONG CODE, found by the tutorial gate, FIXED 2026-10-13

Two places where ours compiled a program without a message and the program did something else than the
real one. Both showed in the tutorial program `ch12/T1206` once its line 13 (T12) compiled.
- **`++ ip` with `ip` an INTEGER POINTER.** PLANC-500 G: `W ADD2 ip,4B` - the pointer steps to the next
  element. Ours wrote `W INCR ip`, one byte on: the program printed 5120 where the real one prints 30.
  Fixed in the front end: `++ p` and `-- p` on a pointer to a type of n bytes are `p + n =: p` and
  `p - n =: p`. Probe `tests/oracle/be/AD02` (an INTEGER pointer up and down, a pointer to a record of 12
  bytes, to an INTEGER2, a pointer of a routine) is the real object.
- **`FOR ip IN ia` with `ip` a pointer.** PLANC-500 G: the pointer gets the address of the first element,
  the address of the last is kept in a frame word, the step is the element size, both compares are without
  sign. Ours gave the pointer the INDEX values 1 to 5, so the body wrote to the addresses 1 to 5. Built as
  the real compiler writes it; probe `tests/oracle/be/AD03` (lowest index 1 and 0, INTEGER2, an array of a
  routine) is the real object. Every other shape with a pointer as the control variable (IN REVERSE, over
  a parameter, over a range) now stops the compile by name: not measured.
`docs/be-nd500/byte-differences.md` 40. Unit case `be_nd500.pointer_steps`. The ND-100 keeps what it had:
not measured there.

### T12 - The address of a component of a record of the module (BUILT 2026-10-13)

**Built 2026-10-13:** `Wn LADDR R.offset` behind `R := the address of the record`, for a component of one
word. Probe `tests/oracle/be/AD01` is the real object and domain; the tutorial program `ch12/T1206` passes
(with T16). A component of another size was not measured and still stops the compile by name. The entry
below is as it was opened.

`ADDR(corner.py) =: ip` (`ch12/T1206` line 13): "an expression the register memory does not write"
### T17 - T1212: the "ND 500 TRAP" of the real compiler is its own stack overflow, after reads through a zero pointer (OPEN, measured 2026-12-11)

`ch12/T1212` (`INTEGER ARRAY : input := (42, 7, 19, 3, 25)`, then `FOR i IN input DO` on line 16). PLANC-500 G
prints the two messages of line 10 (T14) and then, twice, `ND 500 TRAP NO. 00000007633B  AT ADDR. 01000327565B`,
and no summary line. Measured under nd500x with `tools/oracle/planc500-oracle.sh` and `TRACEF` (the same four
messages as `T1212.diag`; compile trace of 405354 instructions):

1. The first wrong step is the compiler's own: the routine at 080145D8H is called from 080193B3H with its parameter
   0 (the caller takes it from word +0EH of the record at 08017200H, which holds 0) and reads through it,
   `W1 GETBF R.4B,$30B,$4B` at 080145E0H with R = 0, an address in segment 0. nd500x gives that protect violation
   (trap 36) to the compiler's own trap handler (08021A4BH, set up by the compiler, see H18), which calls the
   compiler's routine at 08003A46H with the number 7644B and then goes on with the next instruction. No message is
   printed for it.
2. The compiler goes on with what it did not get. Ten more reads through 0 follow (0801460CH, 0801A726H to
   0801A9B8H), then the routines at 0801ACCEH and 0801AF75H call each other with no end (0801ACCEH calls 0801AF75H
   at 0801AF6DH, 0801AF75H calls 0801ACCEH at 0801B055H; each round reads through 0 at 0801A4F3H, 0801ACD6H and
   0801B005H - 0801ACD6H is the same `W MOVE R.6B,B.54B` as in `real-compiler-faults.md` 4.10). 355 traps of this
   kind in all; the stack (B) grows by C4H bytes a round (frames of 78H and 4CH).
3. After about 115 rounds the `ENTS #170B` at 0801AF75H finds B + demand at or above TOS (B = 08005D68H, TOS =
   08005E08H): a stack overflow, trap 27; nd500x calls a handler for it only when it is enabled. Its handler at 080219A9H loads 7633B
   (0F9BH) and prints the message. So `7633B` is the compiler's number for trap 27 (7600B + 27; the protect violation
   in step 1 was given 7644B = 7600B + 36) and `01000327565B` = 0801AF75H is the ENTS that overflowed. The second,
   equal message comes from a second overflow at the same ENTS.

**Cause:** the real compiler follows a zero pointer after the array named INPUT with a start value.
Not checked: whether an nd500x CPU fault earlier in the compile put it there
(as in PKA01, H18) - only another CPU can tell. Not traced: which step
of the compiler should have filled word +0EH of the record at 08017200H. **Not sure:** what follows the first read
depends on how the protect violation is handled. Under nd500x the compiler's handler is called and the compiler
goes on; whether SINTRAN III on the machine does the same here or stops the compiler at the first read is the open
question of H18 (DCL06: the work user GUEST was stopped at the first read, SYSTEM got all messages). So the two
TRAP messages in `T1212.diag` are what the compiler prints under nd500x. **Ours:** gives the two messages of line
10 and compiles on; it does not copy a stack overflow of the real compiler. Kept on `tests/tutorial/TEXT-OPEN` with
this entry; `real-compiler-faults.md` 4.11.

(`addr_known` does not name this address; `PLAN.md` phase 2 todo 4).

### T13 - Blanks in front of a macro parameter in double quotes (FIXED 2026-10-13; the heading below is how it was opened)

**Fixed 2026-10-13.** The refused parameter was `, "square(a + 1)"`: a parameter in double quotes with a
blank in front of the opening quote. The real compiler takes it (the tutorial program `ch15/T1504` prints
64; probe `tests/oracle/pre/MAC31` has one and several blanks, the first and the second parameter, and a
quoted parameter that holds a comma: 21 56 14). `read_actuals` in `src/planc/fe/macros.inc` now skips blanks in
front of an opening quote. `MAC31` is the real object and domain and is in `e2e_nd500`; `T1504` passes; unit
case `be_nd500.macro_quoted_parameter_after_blank`. Still refused, not measured: a double quote in the
MIDDLE of a parameter (`a"b"`), and text between the closing quote and the `,` or `)`.

`show('a + 1 squared is', "square(a + 1)")` (`ch15/T1504` line 27): "macro: a double quote inside a
parameter (what PLANC-500 does here is not measured)". The real compiler takes the program and it prints;
the measurement is the tutorial program itself.

### T14 - Programs the real compiler refuses and ours takes (three of the tutorial) (FIXED 2026-10-14)

**Fixed 2026-10-14**, both rules measured on PLANC-500 G and copied word for word (the probes are in
`tests/oracle/MANIFEST`, so `diag_text` holds them): (1) a parenthesised start value of a record with fewer values
than components is `ILLEGAL SYNTAX ")"` twice, with more it is `EXPECTS ")" ILLEGAL SYNTAX ","`, `IDENTIFIER
ALREADY SPECIFIED/DECLARED ""`, `ILLEGAL SYNTAX ")"` - also inside an array of records; an array may have fewer
values (probes `dcl/RS01` to `RS05`; `check_record_init` in `src/planc/fe/parse.c`). (2) An ARRAY at the outer level
named by a keyword or a standard routine and given a start value gets, after the warning, `MISPLACED STATEMENT ""`
(INTEGER ARRAY) or `MISPLACED STATEMENT "BYTES"` (BYTES); without a start value, or a plain INTEGER, only the
warning (probes `dcl/SN01` to `SN09`; `parse_declaration`).
Since 2026-12-11 (PLAN.md K3) this follows the real start-value code, not the first word: `08008C70` sends only a
name whose entry has class 9 to the array reader `08008F46`; a keyword or standard routine keeps its own entry
(not class 9), so its type goes to `08008D5B`, which jumps on the class of the TYPE entry through the table at
`08009E68` (4-byte addresses in the domain file: classes 0, 2, 3, 9, 11, 13, 14 to `08008E35`, MISPLACED
STATEMENT named by the type entry; 1 to `08008E1F`, NOT PREVIOUSLY DECLARED; 4-7 one constant value; 8, 10, 12
their own readers). An array type has class 9 (nd500x traces of SN01 and SN08), so the message names the type:
"" for a type built with ARRAY, "BYTES", or a TYPE name; the value is not read and the statement is skipped.
New probes on PLANC-500 G: `dcl/SN10` (REAL ARRAY), `SN11` (BOOLEAN ARRAY), `SN12` (named ELSE), `SN13` (BYTES with
bounds), `SN14` and `SN15` (TYPE names VEC and TXT: the message names them), `SN16` (a record: only the warning);
SN01, SN08, SN10, SN12, SN14 on PLANC-100 F the same (`tests/oracle100-fe`). `predeclared_array_value` in
`src/planc/fe/parse.c`. Still refused by name: other element types, BYTES ARRAY (G gives ILLEGAL SYNTAX ":=" for any
name there), TYPE names of other arrays, and all of it in a routine (G gives INITIAL VALUE ILLEGAL HERE "INPUT";
ours refuses start values in routines). An INTEGER ARRAY ARRAY named INPUT gives the same two messages on G but
the compile ends with no summary line; not a probe. `ch09/T0908`, `ch12/T1211`, `ch12/T1212` now get the real
messages. Both are listed in `docs/real-compiler-faults.md`.

The entry as it was opened:

`ch09/T0908`: `pair : pa := (1)` for a record of two components - the real compiler says `ILLEGAL SYNTAX ")"`
twice; ours compiles it. `ch12/T1211` and `ch12/T1212`: `INTEGER ARRAY : input := (42, 7, 19)` - the real
compiler warns `IDENTIFIER ALREADY SPECIFIED/DECLARED "INPUT"` and then says `MISPLACED STATEMENT ""`; ours
compiles it. Of the kind of B8. No gate holds these three yet: the tutorial gate only runs programs that
have a real output.

Also on `tests/tutorial/OPEN`, under entries that exist: `ch15/T1509` (`BYTES : built := $DATE`, B6),
`ch16/T1601` (REAL, B3), `ch16/T1605` (an inline assembly line, A1).

### PD1 - A BYTES ARRAY of two dimensions as a parameter, and a row or a byte of it (BUILT 2026-10-18, PLAN.md D2)

Probes `be/RW03` to `be/RW08` equal PLANC-500 G byte for byte (object and whole domain). The parameter is six
words: the address of the element (0,0), the lowest and highest first index, the length of a row, the lowest
and highest second index. The caller of a module array (also with the first index starting at 0, RW07) or of a
frame array (RW05) writes them one by one as for a one-dimensional array with another lowest index. In the
callee a row `t(k)` is built from the descriptor words (`W2 := len; W2 * k; W3 := lo2; W4 := hi2`, RW03, RW04)
and a byte `t(k,j)` is `W1 := len; W1 * k; W1 + j; BY2 := IND(B.24B)(W1)` (RW06); the product has the length
on the left and the index worked out FIRST (`W2 := len; W2 * W1`), which no other product has (RW08 shows the
ordinary one). Still refused by name: a BYTES ARRAY parameter passed on to another routine, a BYTES ARRAY of
the ND-100, one index on a BYTES ARRAY parameter other than as a row of text. Not measured.
An INTEGER ARRAY ARRAY parameter (4-byte INTEGER) with a module array as the argument is built since 2026-12-11
(probe `be/AQ01`, MATCH): the same six words; an element is `IND(B.24B)(W2)` with `W2 := len; W2 * i; W2 + j`;
MININDEX / MAXINDEX of the second dimension read the fifth and sixth word. A local INTEGER array of two
dimensions as the argument, other element types and passing the parameter on stay refused by name (not measured).
### PD2 - An array passed to a STANDARD routine (BUILT for one-dimensional INTEGER and BYTES arrays, 2026-10-18, PLAN.md D10; the rest OPEN)

Probes `be/SA01` to `be/SA04` equal to PLANC-500 G byte for byte (object and whole domain). Built: the parameter
of a `STANDARD` routine that is a one-dimensional array of INTEGER (4 bytes) or a BYTES is ONE word, the address
for index 0, no bounds travel; the callee reads an element as `IND(B.24B)(Wn)`; the caller of a module array
writes `W MOVE address,B.x` and passes `IND(B.x)` in the CALL list, of a frame array `Wn LADDR B.y; Wn =: B.x`;
the word `B.x` is a temporary of THREE words (the first is used; the routine's frame demand counts all three);
a parameter passed on to another STANDARD routine is copied `W MOVE B.24B,B.x` (SA03); two arrays and an array
beside a scalar or a worked-out value work in any order (SA02). `MININDEX` / `MAXINDEX` of such a parameter read
the words behind it, as the real compiler does (`docs/real-compiler-faults.md` 2.20).
Still refused by name ("a routine with this kind of heading", or the message of `array_argument`): an array of
INTEGER2, REAL or a record, a two-dimensional array, a WRITE array, a part of an array (`ia(2:3)`), an element
row of a BYTES ARRAY, as the parameter of a STANDARD routine. Not measured.
### PD3 - ADDR of a component behind a pointer, and of a component of an element of an array of records (CLOSED 2026-10-19, PLAN.md D11)

Closed: `AE17`, `AE19`, `AE21` (pointer in a register and not; components f, g, h) and `AE22` (constant, data-element and worked-out index; f, g, h) are byte for byte the real object and domain, and run natively. Rules and the table: `docs/measurements/nd500-addr-component-2026-10-19.md`. What was written here before:

Measured 2026-10-18, probes `be/AE10` to `be/AE20`. Built and equal to PLANC-500 G: an element of a local
array of 4 or 2 bytes with a number or a data-element index (AE10 to AE13), an element of a module array
whose index is an element or a component (AE14, AE15; the register of the index is the register of the
address, `W3 := ib(W4); W3 LADDR ia(W3)`), an operation as the index (AE16), a component of a record of
the frame (AE18), a two-byte component of a record of the module (AE20; `H3 LADDR R.10B`). Still refused by
name: `ADDR(rp.g)` with `rp` a pointer (AE17: the real compiler wrote `W4 LADDR W3.4B` because W3 still
held `rp` from the line before; what it writes when no register holds `rp` is not measured) and
`ADDR(ra(2).g)` (AE19: `W3 := 24B; BY RLADDR ra(W3); W3 LADDR R.4B`; the register rule for the index and the
result is not derived). Both probes have the real object and domain beside them and are named in
`tests/bytes/DOMAINS` as `refused`.

### PD4 - Two reads of one component of an element of an array of records in one expression: the register of the second index (CLOSED 2026-10-19, PLAN.md D6b)

Closed. PLANC-500 G reads the RIGHT operand of an instruction with the index first and the register of the value behind it (`W1 := 4B; BY RLADDR va(W1); W2 GETBF`), the left operand with the register of the value first (`W4 := 4B; BY RLADDR va(W4); W3 GETBF`); in a compare the worked-out index of the right side comes before the left read. Built in `packed.inc` (`packed_operand`) and `regs.inc` (`val_jump`); `PKV33` to `PKV38` equal, rule and table in `docs/measurements/nd500-packed-element-index-2026-10-19.md`. `++` / `--`, a `WRITE` / `READ WRITE` parameter and a FOR variable on an element with a worked-out index (`PKV35` to `PKV37`) were equal without a change.

What was open (before the fix): probe `be/PKV33`, the line `IF va(2).py + va(2).py > 5` (and the last line, `IF va(2).py = va(i).py`, where the real compiler works out the index `i` times the record size BEFORE it loads the constant index; ours loads the constant first): PLANC-500 G loads `W3 := 4B; BY RLADDR va(W3); W2 GETBF`, then `W4 := 4B; BY RLADDR va(W4); W1 GETBF` and adds `BY2 + W1`. Ours writes `W1 := 4B` and `W4 GETBF` for the second read: the index and the value of the second read take other registers (the real compiler gives the next index the register after the one the first read used, and the value the lowest free one). The rule for the choice is not derived; one probe is not enough to copy it. Everything else in the probe (line 22, `va(2).py + va(i).py =: n`) was not looked at because the first difference stops the comparison. The probe is on `tests/bytes/OPEN`, not in `MATCH`.

### PD5 - A component of some bits in MONITOR_CALL (PLAN.md D9, ND-500)

Measured 2026-10-18, probes `be/PKM01` to `be/PKM11` (the real object, domain and run). **Built:** a component of some
bits of a RECORD PACKED as a PARAMETER of `MONITOR_CALL` (a number or a name as the call), in a record of the module,
in the frame, behind a pointer and in an element of an array of records with a constant or data-element index
(`PKM01`, `PKM02`, `PKM04` to `PKM08`, `PKM10`, `PKM11`). PLANC-500 G passes the address of a byte that is NOT the
component's, the first byte that starts at or behind the component's first bit: `X LADDR R.K` with
K = offset of the pack word + ceil(s / 8), s the first bit counted from the top of the pack word
(`real-compiler-faults.md` 2.23). 31 one-bit positions (`PKM10`) and six widths (`PKM11`) fit. Not in `e2e_host`: the
host program cannot pass such an address.
**Also built (2026-10-19, `docs/measurements/nd500-d9b-d13b-2026-10-19.md`):** a component as the NUMBER of the call
(`PKM09`: `BY2 LADDR R.1B; W2 =: B.24B`, then `IND(B.24B)` as the number in the CALL), and a component of an element
whose index is worked out (`PKM12` `va(n+1).pc`, `PKM13` `va(n).pc`: the index takes its register first, then the
address register). Objects and whole domains equal to the real ones.
**Refused by name:** an element of a `BOOLEAN ARRAY PACKED` (`PKM03`: PLANC-500 G itself ends with
`ND 500 TRAP NO. 00000007633B` twice and no summary line, so there is no object to copy; the probe has its `.diag`
and no golden object, and is not in MANIFEST). Other widths of a component as the NUMBER, and a component as the
number of an element whose index is worked out, were not measured.

### PD6 - A relation between sets of which one side is worked out first: the words of the operands (FIXED 2026-11-28, found 2026-10-18 by PLAN.md D12)

**Fixed 2026-11-28:** `set_relation` (`src/planc/fe/lower.c`) keeps a worked-out side as a value; `setrel_setup` and
`setrel_worked_store` (`src/planc/be-nd500/regs.inc`) work it into a held register first, clear the flag, take the count,
store the held registers into new words of the pool in the order of the register numbers (NH02 settles the open
question below: it follows the registers, not the sides), then clear the count. Behind the loop the registers come
back in the order W1, W2, W3 (it was W2, W1, W3). Measured: `docs/measurements/set-relation-worked-side-2026-11-28.md`;
`real-compiler-faults.md` 2.38. NH01, NH02, NH04, NH06 are the real object. The history follows.

Probes `be/NH06` (plain routine: `(odds OR evens) = odds`, `odds = (odds AND evens)`, `(odds OR evens) = (evens OR odds)`),
`be/NH01`, `be/NH02`, `be/NH04` (the same relation in a routine and in a routine inside it, followed by a FOR). Sets of
one word, `INTEGER RANGE (0:20) SET`. The first difference is in every one of them and does not need a nested routine.
PLANC-500 G (`docs/measurements/nd500-for-and-nested-2026-10-18.md` section 3): the worked-out side stays in a register;
then the flag is cleared (`W STZ flag`), then the register is stored into a word of the pool, then the count is cleared
(`W STZ count`). The words are taken in the order flag, count, right operand, left operand, all from the pool of
temporaries (given back at the next statement without `keep_temps`: the limit of the FOR behind the relation lies at the
flag's word, NH02). Ours stores the operands first, into words of the frame that stay (`lower.c`, the two `new_local`
of `set_relation`), and takes flag and count behind them. Not derived: which register each side gets (W1 for the
left side in NH06 line 1, W4 in lines 2 and 3) and whether the word order "right operand, then left" follows the
registers or the sides - NH06 has one case with both sides worked out. Built is nothing; the four probes are on
`tests/bytes/OPEN`. The rest of what D12 asked (a front-end word that is not in `ir_hidden`, inside a routine inside
a routine) cannot be measured apart from this: the set words are the only such words (`set_bit` of a worked-out set
crashes PLANC-500 G, `real-compiler-faults.md` 4.12). `be/NH03` (FOR over a list in a routine inside a routine)
is the real object.

### PE1 - ND-100: two exported or imported names equal in 7 characters are refused (OPEN, measured 2026-10-19)

PLANC-100 F compiles them with no message and the BRF loader says `Redefinition. First applies  ABCDEFG....455`
(`docs/measurements/export-names-2026-10-19.md`, probes `oracle100-fe/EXS01`, `EXS02`, `EXS04`, `EXS10` to `EXS12`).
Ours stops in `mod_check_names` (`src/planc/be-nd100/emit100_mod.inc`) with a message that names the cause. Not built:
the object (not decoded for these probes; not verified whether both entry groups are written) and the
register-memory rule that two imported names must not be one place (a store into one would leave an old value
"known" for the other). Also not run: more than one module in one source file stays refused by our ND-100 back end,
so the probes are front-end probes only.

## J3 - The chat measurement scripts are not in the repository (opened 2026-10-19)

Plan item J3 (move the chat measurement scripts into `tools/`) was stopped. Of the scripts named in
the repository-hygiene note of 2026-10-13 (removed 2026-12-12), only `tools/oracle/chat100-run/decode.py` and `tn.py` are tracked. The 18 others
(`chat-*.sh`, `chat-*.py`, `chat-tn.py`) live in the scratch folder `~/npc-chat/scripts` of an earlier
session, with `sin/*.sh`; at least `chat-setup.sh` holds drive paths of that machine. They
stay outside until the owner says which are kept.

**Sorted 2026-12-11** (owner: sort and keep the useful ones; copied, nothing deleted there).

Kept, in `tools/chat/`, each run once on 2026-12-11:

| New file | From | What it does; the test run |
|---|---|---|
| `monscan.py` | `chat-monscan.py` | every monitor call instruction in a linked ND-500 domain, with its library module, from an `ndlink -v` log. Run on the chat client linked from `tests/bytes/golden`: 9 calls (512B x1, 513B x8, all in XMP-500-B02) |
| `real-link-chat.sh` | `chat-reallink.sh` | links the chat client or server with the real ND Linker B01 under nd500x from the real objects and libraries; how `tests/ndlink/chat/*.real-header` were made. Run: both domains made, no undefined entries, first 4096 bytes equal to the `.real-header` files but for byte 1 (the LINKLOCK, 02; today's nd500x varies it, `docs/ndlink/measurements.md`) |
| `run500.sh` | `chat-run500.sh` | runs one domain under `nd500x --monitor` with the monitor-call log on. Run on the server: placed, stops at 513B with "XMSG is not started in this host" |

Already in the repository, the same file but the name (`tools/oracle/chat100-run/`): `chat-decode.py`
(`decode.py`), `chat-tn.py` (`tn.py`), `chat-rawsay.sh` (`rawsay.sh`).

Dead, not copied:

| Script | Why |
|---|---|
| `chat-cmp.sh` | header compare of the chat domains; the test `ndlink_chat` (`src/ndtools/ndlink/tests/e2e_chat.c`) does it field by field |
| `chat-gates.sh` | gates in a private build folder that is gone; `tools/run-gates.sh` does it |
| `chat-ours.sh` | our chain for client and server; `tools/oracle/chat100-run/build-ours500.sh` and `ndlink_chat` do it; its build folder is gone |
| `chat-realcc.sh` | real PLANC-500 G compile; reads a source folder that is gone; `tools/oracle/planc500-oracle.sh` does it |
| `chat-setup.sh` | one-time setup of the old work folder; drive paths of the old machine |
| `chat-survey.sh` | one-time listing of the old WSL folders |
| `chat-monstatus.py` | ndmonlib state of a fixed list of calls; ndmonlib work, not this repository's (`metadata/mon_status.json` there) |
| `chat-monusers.py` | imports `nrfmods` from a scratch folder outside any repository |
| `chat-run3.sh` | calls scripts in the scratchpad of an old session, gone |
| `chat-sinpack.sh` | copies helpers from `~/npc-linkinfo`, gone; `chat100-run/prep.sh` makes the run folder for ND-100 |
| `chat-starttn.sh` | ND-500 form of `chat100-run/start100.sh` (adds START-SWAPPER); needs the run folder of `chat-sinpack.sh` |
| `chat-pair.sh` | ND-500 form of `chat100-run/pair100.sh`; same run folder |

Open: the owner deletes `~/npc-chat/scripts`.

## S1 - The front end ends the process on out of memory (opened 2026-10-19)

`src/planc/fe/support.c`, `must()` calls `abort()` when an allocation fails. Library code must return an
error (house rule 7.4). It has 16 call sites, all in `support.c`: the source buffer
(`planc_source_from_buffer`), the arena block, the growth of tokens, diagnostics, `diag_file`,
`diag_lex`, files and kept, the diagnostic sort key and the `planc_result` calloc. The arena and the
appenders are called from the lexer and the parser, so a clean fix needs an arena that returns NULL,
a sticky out-of-memory flag in `planc_result` and checks in the lexer and parser loops. Not done; no
partial version was made. The back ends no longer call `exit` or `abort`.

## S2 - ndlink: nine public functions have more than 6 parameters (house rule 7.1, opened 2026-10-21)

Each is declared in a header and called from the unit tests, `tests/bytes` and `src/planc/be-nd500`,
so fewer parameters means a new public signature (a struct of arguments) and a change in every
caller. That is a design choice, so none was changed:
`aout_true_length` (9, aorder.h), `ndl_emit_nrf` (8, emitnrf.h), `lit_reference_op` (8),
`lit_reference` (7), `lit_define` (7) (all linkinfo.h), `ndl_symbol_at`, `ndl_undefined_at`,
`ndl_listed_at` (7 each, link.h). Every function in `src/ndtools/ndlink/*.c` is now 100 lines or shorter,
except `exec_group` (one switch over the NRF control code, marked as a size exemption).

## S3 - be-nd500: one public function has more than 6 parameters (house rule 7.1, opened 2026-10-21)

`nd500_text_labels` (7 parameters, jumps.h) is called from `tests/unit/test_jumps_nd500.c` and
`tests/bytes/lengths_nd500.c`, so fewer parameters means a new public signature (a struct of
arguments) and a change in every caller. That is a design choice, so it was not changed. Every
other function in `src/planc/be-nd500/*.c` and `*.inc` is 100 lines or shorter and takes at most 6
parameters.

## S4 - front end: two functions over 100 lines and one public function with 7 parameters (house rule 7.1, opened 2026-10-21)

`src/planc/fe/directives.inc`, `command()` (260 lines, most of them the probe comments of each case) and
`src/planc/fe/stmt.c`, `fe_statement_route()` (118 lines) are each one switch with a few lines per case
(the compiler command, the statement kind) and are marked `size exemption: opcode table`.
`planc_include_find` in `src/planc/fe/support.c` takes 7 parameters (written name, directories, count,
read function, context, found path, capacity). It is declared in `planc.h` and called from the
compiler driver, the linter, the language server and the tests, so fewer parameters means a new
public signature (a struct of arguments) and a change in every caller. That is a design choice,
so it was not changed. `src/planc/fe/lower.c` was done in a later pass: its eight functions over 100
lines were split into helpers and `init_nested` (8 parameters) now takes a small `init_shape`
struct; none is left over the limits there.

### H22 - File probes saw files left by other programs and earlier runs (closed 2026-10-21; one part open)

**Closed.** The host gates ran every program in the test's own current directory (ndmonlib
root "." and user GUEST) and the nd500x gates ran every program in the one SINTRAN root user
folder, so a program that wrote a file left it for the next. Measured on the host with a
`GUEST` folder filled with other sizes of `T19RAND.DATA` (and the H01 to H07 data files):
`filelib/H08` and tutorial `ch19/T1905` printed another FILESIZE and `e2e_host` failed on H08
(`tutorial_host` did not, because T1905 is on HOST-OPEN). No other program changed.
`tests/common/tmproot.h` now makes an empty root per program before the run and removes it after
(`e2e_host`, `tutorial_host`: the current directory; `e2e_nd500`, `tutorial_nd500`: a SINTRAN
root whose SYSTEM is a link to the real one and whose user folder is new). Numbers unchanged:
284, 149 of 212, 520, 163 of 212.

**Probe H06 depended on the folder.** Its case "leading blank in the name" gives code 47
(ambiguous) only when the user folder holds more than one `:DATA` file: an empty name matches
every file of that type (ndmonlib `sintran_resolve_abbrev`, `mon_file_table.c`). The .out was
measured in the oracle's GUEST with thousands of files. H06 now creates a second file
(`H06OTHR:DATA`) itself; in a clean root nd500x prints the committed .out exactly.

**Oracle closed.** `tools/oracle/planc500-oracle.sh` (and so `run-probes.sh`) now compiles,
links and runs every probe in a private root: `SYSTEM` a link to the real `SYSTEM`, new empty
user folders, and the oracle's own `LINKER-AUTO-PLNC.JOB` copied into the user folder (it adds
`MON-CALL-LIB-A00`; without it `#MON_P` stays undefined). The root is removed when the script
ends, and only a directory under `ORACLE_WORK` named `npc-oracle-run.*` is ever removed.
`ORACLE_PERSISTENT_ROOT=1` gives the old way. No stored probe needs a file from the persistent
GUEST. `e2e_chat_host` now makes its root with `tmproot.h` and removes it after the pair ran.

**Windows part closed 2026-11-30.** The Windows branch of `e2e_host` ran in the shared
directory. With ndmonlib c2bce3f it broke: `e2e_host_g` runs filelib H01 to H07 after
`e2e_host` in the same folder, their first step `DeleteFile('GUEST/H01DATA:DATA')` is now
refused (a '/' is 021B ILLEGAL CHARACTER IN PARAMETER, as SINTRAN III answers 70B
DELETE-FILE), the file of the first run stayed, and `CreateFile` gave code 62 (GitHub run
46525015984, Build windows-x64). `tests/common/tmproot.h` now has a Win32 branch and
`e2e_host` makes a root per program on Windows too.

### H23 - T1014 on the host: the frames past the stack leave the program's storage (OPEN, 2026-11-23)
`ch10/T1014` has a `.out` since P7 (recorded on nd500x, where the ND-500 builds the frames past
TOS over the data after the stack and the program ends). Run natively by `tutorial_host` it stops
with `planc runtime: the program used 4 byte(s) at address 288H, which is outside its storage
(274H bytes)`: on the host the data after the stack array is laid out differently, so the same
overrun runs off the end of the storage instead of into other variables. What the frames write
over on nd500x, and so what the host would have to do to print the same text, was not traced.
On `tests/tutorial/HOST-OPEN`.
Read again 2026-11-29: the real `.out` ends `40 calls deep: /100000/0` and nothing after it (no
`the array after the stack` line), so on nd500x the frames reach past `guard2` and `i` into
whatever the domain holds behind the module's data, and the program does not reach its end. To
print that, the host would need the ND-500 domain's memory beyond the program's own storage,
which a C program does not have. Not fixable in the host runtime without such a model; stays open.

## S5 - runtime, be-c, brf, lint, lsp: functions still over 100 lines or over 6 parameters (house rule 7.1, opened 2026-10-21)

Split this round (pure moves, same output): `monp_inner`, `planc_mon_call`, `planc_uti4`,
`planc_real_out` (and `format_e`, `format_f`), `gen_jump`, `gen_node_arith`, `c_emit_facts`,
`brf_load_image`, `rule_output_width`, `lsp_read_frame`, `read_string`, `semantic_tokens`,
`add_finding`, `report`.

Left, with the reason:
- `planc_real_out` (7 parameters, `planc_rt.h`) and `tool_end_position` (8, `lint.h`) are public
  and have callers in several directories and the tests; fewer parameters means a new public
  signature and a change in every caller.
- Static, 7 or 8 parameters, not changed: `make_room` (`src/ndtools/brf/brf.c`), `position_params`
  (`src/planc/lsp/server.c`), `put` (`src/planc/runtime/planc_monx.c`).
- `src/planc/runtime/ndlibxmsg/*` (not touched: no XMSG work without the owner): `handle` in
  `xmsg_server.c` (138 lines, one switch over the request code), `xcl_open` (8 parameters),
  `xmk_open_port` (9), `enqueue` (8), `xmk_send` (7).
- `src/planc/runtime/ndlibscreen/vt100.c`, `vt_read_key` (120 lines, the escape-sequence reader).

## P1 - npl --tokens puts a `#` name at the end of a line on the next line (FIXED 2026-11-23)

What: in `tests/npl/probes/Y703-HS-A-END.npl` (line 2 `A:=#A`) and `Y718-HS-2H-EOL.npl`, `npl --tokens` gave the `#A`
at the end of line 2 the line 3, column 3 to 5 - on top of `RBUS` there. The compiled output was not touched; only the token
list for the editor was wrong. Seen by `vscode-npl/tests/run-tests.js` (the grammar check: "number: 2 coloured differently
from the compiler").

The cause: d03dd0a7 made the scanner set the line of a `#` constant that reads past the line end to the next line
(`k->line = line + 1` in the `#` branch of the scanner in `src/npl/compiler/npl.c`), because the real compiler names that next line
in an error at the constant (measured Y702, Y711). The token had one line field for both uses, and `npl_tokens_json` printed
that field, so the editor got the line of the error message, not the line the text is on.

The fix: each token keeps a second line, `src_line`, the line its text starts on, set once in `tok_new` and never moved;
`npl_tokens_json` prints it. The line for errors is unchanged, so the compiled output stays the same.
Test: `tests/npl/test_npl.c`, in `test_tokens_and_names`, `SUBR S / A:=#A / RBUS` must give a number token on line 2,
columns 3 to 5, and nothing at line 3 column 3 (2 checks failed before the fix, 0 after). `npl_unit_tests` 3051 checks,
1475 probes equal; ctest `-R npl` 4 of 4 passed; `run-tests.js` on Windows 641 checks, 0 failed (1 failed before).

## P2 - Three Linux-only end-to-end tests do not compile on Windows (OPEN, found 2026-11-03)

What: a full build in `build/win` (w64devkit gcc, `-Werror`) stops in three test programs. The compiler, npl, mac, planc-run,
ndlink, aout2brf and the runtime all build; only these tests fail:

- `src/planc/be-nd100/tests/e2e_nd100.c` (test `e2e_nd100`): calls `setenv`, which the Windows C library does not have.
- `src/ndtools/ndlink/tests/e2e_nd500.c` (tests `e2e_nd500` and `tutorial_nd500`): its private SINTRAN root uses `tmproot_make`,
  `tmproot_remove`, `symlink` and the two-argument `mkdir` outside a Linux-only block, while `tmproot.h` and `unistd.h` are
  included only inside `#ifndef _WIN32`.

Measured: `ninja -C build/win -k 0`, 2026-11-03. Not new: the committed version of `e2e_nd500.c` (HEAD) already used
`tmproot_make` unguarded, so these never compiled on Windows; the Windows build had been built target by target until now.
The fourth one, an unused `run_root` in `tests/host/e2e_host.c`, was fixed the same day by declaring it inside the Linux block.

Why it stays open: the tests run nd500x and nd100x, which are Linux programs, so on Windows they could only say "not here".
Decide whether they are left out of the Windows build in CMake (with a message) or given a Windows branch.

## P3 - `planc -g --target 100`: two places where the line marks were wrong (FIXED 2026-11-21)

Found while building the editor's source-to-assembly highlight (vscode-npl/src/asmlines.ts); the test
file is `vscode-npl/tests/data/planc/LINES.PLNC` and its saved output `LINES.nd100-g.s`.

1. `INISTACK stack` (line 17 of that file) got no line mark, so its code was counted with no source line
   and the editor highlighted nothing for that line.
2. The mark written at ENDIF named the line of the IF (10), not the line of the ENDIF (12), so line 10
   mapped to two pieces of assembly, the second holding only labels.

**The causes.** 1: INISTACK makes no statement of the intermediate form; lowering keeps it as a property
of the routine (`ir_routine.stack`), and its code is the head of the routine (SAX 0 and the call of 5INIT
with its five words), written before any statement gives a line. 2: lowering gave every statement it made
for a construct the line of the construct's first word (`emit(lw, kind, n)` with `n` the IF node), also
the labels and jumps made at the word that closes one of its statement lists. The same was true for the
jump in front of ELSIF / ELSE and the label behind it, the labels at ENDFOR (all forms of FOR), the back
jump and the exit label of DO, the jump at the end of an INCASE group and the labels at ENDCASE, and the
end of an ON handler, a FOR over a list and a routine inside a routine.

**The fix.** The parser keeps, for every statement list, the token it stopped at (`fe_node.end_tok`, the
closing word: ELSIF, ELSE, ENDIF, ENDFOR, ENDDO, INCASE, ENDCASE, ENDON, ENDROUTINE, ...). Lowering makes
the statements at a closing word with that word's line (`end_line` and `emit_at_end` in
`src/planc/fe/lower.c`). INISTACK keeps its line in `ir_routine.stack_line`; with -g the ND-100 back end puts
that line in front of SAX 0 of the main program and in front of 5INIT of a routine with a stack of its
own, the ND-500 back end in front of INIT / ENTM. The step and test of a FOR loop stay at the FOR line.
Without -g no text changes: every one of the 2809 corpus sources that compile for the ND-500 and 2258 for
the ND-100 gives, with -g and the line entries taken out, the text without -g byte for byte. Unit tests
`be_nd100.line_entries`, `be_nd500.line_entries`; `LINES.nd100-g.s` saved again from the fixed compiler.

## P4 - Debugging a PLANC program on the ND-100: a breakpoint can stop in SINTRAN's boot instead of the program (FIXED 2026-11-22)

`planc-run --on 100 --debug PORT` starts nd100x with its debugger waiting for a client before the
boot, and the client attaches and sets its breakpoints at once. nd100x ties breakpoints to one
program by "the first stop" (attach argument `programFromFirstStop`): the level and page table of the
first breakpoint that stops become the program's. During the boot, code of SINTRAN runs at the same
virtual addresses as the program, so the first stop can be SINTRAN's.

Measured: `planc_dap_locals_100` (tests/oracle100/BE01.PLNC, breakpoint on line 34, address 611B)
stopped at 611B with B = 10574B, before the program was loaded; SINTRAN then gave no ENTER prompt in
180 s. `planc_dap_100` (N100A, line 12, address 160B) passes only because 160B is not reached during
the boot. F5 in VS Code does the same as the tests.

A second fault in the same path, fixed with this entry: `tools/oracle/planc100-oracle.sh` used
`alive` in the wait for a debug client before the function was defined ("command not found"), so the
wait ended at once and the boot time ran while the client had the machine stopped.

Tried: boot, log in and load first; then tell the client to attach (`planc100-oracle: attach now`,
written to a copy of planc-run's standard error on descriptor 9 or above), wait until nd100x says
the client has finished its set-up (`nd100x: debug client configured`), and only then start the
program. `planc_dap_100` now passes (23 checks). It does NOT fix BE01, so the cause is not the boot
alone.

Measured on BE01 with the attach after the load (four runs, 2026-11-22):

- run 1 and 2: stop at 611B, B = 10574B, all four locals 0; after `continue` the program did not end
  in 300 s in run 1, it ended with the right output in run 2;
- run 3: stop at 611B, B = 10574B. Level 1 has PCR 041606B (PT 1, APT 3, ring 2) and PTM set. The
  words at B - 122 through the APT (`dspace:0x1102@1`) are 0 0 0 0 0, through the PT
  (`ispace:0x1102@1`) 000001 120617 170733 146156 173777 - neither holds 4 4 5 3, which the program
  stores there (`sta ,b -120` ... in BE01.100.s) and prints correctly;
- run 4: no stop at all in 600 s.

- run 5: stop at 611B, B = 10574B. The code at LOC's start, 600B (0x180), through level 1's PT is
  hex cc4f cc62 0807 3b8e b072; BE01.100.o has cd67 ba0a 0005 4986 0988 there (`copy ad1 sl dx`,
  `jpl i`, 5, `lda ,b -122`, `sta ,b -120`).

So the stop is NOT in BE01 (proved by run 5): the breakpoint matches the virtual address 611B on
level 1 in whatever program runs there, and the first such stop ties the session to that program.
B = 10574B in every stop, before and after the load, points the same way.

The fix, in three parts:

- `aout2brf -S` writes after each source line a `CODE:ADDRESS -> W1 W2 ...` line: up to four words of
  the program's code from that address on, those the linker loads as they are (`code_row`,
  src/ndtools/brf/aout2brf.c; test `test_srcmap`).
- nd100x's libsymbols reads the CODE lines (`symbols_find_code`), and its plain line reader now skips
  GLOBAL and CODE lines (a GLOBAL line had been read as a source file named GLOBAL).
- nd100x gives each source-line breakpoint those words (`bkpt_manager_expect_code`) and counts a hit
  only when memory, read through the page table the level fetches with, holds them
  (`entry_code_matches`, src/cpu/cpu_bkpt.c).

A fourth fault came out on the way: nd100x refused `setBreakpoints` with an empty list ("Missing
required breakpoint information") and kept the old breakpoints, so after `continue` the program
stopped at line 34 again on the next call of LOC and never ended. VS Code sends that empty list when
the last breakpoint of a file is removed. nd100x now clears them.

A fifth came out in the gates: with the stabs of routines and locals, `planc -g` refused CHATSV ("more
line entries than nd100-as can number"). The limit was counted over every symbol, but only an
undefined symbol is named by its number in a relocation word (12 bits; nd100-as `relwrd`, numbers in
the order the assembler first meets a name). Now planc -g names every name of the text once with
`.globl` right after `.text` (emit100.c `dbg_names`), so those have the lowest numbers, and aout2brf
refuses only an undefined symbol numbered 4096 or more. CHATSV -g: 98 names, 3719 stabs; its object
and program file are the real compiler's (e2e_nd100).

Measured after the fix: `planc_dap_locals_100` passes (Locals P=4 X=4 Y=5 Z=3, the program ends
with BE01.out), `planc_dap_100` passes (23 checks); nd100x 107 of 107.

## P5 - Debugging a PLANC program on the ND-500: what is still missing (OPEN, found 2026-11-22)

`planc-run --on 500 --debug PORT` (planc -g, ndlink -m, nd500x --dap PORT --dap-wait) gives a
breakpoint on a source line, next / stepIn / stepOut by source line, Locals of a routine, Globals of
the module, logpoints and the end of the program as "exited" + "terminated"; the gate is
`planc_dap_500` (tests/nd500debug/planc_dap_test.js, BE01, 51 checks).

**Built 2026-11-22:** the call chain and typed values. nd500x walks the frames by PREVB (B+0) and
RETA (B+4), as its ENTS writes them (src/cpu/instructions/CALL/Ents.c); measured on BE01: in
fact(1) seven frames, FACT with N = 1 to 6 each read at its own B, and MAIN on line 51, where the
walk ends (which of its end rules stops it at MAIN was not read out). Each frame's Locals are those of its own frame base. A frame name
is "ROUTINE +OFFSET @PC" with the offset from the routine's FUNC address of the map (BUG-3 of
nd500x). Records, arrays of records, arrays and BYTES inside records open to their components and
elements by the type text the front end already writes for the ND-500 (the back end and ndlink -m
carry it unchanged); gates `planc_dap_views_BE35_500` (56 checks: R1, R2, RA(1:3) with V, H, NM
inside, the local record LR of LOCALS, element addresses, RP = the address of RA(2)) and
`planc_dap_views_BE14_500` (46 checks: PR, the RECORD PACKED QR with its INTEGER at byte 1, S, T,
U, HA); every value agrees with what the program prints.

**Built 2026-11-23:** arrays and BYTES declared in a routine, array, BYTES and record parameters,
and REAL. An array or BYTES in a routine lies in the frame itself on the ND-500 (PLANC-500 G, probe
GEN35) and gets the text of an array of the module (`lower_local`); a parameter gets `desc` or
`ref` as on the ND-100, read by nd500x as 32-bit words with BYTE addresses (measured in the real
compiler's listings, docs/be-nd500/code-patterns.md 1.5 and 3.4). A REAL has the text `real N`
(`real 4`, `real 8` on the ND-500, `real 6` on the ND-100), shown by nd500x (`nd500_fx_text`) and
nd100x (`float48_text`) as the exact decimal of its bits, worked out with whole numbers from the
layout of the emulators' own float code; past 40 significant digits the digits are cut and `...`
says so (docs/debug-types.md, "REAL"). Gates: `planc_dap_views_BE35_500` 102 checks (GETV's R at
the address of R1 and of RA(3), LA in LOCALS), `planc_dap_views_BE14_500` 69 checks (NM, SH in
LOC), the new probe `planc_dap_views_DBR1_500` 60 checks (tests/oracle/be/DBR1, its output from
the real PLANC-500 G: an INTEGER ARRAY part and BYTES through their descriptors, a record
parameter, LA and LB in a frame, REAL and REAL8 of the module and of a routine, each REAL against
the exact decimal of the bits readMemory gives and against the print); every element of a simple
array is read back with readMemory. `planc_dap_views_RH01_100`: REAL on the ND-100. Unit tests of
the decimal text: nd500x `test_float_exact` (10 texts), nd100x `test_float` (9 texts).

**Built 2026-11-23, later:** routines inside a routine, the step rule, and REAL in a logpoint.

- A routine inside a routine (ENTD, PLANC-500 G: docs/be-nd500/code-patterns.md 2.4) is a frame
  of the stack trace. The ND-500 back end now writes its name (`.stabs` N_FUN at its ENTD label,
  src/planc/be-nd500/emit.c `nested_enter`) and the front end its parameters, its own locals and the
  names of the routine around it declared before it, all at B + offset of that routine's frame
  (src/planc/fe/lower.c `dbg_param_names`, `lowerer.dbg_owner`). nd500x finds its caller in the slot
  that the `L =: B.x` after the ENTD names, in the same frame (src/debugger/dap_adapter.c
  `map_nested_return`). Gate `planc_dap_views_BE15_500` (24 checks): ADD called by NEST, then
  twice by TWICE, the chains ADD-NEST-MAIN and ADD-TWICE-NEST-MAIN with the line of each, K, M
  and ACC in ADD's Locals against what the program computes.
- The step rule is now the depth of the call chain (the frames the stack trace shows), not B:
  over = as deep as at the start or less, out = less. B alone was wrong for a routine inside a
  routine (same B as the routine around it: stepOut from ADD would have run on to MAIN; this
  was reasoned from the code, the old binary was not run on BE15) and is not safe for a
  routine with INISTACK (ENTM: B is the bottom of its own stack array, src/cpu/instructions/
  CALL/Entm.c, so it lies wherever that array lies in the data). Gates: BE15 (stepOut ADD to
  NEST line 34 and to TWICE line 29, next ADD 25 -> 26 -> TWICE 30), `planc_dap_views_BE28_500`
  (15 checks; OS has INISTACK stk2: next over DBL, stepOut to MAIN line 50, stepIn into DBL,
  stepOut back to OS line 25), `planc_dap_500` (BE01, 51 checks) unchanged. Not measured: a
  program whose own-stack array lies BELOW the caller's B (in BE28 stk2 is declared after
  stack, so B rose there too); the new rule does not look at B, so the order does not matter
  to it.
- A logpoint `{NAME}` of a REAL (`real 4`, `real 8`) gives the same text as the Variables view
  (`map_real_text`, shared by both). Gate `planc_dap_views_DBR1_500` 61 checks: a logpoint on
  line 42 with LR, LD, GR and GD, each equal to the view's text, which is checked against the
  bits readMemory gives.
- nd100x said nothing to the client for a logpoint: it did not stop (right) but wrote the
  message only to its own log (src/cpu/cpu_bkpt.c), though it announces supportsLogPoints. Now
  the message goes to the debugger (`bkpt_set_log_hook`), which replaces each `{NAME}` (a Local
  of the routine of the PC, a Global; a word, a byte or a `real 6`) by the text the Variables
  view shows (`scalar_value_text`, shared by both) and sends it as an output event. Gate
  `planc_dap_views_RH01_100`: a logpoint on line 16 with A, B, K and G.
**Built 2026-11-23, later still:** names two levels out, arrays of two and three dimensions.

- A routine inside a routine inside a routine now sees the names of every routine around it,
  out to the outermost: `lower_routine_inside` keeps a chain of the routines around it
  (`lowerer.dbg_around`) and copies each level's own list. Before, it copied only the list of
  the routine directly around it, which gets the names of its own outer routine only when it
  ends. Probe `tests/oracle/be/DBN1` (INNER in MID in OUTER; PLANC-500 G and PLANC-100 F both
  print 6 73). Gate `planc_dap_views_DBN1_500` (38 checks): the chain INNER-MID-OUTER-MAIN with
  the line of each, J, MID's K and MK, OUTER's M, ACC and GRID in INNER's Locals.
- An array of two or three dimensions now opens on the ND-500: nd500x read only one bounds
  group of the type text, so `4 bytes(0:2)(1:2)` had no reader (BE15 GRID, 0 children). It now
  reads one group per dimension (`map_ty_parse_strip` in src/debugger/dap_adapter.c of nd500x;
  an element of the array is the text without its last group). The order of the elements in
  memory for three dimensions is measured: probe `tests/oracle/be/DA3D` on PLANC-500 G and
  PLANC-100 F prints the 18 elements of cube(0:1,0:2,1:3) through a one-dimension equivalence,
  the last index counting fastest, as for two. The front end keeps up to `FE_MAX_BOUNDS` (8)
  bounds per symbol, and writes the type text for up to three dimensions (more: not measured,
  no text; BYTES of three dimensions on the ND-100: whether an unused byte lies in front was
  not measured, no text). Gates: `planc_dap_views_DBN1_500` GRID in a frame (rows 12 bytes
  apart, each element read back with readMemory), `planc_dap_views_DA3E_500` (30 checks, the
  module array CUBE(0:1,0:2,1:3) with a start value, every row against readMemory).

Still missing (A6 in docs/TODO.md):

1. **Built 2026-11-29:** our compiler indexes an array of three dimensions (`MAX_DIMS` 3 in
   `src/planc/fe/lower.c`; `dims_index` already summed any number of dimensions, the last index
   fastest) and compiles an equivalence of the module (`lower_equivalence`: "= other" takes
   no place, its uses are the bytes of the other one, read with its own type and bounds,
   `module_dims`). Before, no equivalence of the module was compiled at all: DCL09 `e1 = i2`
   was refused too. **Built 2026-11-29, later:** an equivalence of one number over another of
   another type or size (DCL09 `REAL : rl2 = i2`) is compiled as both real compilers do it:
   the bytes of the other one, read and written with the equivalence's own type and size,
   also past its end (probes tests/oracle/dcl EQR1 to EQR3 and tests/oracle100 the same, from
   both real compilers; docs/real-compiler-faults.md "An equivalence of another type or
   size"). DCL09 and EQR1 to EQR3 are in e2e_host and e2e_nd500; on the ND-100 our three
   programs, loaded by the real BRF-LINKER, print the real output (checked by hand with
   planc100-oracle.sh; since item 4 they are in e2e_nd100 too). Arrays of another
   element type stay refused by name. DA3D prints the real output on the PC, the
   ND-500 and the ND-100 (e2e_host, e2e_nd500; tests/oracle100/DA3D from the real PLANC-100 F
   by run-probes100.sh). Gates: `planc_dap_views_DA3D_500` and `planc_dap_views_DA3D_100`,
   CUBE filled by the program, every element against the real print. Not measured: the code
   the real compilers write for a three-dimension index (no listing compared; the values are).
2. On the ND-100 our compiler refuses the start value of DA3E ("this kind of start value");
   the three-dimension array of the ND-100 is checked with DA3D instead (item 1). DBN1 is refused on the ND-100
   (a routine inside a routine with an array in the routine around it, nd100 D2), so the
   names two levels out are checked on the ND-500 only.
3. Probed on the real PLANC-100 F 2026-11-23 (tests/oracle100 DBP1, DBP2, DBK1; all three
   compiled with 0 diagnostics and ran; the layouts are in docs/debug-types.md "What has no
   text yet"). **Built:** a BOOLEAN ARRAY PACKED parameter on the ND-100, text `desc bit`
   (src/planc/fe/lower.c `dbg_param_names`; nd100x opens it bit by bit), gate
   `planc_dap_views_DBK1_100` (102 checks). **Still open:**
   - a pointer to an array or to BYTES: the three words are measured on both machines, but
     our ND-100 back end refuses `ADDR ia =: ap` (DBP1 line 24, "arithmetic on 32-bit
     values"), so no ND-100 program of ours holds one; on the ND-500 our compiler takes DBP1,
     but the real program could not be run to compare with: on 2026-11-23 every
     `planc500-oracle.sh` run (DBP1, DBP2 and the old DBR1 alike) linked without the library
     and stopped at its first instruction ("Invalid instruction 0x00 at PC=0x00000000"; the
     linker's LINKER-AUTO-PLNC:JOB came out as repeated prompts in link.log), while the
     script still reported "run: ok". Measured afterwards: this happens with the script's
     default `SINTRAN_ROOT` (`~/ND500USERS`); with the root the gates use
     (`~/npc-oracle-root`) DBR1 links, runs and prints its golden again. Why the default root
     links without the library is not found (its LINKER-AUTO-PLNC job file is the same bytes
     as the gate root's). The script now reports such a run as `run: failed` and exits 1.
     DBP1 on the ND-500 is still to be run with the gate root.
   - a BOOLEAN ARRAY PACKED parameter on the ND-500: what the first descriptor word holds
     (`W2 := #DCLC++...` in PKA01's listing) is not resolved; needs a run of the real object.
   - BYTES ARRAY parameters of two dimensions on the ND-100: the six-word descriptor is
     measured (DBP2), but our compiler refuses the heading (`lay_out_signature` takes the
     six-word descriptor for the ND-500 only) and the ND-100 back end has no code for it.
   - DBP1 and DBP2 on the ND-500: our compiler refuses DBP2 ("this form of MININDEX /
     MAXINDEX" of the second dimension, lines 12 and 14).
4. **Built 2026-11-29 (found the same day):** on the ND-100 the object of an equivalence
   was not the real one. Fix: the front end marks each use made through an equivalence
   (`set_var` in src/planc/fe/lower.c, ir.h `ir_expr.equiv`, docs/ir.md section 0) and the ND-100
   back end gives each name its own address word (`content_of_name`, `address_of_x`,
   `base_word_eq` in src/planc/be-nd100; the REAL8 copy and address helpers take the place, not
   the entry). cmp.sh EQR1, EQR2, EQR3, DA3D: SAME against the real objects made by
   planc100-oracle.sh (now tests/nd100-golden), and all four are in e2e_nd100. The text
   below is what was found: PLANC-100 F keeps one word with the address of a data-element per NAME: with
   `INTEGER : k = r` the real object of tests/oracle100 EQR2 has the word "LR 456" twice (one
   for `k`, one for `r`, the second placed where `r` is first used), and EQR1, EQR3 the same
   for `rl2` and `d`. Our ND-100 back end keys that word by the data-element it lies on
   (`address_of` in src/planc/be-nd100/emit100.c, `content_of` on the text "Lv<n>"), and the use of
   an equivalence is an IRX_VAR of the other one's entry, so both names share one word: our
   objects are one word short (tools/oracle/nd100-diff/cmp.sh EQR1, EQR2, EQR3: DIFFERENT,
   753 words against 754, 600 against 601, 632 against 633). The output is the real one.
   Not in e2e_nd100 for that reason (its `must` list compares objects). Fix: the use must
   say which name it came through (a mark on the IR place, or an entry of its own in
   ir_unit.vars that lies on the other one), and address_of must key on the name; DA3D's
   `flat = cube` has the same shape and was never compared at object level either.

## P6 - A flat start value list for an array of three dimensions is taken without a message (FIXED 2026-12-11)

`INTEGER ARRAY ARRAY ARRAY : cube(0:1,0:2,1:3) := (1,2,...,777)`: PLANC-500 G and PLANC-100 F give
ILLEGAL SYNTAX "" and INCONSISTENT DIMENSIONS "CUBE"; ours gave nothing. Now the same, from the
real start-value reader `08008F46` (BUGS.md B12, round 9; probe dcl/QL02; the flat list of two
dimensions is QL15).

## P7 - nd500x: ENTS past the top of the stack does nothing, so `ch10/T1014` loops for ever (OPEN, fix in nd500x not committed; found 2026-11-23)
Measured with an instruction trace of the T1014 run (`tools/oracle/planc500-oracle.sh`, `TRACEF`).
The main program's `INIT` gives the stack 364B bytes, TOS = 0x08000108. At the 36th level of
`depth(40)` the `ENTS #34B` at 0x08000004 needs B.SP = 0x080000F4 + 34B = 0x08000110, which is past
TOS, so nd500x raises STack Overflow (`src/cpu/instructions/CALL/Ents.c`, the check before the frame
is built). No handler is enabled for it, and `nd500_instr_Ents` returns before it builds the frame:
B stays the caller's, L is not loaded, and the routine body runs on in the CALLER's frame. There
`n - 1` is the same value again, so it calls `depth` with the same argument, the ENTS overflows
again, and the program never ends (trace lines: B stays 0x080000D8, n stays 0x23 / 0x22).

What the manual says (ND-05.009.4, 6.5.3 and 6.5.3.1): STO is an IGNORABLE trap condition, and
such a condition can be turned off, and then it does not change what the program does.
The only ignorable condition named as turning its instruction into a no-op is IOV. By that text a
disabled STO should leave the ENTS to build its frame past TOS (the program then writes over
`guard2` and what follows, which is what the chapter wants to show). nd500x does the opposite.

What the ND-500 microcode does, read word by word in the real control store CONT-STORE-10611
(ENTS = opcode 270B -> entry 000324B; ENTSN 000326B joins the same words at 002416B):

    000324B  AM#37 = 0 ?  (the "inside a CALL" interlock)              -> 002415B
    002415B  AM#34 := the stack demand operand
    002416B  DP := B + 8
    002417B  read 4 bytes at DP (old B.SP = the new B)
    002420B  AM#34 := new B + demand
    002421B  AM#34 - TOS, condition = carry (carry when AM#34 >= TOS, unsigned)
    002422B  S1 := S1 AND NOT bit 27 (clear STO); no carry -> 002425B
    002423B  TE AND bit 27, condition = zero
    002424B  S1 := S1 OR bit 27 (set STO); zero (STO not enabled) -> 002425B, else -> 000627B (trap entry)
    002425B  AM#33 := new B, and the frame build goes on (002426B..002454B: PREVB, RETA, SP, N,
             argument addresses, B := AM#33 at 002444B, L at 002447B/002454B)

So with STO enabled ENTS traps before it writes anything, and with STO not enabled it sets the STO
status bit and builds the frame past TOS, exactly like any other ENTS. That agrees with the manual
text above. The test for overflow (`>=` TOS) was already right in nd500x.

Fixed in nd500x (not committed): `Ents.c` and `Entsn.c` follow those words - on overflow they set
STO and return only when STO is enabled (OTE or MTE, the same test `raise_trap` makes, now one
function `nd500_ignorable_trap_enabled` in `src/cpu/cpu.c`); otherwise they build the frame and
leave STO set (the clear at the end is skipped on the overflow path, as 002422B/002424B do).
Unit test: `test/test_stack_overflow.c` tests 7 and 8 (6 checks failed before, all pass after).
Not measured: which trap enables SINTRAN gives a PLANC program; the T1014 run shows STO is not
enabled there, since the frame is now built and the program ends.

T1014 now ends: its `.out` was recorded with `tests/tutorial/run.sh`. It prints
`5 calls deep:     5`, then `40 calls deep: /100000/0` and the program exits after 2501
instructions without the guard lines - the frames past TOS write over the data after the stack.
What exactly they overwrite to give that text and the early exit was not traced. OPEN until the
nd500x change is committed.

**Re-checked against ND-05.009.4 only, 2026-11-23 (owner: the microcode is not evidence; the fixes
are kept).** For ENTS, ENTSN, INIT and ENTM (nd500x e3828d9, 6a84e40; RetroCore 69864fd89,
c5946d920, 2e85364d6) the manual supports: the ENTS/ENTSN test, 13.10: stack overflow when B + <stack demand> >= TOS; STO cleared and set
by each of them, 6.5.3.1 (it names ENTS, ENTSN, ENTB, INIT, ENTM and GETB); the frame or stack
still built when STO is not enabled, Table 10 (STO is an Ignorable trap) with 6.1 (an ignorable
condition that is turned off does not change what the program does). NOT in the manual, so OPEN:
1. With STO ENABLED the instruction writes nothing before the trap. 6.5.7 gives STO the timing
   "During", which lets call, enter and return instructions be part done when the trap comes, with
   destinations left undefined - the manual does not say nothing is written.
2. INIT and ENTM compare `bottom + main demand` with `bottom + total demand` as unsigned 32-bit sums.
   13.9 and 13.10 compare the two DEMANDS (>=); 6.5.3.1 even says >. The two agree unless a sum passes 2**32; when one does, the code and the manual's text
   differ. Owner's decision 2026-11-23: keep the sums. We believe the microcode carries corrections
   that the manual's text was never updated for; this is a belief, not a measurement (no working
   microcode CPU exists to run it on).
3. ENTS/ENTSN: that the `>= TOS` test is unsigned is not stated.
4. ENTM: that the test comes before the old TOS is saved is not stated.
The code comments in both emulators now quote the manual and name these four as not documented.

## P8 - e2e_nd500: nd500-as failed once on ASJ09 under load, and not when run again (FIXED 2026-12-13, found 2026-11-30)

In one `ctest -R "e2e_host|tutorial|e2e_nd500"` run, while other emulator runs loaded the machine
(three nd100x oracle sessions and a SINTRAN III lane-2 run), e2e_nd500 reported
`FAILED  ASJ09: nd500-as failed on the text planc wrote` (756 of 757 passed). Right after, the same
`ASJ09.s` assembled with nd500-as (exit 0), and `ctest -R "^e2e_nd500$"` alone passed 757 of 757.
The message nd500-as printed in the failing run was not kept, so the cause is not known.

Seen again 2026-12-05 in a full `tools/run-gates.sh` run (ctest `-j3`): domains_nd500 reported
`FAILED  PKR11: nd500-as failed on .../work-domains/PKR11.PKR11.s` (913 of 914). Right after, the
same `PKR11.PKR11.s` assembled by hand (exit 0), and the next full gate run gave 914 of 914. The
nd500-as binary had not changed (built 2026-11-30). Again the message was not kept: the domain
test printed only the line above. Since 2026-12-05 `domains_nd500`, `bytes_nd500` and
`lengths_nd500` print nd500-as's exit status and what it wrote when it fails (commits 89eb6521 and
8f584f00), so the next failure names its cause. Still open: the cause itself.

Seen a third time 2026-12-13: bytes_nd500_lengths, `FAILED FL02: ... status 139` (SIGSEGV). Cause
found and fixed 2026-12-13: the lexer driver in `toolchain/nd500/pcc-nd500/src/nd500-as/lex.c`
(old lines 2805 and 2815) compared `(int)yyt > (int)yycrank`, the low 32 bits of two 64-bit
addresses as signed numbers. When ASLR loads nd500-as so that `yycrank` (18184 bytes) spans an
address whose low 32 bits are 0x80000000, the compare is wrong and the lexer crashes. Measured on
the FL02.s planc writes: old binary 3 SIGSEGV in 2,000,000 runs, and 2 in another 2,000,000; both
crashes logged had the program at a base whose low 32 bits are 0x7ffe1000 (yycrank at low 32 bits
0x7ffffe20..0x80004528). Fixed binary: 0 in 2,000,000. valgrind and ASan/UBSan on one run show
nothing, because one run almost never gets that load address. The fix compares the pointers
themselves (every yystoff in yysvec points into yycrank). The ASJ09 and PKR11 failures above left
no message, so it is not proven that they were this crash.

## P9 - moncall_nd500: M66 counts the EXIT the runner typed ahead (FIXED 2026-11-30)

Lane 3a (`tools/moncall/run-nd500.sh`, nd500x with ndmonlib ee032b0) prints `01 N 0 5` for 66B
on the own terminal, where SINTRAN III gave `01 N 0 0` (nothing typed ahead; golden
`tests/moncall/golden/nd500/M66.out`). `tools/oracle/planc500-oracle.sh` feeds the program
name and then `EXIT` on the same standard input before the program runs, so the five bytes
`EXIT` and line feed wait on the console when 66B counts them (inference from the count 5 and
the runner's `printf 'EXIT\n'`; not traced). The fault is in the runner, not in ndmonlib: it
types ahead what SINTRAN III's operator did not. Fix: give the runner a way to send `EXIT`
only after the program has ended. Until then `moncall_nd500` is red on M66 (12 of 13 equal).

Fixed in the runner: `planc500-oracle.sh` types the program name (and `ORACLE_INPUT`, the input a
probe asks for) at once, and the closing `EXIT` only when its run log shows `-- program exited`
(`exit_after_program`; the log is written line by line with `sed -u`, nd500x flushes each shell
line). Measured: the same M66 probe gives `01 N 0 5` with the runner of the commit before and
`01 N 0 0`, equal to the golden, with the new one. ndmonlib is not changed.

Changed 2026-12-01 (P12): the runner types no `EXIT` at all; it closes the input after the program
name and `ORACLE_INPUT`, and nd500x ends its shell at the end of its input. `e2e_host` writes no
`EXIT` either.

## P10 - moncall_nd100 (lane 3b): 18 of 18 probes equal (FIXED 2026-12-02; ndmonlib BUGS.md M23)

Lane 3b (`tools/moncall/run-nd100.sh`, ctest `moncall_nd100`, needs `ND100X`): every probe in
`tests/moncall/nd100` assembled by our MAC (`mac -b M<n>.BPUN -e START`), run in `nd100x --shell`
(no SINTRAN; MON answered by ndmonlib b62ec0a through `mon_nd100_dispatch`, plan step M6), compared
with the golden of SINTRAN III. Run 2026-11-30 with nd100x built from the M6 change: M0 equal, 15
differ, for two reasons:

1. **14 probes stop at a call with no ND-100 calling form**: 1B, 3B, 16B, 32B, 36B, 43B, 62B, 66B,
   70B, 71B, 72B, 76B, 143B and 307B. ndmonlib generates the ND-100 fetch and return only for calls
   whose handler has been moved to a work part (`mon_work_<n>B_<Name>`); today that is 2B, 22B and
   162B (`tools/gen_mon_calling.py`). nd100x stops such a call by name (`[STOP] MON 1B: no ND-100
   calling form`), as plan step M6 says; it never guesses. Each closes when its handler is moved
   (ndmonlib monitor-call stage 2).
2. **M2 prints D and X, which the probe never sets.** Every case of M2 is equal in the columns the
   call is about (the return S/N, A, T and the printed byte), and differs in D and X: SINTRAN III
   starts the program with D = 003777 and X = 027514 (golden `tests/moncall/golden/nd100/M2.out`,
   and lane 2 again on 2026-11-30 with the nd100x before and after M6: the same text), the shell
   with D = 0 and X = 0. The probe (`tools/moncall/gen-probes.py`) prints every register after the
   call but loads only the ones the call reads. Fix in the probe: load D and X (and every register
   it prints) before the call, then make the golden again on lane 2. Not fixed by copying SINTRAN's
   start values into the shell: they are SINTRAN's, not the call's.
   **Fixed 2026-11-30:** every case now sets A, D, T and X to 123456B before the call's own loads
   (`gen-probes.py`), and every ND-100 golden was made again on lane 2, twice on two boots, M43 last
   (`docs/measurements/moncall-t2-2026-11-30.md` batch 5). No result column changed; a register the
   call does not take now prints 123456, and X moved where it holds an address in the probe. Lane 3b
   with the nd100x build of 2026-11-30 (58f58ef and changes not committed): M0 and M2 equal; the other 16 (now with 50B and 221B) stop at reason 1.

**2026-12-01, a cause in our MAC (fixed):** M3 and M50 differed only in X, the address of the case's buffer,
by one more word per case up to case 6 (M3: 214 golden, 213 ours, then 253/251, 312/307 ...). The real BRF
of M3 from FMAC-1408D on lane 2 (`tools/image/lane2-nd100.sh`) shows why: the literal pool after case 1 holds
`(1` (an absolute 1, LF group) and `(SVN` (the relocatable address 1, LR group) as two cells; our MAC gave them
one cell because it compared only the value. `literal_intern` (`src/mac/src/mac_expr.c`) now shares a cell
only for the same value AND the same relocation; mac_unit test `[6]`, mac_brf 622 pairs still equal. Run
2026-12-01 (nd100x 53cc3df, ndmonlib 097c039): 9 of 18 equal (M0, M1, M2, M3, M43, M50, M71, M72, M76).
The other 9 are all in ndmonlib/nd100x, not this repository: M36, M66, M307 have no ND-100 calling form;
M143 stops on USERS.JSON with no user index; M70 stops on an ambiguous `WH` command; M16 gives D 6 where
SINTRAN gives 0; M221 cases 5 and 6 skip where SINTRAN takes the error return (67B, 75B); M62 gives
0 0 where SINTRAN gives 1 010000; M32 gives X values that differ by uneven amounts per case (not a
layout difference: the probe loads X 123456, so X is what the call leaves).

**2026-12-01, later: 17 of 18 equal** (ctest `moncall_nd100` alone, nd100x be7ac9a with ndmonlib
d630e07). What each of the 9 was, and the fix:

- **M36, M66, M307**: the handlers were moved to work parts, so ndmonlib generates their ND-100
  entries (ndmonlib 2010631). 36B and 307B give A 0 on success and 177777B on an error (the YAML
  `error_status`, from the golden; the generator now takes return form `none` with no result).
- **M70**: a name that fits more than one command (WH, CRE, C-F) prints an empty line and
  AMBIGUOUS COMMAND and comes back at P+1, as the golden shows (ndmonlib f9d8853).
- **M32**: SINTRAN leaves X at the word after the one that holds the closing apostrophe. The probe
  MONQM, whose note said "X as loaded", was run again on lane 2: X moved in all seven cases, by the
  same rule as the five M32 cases; the carved MSG worker adds the bytes it scanned, halved to words,
  to the saved X. ndmonlib d630e07 (YAML `register_after: past_text`).
- **M16, M62, M143**: the values differed only in fields the cases mark machine-dependent (`T`):
  the terminal type (no type set on the lane-2 terminal, 6 in ndmonlib's start-up default), the size
  of the scratch file on the pack, the user index. The ND-100 probe printed them raw; plan section
  4.2 says the probe prints `T` for such a field, as the ND-500 probe does. `gen-probes.py` now does
  that for an ND-100 result register (a routine after the cases, so no other probe moved), and the
  three goldens were made again on lane 2 (two boots, the same text). `run-nd100.sh` gives its root
  the lane-2 pack's user list, as `run-host.sh` does, so 143B no longer stops.
- **M221 cases 05 and 06, fixed 2026-12-02**: -1 pages gave 067B and 7777777B pages gave 075B on SINTRAN;
  ndmonlib kept no page count per user and made the file. The checks were read from the carved
  code (MON 221B reaches CRALF 105562B, then MCRFI 115430B and CUSED 55206B in 006-S3FS) and
  measured with two probes on lane 2 (`docs/measurements/moncall-221b-pages-2026-12-02.md`). ndmonlib
  1955c9f keeps the user's quota and used pages in USERS.JSON and gives 067B and 075B in SINTRAN's
  order (ndmonlib BUGS.md M23); `run-nd100.sh` gives SYSTEM the quota and used pages of the lane-2
  pack. With nd100x on that ndmonlib: **18 of 18 equal** (`moncall_nd100`, 2026-12-02).

Also open: 0B ExitFromProgram has an ND-100 calling block (`form: no_return`), but its handler has
no work part and the generator does not know the form, so `MON 0` stops the run by name too; that is
how every lane 3b run ends today (M0 is equal because SINTRAN prints nothing for it either).

## P11 - The ND-500 C header files in tools/image/nd500-c-include are made by hand, not original (OPEN, 2026-12-01)

`500-CTYPE`, `500-ERRNO`, `500-FCNTL`, `500-MATH`, `500-SETJMP`, `500-VARARGS`, `500-STDIO`,
`500-STRING` and `500-MEMORY` (`:H`) were made on the owner's order from the ND-100 headers of
floppy 10760A00-1 and the manual ND-60.214.01; no real ND-500 header has been found. Values the
manual does not give (`HUGE`, the `jmp_buf` size, `BUFSIZ`, `_NFILE`, the `_iobuf` layout) are
the ND-100 ones. Each file says so in its first line. Closes when the real files replace them.
Measured use with NC-A06: `docs/measurements/nd500-c-headers-2026-12-01.md`.

`500-STDIO:H` part done 2026-12-01: its FILE layout (28 bytes), `_NFILE` 32, `BUFSIZ` 2048 and the
flag bits are now read from the code and data of NC-LIB-A06 (`docs/measurements/stdio-fs-2026-12-01.md`
section 3). With it the probe FS prints putchar and fprintf(stdout) output and gives the same bytes
on lane 1 and lane 2. Still open in it: the meaning of the words at +16..+23 and of flag bits 0100,
0400 and 01000. The file stays marked MANUALLY CREATED; the other headers are unchanged.

2026-12-02: ND's own headers turned up on the floppy `cat-nc-500.img` (user CAT-NC-500, fourteen
`NAME-A06:H` files of 1989-06-05). Eight of the hand-made files are replaced by them
(`tools/image/nd500-c-include/NAME.H`, README there); six more headers came with them (FILE, STAT,
TIME, TIMEB, TIMES, TYPES). The FILE layout read from NC-LIB was right, and ND's STDIO:H names the
open fields: +16 `_s3fno`, +18 `_s3flags`, +20 `_filend`, +24 `_size`; flags 0100 `_IOLBF`, 0400
`_IOBINY`, 01000 `_IOTOWRT`. The copies of ND-100 headers were wrong where the ND-500 differs
(`docs/measurements/stdio-fs-2026-12-01.md` section 4). Still open: **`500-VARARGS:H`**, because the
floppy has no varargs header. P11 stays open for that one file only.

## P12 - e2e_host: be/IN01 and be/IN02 read past their input; the real chain can no longer make their .out (FIXED 2026-12-01)

The two probes read with nothing typed for them (`P("be/IN01")`, `P("be/IN02")` in
`tests/host/e2e_host.c`, no input line), to show that input that has ended is the end of a
file, error 3 (H16). Their `.out` (`0` and an empty line) was made by the real PLANC-500 G under
an nd500x whose ndmonlib gave the end of a file at once when no byte was waiting.

ndmonlib 097c039 (nd500x 3bb682b) reads the terminal as SINTRAN III does: 1B waits until a break
character is typed and echoes what it reads (ndmonlib BUGS.md M35, M36). Since P9 the runner
types `EXIT` only after `-- program exited`, so under that nd500x the program waits for a line
nobody types: `tools/oracle/run-probes.sh tests/oracle/be/IN01.PLNC` gave `rc=1`, the run log
ends at `-- IN01 placed`, and no `.out` was written (measured 2026-12-01; IN02 the same).

On the host, `e2e_host` still writes `EXIT` behind the input on the program's standard input
(the runner's form before P9), so IN01 reads `EXIT`, echoes it and prints `EXIT0`; IN02 prints
`EXIT`. The goldens say `0` and an empty line. Both stay red: the old goldens cannot be made
again with the real chain, and changing what the host is fed only to match them is not a fix.
To decide: give the two probes lines of their own (and make the goldens again with the runner),
or give the runner a way to end the input (close standard input) so "input has ended" can be
measured again; and whether `e2e_host` should stop typing `EXIT` after the input, as P9 did.

**Fixed 2026-12-01** (owner's decision: the test closes the program's input; `e2e_host` types no
`EXIT`). What SINTRAN III does when a terminal's input ends, read from its source
(NDInsight `SINTRAN/NPL-SOURCE-2/NPL/13-MRES-SINI.NPL` 37.3 TTGET; `SINTRAN/NPL-SOURCE/NPL/`
`RP-P2-MONCALLS.NPL` CHERR and BIOTR/WWT, `MP-P2-TERM-DRIV.NPL` MNHCP/MNCBE, `MP-P2-N500.NPL` 141126):

- A terminal has **no end-of-file character**. TTGET, the terminal's read routine, has three
  answers only: a character; the input buffer is empty; the line is not connected.
- An empty buffer makes the read **wait** (BIOTR goes to WWT and waits for data); with No Wait on
  (36B/307B) the read gives error 3 instead (ndmonlib, nd-lang probe MC27). Measured on lane 2:
  a 1B started on an empty buffer returns only when a break character is typed (ndmonlib M35).
- A line that is gone - FLAGB bit 5LSTA, set on a hang-up or a broken connection (MNHCP, MNCBE,
  TAD disconnect TDDSCN) - ends it: CHERR answers **error 316B, TERMINAL LINE IS NOT CONNECTED**
  (TER02 = 000316 in the symbol lists), and an ND-500 process's terminal call is ended with 316
  (`MP-P2-N500.NPL` 141126). A plain serial line with carrier missing sets DFLAG bit 5LBRK and
  clears the buffer (`MP-P2-TERM-DRIV.NPL` 303); what follows from it was not traced.
- Not measured on lane 2: nd100x's terminal has no carrier or hang-up signal, so a hang-up cannot
  be made there without changing nd100x.

So closing the input is SINTRAN's hang-up. Both runners now do that the same way:
`tools/oracle/planc500-oracle.sh` step 4 types the program name and `ORACLE_INPUT` and closes the
input (no `EXIT`; nd500x ends its shell at the end of its input, after the program), and
`tests/host/e2e_host.c` writes only the `input=` line, and `src/ndtools/ndlink/tests/e2e_nd500.c` (gates
`e2e_nd500`, `tutorial_nd500`) types the domain name and the `input=` line, no `EXIT`. With
`EXIT` still typed, `e2e_nd500` gave `EXIT0` and `EXIT` for IN01 and IN02; without it 757 of 757. `tools/oracle/run-probes.sh` on IN01 and
IN02 with nd500x 3bb682b (ndmonlib 097c039): both rc=0, `.out` `0` and an empty line, the same
bytes as the goldens. ndmonlib answers the ended input with error 3, not SINTRAN's 316: P14.

## P13 - nd500x: a PRT whose handler page is not in memory is reported with the previous fault's code and segment, so LINK-LOAD-ADA still ends with NO SUCH PAGE (FIXED 2026-12-01)

After nd100x 316c82d writes OTE into the domain information table, SINTRAN restarts LINK-LOAD-ADA
with PRT pending (lane 2, ADA pack). nd100x's activation check calls nd500x `check_pending_traps`,
which calls `invoke_trap_handler`. The handler at `08022E22H` (THA + 29*4) is on a page that is not
in memory; `invoke_trap_handler` finds that with a non-faulting peek and stops with
`nd500_stop_on_trap(cpu, TRAP_PGF, trappingP, handlerAddr)`. No walk runs and `raise_trap` is not
called, so `trap_saved_info` and `trap_saved_psn` still hold the previous fault's code D and physical
segment 14 (the data-segment fault at `18000000H`). nd100x's park builds the report from those two:
`fault=0x8022E22 psn=14 mms=0x8000000D`, where earlier program-page faults (addresses 080xxxxxH) in the same run read
`psn=11 mms=0x8000004F`. The handler page does not come in: the same fault comes back 11 times, and SINTRAN
ends the loader with error 18, NO SUCH PAGE. Measured: the instruction trace between the restart and
the second fault is empty (gdb, `ST1=20000000`, `OTE1=fc011800`); the cause above is read from the
code, not traced.

To fix (needs the owner: it is the CPU's trap path, in nd500x and, if it has the same shape,
RetroCore's ND-500 CPU, with the variant run before and after): the page fault on the handler
address must carry what the walk of that address finds (fault code, instruction-fetch bit, physical
segment), not the last trap's. Evidence: `docs/measurements/ada-link-load-2026-12-01.md` section 12.

Fixed (owner's approval 2026-12-01): nd500x 96850d2 fetches the handler's first instruction through
the normal instruction-fetch walk, so an absent page is an ordinary instruction-fetch page fault with
that page's own record, raised through `raise_trap`; the handler is not entered, the status bit and OTE
stay, and the fault is charged to the restart P (ND-05.009.4 pp.51, 65, 67, 68, 75, 76).
`test_fault_record` case 7 fails 6 checks before, passes after. nd100x 70aa9c5 takes it in. RetroCore:
its fetch already walked, but it then cleared the trap bit (PRT lost); same rule there, 148277e18,
commit only. On lane 2 the handler fault is now `psn=15 mms=0x8000004F`, the page comes in, and the
Hanoi demo runs to the end with output byte-equal to the nd500x shell's run of the same domain.
Measurement section 13.

## P14 - ndmonlib: a terminal read after the input has ended gives error 3; SINTRAN III gives 316B (FIXED 2026-12-01)

When the host closes the console input (the runners do, P12), ndmonlib 097c039 `mon_1B_InByte.c`
answers the read with error 3, END OF FILE ("The input has ended for good"). SINTRAN III has no end
of file on a terminal: its only end of a terminal's input is a line that is gone, and the read then
gets error 316B, TERMINAL LINE IS NOT CONNECTED (P12, with the source lines). Error 3 on a terminal
is SINTRAN's answer only with No Wait on and an empty buffer.

What ndmonlib needs (reported, not changed here): its console (`ConsoleIO`) has no way to say "the
line is gone" apart from `read_char` giving -1, and the terminal reads turn that -1 into error 3.
SINTRAN's rule would be: the console reports the line gone, and a read of the terminal then answers
316B (CHERR tests the line before anything else, so before the No Wait check too). What PLANC-500 G's
library does with 316B on `INPUT` is not measured: the goldens of IN01 and IN02 were made with
error 3 and may change when this is fixed; they are then made again with the runner. Not
measurable on lane 2 until nd100x's terminal can hang up.

**Fixed 2026-12-01** in ndmonlib (b2575a0, M40: a lost line gives 316B on every read; ConsoleIO
`line_gone`, NULL = the line is gone when `read_char` gives the end of the input). nd-lang's
`external/ndmonlib` moved from 097c039 to 07abb2f (which holds it, plus M41 and the typed echo);
nd500x 914bc63 is on the same ndmonlib. `src/planc/runtime/planc_mon_ndmon.c` fills the two new ConsoleIO
fields (`is_typed`, `line_gone`) with NULL: a missing initializer broke the build with
`-Werror=missing-field-initializers`. IN01 and IN02 made again with `tools/oracle/run-probes.sh`
under nd500x 914bc63: the same `.out` as before (`0` and an empty line), so what PLANC-LIB's
`INPUT` prints after 316B is the same as after error 3 for these two.

## P15 - COBOL-85-K01: no prompt on lane 2, ILLEGAL PARAMETER on COMPILE on lane 1 (FIXED 2026-12-02)

COBOL-85-K01 installed on a lane-2 pack with ND's COPY-DOMAIN way (nd100x
`tools/installs/cobol-85-k01/install.py`, pack kept as `~/lane2-packs/cobol500/COBOL500.IMG`):
`@ND COBOL` prints nothing at all, not in 300 s and not in more than 10 minutes, as SYSTEM and as a
new user. The ND-5000 is busy in that time. Cause not known; it is in the lane-2 machine (nd100x and
its ND-5000) or in SINTRAN's handling of this domain, not in ndmonlib (lane 2 does not use it).

Lane 1 with the same files (nd500x 0146694): the compiler starts (`ND COBOL-85 Compiler - Version
K01`), and `COMPILE CIO1,"CIO1:LIST","CIO1"` prints `ILLEGAL PARAMETER` (after the second 422B,
`docs/measurements/moncall-422b-in-use-2026-12-01.md`); the NRF is empty. That cannot be fixed
against lane 2 until lane 2 runs the compiler. Probe `tools/image/nd500-probes/CIO1.COB` waits for
both. `docs/measurements/planc-cobol-io-2026-12-01.md` section 2.

**Lane-2 part fixed 2026-12-02**: COBOL's first MON 162B made SINTRAN read 2 bytes at
08002F5AH with DMEMRD (MICFU 10B); that page was not in memory. nd100x answered 5ERANSWER but left
TRAPN holding the 46B of the process's last page fault, so SINTRAN's DECOERRMESS (MP-P2-N500.NPL
135240) started the swapper with the old fault record, the swapper found that page already there,
and SINTRAN sent the same DMEMRD again, for ever. Now the answer carries TRAPN 46B and the real fault
(address, physical segment, MMS status at 17B-23B): nd500x fb39715 (servicer, test
`test_port_dmem_page_fault`), nd100x db2b11b (bridge walk). Which message words the real
microprogram writes here is not in the manuals; words 7B-14B are kept because SWPDECODER sends the
message again without setting them (inference from SINTRAN's code). On lane 2, as LANE2: `ND COBOL`
prints the banner and `*`; CIO1 compiles (0 errors, 1 warning, 1 obsolete), links with
COBOL-85-LIB-K01 and EXCEPT-LIB-D02 (the link needs EXCEPT-LIB; LINKER-AUTO-COB:JOB is not on the
pack) and runs: DISPLAYs right, OPEN/WRITE/CLOSE status 00, CIO1-D:DATA 49 bytes, but the READ gives
the whole file as one record, then status 10 and a runtime error 46 on the read past the end.
**Lane 1, 2026-12-02** (`docs/measurements/planc-cobol-io-2026-12-01.md` section 4): four
faults fixed against lane 2. 421B for segment files of another user (probe G421S) and for scratch
and file segments (probe G421T; COBOL asks 422B for the segment after the named ones, so naming
segment 1 only gave segment 2 again, 174B, ILLEGAL PARAMETER): ndmonlib 8eb9a6b, f561ef9
(`moncall-421b-old-format-2026-12-01.md` sections 5, 6). The segment write-back wrote an unwritten
page over the listing's first 2048 bytes: only pages with the Written In Page bit now (nd500x
c555dc4). 256B gave the caller's `cob`, SINTRAN III the stored `COB` (ndmonlib 043f4b5). nd100x
20eb3d1 carries both. Now CIO1 compiles on lane 1 with lane 2's NRF byte for byte; the listing
differs only in the clock. RetroCore's servicer got the DMEMRD/DMEMWR page-fault answer
(RetroCore 5fcac3aeb, not pushed; its ND-5000 microcode host has no fault walk and still declines).
**Lane 1, later 2026-12-02** (`docs/measurements/moncall-144b-write-2026-12-02.md`): 144B
function 1 measured with probe G144W and built (ndmonlib 445adf7: bytes at the byte pointer, the
size the end of the write, DeviceParam2 not written, 1005B odd, 125B for access 0, 1, 3; function 0
past the size inside the last page with 234B on an odd end; 75B from the ND-500). The top bit on
lane 1's console came from 336B function 12B: the ND Linker's call set 8-bit mode for the rest of
the shell, where SINTRAN III answers 356B on the 7-bit console (probes G336P, G336Q; nd100x's console
trace step W shows SINTRAN III sends program output without bit 7). 45B gave status 1 for a file
opened with access 3, SINTRAN III 0 (probe G41C). ndmonlib 04c9aff, abe78a5; nd500x 37b8a93; nd100x
dae1b10. CIO1 on lane 1 now runs to its end: CIO1-D:DATA equal to lane 2's (49 bytes), no console
byte with bit 7, the output equal up to OPEN INPUT and at the end. tools/image/lane2-probes.sh runs
COBOL probes (NAME.COB) and with LANE2_EXPECTED=1 writes CIO1.out and CIO1-D.DATA beside the source.
**Still open:** the READs. Lane 2 gives the first 40 bytes of the file, CR LF included, as one record
(RECORDS 0001); lane 1 splits at CR LF (RECORDS 0004), as ND-60.144.3 5.3.1 describes RECORDING MODE
T. Every MON answer COBOL gets for the input file is now the same on both lanes (the 41B fields that
still differ were put in lane 1's answer for an experiment and changed nothing), and so are the 49
bytes of the segment. The cause is not found; next step a trace of the COBOL run-time's READ on both
CPUs. There is no gate or ctest for the ND-500 probes (PLANC or COBOL) to add CIO1 to.
**Closed 2026-12-02**: the READ difference was an nd500x CPU fault, and lane 2 was the
wrong lane. An instruction trace of CIO1 on both CPUs (nd500x `--trace-file`; on nd100x's ND-5000 the
same trace, switched on at CIO1's first instruction by a gate that was not kept) ran the same
instructions up to `by sloca b.210B,$12B` at 0x08001EE5: the run-time looks for LF in the record it
has just read from the file's segment page. On lane 1 the page was in memory: I1 = 1, Z = 1 (LF found
after the CR). On lane 2 the page was not in memory: the SLOCA page-faulted on its first byte, the
loop went on over 49 failed reads and stored I1 = 49, and the restart after the page-in started at
the end and found no LF, so the whole file became one record. ND-05.009.4 section 4 (trap timing
"During", page fault): an instruction with one destination operand has not stored a result when it
traps; SLOCA's one result is I1. Fixed in nd500x f8353a1 (SLOCA stores nothing on a faulted read,
test `string_abort`, 3 checks fail without it); nd100x a2922d8 carries it; RetroCore's SLOCA got the
same guard (its default `UnwindOnAbortedAccess` already stopped there). Now CIO1 gives `RECORDS 0004`
on both lanes, output and CIO1-D:DATA equal; `CIO1.out` made again with `LANE2_EXPECTED=1`. The other
string instructions with the same missing guard are P16.

## P16 - nd500x: SSKIP, SSCAN, SSPAN, SSPAR, SCHPAR, SCOPA, SCOPT, SMOVN and SFILLN go on after a page fault inside their loop (FIXED 2026-12-02)

Found while fixing P15 (by reading the code, not by a failing program). These string instructions
test for a faulted access before their loop but not inside it: a page fault on an element read or
write lets the loop run on over failed accesses and store I1/I2 at the end of the string, so the
restart after the page-in does nothing or the wrong thing. SLOCA had this (P15); SMOVE, SFILL,
SMATCH and SCOTR were fixed in nd500x f482a60; SMVTR and SMVTU stop inside the loop. The fix is the
same guard in each loop, with a case in nd500x `test/test_string_abort.c` that fails first. Not done
in the P15 session (time).
**Closed 2026-12-02**: ND-05.009.4 section 4, trap timing "During" (page fault): string
instructions are partly done when they trap and are restarted; one destination operand has not
stored its result, more than one have unpredictable values, and the trap handler leaves the saved
register block alone. nd500x has no part-done state (PD bit, microprogram scratch registers), so the
restart runs the instruction again from the I1/I2 it started with; each of the nine now returns with
nothing committed on the first faulted access: after every element read, and after every write in
SSPAR, SMOVN and SFILLN (SMOVN checks the read before its write, so a failed read is never stored).
SCHPAR no longer clears Z before its loop and SFILLN clears S, C, O only once the fill is done; every
ending sets them anyway. Per instruction, one destination (I1): SSKIP 14.14, SSCAN 14.16, SSPAN
14.17, SCHPAR 14.20; two (I1, I2): SCOPA 14.12, SCOPT 14.13; the string and I1: SSPAR 14.19; the
string and I2: SFILLN 14.9; the string, I1 and I2: SMOVN 14.7. nd500x 3842d47: one case per
instruction in `test_string_abort` (page missing: I1, I2 and the flags unchanged, SMOVN's
destination untouched; after the page-in: the full result); 30 checks fail without the fix, 84 of 84
pass with it; ctest 70 of 70, CI green. nd100x 26a751b carries it (ctest 114 of 114, CI green).
RetroCore: the same guards in the nine C# files (its default `UnwindOnAbortedAccess` already stops
at the faulted access; the guard is for that switch turned off, as in Smove), RetroCore commit
427ff7d75, Emulated.Tests.ND500 2545 passed, 0 failed, 15 skipped before and after. Two things found on the way are P17 and P18.

## P17 - nd500x and RetroCore: SSKIP's status bits at the end disagree with the manual and with each other (FIXED 2026-12-02)

ND-05.009.4 14.14 (our summary): byte above test K=0 Z=0 S=0; below K=0 Z=0 S=1; source empty K=0 Z=1 S=0.
nd500x `Sskip.c`: different byte Z=1 S=0, source empty Z=0 S=1 (Z the other way round from the
manual, and S not from the comparison). RetroCore `Sskip.cs`: Z=1 S=0 for every ending, taken from a
MICRO-5800-B30 microcode run (memory: the microcode is not a source for the ND-500). Found while
fixing P16, not changed there; no test pins the manual's table yet. Needs a decision on what to
follow, then a failing case in both.
**Closed 2026-12-02**. Sources read:
- ND-05.009.4 14.14, operation: S is 0 when the source byte is above the test byte, else 1; the
  bytes compare without sign. Ending table: outside the source K=0 Z=1 S=0, I1 not changed, DR trap;
  byte above test K=0 Z=0 S=0, I1 at the differing byte; byte below test K=0 Z=0 S=1, I1 at the
  differing byte; source empty K=0 Z=1 S=0, I1 at the next byte. The operation and the table agree.
- ND-60.113.02 (assembler manual) lists only "176656 BY SSKIP skip elements"; no status. No other
  manual in NDInsight Reference-Manuals names SSKIP. So the manuals do not conflict.
- Real code (disassembled with nd500-dis): NC-A06.DOM builds a 13-byte AND of two sets, then
  "BY SSKIP B.40, 0 / IF = GO" (branch on Z); CAT-LIB.NRF has "BY SSKIP B.1BC, 60B / IF >< GO".
  Neither shows which outcome each branch is meant for, so code does not settle it either way; it
  does not contradict the manual. The PLANC-500 G compiler holds SSKIP only in its inline-assembly
  word table; FORTRAN-500-K02, COBOL-85-LIB and LINKER-B01 have no SSKIP found.
- RetroCore's Z=1 for every ending came from an ND-5000 MICRO-5800-B30 run and a "corpus" made by an
  emulator core: not a source for the ND-500.
Fix, both emulators: differing byte Z=0, S=0 if byte > test else S=1; source runs out Z=1 S=0.
nd500x 0cffec9: three ending cases in test_string_examine_outside (all three fail without the fix,
18 of 18 with it); conformance case Sskip_BY_Skip3 (byte 66 > test 65) st 32 to 0, recorded again from
the RetroCore generator (same bytes as the edit); its two negative cases edited to match (the
generator does not make them). ctest 69 of 70: shell_typeahead_linker fails with and without this
change (107046 instructions, the test wants 107060; LINKER-B01 has no SSKIP; not looked into). CI
green. nd100x 95d99df pins it: ctest 114 of 114, CI green. RetroCore ff3dba5de:
Sskip_Endings_AsManual (two of three fail without the fix), generator Skip3 expects st 0,
STRING_sskip.json written again by TestND500_DualWriter (36 cases st 32 to 0); Emulated.Tests.ND500
2545 passed, 0 failed, 15 skipped before, 2548 passed, 0 failed, 15 skipped after.

## P18 - nd500x and RetroCore: a restarted string instruction starts again instead of going on (OPEN, found 2026-12-02)

All facts on this question are gathered for the CPU designer in NDInsight `SINTRAN/ND500/ND500-1987-INSTRUCTIONS-AND-STRING-RESTART.md` (2026-12-10), with marked readings of the ND-500 and ND-5000 control stores.

ND-05.009.4 section 4 ("During") and the PD (Part Done) bit in the status register: the real CPU
continues a string instruction after a page fault from where it stopped. Neither emulator keeps
part-done state; after P15/P16 they leave I1/I2 as they were and run the whole instruction again.
That gives the same result for every instruction whose elements read the same the second time. It
does not for a move whose source is changed by its own earlier stores (SMOVE/SMOVN/SMVTR copying in
reverse over an overlapping string, and the while/until moves, whose overlap the manual leaves
unpredictable anyway): elements stored before the fault are read again as source. No program is
known to hit it; noted in nd500x `Smovn.c`.
**Looked at 2026-12-02, left OPEN: the manuals do not describe the mechanism well enough
to build it.** What they say:
- ND-05.009.4 6.5.4: PD (Part Done) is set by the microprogram in a long instruction that can be
  stopped, to mark that it must be restarted, for example after a page fault in a string
  instruction. (ST1 bit 2, status only.)
- ND-05.009.4 chapter 2: the context block holds scratch registers called 'mic', which only the
  microprogram can reach, for instructions that can be stopped while they work on more data than the
  general registers hold. Table 5 numbers them 27, 28, 29, 30, 39 and 40 of the saved register block.
- ND-05.009.4 section 4, "During": such an instruction can be part done when the trap comes and go
  on after a restart; with one destination nothing is stored yet, with several the destinations are
  undefined; the trap handler must leave the saved register block alone if the instruction is to
  be restarted.
- ND-05.012.01 (Micro Program Guide), the user-instruction example MADD (pages 71-72): the first entry
  sets PD in S1 and clears a count of additions done (AM#11); a restart tests COND,PDONE, steps the
  count and the index registers back by one element, and goes on; the end resets PD. This is an
  example for a user-written instruction, not a description of the built-in string instructions.
What none of them says: for each string instruction, which "mic" register holds what (count done,
current source/destination address, direction), whether I1/I2 move before the trap, and how a
reverse move over an overlapping string goes on. Building it would mean choosing that layout, and it
shows in the saved register block a trap handler sees. Not built; nd500x and RetroCore unchanged.

## P19 - CAT-500 on lane 2 refuses a source that uses the putc macro of ND's STDIO:H; lane 1 compiles it (FIXED 2026-12-02)

**Fixed 2026-12-02:** nd500x c0c37ed. Lane 2 was wrong. The first difference between a
lane-1 trace and lane-2 PC dumps: CAT (CAT-CAT5-B06) stores the identifier 0020020E with
`w1 =: r2.1B` at P=0800C751, r2=7FC, so the four bytes are 7FD to 800, over a 2 KB page edge; both
lanes store it, and lane 2's memory, translated byte by byte, still holds it at P=080035DA. The
call there, `call $08004DC3` with the operand `IND(b.35B)` (the pointer at 7FD), then works with
002002F0: the last byte of the pointer came from the physical page after the first one. The hash
lookup with it finds nothing (bucket 70 hex instead of 0E), so CAT says the identifier is undeclared.
`compute_effective_address` read the pointer with `mmu_read32`, which translated only the first
byte. Lane 1 has the same code; its pages are physically contiguous (inference), so it read the
right byte.

Now `mmu_read16/32` and `mmu_write16/32` split at the page edge, and a trap vector entry, the words of
monitor calls and the debugger's word read do the same; a 16, 32 or 64-bit write whose second page is
missing stores nothing (ND-05.009.4 6.5.4). The non-crossing path is unchanged. Tests:
test_page_straddle, 18 of 36 checks failed before, 36 pass; ctest 71 of 71. RetroCore's ND-500 CPU
already split its accesses; its partial store is corrected with a test (11 of 11 cases failed before).
With CR LF sources, PC, FS, EXAMPLE, HW and NCD now compile on both lanes to byte-equal objects, twice
on lane 2: `docs/measurements/stdio-fs-2026-12-01.md` section 8. The text below is what was known
while it was open.

**Withdrawn 2026-12-02:** the entry of commit 30eff5c2 ("the fault did not happen again", "byte-equal
on both lanes") proved nothing. Its sources had bare LF line ends. With them NC-A06 prints `code
generation : ok` and writes an object of 191 bytes, decoded for FS: no MAIN, no string of the
program, only the header's `_CTMP` and the file name. Equal objects without the program say nothing
about P19. Also wrong in it: the lane-2 log "names only 31 calls, mostly 377B" (31 was the number of
answer lines; three call lines had been looked at), and PC1:CAT was not equal between those runs
(md5 4fcdc023... lane 1, 9be2645b... lane 2; not decoded), which the entry left out. "Built from
a09b1c2" was read from file times. CAT-500's MON call order on lane 1 in that entry is of a run
on that source without a body. The kept failing FS.C is the same text with CR LF line ends (595
bytes against 573).
**2026-12-02, morning: shown again, twice.** Lane 2, pack ND5000-NC.IMG (its NC-LIB:NRF now the November
1989 library; a compile does not link it, inference), `DIRECTORY SYSTEM`, the source FS.C (ND's
STDIO:H): `COMPILE EXAMPLE` then `COMPILE FS` in one boot, and `COMPILE FS` alone after the boot in
another. Both stop with `*ERROR* at 19   undeclared CAT identifier` and leave FS:NRF at 0 bytes. The
nd100x binaries are built from 0342132 and 772fd42 with uncommitted work of other sessions in the
checkout (the first one's exact state is not known). HW and NCD compile. Lane 1 compiles the same
FS.C. Kept on the machine in `~/lane2-packs/p19-2026-12-02`: the first run's pack after the run,
its transcript, emulator.err, command list and FS files, the second run's transcript and nd100x
binary (md5 d5cf365bdd842238ea1d79fcf83ec7d1). The pack of the second run was not kept.

With ND's own STDIO:H (`tools/image/nd500-c-include/STDIO.H`), the probe FS written with
`#include <stdio.h>` (`tools/image/nd500-probes/FS.C`; run as FSR while the old FS was compared)
passes NC-A06's preprocessing, syntax and semantic checks on both lanes. On lane 2 (SINTRAN III
VSX/500 L on nd100x 56a6904 with its ND-5000) CAT-CAT5-B06 then prints `*FILE* (LANE2)FSR:C;1`,
`*ERROR* at 19   undeclared CAT identifier` and leaves an empty FSR:NRF (0 bytes); NC's own listing
says no errors. Line 19 is `putchar(80)`, the first use of the `putc` macro, which stores into the
header's `static int _ctmp`. On lane 1 (nd500x 5f630b5, ndmonlib 5c8b992) the same source compiles
with no error, links and runs (`SIZE 28 FLAGOFF 12`, `P`, `END`). Sources without the macro (EXAMPLE,
NCD, and FS with the old header, whose putc is the library routine) give byte-equal NRF on both
lanes. ND shipped this header for NC-A06, so inference: lane 2 is the one that is wrong, in the
nd100x ND-5000 CPU or in what SINTRAN III gives CAT; not decoded. A two-line source with only
`putchar(80); putchar(10);` (PC.C in the measurement) gives the same CAT stop on lane 2 at its
first putchar. Measured: `docs/measurements/stdio-fs-2026-12-01.md` section 4.

Narrowed the same day: the header on the lane-2 pack is byte-equal to the floppy's and to lane 1's
copy (cmp). With NC's two-step form (`CHECK PC,"PC1","PC1"` then `GENERATE-CODE PC1,"PC1"`) the
intermediate file PC1:CAT that NC writes is **byte-equal on both lanes** (4096 bytes, cmp), and
CHECK passes on both; only GENERATE-CODE (CAT-CAT5-B06, started by MON 317B) fails on lane 2. On lane
1 CAT opens only PC1:CAT (read) and PC2:NRF (write), and also calls 412B FSCNT twice and 413B
FSCDNT (connect / disconnect a file as a segment), 117B RFILE, 120B WFILE, 422B GSWSP. So the
difference is inside CAT's run - the CPU or one of those MON calls - not in the header or in NC.
Not decoded further (stop rule). Next step: log CAT's MON calls on lane 2 (LANE2_MON_LOG) and compare
them call by call with lane 1's ND500X_MONLOG, starting with the 412B segment connects.

## P20 - nd100x: an illegal instruction goes on unnoticed in a shell run (FIXED 2026-12-02)

`docs/measurements/fault-loops-2026-12-02.md` section 4. 140177B in a :PROG: the nd100x shell runs on to the
next instruction (IID bit 4 is set and nobody looks); lane 2 prints `ERROR 24 AT      5; ILLEGAL INSTRUCTION`
(the address after the instruction), a console report, and is back at `@`.

Fixed in nd100x ec6d261: a program run by the run library ends with SINTRAN's line and the address after the
instruction. `test_run_end` with 140177B, 141100B and 142501B (without the change the run does not end: killed at 60 s);
`test_fault_loop` checks that outside the run library nothing stops and IID bit 4 is set, as before. Which words
the hardware refuses was read (ND-06.014.2A 3.3.9 names ten groups), not measured: nd100x takes every word it has
no instruction for.

## P21 - nd100x: a repeated fetch fault never sees a stop request (FIXED 2026-12-02)

`docs/measurements/fault-loops-2026-12-02.md` section 3. With a fetch from an absent page, or memory full of
illegal words in the shell, `cpu_run` does not return: F12 and ESCAPE are not answered; in the fetch
case the instruction limit is not seen either. SIGTERM ends it.

Fixed in nd100x ec6d261: a faulted instruction uses its tick, so `cpu_run` returns at the end of its slice; the limit
counts fetch faults. `test_fault_loop`, 4 of 5 checks failed first (cpu_run never returned, the limit and the stop
flag not seen). F12 and ESCAPE are read in the same place between slices and were not typed again.

## P22 - nd500x: a debugger read of an unmapped address moves a live program into its trap handler (FIXED 2026-12-02)

`docs/measurements/fault-loops-2026-12-02.md` section 3. `readMemory` of 00000014 on stopped LED-NEW dispatched
a 44B: P went from 08001A24 to the handler 080200F4 and OTE1/OTE2 to 0; the read answered 4 zero bytes and
success. `dap_xlate_addr` clears the trap state after `raise_trap` has already entered the handler.

Fixed in nd500x b1b0119: the debugger only looks at the tables (`nd500_mmu_peek_access`) - readMemory, writeMemory,
variables, watchpoints, disassembly, the monitor's memory, heap and stack dumps. An address with no page is
answered unreadable and nothing is stored. `dap_adapter` `test_unmapped`, 18 checks failed first; the whole CPU
record is compared before and after. LED-NEW itself was not run again. RetroCore's ND-500 debugger reads memory
with `ReadVirtualMemory` (`DebugCommands.DebugStepper.cs` ReadMemoryWithMMU, `DebugCommands.ND.cs` heap and
stack), which raises the trap: by reading only, not changed.

## P23 - nd500x: tests fail in the sanitizer build (FIXED 2026-12-02)

Found in the sanitizer build (`build-asan`): `ndbus`, `wext_clock`, with leak detection on eight more, `dom_nc_compile_a` and
`_b`. Fixed in nd500x 3005796 and ndmonlib 6b4bb6f. Our own code: the source lines of a symbol file and the handler table of
ndmonlib were never freed; `nd500_cpu_free` left the freed CPU in its machine, and `nd500_machine_free` freed it again
(`wext_clock`). Test code: 1,024 bytes copied from a text of 20 (`ndbus`), machines, CPUs and pools not freed, an int
overflow (`float_math_ballpark`). `dom_nc_compile_*`: the test gave the CPU no monitor call handler and its SINTRAN root
had no USERS.JSON. 10 tests failed before, none after, with leak detection on.

## P24 - nd500x: several programs in one process disturb each other (FIXED 2026-12-02)

`docs/measurements/many-cpus-2026-12-02.md`. Found for `src/docs/plan-many-cpus.md` in the sintranx repository:

1. The start and the end of a machine reset the SINTRAN file tables (nd500x 07224fc).
2. Settings and instruction tables were not safe at first use, also for the ND-5000 CPUs of a booted machine (a9868cb).
3. One staged domain per process (02a5413); one list of growing segments (b858578); one set of translation caches, and
   a map of translation pages that was never cleared (b4dbdac); one trap store (051b79f); one CPU lock (d8c6943).

## P25 - ndmonlib: the end of a program gave back reservations (FIXED 2026-12-02)

Measured on lane 2: an ND-100 program (`docs/measurements/log-in-out-2026-12-02.md`) and an ND-500 program (0B, and the end by a
fault: `docs/measurements/many-cpus-2026-12-02.md`) leave their reservations with the terminal until the log-out; the same
terminal may reserve again. ndmonlib 6747d77, 05b804a. `mon_session_end` (5991e81) gives back what one session holds when
its console goes; it is not a log-out. 104B waited on the thread that makes every monitor call; it waits on the program's
thread now (4db1211). The notes for 104B, 122B and 123B are in the YAML (NDInsight 9032680a).

## P26 - nd500x: a closed terminal does not end the session (FIXED 2026-12-02)

A shell whose terminal closed was killed at the prompt (nothing given back), and inside a program `exit` was called in
the signal handler (status 129). Fixed in nd500x d8c6943: SIGHUP and the end of a telnet line end the program's run, then
the shell; `shell_hangup` closes a real terminal. ndmonlib's own handler called `exit` too; since ndmonlib 1d18cca it
sets a flag (`mon_console_stop_flag`) or lets the signal end the process (test `console_end`, 5 of 5 checks failed first). nd500x
086a9a3f uses the flag; nd100x 4bdcf3f ended the process inside its own handler and now ends the shell in order (test
`shell_hangup`, a closed pseudo-terminal at the prompt and during a program, both failed first).

Since nd500x d8c6943 a shell with piped input did not end at the end of the input (readline's hook kept it waiting); the hook is now set
for a terminal only: 9162c37, test `shell_hangup`, two cases that failed first. Runs through the oracle scripts with builds d8c6943 to 373fe76 hung.

## P27 - nd100x: nd120_tpe_pipe sometimes stopped with "TPE42 The clock does not work" (test FIXED 2026-12-10; hand boot without the setting OPEN)

Cause, measured 2026-12-02: TPE Monitor B01 starts the clock at instruction 1,000,194 and reads its count of clock
pulses once, 152,001 instructions later (056347B, test at 030566B): 0 is fatal. The default clock (`--rtc=wall`) pulses every
20 ms of host time, and the CPU runs at full speed: 152,001 instructions take 8 ms, so a pulse among them is a matter of phase.
A real ND-100 (0.5275 MIPS) takes 288 ms for them. Older than the many-CPU steps: the nd100x binary of 16 November fails too
(10 of 80 runs, 4 at a time; 1,172,996 instructions, as on 2 December). With it, `--rtc=ticks` 0 of 16 and `--throttle` 0 of 16 fail.
Not fixed: the wall clock is the chosen default (nd100x e3e93ee), and a longer limit or a retry would only hide it. The owner's
choice: what a stand-alone program gets (ticks, or a throttled CPU). Also nd100x BUGS.md I2.

Owner's decision, 2026-12-10: the default clock stays the wall clock at full speed. `nd120_tpe_pipe` passes `--rtc=ticks`
(nd100x eeb9743, `tools/examples/tpe_instruction_nd120.py`): 12 of 12 runs passed (Debug, `HOUSE_WERROR=ON`). A TPE floppy booted
by hand uses the same setting, `--rtc=ticks` or `[machine] rtc = ticks` (nd100x docs/TPE-AUTORUN.md). Still open: a hand boot of a TPE
floppy without that setting can stop with TPE42 (nd100x BUGS.md I2 stays open for that).

## P28 - nd500x: a :DOM that is a FIFO hung the shell; the services pointer raced (FIXED 2026-12-02)

The loader opened NAME.DOM with `fopen`, which waits for the other end of a FIFO (test `old_domain` hung, killed by its alarm). It uses
ndmonlib's `mon_host_open` now. `nd500_run_machine_start` wrote the process-wide services pointer at every start while other
programs read it (ThreadSanitizer reported it with two starts, test `run_many_starts`): written only when it differs, atomic.
Two races of the telnet line, found by the sanitizer run, are fixed too. nd500x 8bad48e.

## P29 - The image held PLANC-100-I01 as two files that are started by name; its second segment is not a program (FIXED 2026-12-02)

`make-nd-planc-img.sh` step 7 installs the pair (DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT), and
`verify-nd-planc-img.sh` step 4 starts PLANC-100-I01 after a new boot; both scripts run, steps 1 to 8 ok (`docs/image/verification.md`).
Why PLANC-100-B-I01 printed nothing, and why ESCAPE often did not stop it: `docs/measurements/nd100-compilers-shell-2026-11-30.md` sections 26 and 27.

## P30 - nd500x: `nd500_domain.c` puts and reads the domain boundary marks at virtual B-8 and B-4 as physical addresses (FIXED, 2026-12-10)

`nd500_domain_switch` and `nd500_domain_is_boundary` read and wrote `cpu->B - 8` and `cpu->B - 4` with `nd500_bus_read32` / `write32`,
which take physical addresses, at the wrong places (the entry instructions put PREVB at B+0 and RETA at B+4, `Ents.c`, `Retk.c`).
Nothing called them; a domain call goes through `nd500_indirect.c`.

Fixed by removal: nd500x be8208e (2026-12-03, on origin/main) removed the 21 never-called functions of `nd500_domain.c`, these three
among them; init, allocate and free stay. Checked 2026-12-10 on nd500x 624ad36: `nd500_domain.c` is 94 lines with only those three
functions, and a search of `src` finds no access at B-8 or B-4. No CPU instruction changed, so there is no RetroCore counterpart: the
removed code was nd500x's own domain helper, never part of the instruction set.

## P31 - nd500x: a debugger's pause ended a program of the run library (FIXED 2026-12-02)

A pause cleared `run_flag`; the run loop took that for the program's end. `nd500_dbg_pause` now asks the loop to stop, and the loop calls
`debugger_stop` as at a breakpoint. nd500x a6e0c24, test `run_many_dap_pause` (3 of 6 checks failed first).

## P32 - nd500x: two machine starts at once wrote the process-wide trap store (FIXED 2026-12-02)

`nd500_run_machine_start` reset its CPU with no trap store bound, so the reset cleared `g_trap_state` - of every program
that uses the default store - and two starts on two threads raced (ThreadSanitizer, `run_many_starts`, one run of several). It binds the
CPU's own store around the reset now. nd500x, with ndmonlib 3d7c4d9; check "a machine start leaves the thread's other trap store alone" failed first.

## P33 - nd500x and RetroCore's ND-500 CPU: five of the six 1987 words PLANC-500 G writes are not decoded, PLCCN has two operands where the compiler writes three (OPEN, 2026-12-05)

All facts on this question are gathered for the CPU designer in NDInsight `SINTRAN/ND500/ND500-1987-INSTRUCTIONS-AND-STRING-RESTART.md` (2026-12-10), with marked readings of the ND-500 and ND-5000 control stores.

PLANC-500 G compiles `W PLCCN`, `W NCPLC`, `BY WHOLE`, `BY RHOLE`, `BY MHOLE` and `BY SSMOV` in `$*`, each with three
data-element operands, to the codes FFFD, FFFE, FE9D, FE9E, FE9F and FE77 (real object of `tests/oracle/pre/ASP51`;
forms and messages `ASP50`; `real-compiler-faults.md`, "The 1987 instruction words"). Owner 2026-12-05: all five are
to be built in nd-lang, and the CPU emulators must know what to do with them.

What the emulators have (read 2026-12-05, nd500x 89604e0, RetroCore 88a8a860a):
- **PLCCN (FFFD):** decoded in both, with TWO operands (`nd500x src/cpu/instructions/SYSTEM/Plccn.c`, RetroCore
  `Emulated.HW/ND/CPU/ND500/Instructions/SYSTEM/Plccn.cs`); a third operand gives an illegal operand trap. Both
  files already note that the PLANC-500 assembler writes three.
- **NCPLC (FFFE), WHOLE (FE9D), RHOLE (FE9E), FE9F, FE77:** decoded by neither.
- RetroCore's `Svers.cs` says in its comment that SVERS is 0xFFFE; its table and the manual say FFFB (16.35). The
  comment is wrong; FFFE is NCPLC.

What the manual gives (ND-05.009.4): PLCCN 15.15 and NCPLC 15.16 (the descriptor conversions, operation and status
bits), RHOLE 16.26.1 and WHOLE 16.26.2 (moves between a string and a NUCLEUS hole, traps PV, IOV and descriptor
range), all with two operands; FE9F is TOSSP (16.30, one operand, a stack overflow check); FE77 SSMOV is "reserved
for future use" with no operation.

Not known, and needed before an emulator can run them as the machine does: what the third operand is, what FE9F does
with three operands, and what FE77 does. These belong to the emulator owner (nd500x, then RetroCore with its variant
tests); nd-lang does not change the emulators.

2026-12-10 (sintranx PLAN P3, EMU lane): the real compiler run again on ASP51 (PLANC-500 G, June 9, 1986): each
of the six is the opcode then three operands of five bytes (specifier byte, four-byte displacement), codes
FFFD FFFE FE9D FE9E FE9F FE77 in its NRF. The manual pages were read again (15.15 p268, 15.16 p269, 16.26.1 p301,
16.26.2 p302, 16.30 p313; SSMOV reserved in the code table, octal 177167); no ND-500 manual describes a third
operand, the NUCLEUS hole table, an MHOLE, or an SSMOV operation. So none of the five is built. Instead both
emulators now stop BY NAME on FFFE, FE9D, FE9E, FE9F and FE77 (not the illegal instruction trap, since the codes are
in the manual): nd500x a26699c (`STOP_INSTRUCTION_NOT_BUILT`, test `not_built_words`, failed 5 of 5 before;
test_conformance 100437 passed 0 failed before and after; ctest 103 of 103); RetroCore the same in
`CpuND500.Execute.cs` (`TestND500_NotBuiltWords`, failed 5 of 5 before; Emulated.Tests.ND500 2569 passed, 5 failed
(the new test), 15 skipped before; 2574 passed, 0 failed, 15 skipped after; commit 612e037b4, not pushed) and RetroCore's wrong `Svers.cs` comment corrected to FFFB. PLCCN is left as it
was (two operands, the manual's form), so compiled code with its third operand still decodes wrongly after it.
Still OPEN: what the third operand is, which of TOSSP/MHOLE FE9F runs, and what FE77 does; and whether to build
NCPLC/WHOLE/RHOLE/TOSSP in the manual's own forms, which the compiler never writes (owner's decision).

## P34 - ND-500: an imported `MON74` (SetStartByte) receives the value last left in W1, not the INTEGER4 argument the call stores (OPEN, 2026-12-07)

Measured 2026-12-07 in sintranx (MON 74B log) with `src/planc/runtime/screen-planc/VTLIB.PLNC`, which declared
`IMPORT ( ROUTINE VOID, VOID (INTEGER, INTEGER4) : MON74 )` and linked PLANC-LIB. Our ND-500 code puts
the two arguments at `r.20` and `r.24` and calls `ndref_MON74,$0`. The start byte the monitor received
was each time the value in W1 at the call, not the one stored at `r.24`:

| call | stored at r.24 | W1 at the call | start byte received |
|---|---|---|---|
| `6 =: pos; MON74(vtFile, pos)` | 6 | the file number from MON50 (101B) | 101B |
| `114B + 16*(k-1) =: pos; MON74(vtFile, pos)` | the position | the position (computed in W1) | the position |
| `2 * off =: pos; MON74(vtFile, pos)` (computed in W2) | 2 x 811 | the record length 720 | 720 (1320B) |

`MON1`, `MON16`, `MON43` and `MON50` called the same way received their arguments correctly. Cause NOT
known: whether PLANC-LIB's MON74 expects its INTEGER4 in a register, by address, or our IMPORT type is
wrong, has not been checked against the real compiler's code for a MON74 call (no such call in the
golden listings). Until it is: `VTLIB` positions with `MONITOR_CALL('SetStartByte', ...)`, a different
call path, and this entry stays open.

## P35 - Screen library: the echo of the keys VTINBT reads differs from the real VTM's (FIXED, 2026-12-09)

The real ND-500 VTINBT reads with InputString (MON 503B): at most 1 byte, break and echo strategy 5,
tables -1 0 0 3 (its MON log, 2026-12-07); the real ND-100 VTINBT calls SetBreak (4B) and SetEcho (3B) with
strategy 5 before In8AndFlag (310B) (its MON log, 2026-12-08). The library now does the same on each machine
(`ECHO34` in `src/planc/runtime/screen-planc/<target>/VTFILE.DEFS`); the ND-500 503B goes through MONITOR_CALL with an
INTEGER ARRAY element as the buffer (one operand) and takes the byte count, since #MON_P takes the error exit
after a normal read (`real-compiler-faults.md` 3.20). Measured: the ND-500 build in sintranx gives output and
input bytes equal to the golden (SCRKEY, type 103, the MON-log cut of `tests/screen/golden-from-log.py`); the
ND-100 build on SINTRAN K prints the same as the real VTMR. Still open: on the PC (`screen_gate`, the host
runtime with the same 503B arguments) each key is still echoed before its code, on types 6 and 103, so
SCRKEY stays red there. Where the PC's echo comes from is not found yet. In sintranx the screen shows the
same difference while the MON logs do not: SCRKEY with the real VTM shows only `z` before its code, ours shows
most keys, and yet from CloseFile on the two logs hold the same calls in the same order (the read part
included). In the first key read only the buffer address and the device differ (real 44B, ours 1; passing the
ExecutionInfo device did not change the echo, tried 2026-12-08). Before CloseFile the logs differ: ours reads
the table with about 2,170 InByte calls where the real VTINIT makes two DeviceFunction (144B) reads, and the
real VTINIT also makes 262B, 143B, 13B ClearInBuffer and 263B, which ours does not. Whether any of these
explains the echo is not tested. Adding the real VTINIT's SetTerminalType (17B, type + 166000B) changed
nothing (tried 2026-12-08). The echo is not one of the program's output calls.
With the device written as 44B in the 503B call (a scratch build, 2026-12-08) every argument of every
key read equals the real VTM's except the buffer address (the real VTM moves its buffer on by one byte
per read), each read returns ok with one byte, and the screen still shows the keys. ClearInBuffer (13B)
at the start of VTINIT changed nothing either. The real VTINIT's other early calls (262B, 143B, 263B)
read information only. So the echo on the sintranx screen does not follow from the program's monitor
calls; where it comes from is outside this repository's code and not found.
Read in the code, 2026-12-08: ndmonlib echoes a typed byte in its terminal driver step, with the echo
strategy set at that moment (5 here: table ECH5, which echoes every printable character but 126 and 127,
`mon_terminal_state.c`). On a typed console (sintranx) the step runs when the byte ARRIVES, and only
while a read found nothing waiting (5ECHO on, `tin_read_found_empty`); a break turns it off again
(`tin_step_in`). Bytes that arrive while it is off are read later without any echo. So on sintranx
whether a key is echoed depends on WHEN it arrives against the program's reads, not on the call
arguments - which fits equal MON logs with different screens. On the PC the host console sets no
`is_typed` (`src/planc/runtime/planc_mon_ndmon.c`), so ndmonlib runs the step when a read TAKES the byte (the
script form): every printable key byte is echoed, which is exactly the extra text in `screen_gate`
(`[A`, `a`, `OQ`, `OR`, `[17` before the codes on type 6; ESC and control keys not). The golden files
come from keys typed into sintranx, where most were not echoed. So the PC gate compares an echo that
depends on typing time with one where every byte counts as typed during the read; it cannot be equal
until the PC run models when each key arrives, or the echo is compared separately. The question left
for sintranx: why the real VTM's run did not echo `a` (typed while its read waited, ECH5 echoes it) -
not measured; the sintranx session owns the terminal timing.
Correction, 2026-12-08 (later): the real VTINBT does NOT read every byte with strategies 5 5. It reads
the first byte of a key with break 5 and echo 5, and every later byte of the same key with break 0 and
echo -1 (real SCRKEY MON log in sintranx, type 103, every escape key). The earlier "same calls" compared
the first read only. Ours now does the same (`keyByte`). Measured after the change, keys
`ESC [00_`, `ESC [68_`, `ESC [42_`, `a`, CTRL-A, `ESC [13U`, `z`, RETURN: our ND-500 build in sintranx
makes the same 503B calls with the same bytes, except the device (ours 1, real 44B) and the buffer
address; its screen shows `a` and `z` before their codes, the real VTM's only `z`. A scratch build with
device 44B still showed `a`. On the PC the extra text is now `a` and `z` (type 103) and `a` (type 6),
no longer the bytes of the escape keys. Also found: the golden files are cut from the MON log
(`golden-from-log.py`), so they hold the program's own output only and never an echo, while the PC gate
compares the whole terminal stream, echo included.
2026-12-09: ndmonlib 91382ed gives ConsoleIO an optional `write_echo` that gets the terminal driver's
echo (and the BEL for a dropped byte); the program's own output stays on `write_char`. The PC runtime
sets it (`con_write_echo` in `src/planc/runtime/planc_mon_ndmon.c`): with `PLANC_ECHO_FILE` set, the echo goes to
that file. `screen_gate` now compares the program's own output only, as the golden files hold, and
SCROUT and SCRKEY are equal on types 103 and 6. The echo files of that run: `az` on type 103, `a` on
type 6. Still open: (1) the echo is not compared with anything, since there is no echo reference yet;
one has to be recorded in sintranx with the arrival time of each key against each 503B call. (2) Why
the real VTM's run in sintranx did not echo `a` while ours did. The sintranx session read SINTRAN's
terminal driver and TTGET (13-MRES-SINI.NPL) and found ndmonlib following them; ECH5 echoes both `a`
and `z`. ndmonlib c811217 then added the two parts of SINTRAN's driver it did not model, the count
break and the flag 5ALEC (XC-P2-1.NPL, 13-MRES-SINI.NPL); its test vtm_key_timing gives the same
result before and after. In that test `a` goes unechoed only when it arrives while a read with echo -1
waits on an empty buffer, and that needs a read with echo -1 issued after a key's last byte. The MON
logs show the read after a key is a first-byte read with echo 5, so that case does not fit them. The
cause is not found.
2026-12-09, cause found: that last point was wrong for the real VTM. In its MON log (type 103) the
read after ESC [42_ - a key word 80 1F, which gives no code and reads on - is a read with break 0 and
echo -1; it waits, and `a` arrives during it (341B, parity kept). On type 6 the same after Control-_
and ESC O Q. Ours read that byte as the first byte of a new key (5 5), so `a` was echoed. `keyByte`
- ndchat CHATUI: no key ever acts on the ND-500 build or the .snx build. CHATUI compares VTINBT's
  answer with plain codes (27, 13, 8, 127, 32-126, 201, 197) and does not use VTKEY.DEFS; the ND-500
  VTINBT gives the code in the top byte (docs/screen-library-analysis.md), and so does ours for .snx.
  This is why neither ESC nor `/exit` ended the ND-500 CHATUI (P41 sixth round): the typed letters never
  reach its input line, so `/exit` is never seen. Also on type 6 a lone ESC waits for the next byte (above).
- sintranx: `@CHATUI` answers NO SUCH FILE NAME while LIST-FILES shows (SYSTEM)CHATUI:DOM; `@CHATUI:DOM`
  runs it. A command typed right after start, before the `@`, is lost.
- CHATUI's history lines carry the wall-clock minute, so two runs started across a minute differ there.

now reads the byte after 80 1F with 0 -1 as well. Measured in sintranx, keys 0.7 s apart and all at
once, types 103 and 6: the 503B calls of ours equal the real VTM's in order, strategies and bytes;
both screens show only `z` on type 103 and no echo on type 6. The PC gate's echo files are now `z`
(type 103) and empty (type 6), and `screen_gate` holds them to golden/SCRKEY.103.echo and
golden/SCRKEY.6.echo, written from the real VTM's screen (the MON log holds no echo). Not measured:
whether a control byte (ESC, CR, Control-A) is echoed (the screen cannot show it; ECH5 echoes printable
characters only), and the MON log has no arrival time per byte (only "return waits").

## P36 - Screen library on the ND-100: OutputString to the terminal ended in ERRETURN -2 (FIXED, 2026-12-08)

On the ND-100 (nd100x, SINTRAN K, the console) `MONITOR_CALL('OutputString', 1, n, buf)` ends in
ERRETURN 177776B (-2), also with the device ExecutionInfo (MON 143B) returns (1 on the console). The real
ND-100 VTM (`VTMR:BRF`) refers to no OutputString; its VTWBUF unit refers to MN162 (OutString) and MON2.
Fixed: the ND-100 build sends with `MONITOR_CALL('OutString', 1, buf, n, status)` (`OUT162=1` in
`src/planc/runtime/screen-planc/100/VTFILE.DEFS`). Without the fourth parameter (ReturnStatus, as in the manual's
form) the call wrote over the library's data and the cursor column came out wrong. Two more ND-100 faults
were found on the way: OpenFile access 3 makes every InByte end in ERRETURN 124B (the ND-100 build opens
with access 1), and on the 16-bit INTEGER a table word with its top bit set is negative, so every high byte
taken with `SHIFT -8` is now masked with 377B. Proof: SCROUT built with the real VTMR and with this library,
run through `tools/oracle/planc100-oracle.sh` with `ORACLE_TERMTYPE`: the raw console bytes in the session
log are equal, 372 bytes on type 103 and 332 bytes on type 6. That comparison is not in a gate yet.
Since 2026-12-09 the ND-100 build sends with OutUpTo8Bytes (22B) as the real VTOPSTR does (`OUT162=2`:
OutByte for one byte, 22B per 8 bytes, a 0 byte alone; VTMR:BRF unit 77, which uses OutString only for
a write over 384 bytes to a device other than 1); the 65 calls of SCROUT equal the real VTMR's, traced
on SINTRAN K with nd100x's `ND100X_GUEST_MON_TRACE`.

## P44 - sintranx: a line sent at once while a program reads device 0 keeps only 72 bytes (FIXED, 2026-12-10)

At COS-CONN-TO-E02's `C-T:` prompt, 110 characters and RETURN sent in one piece: lane 2 echoed all 110 (MONED
reads each byte as it comes), sintranx kept the first 72 and lost the rest and the RETURN
(`measurements/moned-keys-lane2-2026-12-09.md` section 4). 72 is the terminal input buffer of ndmonlib e2a3d8b
(type-ahead, P43); in sintranx the bytes come into it before the program's 1B empties it. How SINTRAN III's
driver and MONED share the buffer while a read is waiting is not read. Seen with the MCP `terminal_send` tool,
which gives the whole text at once; typing at human speed was not tried.

Fixed in ndmonlib 7542a84 (its BUGS.md M112). Read in ndmonlib: `mon_tin_arrive` moved every byte a typed console
held into the 72-byte buffer at the next monitor call or ESCAPE poll, before MONED's read took the first one, and
threw the rest away as a full buffer does. MONED waits for each byte and takes it as it comes, so while MONED
reads, the bytes now stay in the console and MONED's read takes them one at a time; the 72-byte limit is
unchanged for bytes typed while no read waits (`measurements/type-ahead-2026-12-09.md`). sintranx built with
ndmonlib 7542a84 (pin not moved), the same 110 characters and RETURN through `terminal_send` at `C-T:`: 110 X,
then `\r\nTOO LONG STRING\r\n\r\n`, then `\r\nIllegal command`, as on lane 2. ndmonlib test
`test_nd100_device0_line_reader`: 1 check failed before, 0 now. No new lane-2 run was needed: the 110-character
case was measured already (section 4 of the measurement above).

## P42 - chat typing on .snx: an ESC that starts no key sequence loses the byte after it (OPEN, 2026-12-09)

Measured with `tools/snx/chat-typing.py` (keys `tools/snx/chat-keys.txt`): ndchat's CHAT and CHATUI built as
.snx with our screen library and for the ND-500 with the real INTERF, COBOL-85-LIB, MON-CALL-LIB-A00,
PLANC-LIB (and XMP-500-B02 for CHAT), each run in a sintranx of its own (types 6 and 103), the same 31 keys
typed into both, the bytes passed to MON 504B/2B compared key by key.

- CHAT, type 6: equal for the start screen and every key (letters, space, BACKSPACE, DEL, RETURN, the
  four arrows, PAGE UP, PAGE DOWN, Control-W, `/help` RETURN and the key that closes the help panel)
  up to ESC. After ESC the next key `/` differs: the real VTM gives `/` (the program's input line shows
  `/exit` and `/exit` ends it with `bye`); ours gives nothing for ESC `/`, the line is `exit` and the
  program answers `not in the room yet`.
- CHAT, type 103 (the VT100 key bytes typed on a TDV 2200 type): ESC `[` `A` ... gives `[A` as typed
  characters on the real VTM; ours gives nothing for the whole sequence. Equal before that key.
- The real VTM, read in the MON log (CHATUI and KEYPROB, ND-500, type 6): after ESC it reads the next
  byte with no time limit (MON 511B, words 0, -1, -1; the first byte of a key is read with 5, 5, -1),
  and after ESC `/` the following read takes the next typed byte (`a`), so ESC and `/` are taken in one
  VTINBT call. Ours (VTLIB VTINBT): escPlace finds no entry, VTINBT gives status 9 and drops the bytes.
- Read and copied (2026-12-09): COBOL-85-LIB's VTBREAD (probe `tests/screen/SCRESC.PLNC` linked by
  `ndlink -v`, `nd500-dis`; the addresses are in VTLIB's escPlace and VTINBT). When no key matches, only
  the first byte read is given (its part 0 word if in the record's range, else the byte itself); the
  bytes read after it stay and are matched again from the start, each giving its own key on the next
  calls. A byte is read only when an element needs one. The VTM itself writes such a later byte when it
  is 40B-175B. Also read and copied: element 02 is exactly two characters (the second not tested), an
  entry's count is that of its last range element, lengths are rounded up to even, and type 6's second
  list after the entries (head 01 ESC, then strings) gives keys too.
  Measured on the real VTM in sintranx (SCRESC goldens, in the gate, which failed on the old VTLIB):
  type 6: ESC `/` gave 33B, `/`; ESC `[` `Z` gave 31B (second list); ESC ESC `c` gave 33B, 33B, `c`;
  ESC `[` `2` `/` `~` gave the ESC [19~ code 335B. Type 103: ESC `[` `A` gave 33B, `[`, `A`; ESC `[` `1`
  `Z` `_` gave the ESC [52_ code 214B.
  This explains both chat runs: on type 103 ESC `[` `A` gives 27 first (CHATUI takes its ESC branch),
  then `[` and `A` (CHAT ignores the 27 and puts `[A` into its line). The parity bit on `[` (333B in
  the log) is dropped before matching, as for every key (ESC [17~ decoded with 261B 267B in SCRKEY).
  Not done: ESC at the end of input (the real VTM waits with no time limit, nothing to measure); the
  second list with more than one first byte (refused, status 9); the ND-100 VTM (not read, unchanged).
  The VTM's own echo of a later byte (read and measured 2026-12-10): VTBREAD 14746B-15073B writes a
  byte it hands back from its buffer when its bit is set in the echo table (17522B) and clear in the
  break table (17602B) and the echo strategy cell 17350B is 3 or more. VTINBT passes 17350B, which only
  VTINIT (5) and VTBREAD set, so it is 5 in CHAT too; the program's own MON 3B (CHAT sets -1) does not
  change it (measured: SCRESC with MON 3B -1 first, and with ESC and `/` typed apart, still echoed `/`).
  CHAT did echo: the echo goes through VTOPSTRING into CHAT's VTDBUF buffer (INTERF's #GETTERMINA turns
  it on), and before its next read the real VTBREAD sends that buffer as the output part of MON 511B
  Why PLANC cannot make that call (read 2026-12-10, probe SCRESC linked by `ndlink -v` against COBOL-85-LIB,
  MON-CALL-LIB-A00, PLANC-LIB, `nd500-dis -o`): the real VTBREAD does not use MONITOR_CALL. At 7266B-7455B
  it fills the next frame (R := B.10; R.24 to R.114) and calls 31323B, the COBOL-85-LIB module VTSTOI,
  whose only work is `CALL` MON 511B with 16 operands (31331B), as VTINST (31244B) is MON 503B with 14 and
  VTOUTS (31301B) MON 504B with 3. PLANC's MONITOR_CALL goes through #MON_P, and #MON_P's table of ways
  (MON-CALL-LIB-A00, src/planc/runtime/planc_monp.c monp_way) has way 7 for 511B: no call, error 76B. No 511 line in
  MON-CALL-NAMES.DATA either. So the same call needs a VTSTOI of our own (on the PC a runtime routine that
  hands the 16 words to MON 511B; ndmonlib has 511B DVIO with 16), which is new runtime code: not built.
  (read routine 6727B-7174B; with the buffer off it calls VTWBUF and reads with MON 503B). chat-typing.py
  cut only MON 504B and 2B, so the `/` looked missing; ours sent it later, with CHAT's next VTWBUF.
  Copied: VTLIB's keyByte calls VTWBUF before each read (the same bytes in the same order, but with
  MON 504B, not MON 511B: no 511B name in PLANC's MONITOR_CALL table). Gate probe SCRESB (failed on the
  old VTLIB); golden-from-log.py and chat-typing.py now also cut MON 511B's output part.
  chat-typing.py rerun (2026-12-10, ndchat 1f7d9ff, both builds made that day): CHAT with chat-keys.txt
  equal for the start and all 31 keys on types 6 and 103; CHATUI with chatui-keys.txt equal for the
  start and all 25 keys on types 6 and 103 (on 103 both leave at ESC [ A, as above).
  Still different: the call that carries the buffered bytes (MON 511B on the real VTM, 504B in ours).

Not ours, written down for their owners:
CHATUI again after ndchat 1f7d9ff (VTKEY:DEFS included, the key shifted down when KEYTOP=1), keys
`tools/snx/chatui-keys.txt` (CHATUI's own keys: no `/help`, no ESC, ends with `/exit` RETURN), both builds
from that commit:
- Type 6: equal for the start screen and all 25 keys; `/exit` RETURN ends both. The CHATUI fault above is
  gone.
- Type 103: equal up to the VT100 cursor-up bytes ESC `[` `A`. Both sides read the same three bytes
  (MON 511B on the ND-500, MON 503B on .snx, the same wait words). The real VTM's CHATUI then leaves
  (it clears the screen and resets the terminal), which only its ESC branch does with an empty input
  line, so the real VTINBT gave ESC (27) for the sequence (taken from the branch, the value itself is not
  in the log). Ours gives no key and the program goes on; the next six keys print nothing on either side, then every key is SKEW (one side
  has ended, the other's timer still fires).
  This is this bug: a sequence that matches no entry. It agrees with the CHAT measurement above: the
  real VTM gives 27, then `[`, then `A` (the rule read above).

The every-five-seconds output of CHATUI is cut out on both sides: output between a MON 11B (Time) and
the next MON 104B (Hold) is the timer's, counted per side and not compared. Not in ctest: it needs
sintranx, ndchat, wasi-sdk and the real ND-500 libraries, none of which the screen gate needs.

## P41 - Screen library for .snx: the PLANC-SCREEN-H routines and three VTM routines they call do not exist (OPEN, 2026-12-09)

ndchat's CHAT, CHATUI and KEYPROB do not link as .snx modules. Since 2026-12-09 `tools/snx/build-snx.sh`
adds `src/planc/runtime/screen-planc/VTLIB.PLNC` (with `src/planc/runtime/screen-planc/snx/*.DEFS`, the ND-500 values) when a
program calls one of its routines, so every VTM name the three programs call is defined. What wasm-ld still
refuses by name (measured, the three builds of 2026-12-09):

- KEYPROB: `BLANKSCREEN` `BYTDIS` `RESETSCREEN`
- CHATUI: those and `FRAME` `FULLBAR` `INTDIS`
- CHAT (with CHATARR, CHATLIB): `BYTDIS` `FRAME` `FULLBAR` `INTDIS`

These are PLANC-SCREEN-H (`SCREEN:SYMB`; the ND-500 code is `INTERF.NRF`, the ND-100 code `INTRF1B:BRF`).
`src/planc/runtime/ndlibscreen/screen_planc.c` has them in C for a VT100 only, written from console bytes, not from
the library's code and not from the terminal tables, so it is not used for .snx.

Read in the real code (KEYPROB's ND-500 objects linked by ndlink with `INTERF.NRF`, `COBOL-85-LIB.NRF`,
`MON-CALL-LIB-A00.NRF`, `PLANC-LIB.NRF`, disassembled with nd500-dis; docs/screen-library-analysis.md,
"PLANC-SCREEN-H on the ND-500: what the code calls"): `BLANKSCREEN` and `RESETSCREEN` first call an inner
routine (`#GETTERMINA`) that, on its first call only, calls `VTINIT`, `VTINFO`, `VTDBUF` and `MON71`
(DisableEscape). `RESETSCREEN` then calls `VTEXIT`. `VTINFO`, `VTDBUF` and `VTEXIT` are not in VTLIB, so
not even these two short routines can be copied yet. `BYTDIS` (about 1000B bytes, with the inner routines
`#GETDISATTR` `#FANCY` `#WTEXT` `#MERK` `#XCHAR` `#BELL`), `FRAME`, `FULLBAR` and `INTDIS` are not read
yet.

To close: read `VTINFO`, `VTDBUF`, `VTEXIT` in COBOL-85-LIB and add them to VTLIB; then write the
PLANC-SCREEN-H routines in PLANC from INTERF's code; then run KEYPROB and CHAT in sintranx and compare the
MON log's output bytes with the same programs built for the ND-500 with the real INTERF. ndchat's
`src/include/snx/VTKEY.DEFS` says `KEYTOP=0`; VTLIB for .snx gives the key in the top byte (`KEYTOP=1`,
as the ND-500), so that file has to change to 1 when the chat runs as .snx.

Done 2026-12-09: `VTDBUF`, `VTEXIT` and `VTINFO` are in VTLIB (ND-500 and .snx), read in COBOL-85-LIB
(code addresses in the routines' comments) and measured on the real ND-500 VTM in sintranx, types 103
and 6 (probes `tests/screen/SCRDBF.PLNC`, `SCRINF.PLNC`, goldens cut by golden-from-log.py; both in the
gate, which could not build them before). The VTDBUF buffer works as the real one: bytes go in, the byte
that finds it full sends the whole buffer first, VTWBUF sends the rest, a VTPCUR right after a VTPCUR
replaces it (the mark). Proof the gate sees the mark: with VTPCUR not setting it, SCRDBF failed on both
types. Still open, refused with status 9 by name in the code: VTDBUF while bytes wait in the buffer (the
real one compares the buffer's address; ours keeps the bytes in its own copy, not in the caller's
BYTES); VTINFO for more than 15 words, with record bytes 16B/17B not 0, or for the cursor after a VTDSCR
with no VTPCUR since; all three on the ND-100 (VTMR's are not read). Not copied: the ND-500 VTINIT's
cell 40044B (VTEXIT sends its entry only when it is 1-3; on the console it is, measured).

Measured, not yet copied (2026-12-09, real INTERF and COBOL-85-LIB, golden/SCRBLK.103.out and .6.out
kept for the gate case still to come; probe `tests/screen/SCRBLK.PLNC`): BLANKSCREEN sends VTINIT's
start-up string and its move to 1;1 (each its own write), then, after VTDBUF, `ESC [2J ESC [1;1H` as one
write: `VTCREC(1, 1, 77B, 77B)`, an area past the screen, clears the whole screen. Our VTCREC refuses an
area past the screen with 7, so BLANKSCREEN cannot be written yet: VTCLAREA's rule for such an area has
to be read first (COBOL-85-LIB module VTCLAREA). RESETSCREEN sends VTEXIT's entry. Not read yet: the size
of INTERF's own buffer (its descriptor at INTERF data 13134B in the KEYPROB link), and the six
PLANC-SCREEN-H routines are still not written (`src/planc/runtime/screen-planc/SCREEN.PLNC` does not exist).
`#GETTERMINA` calls VTINFO with two arguments (an array 0:16B and the count 17B), not four as the
analysis first said.

Read 2026-12-09 (second round; docs/screen-library-analysis.md, "BYTDIS, its inner routines and INTERF's
data"): INTERF's own buffer is 200 bytes (descriptor at data 13134B: high 307B). `#GETDISATTR`'s ten
attribute words and the bit each sets (AUTO-ERASE, BEEP, BLINK, BLANK-WHEN-ZERO, INVERSE-VIDEO,
LOW-INTENSITY, NORMAL, PROMPT, SPACE-FILL, UNDERLINE); BYTDIS's steps 1-8 and 10; `#FANCY`'s byte codes
20B-24B; the screen copy at 14160B. VTCLAREA's rule for an argument 77B: lines become data 36530B, columns
36534B, before the checks (10030B columns, 10031B lines); 0 becomes 36560B/36564B (10037B/10036B when
377B). For SCRBLK to join the gate, VTCREC must call that rule instead of refusing with 7 - which cells
36530B-36564B are (screen or viewport) must be read first. Still not read: BYTDIS step 9 (AUTO-ERASE,
2531B-3213B), what COBOL-85-LIB's entry 32174B (inside VTWRIT's module) does with the arguments
`#XCHAR`, `#BELL`, `#WTEXT` and `#MERK` give it, the two 80-byte texts at 13104B/13120B, the error return
(1547B), and FRAME, FULLBAR, INTDIS (not in KEYPROB's link; CHATUI's link is next). So
`src/planc/runtime/screen-planc/SCREEN.PLNC` is still not written: no routine is copied until its whole code is read.

Third round (2026-12-09; docs/screen-library-analysis.md, "#GETTERMINA, RESETSCREEN, BLANKSCREEN read in
full" and "BYTDIS step 9, as far as read"): `src/planc/runtime/screen-planc/SCREEN.PLNC` now holds RESETSCREEN,
BLANKSCREEN and `#GETTERMINA`, every instruction read (code addresses in the comments); on the ND-100
(INTRF1B not read) both give ERRETURN 9. A VTLIB status not 0 is taken as the real routine's error
return (K set, status in W1), which is how the real VT routines give an error; whether every non-zero
status VTLIB gives is an error with K on the real VTM is not checked. `tools/snx/build-snx.sh` adds
SCREEN.PLNC when a program calls BLANKSCREEN or RESETSCREEN. Probe `tests/screen/SCRRS1.PLNC`
(RESETSCREEN once) is in the gate, goldens cut by golden-from-log.py from the real INTERF's runs in
sintranx (types 103, 6); it could not build before (RESETSCREEN undefined), and with VTEXIT left out of a
scratch copy it fails on both types. Built as .snx and run in sintranx, SCRRS1's bytes equal the goldens
on both types. Waiting, not in the gate:
- SCRRST (RESETSCREEN twice; goldens `golden/SCRRST.103.out`, `.6.out` cut the same way): VTLIB's VTINIT
  called a second time gives status 1; the real one sets the terminal up again and does not open the
  table file (MON 262B, 143B, 13B, 16B, 17B, then its two writes). A VTLIB change.
- SCRBLK (BLANKSCREEN): VTCREC still refuses the argument 77B with 7 (VTCLAREA's rule, a VTLIB change).
KEYPROB for .snx now stops only at `BYTDIS`; BYTDIS step 9 is read only in part (see the analysis), and
FRAME, FULLBAR, INTDIS are not read (CHATUI's link loads them: FRAME 7476B, FULLBAR 12030B, INTDIS 12531B).

Fourth round (2026-12-09; docs/screen-library-analysis.md, "BYTDIS read to the end"): BYTDIS and its inner
routines `#GETDISATTR`, `#FANCY`, `#WTEXT`, `#MERK`, `#XCHAR`, `#BELL` read to the end and written in
`src/planc/runtime/screen-planc/SCREEN.PLNC` (code addresses in the comments). The entry 32174B they call is VTWRIT
(checked by linking a VTWRIT probe). Two earlier readings were wrong and are corrected in the analysis:
14160B is BYTDIS's copy of the text from index 0, not a copy of the screen; a word of the attribute text
not in the list ends the walk. `tools/snx/build-snx.sh` adds SCREEN.PLNC for BYTDIS too. Probe
`tests/screen/SCRBYT.PLNC` is in the gate (goldens cut by golden-from-log.py from the real INTERF's runs in
sintranx, types 103 and 6); it could not build before (BYTDIS undefined), and with an unknown word not
ending the walk it fails on both types. KEYPROB built as .snx and run in sintranx (type 103) sends the
same bytes as KEYPROB built for the ND-500 with the real libraries, except BLANKSCREEN's `ESC [2J ESC [1;1H`
(the VTCREC 77B rule above, a VTLIB change). Refused by name in SCREEN.PLNC (status 9): `#MERK` for more than
80 bytes (VTWRIT past the 80-byte text is not read) and a BYTDIS length above 14120B (the room INTERF's
data has for the copy in this link; its declared size is not read). Not checked: who reads the AUTO-ERASE
tables (kept as arrays, written as read); BLANK-WHEN-ZERO (bit 37B) is kept but nothing built reads it.
Waiting, not in the gate:
- SCRBY0 (BYTDIS with an attribute at column 1; goldens `golden/SCRBY0.103.out`, `.6.out`): `#FANCY`
  calls VTPCUR(line, 0), which the real VTPCUR takes as the cursor's column (measured: `ESC [5;3H`);
  VTLIB's VTPCUR gives an error for a column 0, so BYTDIS leaves with that error and its attribute bits
  stay set. A VTLIB change (VTPCUR: 0 is the cursor's line or column; whether a line 0 does the same is
  not measured).
Still not read: FRAME, FULLBAR, INTDIS (CHATUI's link: FRAME 7476B, FULLBAR 12030B, INTDIS 12531B), so
CHATUI and CHAT still do not build for .snx.

Fifth round (2026-12-09; docs/screen-library-analysis.md, "FRAME and FULLBAR read in full"): BLANKSCREEN
now calls VTCREC(1, 1, -1, -1) (its `$77` is the short constant 3Fh, -1). FRAME and FULLBAR read to the end
in CHATUI's link and written in `src/planc/runtime/screen-planc/SCREEN.PLNC` (code addresses in the comments);
`tools/snx/build-snx.sh` adds SCREEN.PLNC for them too. New probes in the gate, goldens cut by
golden-from-log.py from runs with the real INTERF and COBOL-85-LIB in sintranx (types 103, 6):
`SCRBL1` (BLANKSCREEN once; fails on the old code, which passed 77B), `SCRFUL` (FULLBAR) and `SCRFRM`
(FRAME) (both could not build before: FULLBAR, FRAME undefined). All three equal on both types.
SCRBLK (BLANKSCREEN and RESETSCREEN twice) still waits: its first half now equals the golden; the second
BLANKSCREEN meets VTLIB's VTINIT called again (the SCRRST matter). Still not read: INTDIS (12531B-14602B)
and the INTERF routine it calls, `#SINTASC` (21040B), so CHAT and CHATUI still need INTDIS for .snx.

Sixth round (2026-12-09; docs/screen-library-analysis.md, "INTDIS and #SINTASC read in full"): INTDIS
and `#SINTASC` read to the end in CHATUI's link and written in `src/planc/runtime/screen-planc/SCREEN.PLNC` (code
addresses in the comments); `tools/snx/build-snx.sh` adds SCREEN.PLNC for INTDIS too. Probe
`tests/screen/SCRINT.PLNC` in the gate, goldens cut by golden-from-log.py from its run with the real
INTERF and COBOL-85-LIB in sintranx (types 103, 6); it could not build before (INTDIS undefined), and
with the PROMPT / BLANK-WHEN-ZERO test taken out of a scratch copy it fails on both types. Equal on both.
Refused by name in SCREEN.PLNC (status 9): `#SINTASC` for a number of -2**31 (its unsigned path needs a
32-bit unsigned divide), for another base than 10 and for the empty-descriptor cases (INTDIS never
gives those); an INTDIS length above 14120B (as BYTDIS). Two nd500x results differ from the code and the
manual and are left out of the probe (nd500x is not ours to change here):
- SMOVE with overlap: field 4, number 123 gives ` 111` on nd500x (its Smove.c copies forward);
ND-100 round (2026-12-10). INTRF1B:BRF (SYSTEM on BIGDISK0-K-100.IMG, MD5 c9f6c580...) read with
brfdump and nd100-dis for RESETSC (unit 1), BLANKSC (2), FULLBAR (5), 5GETTER (23), 5BELL (17), 5FANCY
(18), 5WTEXT (19), 5MERK (20), 5XCHAR (21), and the start of INTDIS (8) and 5SINTAS (31). They are the
same steps as INTERF's, in the same order with the same values (VTCREC(1, 1, -1, -1); VTINFO array 0:16B,
count 17B; VTDBUF buffer 0:307B, on; MON71 with record word 0; #FANCY's bytes 20B-24B and bit order;
#MERK's blanks/dots by byte 40B). What differs is only width and layout: the attribute word 5CB04 is a
double word (bits 0-17B in its low word, BLANK-WHEN-ZERO bit 17B of the high word, as bit 37B on the
ND-500); the record word INTERF has at byte 674B is word 326B; #SINTASC works on double words (start and
high index too); errors come back through the word after the call (ELEAV or a jump to the routine's
error exit), the same meaning as K set. FRAME (unit 4), BYTDIS (9), 5GETDIS (13) not read in full.
Not found in INTERF: 5WCHAR (unit 22, VTWRIT mode 1 of one byte when record word 326B is 0); none of
the six routines calls it.
SCREEN.PLNC compiles with planc --target 100 with its ND-100 refusals taken out (no back-end refusal).
The real PLANC-100 F refused it once: `ILLEGAL DATA TYPE "VTWRIT"` at wText, a value parameter passed
as VTWRIT's INTEGER READ WRITE count; wText now passes a local, as the real 5WTEXT. Our front end now
gives the same message: a parameter of the caller whose access does not hold the access of the
parameter it is given for is ILLEGAL DATA TYPE "<routine>", and a named constant for a WRITE
parameter is INVALID ACTUAL PARAMETER (probes RWA1 to RWA4 in both MANIFESTs, measured equal on
PLANC-100 F and PLANC-500 G; real-compiler-faults.md). The same rule for BOOLEAN, INTEGER1, INTEGER2,
INTEGER4, REAL, a pointer and an enumeration; none for BYTES, a record or a whole array, as the real
compilers (probes RWB1 to RWB11, both MANIFESTs).
Run on the ND-100 (screen100-compare.sh with SCREEN added, terminal type 103, a scratch VTLIB with the
ND-100 status-9 refusals of VTDBUF and VTEXIT taken out): SCRRS1, SCRRST, SCRBL1, SCRFUL, SCRFRM,
SCRINT, SCRBY0, SCRBYT all stop with ` - STACK OVERFLOW AT 0132xxB-0141xxB` right after VTINIT's
start-up string, built by ours and by the real PLANC-100 F alike, in VTLIB's code (inner routines
before VTPCUR), so not a back-end fault. With the VTLIB as it is, RESETSCREEN gives ERRETURN 11B
(VTDBUF/VTEXIT status 9). Measured on the real INTRF1B + VTMR, type 103: RESETSCREEN sends nothing
after VTINIT's string (no VTEXIT entry); BLANKSCREEN sends nothing either (no `ESC [2J`); INTDIS,
BYTDIS, FULLBAR, FRAME send their text with no cursor moves seen in the console text. So the ND-100
VTM part (VTLIB) has to be done before SCREEN.PLNC's ND-100 path can be compared; its ERRETURN 9 stays.
Link (real BRF-LINKER, our objects of KEYPROB, CHATUI, CHAT+CHATARR+CHATLIB with our VTLIB and SCREEN,
no INTRF1B): no undefined entries for any of the three. KEYPROB run that way stops with the same stack
overflow; the real KEYPROB prints its text and key codes.
ND-100 round, second part (2026-12-10). The stack overflow: VTLIB's dbSend (VTWBUF's send of the VTDBUF
buffer) had a local `BYTES piece(0:2047)`, 1024 words, more than a program's whole stack (probes: 0:1000);
the overflow is at dbSend's entry (link map of SCRRST and SCRDBF, our build and PLANC-100 F's alike). The
real VTWBUF (VTMR:BRF unit 72, nd100-dis) calls VTOPSTR on the buffer itself with the on flag 0; ours now
sends straight from the buffer with the same 2B/22B steps as flush (sendOut), no copy on the stack.
VTDBUF (unit 71) and VTEXIT (unit 70) read with nd100-dis and built (comments in VTLIB.PLNC); the status-9
refusals are gone. #SINTASC took INTDIS's INTEGER4 as INTEGER (16 bits on the ND-100): 2147483647 printed
-1; now INTEGER4. SCREEN's ND-100 ERRETURN 9 taken out. Measured three ways (our build / PLANC-100 F on our
source / real INTRF1B+VTMR, type 103): SCRDBF, SCRRS1, SCRRST, SCRBL1, SCRFUL, SCRFRM, SCRINT, SCRBY0,
SCRBYT and KEYPROB (typed `abQ`, linked with our VTLIB+SCREEN, no INTRF1B) have equal console text and
equal calls apart from registers SINTRAN does not read (D/X left-overs) and T of the runtime's final MON 0.
The real RESETSCREEN does send VTEXIT's entry (three 22B calls after DisableEscape; the terminal takes it,
so the console text does not show it); the earlier note above that it sends nothing read only the text.

ND-100 round, third part (2026-12-10): ndchat's CHATUI typed key by key on SINTRAN K in nd100x (planc100-oracle.sh
with ORACLE_LIVE, terminal type 103, one key every 3 s), ours (planc --target 100 + VTLIB + SCREEN, no ND screen
library) against the real object of `tests/nd100-golden/ndchat` linked with INTRF1B, VTMR, VTMDATA, VTMARR. The
keys of `tools/snx/chatui-keys.txt` without `ESC [6~`: nd100x's console takes those bytes as its F12 menu key
(nd100x src/ndlib/keyboard.c), so they cannot be typed through its keyboard pipe. Start screen and every key up
to RETURN the same (console text, the clock taken out: each boot has its own time); the same line said. At the
first `ESC [ A` the real CHATUI left (VTINBT gave 27, CHATUI's ESC), ours went on. Probe: ndchat's KEYPROB with
`ESC [ A`, `a`, `ESC`, `b`, `ESC A`, `Q`: the real VTMR gives 27 91 65 97 27 98 27 65 81; ours gave 3 1 2 81.
Our ND-100 VTINBT refused an ESC that starts no key and dropped the bytes read after it. Fixed: such an ESC gives
27 alone and the bytes after it come back one per call (VTLIB.PLNC, ND-100 branch of VTINBT); KEYPROB now gives
the real codes. Then the VTBREAD of VTMR:BRF unit 42 was read with nd100-dis (word addresses in the comments
of VTINBT, seqByte and escPlace in VTLIB.PLNC): it keeps the bytes of a key in VT1INBU (VT1INX the next to
use, VT1INLE the count) and reads a first byte only when none is left (1001B-1007B); every first byte goes
through part 5 (1255B-1266B), the same matcher as the ND-500 one (two-character 02 element, last element's
count, 04 against VTAIFSN, entries rounded to even, the string list), later bytes read only as an element
needs one (353B), each read after SetBreak and SetEcho (word 0B: strategy 5 and 5 for a first byte, 0 and
-1 for a later one); a matching key moves VT1INX past the bytes it took, no key uses the byte at VT1INX
alone (2031B-2036B), then VTLOTRI..VTHITRI through part 0, else VTEXRAN when VTEXTRI is set (refused, not
in the library), else the byte. Ours now does these steps (the ND-500 escPlace is used on both; the old
ND-100 one read any number of digits for 02). Probe `tests/screen/SCRESN.PLNC` with
`tools/oracle/screen100-compare.sh`, type 103, keys `ESC [ A`, `ESC A`, `ESC [ 1 Z _`, `ESC [ 5 0 _`: codes
and statuses equal to the real VTMR (33 133 101, 33 101, 214, 204); console and calls equal to F; against
R the calls from CloseFile on were equal apart from three OutByte calls: the real VTM writes a byte it hands
back from VT1INBU itself (OutByte of `[` and `A`). Its echo step is now read (unit 42, nd100-dis, 2026-12-10)
and built (`echoKey` in VTLIB.PLNC, ND-100 branch). Every code VTINBT hands back passes word 2251B; bit c of a
table is bit 15 - (c MOD 16) of word c / 16. Path one (2251B-2352B: VTBECHT bit set, VTBBRKT bit clear,
VTUSECH >= 3) writes the constant 7 (`SAA 7` at 2311B, stored with SBYT into a one-byte local) through
VTOPSTR and hands nothing back. Path two (2353B-2440B) stores the code and writes it with VTWRIT when its
VTBECHT bit is clear and (frame cell B-123 = 0 or its VTBECHV bit set). B-123 is 0 at each call (465B) and set
by each read: 0 for echo strategy -1, else 1 (words 4B-14B). The table set-up (520B-603B, jump table at 2543B)
copies VTIECH5 into VTIECHT for strategies 2-6 and 9-17B, and VTMDATA:BRF puts VTBECHT at the same word as
VTIECHT (VTBECHV = VTIECHV, VTBBRKT = VTIBRKT); the break side (650B-716B, table 2563B) copies VTIBRK5 into
VTIBRKT. VTIECH5 and VTIBRK5 (unit 68 words 60B-77B, 160B-177B) are equal and clear for 40B-175B only, so
with VTINBT's strategy 5 path one is never taken; `[` (133B) and `A` (101B) take path two, and a left byte
is handed back with no read, B-123 = 0, so it is written; ESC (33B) is not. VTBECHV is VTIECHT OR VTIBRKB
(720B-733B); ours uses vtBrkTab for it, as for SetEcho (VTIBRKB of type 103 not read). Measured after the
change (SCRESN, keys typed after 3 lines of `a` and with none): console O-R and O-F equal, calls from
CloseFile on equal to R and F. Type 6 not run on the ND-100. CHATUI and KEYPROB not run again.
CHAT (with CHATARR, CHATLIB and the pack's XMP-100-1-B02) runs on the same SINTRAN K with the pack's own XMSG: both
builds (ours with the fix) joined LOBBY ("2 here", so a *CHAT server is up on that pack) and said the typed lines;
`hello` and `ESC [A ESC [B ESC [D ESC [C ESC [5~` (said as the text `[A[B[D[C[5~`) the same on both. The keys after
that were not compared (a stray `/exit` typed into the real run).
ND-100 round, fourth part (2026-12-10). KEYPROB, keys `ESC [ A`, `a`, `ESC`, `b`, `ESC A`, `Q`: codes equal
(27 91 65 97 27 98 27 65 81), console text not: the real VTMR wrote its echo of a left-over byte at once (`[A` with
22B, `b` and `A` each with OutByte, each just before the next SetBreak), ours held them in the VTDBUF buffer to the
end. Read in VTMR:BRF unit 42 with nd100-dis: the inner read routine's first call (words 0B-3B) is VTWBUF. Ours now
calls VTWBUF there too (seqByte, ND-100 branch); KEYPROB console text then equal. CHATUI with chatui-keys.txt less
`ESC [6~`: the input line after every key equal up to the first `ESC [ A`, where both now leave. The amount of
screen text differs: CHATUI makes up lines on a timer, so it follows run time. CHAT with chat-keys.txt less
`ESC [6~`, all keys typed: every input line and every line said equal (`hello`, `[A[B[D[C[5~/help`, then `q/exit`
said as text on both, since `q` and the ignored ESC leave `q` in front); both left on a later `/exit`. The start
screens differ only in what the *CHAT server held from the earlier run on the same boot.

## P40 - screen_gate cannot see bit 7 or a 0 byte the screen library sends (FIXED, 2026-12-09)

The golden files hold the bytes the program passed to the output monitor calls (cut from the real
VTM's MON log). The PC run is compared through its terminal stream, and ndmonlib's host terminal takes
bit 7 off (mon_terminal_put_byte, as SINTRAN III to a terminal not in 8-bit mode) and drops a 0 byte
(stdio_write_char). So `tests/screen/gate.sh` puts the golden through the same two steps before the
comparison. What this hides: a wrong bit 7 or a missing or extra 0 byte in what our library sends
(SCRCHR type 103, byte 235B: the real `FF FF 80` is compared as `7F 7F`). Closes when the gate compares
the bytes our library passes to the monitor calls (for example from the PC run's own monitor-call log,
`PLANC_MON_LOG`) with the golden as it is.

Done for SCROUT and SCRCHR (2026-12-09): ndmonlib's log cannot serve (mon_504B_OutputString.c logs
only the first 32 bytes of a buffer, and the probes pass up to 53 and more), so the PC runtime writes the
bytes it passes to monitor calls 2B and 504B to the file named by `PLANC_MON_OUT_FILE`
(`src/planc/runtime/planc_mon_ndmon.c`, read from the program's memory before ndmonlib runs the call), and the
gate compares that file with the golden as it is. Proof: a scratch change in VTLIB.PLNC that set bit 7
on a plain byte (`putByte(c + 200B)`, reverted) failed SCROUT and SCRCHR on both types; the old
comparison could not see it. Still open for SCRKEY (and its p2, p2z runs): its OUTPUT text goes out
through `planc_outbt` (`src/planc/runtime/planc_io.c`) with no monitor call on the PC, so it is not in that file,
while the real library sends it with monitor call 2B; SCRKEY keeps the terminal-stream comparison with
the bit-7 and 0-byte steps. Closes when planc_outbt's device-1 path also writes the byte to that file
(a change in planc_io.c).
Done for SCRKEY too (2026-12-09): planc_outbt calls `planc_outbt_note` with every byte an OUTPUT routine
sends to device 1, before the 0 drop and the CR rule (`src/planc/runtime/planc_rt.h`, `planc_io.c`); the PC runtime
records it in the same file, and skips the bytes that come through con_write (ndmonlib's terminal: a
monitor call already recorded, or the echo). SCRKEY's file then equals golden/SCRKEY.TYPE.out byte for
byte on types 103 and 6, carriage returns included, and the gate compares every probe this way, with no
change to either side; the terminal-stream comparison and its two steps are gone.

## P39 - Screen library: VTINBT made a key word `00 xx` into 159 and (xx+1)/2; the real VTM reads part 2 (FIXED, 2026-12-09)

Fixed: `VTINBT` in `src/planc/runtime/screen-planc/VTLIB.PLNC` now does what the real VTBREAD does (read in
`VTMR:BRF` unit 42 and unit 76 VTINTER; docs/screen-library-analysis.md, the part 2 section): a key word
`00 b` takes value b of part 2, record word 6 + part 2 + b - 1; its first byte is a count, the codes follow;
the first code comes back at once, the others one per later call. A code from 40B-175B is also sent to
the terminal by the VTM itself (its echo: the code was never typed). A count of 0 gives no code and the
next key is read. Measured on the real ND-500 VTM in sintranx, type 103, E file with value 1 (key
`ESC [68_`) edited: `03 9f 33 00` gave 237, 63, 0 and a one-byte write of `3`; `00 9f 01 00` gave
nothing, the call returned the next key. Both runs are in `tests/screen/gate.sh` (SCRKEY p2, p2z; the gate
makes the edited table from VTM_TABLE); the old code fails both.

Still open, refused by VTINBT with status 9 (read in the code, not measured): a key word `00 00`; a
table with no part 2 (header word 2 = 0; the real VTINTER gives error 10053B); a count with bit 7 set
(VTINTER then takes its parameter path, unit 76 words 127B-375B, not read through); a count above 50 (the
real one gives error 10056B: its input buffer holds 50 codes); a key word whose first byte is not 00 or
80 (the ND-100 code treats any first byte below 80 like 00, but on output the ND-500 VTM was measured to
differ, P37). Not measured: the echo of a FIRST code from 40B-175B (the same path in the code as the
later codes); that the echo table VTBREAD uses here is VTIECH5's (bits read in unit 68; it fits the three
codes measured). Types 110 and 113 (part 2 in another order) are not run.

## P38 - Screen library on the ND-100: VTINBT reads with InByte (MON 1B), the real VTMR with In8AndFlag (MON 310B) (PARTLY FIXED, 2026-12-09)

Fixed: `keyByte` on the ND-100 reads with `MONITOR_CALL('In8AndFlag', 1, n, buf)`, buf a `BYTES (0:7)`.
Measured with the real PLANC-100 F (probe of that call, SINTRAN K, nd100x `ND100X_GUEST_MON_TRACE`): n
gets T (count, bit 15 the break flag), buf(0) the byte with its parity bit; with an INTEGER ARRAY element
as buf no bytes arrive. Several keys typed ahead in one write ("abcdefg" and RETURN): the real VTMR and
ours both make one 310B call per key, each giving one byte, T=100001B - SetBreak's count 1 (D=1) ends
every read after one byte. SCRKEY on type 103, real VTMR and this library: equal program output, the same
SetBreak / SetEcho / 310B calls in the same order with the same answers. A count other than 1 is not
measured and is refused (-1).

Also copied (ND-100 only, the unknown-type question, measured on the real VTMR, type 7): a character that
is not a digit is answered with BEL (OutByte 7) and dropped; DEL after a digit is answered with `^` and
drops the last digit. Output of "1x03" and "15<DEL>03" equal to the real one's.

Fixed 2026-12-09 (second round), the rest of the type question on the ND-100, read in the real VTINIT
(VTMR:BRF unit 68 words 1610B-2030B, its words put through nd100-dis) and run on the real VTMR and ours
(probe: VTINIT and its status, type 7, planc100-oracle.sh with the nd100x MON trace):
- `?`, `H`, `h`: the number is set to 999, the record of type 999 is looked up as any type and all its
  bytes are written (in DDBTABLES-D and -E it is the list of types, ending "What is your terminal type?  "),
  the number is set to 0, SetEcho and SetBreak are given again, and reading goes on;
- Control-A and DEL: BEL when the NUMBER is 0, else `^` and number / 10. So "0<DEL>" gives BEL (measured),
  not `^` as our first copy did;
- ESC: ERRETURN 10041B from VTINIT, the table file left open (measured with escape disabled first,
  MON 71B; without that SINTRAN takes ESC as the break key on both: "USER BREAK");
- asking again has no limit: a number from 400B (256) up is not looked up (word 2017B holds 400B - the
  earlier "600B" in the analysis was wrong), a smaller one is looked up; either way the 48-byte question
  comes again. Measured: 5, 255, 256, 300, 383, 384 and an empty line all ask again.
Equal program output (the console text, byte for byte) for `?|103`, `H|103`, `h|103`, `300|103`,
`255|103`, `256|103`, `383|103`, `384|103`, `5|103`, `^A103`, `<DEL>103`, `0<DEL>103`, `10<DEL>03`,
and ESC (both with and without MON 71B). The calls (OutByte, OutUpTo8Bytes, SetEcho, SetBreak and InByte
on device 1) are the same with the same bytes, apart from SetEcho's D and one call the trace shows twice on
one side only (an OutUpTo8Bytes or InByte given again after a wait: the same P, the same registers, one
return - a timing matter of the run, seen on both sides).

Still OPEN:
- registers SINTRAN does not read by the manual differ: SetEcho's D (real 177B, ours left-over), A and D on
  entry to 310B (real 0, ours left-over), and the real uses two tables (VTBBRKV for SetBreak, VTBECHV for
  SetEcho) where ours passes one (same contents, measured earlier). Read 2026-12-09: the real VTINIT (unit 68
  words 1612B-1622B) hands MON3 the table as a three-word array descriptor (address, then A, then D = 177B,
  `STF ,X 10`), so D=177B is that descriptor's top index left in the register. MON1, MON3, MON4, MN310 are
  NOT in MON-CALL-1B-A00. Found 2026-12-09 (third round): they are in the PLANC runtime library
  PLANC-1BANK-F00:BRF (brfdump: MON1 unit 58, MON3 unit 60, MON4 unit 61, MN310 unit 108; also MN143 unit
  101 and MN263). Their code (nd100-dis on the units' words): MON1 is `LDX ,B -176; LDT ,X 6; MON 1`; MON3
  and MON4 take (device, strategy, table as a three-word array descriptor) and, unless the strategy is 7,
  give ERRETURN 0 when the table's lower bound is not 0 or its upper bound is below 177B; then T = device,
  X = table address, A = strategy, MON 3. MON3 does not set D: the D=177B seen is what the caller's code
  left there (VTMR's `SAA 177` for the descriptor). MON4 sets D from its fourth parameter (the count).
  So ours can make the same set-up only by importing MON3/MON4 with an INTEGER ARRAY parameter and
  passing tables of at least 0:177B (ours are 0:7 and 0:3, which MON3 would refuse); that the D left by
  our own compiled call is then 177B is not proved. Not done: not built or run yet.
- (FIXED 2026-12-09, fourth round, as far as it is reachable) VTINIT's first calls and VTBREAD's choice of
  read. Read in VTMR:BRF unit 68 (nd100-dis; AFR rule: "AFR a,b" adds a to word b-1): 1210B-1215B
  CheckMonCall (312B) A=162B into VTMN162; 1216B-1234B ExecutionInfo (143B) gives VTEXECM=A, VTINPNO=T,
  VTDEVNO=D; mode 3 puts the old VTINPNO/VTDEVNO back; mode 1 or 2 sets VTINPNO to 1, any other mode gives
  ClearInBuffer (13B) on VTINPNO; VTDEVNO 100B-177B sets VTOUTYP 7; VTDEVNO 1 goes straight to 1434B
  (no 262B/263B); 1434B-1444B VTINTYP = VTOUTYP when VTINPNO = VTDEVNO, else 7; 1447B-1472B VTOUTYP 1-3
  gives GetTerminalType (16B) on VTDEVNO, else VTOUTYP = 7 and mode 3 gives ERRETURN 10070B. So the
  console reaches 16B because VTOUTYP keeps VTMDATA's start value 1 (VTMDATA:BRF: VTDEVNO 1, VTINPNO
  177777B, VTOUTYP 1, VTINTYP 1, VTEXECM 0). Built in our ND-100 VTINIT in that order; measured (SINTRAN K,
  console, type 103, 'a' typed, probe VTINIT + one VTINBT): real VTMR and ours both make 312B (A=162B,
  back A=77532B), 143B (back A=0, T=1, D=1, X=16B), 13B (T=1), 16B (T=1), 50B, then 17B, 4B, 3B, 310B;
  equal console text. Registers SINTRAN does not read differ (143B's A on entry, D of 312B/13B).
  VTBREAD (unit 42): the read is its inner routine at word 0B; it uses InByte (1B, loop 153B-222B) when
  the type is above 3 or VTEXECM is 2 or 1 (words 67B-101B), else 310B (102B-116B). The earlier note that
  VTINBT's mode 1 also chooses InByte was WRONG: mode 1 (502B-517B, 2501B-2521B) only changes SetBreak's
  strategy to 7 and SetEcho's to -1 (D=177B). Measured on the real VTMR, mode 1, 'a': 4B A=7, 3B A=-1
  D=177B, then 310B, KEY 141 (no echo). Ours copies the test (device 1 is VTINPNO, as words 453B-462B).
  Still refused, by name: the InByte loop and what follows it (words 153B-345B: a record byte at VTDDB + 6
  and VTCAPSO decide parity and case) - keyByte gives -1; VTINIT's 262B/263B code (VTDEVNO not 1 and not
  100B-177B, words 1312B-1433B) and the code at word 2105B (VTOUTYP outside 1-3) - VTINIT gives status 9;
  VTINBT mode 1 (status 5, its break/echo strategies now read but not built). On the console the InByte
  path is not reachable on ours (VTINTYP stays 1; execution mode 1 or 2 is not reached by the oracle).
- (MEASURED, EQUAL 2026-12-09) LF ending the number. nd100x f57841b passes a typed LF on as 012 with
  `--console-lf=lf`; planc100-oracle.sh writes it into oracle.ini when `ND100_CONSOLE_LF=lf` (default
  unchanged, cr). Run: type 7, VTINIT and its status, the bytes written one at a time to the keyboard
  fifo (ORACLE_LIVE), ND100X_GUEST_MON_TRACE=1; real = VTMR, VTMDATA, VTMARR, VTMR (loaded twice: once
  gives VTPCUR undefined), MON-CALL-1B-A00; ours = VTLIB.PLNC with src/planc/runtime/screen-planc/100. Input trace
  on every run: `K 000000 012`, `Q 000300 012`, `C 000300 012`. Inputs `103<LF>` and `10<DEL>03<LF>`:
  console text equal byte for byte ("Terminal type? 103" or "Terminal type? 10^03", then the type-103
  start-up string, `ST 0`); device-1 calls equal: InByte gives 261B 060B 063B (and 377B for DEL, echoed
  136B), then 012B, which ends the loop with no echo, then the same 22B writes. (One 22B's return comes
  late in the real run's trace, after another program's call - the timing matter above.) Not compared:
  the record look-up's file calls after the LF (the real shows 74B and no InByte on the file, ours 74B
  and InByte on 101B) - the same with CR, outside this item.
  Found on the way: the ND-100 PLANC-100 F refuses VTLIB.PLNC as committed in 92733c81 (and as in the
  working copy): "LINE IS TOO LONG" at a 159-character comment line in VTWRIT (the one ending "group 2,
  3, 0 (no"), then "ILLEGAL SYNTAX". The measurement used a scratch copy with that one comment line split.
  (FIXED 2026-12-09) The line is wrapped; PLANC-100 F reads 149 characters and refuses 150, a tab
  counted as its blanks (docs/measurements/planc100-f-line-limit-2026-12-09.md); the real compiler then
  gives VTLIB.PLNC 0 diagnostics. ctest screen_line_length (tests/screen/line-length.sh) fails on a
  line of 150 or more in src/planc/runtime/screen-planc. Our lexer counted a tab as one for the ND-100 and now
  counts its blanks (probes LLT144, LLU145, LLV139 in tests/oracle100-fe). (FIXED 2026-12-09) From
  151 places on the real F reads the rest from place 152 as a line of its own, the next line number,
  counted; ours does the same now (lexer.c line_too_long; 14 probes LLA..LLF in the MANIFEST). (FIXED
  2026-12-09) The real F, and G the same, shows a name of more than ten characters in ten in every
  message measured; ours showed the whole name, now ten (parse.c tok_name; LLA300, LLB255 and probes
- (MEASURED 2026-12-10) VTLIB.PLNC compiled by OUR compiler (planc --target 100, nd100-as, aout2brf,
  loaded by the real BRF-LINKER with MON-CALL-1B-A00 and PLANC-1BANK) runs as the same VTLIB compiled
  by the real PLANC-100 F: SINTRAN K, type 103, nd100x MON trace, `tools/oracle/screen100-compare.sh`.
  Console text equal byte for byte, ours against F, for SCROUT, SCRKEY (keys "abcdefg" and RETURN),
  SCRCHR, SCRATR, SCRMOV. The calls (call and T) are the same in the same order for SCROUT and SCRCHR
  (for the other three the run's end was cut too late in the trace - fixed in the script after, not
  run again). Only left-over
  registers and addresses differ (D, X: our data lies a few words off F's). Against the real VTMR:
  console text equal for SCROUT, SCRKEY, SCRCHR, SCRATR; from VTINIT's CloseFile on the same calls
  (SCROUT, SCRCHR; SCRKEY with the register differences listed above, 310B A/D, 3B D), apart from
  T at the runtime's MON 0 (ours 377B or 1, real 0; whether SINTRAN reads T there is not checked).
  Before CloseFile the table read differs as known: ours OpenFile access 1 and InByte per byte (about
  1,900 calls), the real VTMR access 3 and two DeviceFunction (144B) reads; not copied yet.
  OPEN: SCRMOV (bytes 235B-237B, VTWRIT mode 4) differs from the real VTMR in both builds of VTLIB
  (ours = F, so not our compiler): the real gives statuses other than 0 (printed "05120612007103..."
  where ours prints "000000...") and sends no 22B cursor move, ours sends 22B moves. The real ND-100
  VTWRIT's code for these bytes is not read yet; the ND-500 rule (P37, SCRMOV) is what ours does.
- (MEASURED 2026-12-10, second run) The OPEN item above was misread. SCRMOV prints status, line and
  column for each case, and the real VTMR printed `0 5 12`, `0 6 120`, `0 7 1`, `0 31 12` for every
  byte 235B-237B: status 0, and the cursor where VTPCUR put it. Ours printed `0 0 0`: status 0 from
  VTWRIT too, but our ND-100 VTINFO refused (status 9), so line and column stayed 0, and case D's
  VTPCUR went to "last line" 0. The 22B cursor moves in the cases (A and D registers, the bytes)
  were the same in R and O apart from case D. Fixed: the ND-100 VTINFO now builds its words as the
  real one does (VTMR:BRF unit 37, read with nd100-dis; see VTINFO in VTLIB.PLNC). After it, with
  `tools/oracle/screen100-compare.sh`: SCRMOV and SCRINF console text equal to the real VTMR and to
  F, calls from CloseFile on equal apart from T at the runtime's MON 0 (known, above). SCRKEY and
  SCRATR were run again with the fixed cut (before this change): console equal, calls from CloseFile
  on equal apart from that MON 0 T. Still different, before and after: the X register of some 22B
  calls (real 0, 1 or 104B; ours 2 or 217B), the same left-over register difference as above.
  Read, not changed: the real VTWRIT (unit 47, entry 746B) per byte at 1416B-1636B does the same
  legal-range test (status 10032B), group look-up (VTEXRAN) and VTINTER call as the ND-500 one; its
  move and edge routine is at words 200B-673B (column F AND 3, line (F AND 30B) >> 3 into VTXEXT and
  VTYEXT, words 234B-241B; a changed answer with VTPREVE not 0 gives 10017B, 265B-307B). The rest of
  that routine is not read in full, and no edited table was run on the ND-100.
  NMA1 to NMA5 in the MANIFESTs of tests/oracle100-fe and tests/oracle). (FIXED 2026-12-09) NMA6: a routine with an out-value and no statement gets the warning ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN on both real compilers, ours gave none (the ILLEGAL DATA TYPE for the call `jklmnopqrstuv(a) =: a` after it is the real compilers' too). Ours now gives it for an empty body, a loop, a GO, a CASE with a group that does not end with RETURN and an ERRETURN with no value as the last statement (parse.c routine_body_and_end, types.inc ends_routine; probes RRQ1 to RRQ3 and NMA6 in both MANIFESTs; docs/real-compiler-faults.md).
- (FIXED 2026-12-09, third round) a table file with no record 999. Read: the look-up routine (unit 68
  words 241B-346B) ends at the index's end and gives 10066B (word 361B) on its error exit for any wanted
  type but 205B; VTINIT's error path (word 721B) makes it ERRETURN 10066B, no CloseFile. Measured on the
  real VTMR and ours (SINTRAN K, type 7, a pack copy with a SYSTEM DDBTABLES-D:VTM whose entry 999 was
  made 998, input `?`): both print "NO ROUTINEERROR HANDLER, ERRETURN=010066B", equal console text. Also
  copied, read only: an index entry of type 999 ends every look-up (words 255B-266B: the wanted type is
  compared first, then 999 in word 355B); nothing changes in the D and E files, where 999 is the last
  entry. Still open: the type-205B path when the type is not found (word 314B, not read).

## P37 - Screen library: VTWRIT sends control codes and bytes above 177B unchanged; the real VTM translates them (MOSTLY FIXED, 2026-12-09)

Fixed for every byte whose part 3 word has a first byte 00, 04 or 80-FF. `VTWRIT` in
`src/planc/runtime/screen-planc/VTLIB.PLNC` now does what the real VTWRIT does (read in `VTMR:BRF` unit 47, words
1416B-1636B, and unit 76 VTINTER; measured for every byte 0-377B on the real ND-500 VTM in sintranx,
types 103 and 6, probe `tests/screen/SCRCHR.PLNC`):

- control codes 0-37B (record bytes 18h-19h) and 177B send the cell VTSUBST, which VTINIT sets to 46B
  `&` (unit 68 word 2332B). This is for modes 4 and 5 (unit 47 word 1543B);
- a byte in group 1 of the output ranges (record word 6 + byte 22h) at place k sends the function word
  at record word 6 + part 3 + 32 + k - 1: first byte 80-FF sends the second byte, first byte 00 or 04
  sends output entry b (the second byte);
- any other byte below 177B is sent as it is, 200B-237B sends nothing, 240B-377B sends VTSUBST.

`screen_gate` compares SCRCHR's output with the real VTM's (golden/SCRCHR.103.out, SCRCHR.6.out); with
the old VTWRIT both fail.

Fixed 2026-12-09 (second round), the other first bytes. Read in the ND-500 code itself (COBOL-85-LIB:NRF,
modules VTINTERPRE and VTWRIT, disassembled with nd500-dis from a probe linked by ndlink):

- VTINTERPRET takes the entry number as the low 10 bits of the word when the cell VTINIT sets from record
  byte 25h is 1 (type 103: 1, type 6: 0) and the function number lies between part 3 and part 4; otherwise
  the second byte alone. This explains every measured case (type 103 `05 5c` entry 15Ch, `05 1a` and
  `01 1a` entry 11Ah, `0C b` and `00 b` entry b; type 6 `01 b`, `05 b` entry b). An earlier note here,
  "01 sends nothing", was for another second byte: `01 1a` (edited, measured) sends entry 11Ah;
- what VTINTERPRET hands back (the first byte AND 177B, its bits moved on the 10-bit path) is used by
  VTWRIT: when the first byte made for the character is 377B and that answer is 0, nothing is sent.
  Measured with an edited table: `01 5c` on type 103 sends nothing where `05 5c` sends `FF FF 80`;
- the templates are the entries from part 5 on, counted from 0, each length rounded up to even - not
  "the bit-6 entries from number 3": type 6 template 14 (`0E ch 0F`) is now sent right. Elements 01 x y
  (sends ch) and 04 x (nothing) are built from the code.

SCRCHR now writes every byte 0-377B; new goldens cut by golden-from-log.py from the real VTM's MON log
(with the VTWRIT before this round both types fail). The gate takes bit 7 off and drops 0 bytes in the
golden, as ndmonlib's host terminal does with the program's bytes (`tests/screen/gate.sh` says what
that hides). Our VTWRIT also equals the real one on the three edited tables above (checked by hand, not in
the gate).

Fixed 2026-12-09 (third round), measured on the real ND-500 VTM in sintranx with edited copies of
DDBTABLES-E (gate cases t02, t02c, e07 in `tests/screen/gate.sh`, goldens cut by golden-from-log.py):

- template element 02 x y sends '0' + ch / 10, then '0' + ch modulo 10 (VTINTERPRE bytes 22Fh-277h, two
  unsigned divides of the byte ch by 10). Type 103 template 3 edited to `c6 00 1b 02 4e 03`: ch 38h
  sent `ESC 5 6`; with entry 1Ah's ch edited to C8h, `ESC D 0` (no limit on the first digit). t02 and
  t02c fail with the VTWRIT before this round;
- entry 0: the 7 and bit-6 tests read the cell F after the bit moves of the 10-bit path, not the table
  byte. (Wrong evidence, corrected in the fourth round below: `07 00` is entry 300h, not entry 0.) e07 does not fail with the old code: SCRCHR writes one byte per call, so the old
  refusal also sent nothing, and the probe does not print the status.

Fixed 2026-12-09 (fourth round), several bytes in one call and the cursor move (VTPREVE). New probe
`tests/screen/SCRMUL.PLNC` (six cases, each one VTWRIT call of several bytes, then a 'Z'/'N' mark for
status 0 / not 0); goldens SCRMUL.103.out and SCRMUL.6.out cut by golden-from-log.py from the real
ND-500 VTM in sintranx. Read in module VTWRIT (COBOL-85-LIB:NRF, `ndlink -v` then `nd500-dis`):

- the frame word B+5Ch is the answer for the byte: 1 before every byte (module bytes 756h), 0 for
  200B-237B (7E3h), VTINTERPRET's answer for a part 3 word (88Ch). It is kept as VTPREVE (cell 1D78h)
  after the bytes are buffered (93Dh); the routine at FBh-465h turns it into a column/line move, adds it
  to the cursor (3EDh-3F8h) and checks the edge; a changed answer flushes the buffer first (only splits
  the monitor calls, the bytes stay the same). A byte that made no output does not move (8A0h-8A2h);
- measured, type 103: twenty 236B (answer 0) at column 70 all sent, status 0; four 235B (answer 1) at
  column 78 send three, then status not 0; ten letters at column 75 send six (to column 80), then not
  0. Type 6: four 235B and twenty 236B (answer 0 there) all sent. So the cursor moves by the answer,
  and a byte that would leave it past column width + 1 is not sent and ends the call; the bytes before
  it are sent. VTWRIT now does this; before, it refused the whole call when n bytes did not fit.
  Both SCRMUL goldens fail with the VTWRIT before this round (type 103 at byte 108, type 6 at byte 69).

Corrected: gate case e07 (word `07 00` on type 103) is NOT entry 0. On the 10-bit path the entry is the
word AND 3FFh = 300h, past the record (its last entry is 15Ch). SCRMUL on that table (measured): 'A'
235B 'B' in one call sent `A B`, status 0 - the real VTM sent nothing for 235B and went on; ours
refuses the call (status 8), so SCRMUL is not in the gate for e07 (it would be red until the case
below is known). And no table edit can test the entry-0 F rule: on the 10-bit path entry 0 needs bits
1-0 of the first byte clear, so F = 7 cannot occur and bit 6 stays; on type 6 F is the byte itself.

Still OPEN, refused with status 8 (template: 2) by name:

- from the cursor move (thirteenth round, below): a column move below 1 with flag 2 or 4 (the flag
  routine's "line before, last column" path, 8001099h-80010F0h in SCRMOV's link, read, not measured);
  a line move out of the viewport with flag 4 (wrap, 8001313h-8001358h); a line move together with a
  column wrap; a bit-6 byte with the viewport not at the screen's corner (VTPCUR path, 80013A8h); the
  after-move edge test reached with a column move of 0 or below or by a bit-6 byte: all status 8. The
  operand order of `w move` in the second pass of the byte routine (8001216h-800122Ch, b.80 set) is
  not settled, so that pass is not copied beyond what is measured;
- the edge test "column sent so far above the width less E" (1010h) after a flush in the middle of a
  call: the real VTWRIT makes the answer-change flush before that test, ours after; not measured;
- an entry past the end of the record (the real code reads on with no check): type 103 `02 1a`, entry
  21Ah - the real VTM sent nothing, ours refuses; what lies past the record in the real VTM's memory is
  not known. Also `07 00` (entry 300h, gate table e07): nothing sent for the byte, the rest of the call
  sent, status 0 (SCRMUL, measured 2026-12-09);
- entry 0 with F = 7 (second-byte path, e.g. type 6 `07 00`: BEL through VTOPSTRING at once) and with
  F bit 6 (error 10033B): not measured. Type 103 `40 00` (edited, F = 40h) sent nothing for that call,
  as our refusal does; the status VTWRIT returns is not seen in the MON log;
- the 220B sequence left in the buffer: VTPCUR sends it first (measured), and VTCEOL at column 1 and
  VTCREC send it through their VTPCUR calls (measured, eighth round); VTCBOL, VTCLIN, VTCSCR and
  VTWRIT measured in the fourteenth round (SCRSQ2). Step 13 with an answer above 0 (MON 104B Hold,
  VTWRIT 80019F3h-8001A0Ch in probe SCRATR) and a place step 14 did not write: status 8;
- after mode 1 (cursor cells FFh): VTCEOL and VTWRIT are copied (eighth round); what VTCBOL, VTCLIN
  and the other routines do with the FFh cursor is not read, ours keeps row and column 255 there;
- VTPCUR with row 0 or a column outside, and VTDSCR's other wrong forms: still 7 and 8, not measured
  (only a row / r2 past the last line is, ninth round);
- a mode outside 0-255 (high byte not read), and mode 1 with more than 256 bytes: status 5.

Fixed 2026-12-09 (thirteenth round), the cursor move for answers other than 0 and 1. Read in probe
`tests/screen/SCRMOV.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTWRIT module at 800104Ah,
VTPCUR at 8001A96h), `nd500-dis`; measured on the real ND-500 VTM in sintranx with two edited tables
(gate cases mov and mv2: the first bytes of part 3 words 32-34, bytes 235B-237B):

- the move (800118Ah-80011D7h): bit 6 clear: column F AND 3 (negated by bit 2), line (F AND 18h) >> 3
  (negated by bit 5), added to the cursor; bit 6 set: column F AND 7, line (F AND 38h) >> 3, each when
  not 0 put as the screen's corner + it (800144Fh-800147Dh). Measured: F 9 +1, +1; 5 column -1; 8 line
  +1; 28h line -1; 42h column 2, line kept; 52h line 2, column 2 (from 5;10, 6;80, 7;1 and 25;10);
- a column move below 1 with flag 1: 10021B, the byte not sent (8001284h-80012A2h, flag routine);
- a line move past the viewport (80012CDh-8001311h): 10020B, the byte not sent, flags other than 4;
- a bit-6 byte flushes the bytes before it (80011EEh) and is range-tested against the width and the
Fixed 2026-12-09 (fourteenth round), VTINFO after VTDSCR; the 220B sequence measured for VTCBOL,
VTCLIN, VTCSCR and VTWRIT. Read in probe SCRINF linked by `ndlink -v` against COBOL-85-LIB:NRF,
`nd500-dis` (VTINFO 80001A5h, VTDSCR 80022BBh): VTINFO words 8 and 9 read the cursor cells
8001B84h/8001B88h, the ones VTDSCR moves (800238Eh-80023B4h) and sets to FFh when outside the new
viewport (800240Ah-8002437h). The other FFh cells, 8001B94h/8001B98h, are read only by VTSSYM, which
writes them first (SCRREC link 8000A3Fh, read at 8000B68h). So VTINFO after VTDSCR answers the moved
cursor (0 for FFh); VTLIB refused it with 9. Measured on the real ND-500 VTM in sintranx (build of
the binary dated Dec 9 21:38), types 103 and 6, new probe `tests/screen/SCRIDS.PLNC`: VTPCUR(5, 7),
VTDSCR(3, 4, 10, 20), VTINFO: cursor 3, 4; VTDSCR(10, 10, -1, -1), VTINFO: 0, 0; status 0 both.
New probe `tests/screen/SCRSQ2.PLNC` ('A' 220B 'B', then the routine): VTCBOL sends the sequence
before its move (its VTPCUR); VTCLIN and VTCSCR send their clear, then the sequence and the move;
a VTWRIT call after it does not send it ('C' 'D', then 'E' sent bare), the next VTPCUR does.
Goldens cut by golden-from-log.py. SCRIDS is in the gate; VTLIB.PLNC of 797727d3 fails it (type 103
at byte 72, type 6 at byte 34). SCRSQ2 is NOT in the gate: VTLIB.PLNC of 797727d3 already equals both
goldens (golden/SCRSQ2.103.out, .6.out), so it only measures what we already did.

  height (8001377h-80013E3h, read: 10020B);
- after the move (8001483h-800149Ch) a column past the width less E calls the flag routine: one byte
  with answer 1 at 6;80, flag 2, is followed by `ESC [7;1H` (F 9: `ESC [8;1H`). VTLIB's VTWRIT only
  had the test before the byte; it now has both.

VTLIB.PLNC before this round fails SCRMOV type 103 at byte 86 (the move after the byte at column 80),
mov and mv2 at byte 67 (status 8). SCRMOV type 6 passed on the old code too.

Fixed 2026-12-09 (twelfth round), the screen's corner, VTDSCR and VTSSYM. Read in probe SCRREC linked by
`ndlink -v` against COBOL-85-LIB:NRF, `nd500-dis` (VTINIT 800159Fh-80015AAh, VTDSCR 8002BA3h-8002D2Ah,
VTCLAREA 800056Ah-8000720h, VTCLLINE 80007FAh-80008B6h, VTSSYM 8000A2Ch-8000B88h, VTPCUR
800234Eh-800237Ah and 8002603h), measured with two new probes on the real ND-500 VTM in sintranx,
goldens cut by golden-from-log.py:

- the corner: VTINIT puts record bytes 0Eh/0Fh into the viewport's corner cells and VTPCUR adds only
  those cells; VTCLAREA and VTCLLINE take the screen's first line and column as those record bytes,
  not 0, and the start-of-screen test is "the viewport's last column cell + 1 is the width". VTLIB
  added the bytes again in VTPCUR and refused VTCREC with 8 for such a table: both gone;
- VTDSCR: -1 is the screen's last line or column, 0 the corner + 1 or the last line / column; r1
  10031B, c1 10030B, r2 10031B, c2 10030B (before: 8); the cursor keeps its screen place, FFh when
  outside; the corner r1 - 1, c1 - 1 also for (1, 1, -1, -1);
- VTSSYM(text) (new in VTLIB): VTPCUR(254, 254) - the screen's corner column and the symbol line (the
  screen's last line; VTINIT's argument 1 would make it 1) - then up to 140 bytes into a kept buffer
  (220B and its next byte not counted, bytes from 40B counted up to the width, less 1 on the last
  line), spaces to the limit, VTWRIT mode 2 flag 3, then VTPCUR back. VTCREC's whole / end / start of
  screen clear sends the whole 140-byte buffer again through VTSSYM when a symbol was set (its zero
  bytes too).

Probe `tests/screen/SCRCOR.PLNC` (types 103, 6, and 103 with record bytes 0Eh/0Fh edited to `01 02`,
gate case cor) and `tests/screen/SCRSYM.PLNC` (types 103 and 6) are in the gate; with VTLIB.PLNC of
ae969e8e SCRCOR fails (type 103 at byte 133, type 6 at byte 95, cor at byte 69) and SCRSYM does not
link (no VTSSYM). Still open from it: VTSSYM's spaces past the 140-byte buffer (the real one writes
into the cells after it) are refused with 8; (VTINFO after VTDSCR: fourteenth round); VTCLAREA's skip of the column test when its w1 is 11 (8000680h) is not
followed. Not done this round: the cursor answers other than 0 and 1, the 10020B check after a mid-call
flush, the 220B sequence for VTCBOL, VTCLIN, VTCSCR and VTWRIT.

Fixed 2026-12-09 (eleventh round), VTPCUR's range tests and VTINIT called again. Read in the ND-500
VTPCUR (COBOL-85-LIB:NRF, probe SCRREC relinked by `ndlink -v`, `nd500-dis`; VTPCUR at 80022CEh) and
VTINIT (same link, main entry 8000E34h; and probe SCRRST linked with INTERF:NRF, VTINIT entry 800049Bh):

- VTPCUR(0, 0): status 0, nothing sent; -1 is the viewport's width or height; 0 is the cursor's column
  or line (cursor unknown: 10036B column, 10037B line); a column outside gives 10030B (one more column
  allowed when the viewport does not end at the screen's last column), then a line outside 10031B
  (before: 7 for both). Measured by SCRBY0 (BYTDIS at column 1, the mark at column 0).
- VTINIT: every call forgets the VTDBUF buffer (8000505h-800051Ah); the type is the low byte of
  MON 16B's answer (8001155h; the host's 16B answers the whole word SetTerminalType gave); the same
  type again with an execution mode (MON 143B) other than 3 skips the table file (800134Dh-8001365h).
  Measured by SCRRST (MON 16B, 143B, 17B, then the same two writes). VTINIT now calls 143B on the
  ND-500 path, so the gate's roots get tools/sintran-users.json as USERS.JSON.

SCRBY0 and SCRRST are in the gate; both fail with VTLIB.PLNC of 92733c81 (SCRBY0 type 103 at byte 80,
type 6 at byte 42; SCRRST ends after the first RESETSCREEN, bytes 80 and 26). Still open from it:
VTINIT's argument (a
negative one always reads the file) does not exist here; VTINIT's clears of 800376Ch, 8003770h,
8003748h-8003754h are not followed; the ND-100 VTINIT's second call is not read. (The corner and VTPCUR(254, 254): twelfth round.)

Fixed 2026-12-09 (tenth round), VTCREC's area rule. Read in VTCLAREA and VTCLLINE (COBOL-85-LIB:NRF,
new probe `tests/screen/SCRREC.PLNC` linked by `ndlink -v`, `nd500-dis`; VTCLAREA at 800037Bh, VTCLLINE
at 800070Ch) and measured with SCRREC (19 cases) on the real ND-500 VTM in sintranx, types 103 and 6,
goldens cut by golden-from-log.py; details in docs/screen-library-analysis.md "VTCREC's area rule":

- -1 is the viewport's last line or column; 77B is NOT (the earlier reading "77B" was the short
  literal 3Fh, which is -1): VTCREC(1, 1, 77B, 77B) gave 10031B, (1, 1, 4, 77B) cleared to column 63;
- 0 is the cursor's line or column (cursor cell FFh: 10036B column, 10037B line); a column outside
  gives 10030B, then a line outside or r1 > r2 10031B; c2 < c1 gives 10030B on the row path;
- the whole screen sends the screen clear (part 4 word 11) and a move to (r1, c1) - BLANKSCREEN's
  `ESC [2J ESC [1;1H` (the `ESC [1;1H` before it in golden/SCRBLK is VTINIT's); end of screen word 9,
  start of screen word 10; per row the line clear (14), the end-of-line clear (12), the start-of-line
  clear (13) or spaces, each with its moves.

VTCREC in VTLIB.PLNC copies all of it (before: status 7 for any area past the viewport, spaces always).
SCRREC is in the gate; it fails with VTLIB.PLNC of c6a584e3 (type 103 at byte 68, type 6 at byte 30).
Still open from it: a table whose record bytes 0Eh/0Fh are not 0 is refused with 8 (VTLIB adds them
in VTPCUR only); VTSSYM's re-send after a clear is not built (no VTSSYM here); a function word other
than the plain second-byte form is not checked for "missing" (entry length 0 is) (the corner and VTSSYM:
twelfth round); the one-space-less
rule on the last line is read, not measured (both tables have the end-of-line clear).

Fixed 2026-12-09 (ninth round), VTWRIT's flag and the viewport's last line. Read in module VTWRIT
(COBOL-85-LIB:NRF, probe SCREDG relinked by `ndlink -v` with today's planc: module at 8001841h, VTPCUR
at 800228Dh; data at DOM file offset 602000h) and measured with two new probes on the real ND-500 VTM in
sintranx, types 103 and 6, goldens cut by golden-from-log.py:

- the flag: only its low byte (b.71). The edge routine's table at data 800126Ch sends flag 3 to the
  return (8001BDCh): no edge test at all. The flag routine (module start, table at data 8001254h): 1
  gives 1011h, 0 and above 4 give 1029h (10051B), 2 and 4 with a column move above 0 go to the next
  line, column 1, by a call of VTPCUR (8001868h-80018D4h); on the viewport's last line flag 2 gives
  1010h (10020B) and flag 4 goes to line 1, column 1. The byte is then sent there and the call goes
  on. Probe `tests/screen/SCRFLG.PLNC` measured all of it: ABC, move, D for flags 2 and 4; 30 letters
  from column 70 wrap once; last line AB + 10020B (flag 2), AB, 1;1, CD (flag 4); flags 0 and 5 ABC +
  10051B; flag 3 ABCD + 0; flag 401B as flag 1;
- the viewport: VTDSCR puts r1 - 1 and c1 - 1 in the cells E reads, so E = 1 when the row plus r1 - 1
  is the screen's last line and the width plus c1 - 1 the screen's width. Probe `tests/screen/SCRVPT.PLNC`:
  seven viewports, E = 1 and E = 0 both seen on each type; VTDSCR with r2 past the screen and VTPCUR
  with a row past the viewport return 10031B (type 6), and the viewport stays as it was.

VTWRIT, VTPCUR and VTDSCR copy this (the VTWRIT part went into commit 4b0bce6a with another session's
work). SCRFLG and SCRVPT are in the gate; both fail with VTLIB.PLNC of d226a22a (SCRFLG type 103 at
byte 67, type 6 at byte 29; SCRVPT type 103 at byte 68, type 6 at byte 30).

Fixed 2026-12-09 (eighth round), the edge status, the last line, mode 1. Read in module VTWRIT
(COBOL-85-LIB:NRF, new probe `tests/screen/SCREDG.PLNC` linked by `ndlink -v`, `nd500-dis`; module
at 800118Dh in that probe, 16Eh below its place in SCRATR's link today) and measured with SCREDG on
the real ND-500 VTM in sintranx, types 103 and 6, goldens SCREDG.103.out and SCREDG.6.out cut by
golden-from-log.py:

- the right edge returns 1011h (10021B): the edge routine (8001288h) flushes the bytes before the byte
  (100Fh, then again) and calls 800118Dh, which for flag 1 (frame byte b.71, VTWRIT's fifth argument,
  table at data 80011E8h) stores 1011h (80011ACh). Measured: four 'A' at column 78 sent three, 10021B;
  four 235B on type 103 three, 10021B. Ours gave 6;
- the last line: E = 1 when the cursor's line plus the viewport's first line is the screen's last line
  (record byte 0Ch) and the viewport's width plus its first column the screen's width (record byte
  0Dh), 80012AEh-80012C6h; the limit is then width + 1 - E. Measured on the whole screen: four 'A' at
  column 78 of line 25 (type 103) and line 24 (type 6) sent two, 10021B. Ours refused with 8;
- mode 1: VTOPSTRING of the text as it is (80016A8h), then the cursor cells 8001B60h and 8001B5Ch set
  to FFh when the device-type cell 8001E10h is 3 or less (80016B6h-80016C4h). That cell starts as 1 in
  the DOM's data and VTINIT skips the device-type call for device 1 (800092Eh), so for device 1 the
  cells are always FFh: ndmonlib's device-type answer plays no part. After it VTCEOL sends nothing and
  returns 0 (VTCLLINE 800022Eh returns 0 when column + origin - 1 is not below width + origin,
  8000253h-8000259h), and VTWRIT returns 1010h (10020B) at the first byte that makes output with no
  flush, so nothing is sent: the column cell is above the width less E (800138Ch-80013A3h, before the
  FFh tests of 101Eh and 101Fh). Measured: 'A' 'B' in mode 1 sent `AB`, 0; VTCEOL nothing, 0; 'C' 'D'
  in mode 4 nothing, 10020B; VTPCUR moved as usual. Ours refused mode 1 with 5;
- VTCEOL at column 1 after `220B B` written at column 1 sends its clear, then the
  sequence again with its move (`ESC [2K`, `ESC [2;7m`, `ESC [4;1H`); VTCREC after 'A' 220B 'B' sends
  the sequence before its first move. Ours already did both (VTPCUR sends the sequence first).

VTWRIT and VTCEOL copy the first three. SCREDG fails with the code before this round on both types
(type 103 at byte 77, type 6 at byte 39).

Fixed 2026-12-09 (seventh round), the byte after 220B and the flush rule. Read in module VTWRIT
(COBOL-85-LIB:NRF, new probe `tests/screen/SCRATR.PLNC` linked by `ndlink -v`, `nd500-dis`; code
addresses in that probe, module base 80012FBh) and measured with SCRATR on the real ND-500 VTM in
sintranx, types 103 and 6, goldens SCRATR.103.out and SCRATR.6.out cut by golden-from-log.py:

- 220B marks the next byte (frame mark b.78, 8001A22h). That byte (80018E3h on): VTINTERPRET of part 4
  step 13 (the cell 8001D74h is record header word 4, VTINIT 8000ED4h - part 4, not part 3; word `00 01`,
  ESC [) into the common buffer 8001D30h from place 0, length L kept in 8001DE0h; L = 0 ends the byte.
  The byte is stored at place L and step 14 (`ee 6d`, 'm') written behind it; its answer must be 6Eh
  or 6Fh, else status 101Dh (10035B). Through the table at data 8001024h + 4 x answer: 6Eh
  (8001C65h) makes '0' for byte 0, else '1' + i and ';' for each bit i set, the last ';' replaced by
  step 14's byte; 6Fh (8001CDDh) makes one byte (read, not measured). Then the buffered bytes are
  flushed, the frame's answers cleared, and the text sent by VTOPSTRING (80019E5h). The length cell is
  not cleared, and VTPCUR sends the buffer first when it is not 0 (VTPCUR 8001E39h-8001E5Ah), then
  clears it (8001F59h): that is why the sequence comes again - the VTCEOL after the call sends it.
  Measured: 'A' 220B 'B' 'C' sends `A`, `ESC [2;7m`, `C`, then VTCEOL `ESC [2;7m` before its move;
  235B `ESC [1;3;4;5;8m`; 0 `ESC [0m`; 220B 377B `ESC [1;2;3;4;5;6;7;8m` twice; 'A' 'B' 220B sends
  `AB`. The byte is not range-tested and does not move the cursor. VTWRIT copies it (attrSeq).
- the flush rule (edge routine 80013F6h, 800148Eh-80014BDh; VTWRIT 8001BC9h-8001C38h): a byte whose
  answer differs from VTPREVE (8001DD4h) while VTPREVE is not 0 flushes the bytes buffered before it;
  VTPREVE is set to each buffered byte's answer, and cleared at the start of each call (80017C3h) and
  by every flush (800178Ch). Corrected: the lgA case `235B 236B 377B C` is not answers 1, 0 - with
  range 00-7E the bytes are taken AND 177B, so 235B and 236B are control codes (`&`, answer 1 both),
  the same-answer case. Measured (SCRMOD on lgA, golden SCRMOD.103lgA.out, now in the gate): mode 0
  'A' 7 'B' 177B sends 'A', cursor column 11, 10032B. VTWRIT copies the rule; the illegal byte after
  a change of answer is no longer refused.

SCRATR fails with the VTWRIT before this round (type 103 at byte 67, type 6 at byte 29), and so does
SCRMOD on lgA (byte 67).

Fixed 2026-12-09 (sixth round), VTWRIT's mode (second argument) and the byte 36B. Read in module
VTWRIT (COBOL-85-LIB:NRF, probe `tests/screen/SCRMOD.PLNC` linked by `ndlink -v`, `nd500-dis`;
code addresses in that probe), measured with SCRMOD on the real ND-500 VTM in sintranx, types 103 and
6, goldens SCRMOD.103.out and SCRMOD.6.out cut by golden-from-log.py:

- every mode but 1 takes the path of mode 4 (the low byte is compared with 1 at 80014E6h, the table
  at data 8001254h holds 8001529h for 0 and 80014F4h for 1). Only in modes 4 and 5 does a control
  code or 177B send VTSUBST (80017F1h); in the other modes a control code c takes part 3 word c
  (8001829h) and 177B is sent as it is with answer 0 (8001811h). Measured in modes 0, 2, 3, 6: BEL
  (word `80 07`) sends 7 and does not move the cursor, 1 and 37B (`80 FF`) send nothing, 177B
  sends 177B; mode 5 sends `&` as mode 4;
- modes 3 and 5: 36B (cell set to 1Eh by VTINIT) marks the next byte of the call; that byte flushes
  what is buffered and goes to VTEMBD, which returns 102Fh (10057B) at once; VTWRIT returns it.
  Measured: 'A' 36B 'B' 'C' sends 'A', status 10057B, cursor moved by 'A'; 'A' 'B' 36B sends 'AB',
  status 0 (the mark is cleared at the start of each call); in mode 4 36B is a control code (`&`).

`VTWRIT` copies both. SCRMOD fails with the VTWRIT before this round (type 103 at byte 67, type 6
at byte 29: the first case, mode 0, was refused with status 5).

Fixed 2026-12-09 (fifth round), read in the ND-500 code (COBOL-85-LIB:NRF, modules VTWRIT, VTEXRANGE and
VTINIT; probe SCRGRP linked by ndlink -v, disassembled with nd500-dis; code addresses in that probe) and
measured on the real ND-500 VTM in sintranx:

- output character groups (VTAOCSN). VTINIT sets VTACI to the constant 91h (8000DA3h) and VTAOCSN to
  1 (8000DDBh). In VTWRIT a byte 221B makes the next byte of the same call the new VTAOCSN; neither is
  sent or moves the cursor (8001555h-800156Eh, before every other test); the mark is cleared at the
  start of each call (8001533h), so a 221B that ends a call is lost. VTAOCSN 0 means no look-up; the
  group is 1 for 200B-237B and VTAOCSN for the others (800175Ah-800179Ah). VTEXRANGE (80026EEh) counts
  the places of every group before the one asked for (the earlier GUESS, now read). New probe
  `tests/screen/SCRGRP.PLNC` (groups 2, 3, 0, 9, 145, 221B 221B, a 221B at a call's end), goldens
  SCRGRP.103.out and SCRGRP.6.out cut by golden-from-log.py. Both fail with the VTWRIT before this round
  (type 103 at byte 67, type 6 at byte 29);
- the legal output range (record bytes 16h-17h), 8001712h-8001739h: when VTHILGO is 177B or less the
  byte is taken AND 177B; a byte outside the range ends the call with status 10032B and the bytes the
  call buffered are not sent. New probe `tests/screen/SCRLGO.PLNC` (prints the status), gate cases lgA
  (range 00-7E) and lgB (20-FF) on edited copies of DDBTABLES-E: 'A' 301B 'B' sent `A A B` (lgA);
  'C' 377B 'D' nothing, 10032B (lgA); 'E' 7 'F' and 'G' 37B nothing, 10032B (lgB). Both cases fail with
  the VTWRIT before this round (at byte 67), which refused such a record with status 5.

## P43 - npl: `A:=Q` with Q unknown names `-A-`; the real NPL-1896D names `-Q-` (CLOSED 2026-12-26, found 2026-12-12)

What: for the source `SUBR S` / `A:=Q` / `RBUS` ours prints `3 IN S ERROR, ILL. OPERATION  -A-`; the real NPL-1896D
prints `3 IN S ERROR, ILL. OPERATION  -Q-`. With a longer unknown name both agree: `A:=UNDEF` gives `-UNDEF-` and
`A:=QZ` gives `-QZ-` from both. So the fault is seen with a one-letter unknown name; which one-letter names it hits
(all of them, or only some) was not measured.

Measured 2026-12-12: the three sources through `tools/oracle/npl-oracle.sh --batch` (nd100x, SINTRAN from a copy of
BIGDISK0-K-100.IMG, the real NPL on the pack), and through `npl` of this tree. Cause in `src/npl/compiler` not looked for yet.
Closed 2026-12-26: Q is a flag word (like K Z O M), not unknown, and the load refused named the register instead of
the last name read. Same cause as `B:="SBF"` naming -B- (real: -SBF-). Fixed as one rule, err_op_rq in
src/npl/compiler/expr.inc; probes tests/npl/probes IN01..IN52 (an unknown one-letter name, A:=W, was already right).
Rule in docs/real-compiler-faults.md "ILL. OPERATION on a load names the last name read".

## W1 - .snx programs: the stand-in host of the gate serves monitor calls 0B and 2B only (OPEN, 2026-12-04)

The gate `snx_tutorial` (`tests/snx/gate.sh`) runs the tutorial programs as .snx modules under
`tools/snx/run-snx.cjs`, a stand-in for sintranx written for the tests of this repository. It serves
monitor call 0B (end) and 2B (OutByte) to device 1, and stops by name on anything else. The real host,
sintranx with its engine snxwasm, serves every call with ndmonlib; writing a second set of monitor calls
in the stand-in would be a copy of ndmonlib that nothing checks. So the programs that read a typed line,
use files, use a device other than 1 or another monitor call are open in `tests/snx/SNX-OPEN`.
Closes when the gate runs the modules under snxwasm with ndmonlib (sintranx), or a host that links
ndmonlib itself.

## W2 - .snx programs: where the runtime's own stop message goes is not decided (OPEN, 2026-12-04)

When the runtime stops a program (a PROTECT VIOLATION, an address outside the storage, a monitor call it
refuses), the native program writes the message on standard error and ends with status 3 or 4
(`src/planc/runtime/planc_core.c`). A .snx program has one door and no standard error, so `planc_stop` writes the
message to device 1 through monitor call 2B and ends with monitor call 0 (`src/planc/runtime/planc_mon_snx.c`
`planc_mon_snx_end`, which does not pass the status on). The tutorial program `ch12/T1208` (REMOVE
of a record not in the list) therefore prints one line more than the real program's output, where the
emulator's message went to the emulator's own log. Which channel the message and the status take is
part of the door still open in `docs/snx-format.md` ("Not decided yet"); the program is open in
`tests/snx/SNX-OPEN` until it is decided.

## W3 - IEEE REAL: no real output to compare with, and an infinity cannot be printed (OPEN, 2026-12-04)

REAL is a compile-time choice (owner, 2026-12-04, docs/snx-format.md): the ND-500's own arithmetic, bit
for bit, or the PC's IEEE arithmetic (`-DPLANC_REAL_IEEE`, `src/planc/runtime/planc_real_ieee.inc`; the default of
a .snx program, `tools/snx/build-snx.sh`). With IEEE REAL a program that prints REAL numbers prints other
last digits than the real compiler's program, by design, and nothing exists to check those digits
against: the gate `snx_tutorial_ieee` names the four tutorial programs in `tests/snx/SNX-OPEN-IEEE`
(T1601, T1704, T1706, T1708). Every other tutorial program prints the same in both choices.

An overflow gives an infinity in IEEE (a division by zero too), where the ND-500 gives its largest
number (6.5.1). OUTPUT runs the ND routine read from the real #UTRE on the ND double, and an infinity or
a NaN has no ND double, so the program stops by name (T1706). What OUTPUT should print for them under
IEEE REAL is not decided.

## W4 - .snx programs: CHATSV, CHATKT and CHATVT do not link, XMP routines missing from src/planc/runtime/xmp_snx.c (FIXED, 2026-12-11)

ndchat's `src/build/build-all.sh` with NDLANG set (ndchat 3bf5856 plus the SF15 rename, 2026-12-11):
planc compiles every program with no message, and three .snx links fail in wasm-ld because
`src/planc/runtime/xmp_snx.c` does not have the routine: CHATSV `undefined symbol: planc_p_XMPOPCN`, CHATKT and
CHATVT `undefined symbol: planc_p_XMPFP2M`. The file has XMPFOPN, XMPFCLS, XMPFGET, XMPFREL, XMPFREA,
XMPFWRI, XMPFSND, XMPFSCM, XMPFRCV, XMPFMST, XMPROUT, XMPSEND, XMPBLET and XMPOPNM. CHAT, CHATMON,
CHATTST, CHATUI and KEYPROB link. Closes when XMPOPCN and XMPFP2M are built from the real XMP-500-B02's
monitor calls, as the other routines in that file are.

Fixed: XMPOPCN, XMPFP2M, XMPFM2P and XMPINFC (the last two were the next missing symbols of CHATSV)
and the helper XMPBAIN built in `src/planc/runtime/xmp_snx.c` step by step from the real XMP-500-B02's code,
disassembled with nd500-dis from ndchat's CHATSV.DOM linked with the real library (XMPOPCN 6730H,
XMPINFC 6A2FH, XMPFP2M 6DB1H, XMPFM2P 6DDCH, XMPBAIN 6F13H). Unit test `host_unit_xmp_snx`
(tests/host/test_xmp_snx.c) checks each monitor call made, its operands, the letters and the answers.
ndchat `build-all.sh` with NDLANG set: all 34 lines OK, every .snx links.

## W5 - .snx programs: src/planc/runtime/xmp_snx.c used 63 where the real XMP-500-B02 uses -1 (FIXED, 2026-12-11)

The real XMP-500-B02 loads the short constant 3FH in two places: as the result of a failed letter
step (`W1 := 3FH:S` in XMPBINI at 6EBFH and 6EC7H, the type routine at 6EFAH, XMPBAIN at 6F26H,
6F4DH, 6F61H, XMPBAST at 6FABH, 6FE9H, 6FFDH) and as the message number that makes XMPROUT and
XMPSEND skip XFSCM (`W COMP2 B.18H,3FH:S` at 6B43H and 6B7EH; XMPOPCN passes it with
`W MOVE 3FH:S` at 68F1H and 69B7H). Addresses from nd500-dis -a of ndchat's CHATSV.DOM linked with
the real library. A :S constant is six bits, sign extended to a word (ND-05.009.4 Table 13, "SX");
nd500x does the same (`nd500_sign_extend_6bit`). So 3FH is -1. `src/planc/runtime/xmp_snx.c` returned 63
from XMPBINI, the type routine and XMPBAST (so from XMPBLET, XMPOPNM, XMPOPCN and XMPINFC too),
and XMPROUT/XMPSEND skipped XFSCM for 63 and called it for -1. XMPBAIN already returned -1.

Fixed: XMP_FAIL and XF_DIRECT are -1. `host_unit_xmp_snx` checks -1 on each failure path that a
public routine can reach (XMPBLET odd index, size below 4, name too long; XMPOPNM and XMPOPCN name
too long) and that XMPROUT/XMPSEND skip XFSCM for -1 and call it for 63; 9 checks fail on the old
code. The host copy `src/planc/runtime/ndlibxmsg/xmp_planc.c` already returns -1 and is not changed.

## T1 - 28 of 877 nd100-pcc run-level tests linked objects that nothing built (FIXED 2026-12-13)

`toolchain/nd100/nd100-pcc/tests/nd100/run_tests.sh --level=run` in a fresh build's work copy
(`<build>/toolchain/work/nd100-pcc`), with the build's ccom, cc2, cpp, nd100-as, nd100-ld and nd100x:
first 82 failed, after the path fix below 28 failed, all "link error" on a file that was not there:

- `lib/nd100/fcret.o` (25 tests: 349-369, 385, 390-392): source `lib/nd100/fcret.s` is in the tree, but
  run_tests.sh assembles only crt0, csav, cret, the shift, long and char-pointer helpers into its temporary
  folder, and no Makefile assembled fcret.
- `tests/nd100/helpers/377_stubs.o` (377_colormap_grep_real): source `helpers/377_stubs.c`; the upstream
  nd100-pcc repository tracks a built .o, the copy here has only the .c.
- `tests/nd100/leaf_get_arg2.o`, `leaf_get_charptr_arg2.o` (778, 779): no source anywhere; upstream has the
  two objects untracked. Their 8 words were disassembled with nd100-dis and written out as
  `tests/nd100/helpers/leaf_get_arg2.s` and `leaf_get_charptr_arg2.s` (the leaf argument prolog); assembled
  with `nd100-as -u` both are byte-equal (cmp) to the upstream objects. The two .linklibs now name
  `helpers/`.
- Before those, a path fault in run_tests.sh: it replaced `toolchain/` in the .linklibs with TOOLCHAIN_DIR,
  whose default is `toolchain/nd100`, giving `toolchain/nd100/nd100/...`; libc.a was never found (54 more
  tests). It now replaces `toolchain/nd100/`, so the default works in the source tree and
  TOOLCHAIN_DIR=`<build>/toolchain/work` works in a build.

Fixed: nd100-pcc `Makefile.in` has a `test-objects` target (and `tests` depends on it) that assembles
fcret.o and the two leaf objects and compiles 377_stubs.c through the build's cpp, ccom and cc2;
`toolchain/CMakeLists.txt` runs it after the compiler (tc_nd100_pcc now depends on tc_nd100_as for the
assembler). Run level after a fresh `make BUILD_DIR=...`: 877 of 877 passed, compile level 877 of 877.
The built 377_stubs.o is not byte-equal to the upstream tracked one (built by an older compiler); 377 passes.
Not done: no ctest runs this suite (it needs nd100x, which CI does not have).

ND-500, not the same kind of fault: `nd500-cc` links `/lib/crt0.o` and `-lc`, and pcc-nd500 has no ND-500
crt0 or libc source at all (pcc-nd500 TODO.md, "nd500-cc cannot link on the host"). Missing sources, not a
missing build rule; not changed.

## T2 - the two C compiler drivers find their passes only in the build machine's folders (OPEN, found 2026-12-12)

The release archives for Linux and macOS hold the toolchain (`cp -a build/toolchain/prefix/.` in
`.github/workflows/build.yml`), but both C drivers have absolute folders of the build compiled in.
`nd500-cc`: `src/compiler/driver/Makefile` sets `PASS1NAME`, `PASS2NAME`, `CPPNAME`, `ASMNAME`,
`LDNAME` to `$(BINDIR)/nd500-cc1` etc., and BINDIR there is the work copy's `bin/`
(`strings` of a fresh build shows `<build>/toolchain/work/pcc-nd500/bin/nd500-cc1`, not even the
prefix). `nd100-nd-bsd-pcc`: configure's `--prefix` is compiled in for `libexec/` (cpp, ccom, cc2),
`include/` and `lib/` (`strings` shows `<build>/toolchain/prefix/libexec/`). Unpacked anywhere
else, the drivers do not find their passes. nd100-as, nd100-ld, nd100-dis, nd500-as, nd500-ld and
the other single programs do not depend on this. Fix: each driver finds its passes from the folder
of its own program file (Linux `/proc/self/exe`, macOS `_NSGetExecutablePath`), the build folder
only as the fall-back for an uninstalled build.

## T3 - ctest gdb_host fails when nd-lang is built with clang (FIXED 2026-12-13)

**Fixed 2026-12-13.** Re-run before the fix with clang 15 (Debug): gdb printed
`$1 = {be = "\000\000\000\004"}` and `$2 = {be = "\000\000\000\b"}`, gdb_host failed "K is not 4".
clang has no big-endian struct and writes no DW_AT_endianity, so the number has to come from gdb:
under any compiler without scalar_storage_order, on ELF, planc_rt.h now puts a gdb Python
pretty-printer into the program's `.debug_gdb_scripts` section (gdb's own mechanism, entry kind 4,
an inlined script). It shows planc_dbg_i32 / planc_dbg_i16 (signed) and planc_dbg_u32 as the
number read high byte first. The memory layout and the GCC branch are unchanged (the GCC
program carries no such section). The section is "MS", so the copy from each file becomes one
(measured: one copy, 785 bytes, in T1002). gdb runs a program's script only from a trusted
folder, so gdb_host.sh adds `-iex "add-auto-load-safe-path $WORK"`; the check stays `$1 = 4`,
`$2 = 8`. A user debugging a clang build adds the same line (or the folder to the safe-path
in ~/.gdbinit). Not covered: clang on macOS (Mach-O, no such section) still shows the bytes.
After the fix with clang 15: gdb printed `$1 = 4`, `$2 = 8`, gdb_host passed.

The entry as it was opened:

Built with clang 15 on Linux (CC=clang-15, Release), ctest 82 of 83 pass; gdb_host fails with
"K is not 4". planc-run compiles the PLANC program with the compiler that built nd-lang, here
clang. src/planc/runtime/planc_rt.h gives the DATA / LOCALS views their big-endian layout only for GCC
(`scalar_storage_order` under `__GNUC__ && !__clang__`); under clang gdb shows the bytes:
`$1 = {be = "\000\000\000\004"}`, the right value, which tests/host/gdb_host.sh does not take.
CI does not see it: Linux builds with GCC, and the macOS runner has no gdb, so the test is not
added there. Fix: gdb_host.sh checks the byte form when the view has no scalar_storage_order
(or the clang build gets a view gdb reads as a number).

Checked 2026-12-13: nothing under toolchain/ takes part. The only uses of scalar_storage_order
are src/planc/runtime/planc_rt.h (PLANC_DBG_VIEW) and the comment in src/planc/be-c/emit_c.c
("-g: the names a C debugger shows"); toolchain/ only has the DWARF constant DW_AT_endianity in
nd100-pcc's dwarf.h, which the host build does not use. clang accepts the attribute with
"warning: unknown attribute 'scalar_storage_order' ignored" (tried with a one-line struct), so
under clang the header's byte-struct branch is the one that is compiled, as the header says.
The gdb output above under clang was not run again in this check. What fails is the test: tests/host/gdb_host.sh line 80 accepts only `$1 = 4`. The fix belongs in
gdb_host.sh (also accept `$1 = {be = "\000\000\000\004"}` when the compiler is clang), or in
planc_rt.h / emit_c.c if gdb is to print a number under clang too.

## B29 - xmsg_peer: the listener could miss the 19h it should answer (FIXED 2026-12-14)

CI run 49196877618 (macOS, first attempt) failed in ctest `xmsg_peer` with `FAIL held: no 13h for the 19h`; the rerun
passed. The listener's log shows the cause: LAPB came up on its side at 0.214 s, the dialler's 19h arrived at 0.237 s,
and the listener's `WAIT_UP up` printed at 0.254 s. `tools/xmsg-peer/test.sh` gave the listener `wait_up 10` first and
`auto13 1` after it. `xmsg_peer.c` reads its next command only when `wait_up` has returned, and it goes on
handling frames inside `wait_up` (`pump(0.05)`), so a 19h that came in during the last pump of the wait was handled
with `g_auto13` still 0 and got no 13h. The dialler sends its 19h as soon as LAPB is up on its own side, so this
depends on timing. Fix: the listener's script sets `auto13` and `autoack` before `wait_up`, so they are on
before any frame can arrive.

## B30 - ND-500: a call inside a parameter value, in a call that has a WRITE parameter, as in CHATXMS, was made in front of the parameter block (FIXED 2026-12-14)

ndchat's `CHATXMS.PLNC` line 66, `xmpfwri(0, 0, xrAddrOf(buf) FORCE XMUSERADDRESS, 0, length, wLen) =: st`.
PLANC-500 G stores the two zero parameters, moves FREES up over them (`W ADD2 B.10B,34B`), moves the descriptor of
`buf`, calls `XRADDROF`, moves FREES back (`W ADD2 B.10B,-34B`) and stores the result in the third slot. Ours
made the inner call before the whole parameter block. It was the only difference left between our ND-500 objects
and the real ones in the 12 current chat sources (docs/measurements/real-programs-2026-12-14.md). The same form is
on lines 116, 119 and 171 of the file.

Cause: not `wrap_expr`. It takes `xrAddrOf(buf) FORCE XMUSERADDRESS`: a FORCE between two one-word types makes
no node of its own (`std_convert` in src/planc/fe/lower.c returns the value), and the BYTES argument is a
descriptor, which `wrap_expr` lets through. The cause was the loop in front of the parameters in `call_start`
(`src/planc/be-nd500/regs.inc`, behind "A CALL OF A ROUTINE DECLARED INSIDE THIS ONE"):
`if (a->mode == IRA_WRITE) cs->in_turn = 0;` - ANY WRITE parameter anywhere in the call sent every value with a
call in it out in front of the block. `xmpfwri`'s last parameter is `INTEGER WRITE`. Shown by the probe
`tests/oracle/be/FW01`: the same call with the last parameter a plain INTEGER was already written as the real one;
with `INTEGER WRITE` it was not.

Fix: only a WRITE parameter IN FRONT of a value with a call in it sends the values out in front of the block (that
form is not measured, so it stays as it was); a WRITE parameter behind it changes nothing - nothing is stored for
it before the CALL (its value is copied out of the block behind the call), so the inner call cannot overwrite it.
Evidence: real PLANC-500 G, `tests/oracle/be/FW01` line 21 (`tests/bytes/golden/FW01.LIST`). After the fix: FW01
is in tests/bytes/MATCH (bytes_nd500 993 of 993), and all 12 current chat sources (ndchat e71aed6, real objects
made again on 2026-12-14) are byte-equal to the real ones, CHATXMS included. The DOMAIN of FW01 is not yet the
real file: a difference in ndlink's link information that is there also when ndlink links the REAL object - B31.

### B31 - ndlink: the domain of tests/oracle/be/FW01 differs from ND Linker B01's in 9 bytes (FIXED 2026-12-14, found 2026-12-14)

**Fixed 2026-12-14. Cause: the test setup, not the linker.** FW01.packed was written by ND Linker B01 under
today's nd500x. That nd500x gives the linker the domain file as segment 1 (so every ELINK is `082020xxH`) and
a LINKLOCK that is not 0 (byte 1 of the file). The other domains of tests/ndlink/order were made before nd500x
57f6143 (segment 3, `182020xxH`; LINKLOCK 0). The rule for such domains already existed: the list
`tests/ndlink/order/NEWER-ND500X` (made for N19, read by `src/ndtools/ndlink/tests/test_oracle.c`). Those
links keep ndlink's default segments (0 and 1), and the random LINKLOCK is the one thing not compared. The real
one must not be 0 and ours must be DOM_LINKLOCK, as for tests/ndlink/sintran. FW01 was not named in that list,
and `tests/bytes/domains_nd500.c` (`link_chain`) never read the list: it gave every order domain segments 2
and 3.
Measured 2026-12-14: the real chain (tools/oracle/planc500-oracle.sh, nd500x a730a9a) was run again on LK01 and
FW01. LK01 differed from its older golden in exactly 15 bytes: byte 1 (00H/01H) and the first byte of all 14
ELINKs (18H/08H). FW01 differed from its golden only in byte 1 (01H/02H): the LINKLOCK changes from link to
link. So **today's real chain gives other bytes than the one the older goldens of tests/ndlink/order were made
with** (segment 3 before nd500x 57f6143, segment 1 at a730a9a). Those goldens still hold for that older chain.
Fix: FW01 added to NEWER-ND500X. domains_nd500.c reads the list (`newer_nd500x`, `newer_lock`) with the same
rule for every listed file: ndlink's default segments, and LINKLOCK checked (real one not 0, ours
DOM_LINKLOCK) then left out. The ELINK bytes are compared. The open line taken out of tests/bytes/DOMAINS.
Before: ndlink_oracle 846 of 847 (FW01, 9 bytes). After: 847 of 847, domains_nd500 997 of 997.


## B32 - ND-500: $LIBRARY-MODE over a module that exports, and $MODULE-LIBRARY-MODE, are refused: our object has no place for a library mark (OPEN, found 2026-12-18)

Real PLANC-500 G writes a `LIB` group per exported name in front of a module's definitions under
`$LIBRARY-MODE ON` (probe `tests/oracle/pre/CMD11`), and under `$MODULE-LIBRARY-MODE ON` splits the module into
a data module plus one `LIB`-marked module per routine, with `@MODULE` names (`CMD07`, `QG15`;
docs/real-compiler-faults.md). Our ND-500 object is an nd500-as a.out: one module, no `LIB` group
(src/ndtools/ndlink/aout.h, emitnrf.h "one NRF module"). So these three are refused by name
("$LIBRARY-MODE ON for a module that exports", "$MODULE-LIBRARY-MODE ON"). The byte test cannot compare them
either: ndlink's loader, given the real CMD11 alone, stops at the first `LIB` ("NOT FOLLOWED LIB at 00000004",
`ndlink --dump-nrf`), and loads only the data module of CMD07. Needs: a way for our object to carry LIB groups
and more than one module, and a compare of LIB-marked objects. The a.out of nd500-as has no LIB group, but
the NRF writer (src/ndtools/ndlink/emitnrf.c) and the loader are ours: the compiler can leave a mark in its
assembly text that the NRF writer turns into LIB groups and extra modules, and the loader can learn to read them.
So this is work to do, not a limit of the tools. Built: a module that exports nothing (CMD06,
CMD28, QG13 equal G's objects).

2026-12-22, measured again on G (objects read group by group) with new probes QW01-QW04 (not yet in
tests/oracle): CMD11 = BEG, DMO, LIB SHARED, DDF SHARED, END, then the main module. QW01 (`EXPORT xb, xr, xa`)
gives LIB XB, LIB XR, LIB XA: the LIB groups follow the EXPORT list, not the declarations, and cover routines
too. QW02: only the modules after `$LIBRARY-MODE ON` get them. QG15/CMD07: a data module (DDF STACK@QG15 ...),
then per routine a module BEG, DMO, LIB MAIN, PMO, DEF MAIN@QG15, MSA ...; data is reached by DRF NAME@MODULE,
library routines as REF #UTI4@CMD. G's link of CMD11, QW01, QW02, QW04 fails (the LIB module is passed over
before anything refers to it); CMD07, QG15, QW03 link and trap when run.
CORRECTION to the paragraph above: it IS a limit of the object format. An nd500-as a.out holds a header, text,
data, relocations, symbols and strings (src/ndtools/ndlink/aout.h) and no record for a LIB group or for a
second module. Writing the LIB names as made-up label names that ndlink turns back was built and taken out
again the same day: it is the pattern taken out for QK16 (any other reader of our object sees the made-up
names). Nothing is built for it: the lowering still refuses a module that exports. Needs: a real way for our object to carry LIB groups and
more modules (an assembler / object format change, owner's decision), then the NRF writer and the loader.
2026-12-23: the NRF writer is now one library, `src/ndtools/nrf` (nrfout.h), and it writes LIB groups the way
G does, measured again on G the same day (CMD11, QG15, and a probe with `EXPORT xb, xr, xa`): BEG, DMO, then one
LIB with NL 0 per name of the EXPORT list in that order, before every definition (`nrf_out_beg_library`, test
`library` of ndnrf_unit). Still OPEN: our objects reach the writer as nd500-as a.out, which has no record for
a LIB group or a second module, so nothing in PLANC calls it yet; and ndlink's loader still stops at a LIB group.
Evidence: docs/measurements/nd500-object-path-analysis-2026-12-22.md section 6.

## B33 - ND-500: a row of an INTEGER ARRAY ARRAY as a side of a store, `m(1) =: m(2)`, is refused (FIXED 2026-12-22, found 2026-12-18)

Fixed 2026-12-22: a row of an array of arrays of halfwords or words of the module (the last index left out; the
row named with a constant or a data-element, with three dimensions the first two as constants) is a side of a
store with a part, another row or a whole array of the module (lower.c word_row_argument; regs.inc val_text_move,
row_side_finish). Rules measured on G: the twelve bytes of every side first, the source's then the target's, each
built when taken (a part of words too); then the eights in the same order; IF < GO behind the last of them; the
row's address `Wn := lowest; Wn MULAD size,address`; the register of the row's LADDR keeps the stamp GIREG gave it.
GEN21 and the new probes exp QV10 to QV13 equal G's objects, on tests/bytes/MATCH. Still refused by name: a row of an
array in a frame or of a parameter, of REAL or BOOLEAN, and the host.

Probe `tests/oracle/gen/GEN21` line 39. Real PLANC-500 G builds the twelve-byte descriptor of each row
(`W MOVE 3B,B.54B; W STZ B.50B; W2 := 4B; W1 LADDR m(W2); W1 =: B.44B`, the same for `m(2)` at B.60B), then
for each side the eight bytes of the move (`W SUB3 B.54B,B.50B,B.24B; W1 := B.50B; W1 MULAD 4B,B.44B;
W1 =: B.30B; W INCR B.24B`), `IF < GO`, `W1 CLR; W2 CLR; W SMOVE B.24B,B.34B`. Ours builds a row only for an
array of BYTES (BUGS.md T15, row_desc_build) and refuses this one by name ("this kind of array or this number of
indexes"). Needs: a row of an array of halfwords or words as an array argument, with the MULAD address. The
other part stores of GEN21 (line 38, `ia(2:3) =: ic(4:5)`) are built; GEN21 stays unequal until this is.

## B34 - ND-500: a part of an array of arrays of three dimensions named with fewer indexes, `c(2,1) =: v` and `c(2) =: w`, is refused (FIXED 2026-12-22, found 2026-12-19)

Fixed 2026-12-22: `c(2,1) =: v` is the word row move of B33. `c(2) =: w`, and a whole array of two dimensions into
another (`x =: w`), are a call of #MOVF (lower.c plane_move; regs.inc val_plane_move): a plane's descriptor of two
dimensions is built in 24 bytes of the frame (the highest second index first, down to the lowest first index, then
LADDR), BY BMOVE to R.24B (source) or R.54B (target); a whole array is written there word by word; then
`W1 := size * 200000B + 2; CALL #MOVF,0B` with no IF K RET, and W1 is the next register given out. QL14 and the new
probe exp QV14 equal G's objects, on tests/bytes/MATCH. Still refused by name: other lengths or element sizes on the
two sides, a plane named with a data-element, arrays not of the module, the host.

Probe `tests/oracle/dcl/QL14` (gap list row 26; `INTEGER ARRAY ARRAY ARRAY : c(1:2,1:2,1:3)`). Real PLANC-500 G:
line 9, `c(2,1) =: v`, builds the row's descriptor (`W MOVE 3B,B.34B; W MOVE 1B,B.30B; W2 := 17B; W1 LADDR c(W2);
W1 =: B.24B`) and moves it with `W SUB3 B.34B,B.30B,B.40B; W3 := B.30B; W3 MULAD 4B,B.24B; W3 =: B.44B;
W INCR B.40B; W ADD3 v,4B,B.54B; W MOVE 3B,B.50B; IF < GO; W1 CLR; W2 CLR; W SMOVE B.40B,B.50B` - the word-row
move of B33. Line 12, `c(2) =: w`, builds a descriptor of two dimensions (address, 1, 2, 3, 1, 3 at B.60B to
B.104B), copies it and one of `w` into the parameter block (`BY BMOVE B.60B,R.24B,30B`; `W4 := w; W4 =: R.54B;
W SET1 R.60B; ...`) and calls the library: `W1 := +1000002B; CALL #MOVF,0B`. Ours refuses both by name ("this
kind of array or this number of indexes", "a store of a single value into a whole array that is not BYTES").
Needs: B33's word row move, a row of three dimensions, and the #MOVF call with the two-dimension descriptors.
QL14 stays off tests/bytes/MATCH until then. Built in the same row: an index on one row, `t(2) (3)` (QF10 equal).

A1, gap list row 29 (2026-12-19): the inline assembly words of one name are built on the ND-500 with no, one
or two operands (and CALL with two), each operand an INTEGER data-element of the module or a number (probes
pre/ASP139, pre/ASP140 equal G's objects). Still refused by name, bytes not measured: CALL with three operands
and the words of three and four (LCNTXT, INIT, ENTM, PADD, PMPY, PADDR, PSUB, PSUBR, PMPYR); an operand of
another type; a local, parameter, register or indexed operand (the back end stops by name); the ND-100 and the
host.

## B35 - ND-500: one global name defined twice in our text, and nd500-as crashes writing that message (EXS05/QR01 part CLOSED 2026-12-20; the nd500-as crash part OPEN, found 2026-12-19)

Gap list row 32 (docs/measurements/cross-compiler-gaps-2026-12-17.md). Two probes compile, but our ND-500 text
defines one global label twice, and nd500-as stops with status 139 (segmentation fault) and no message:

- `tests/oracle/dcl/EXS05`: three modules in one file, `lib` and `lib2` both `EXPORT shared`. Our one text file
  has `.globl SHARED` / `SHARED:` twice. Real PLANC-500 G writes one object with three module groups (BEG ... END
  each), both defining SHARED; the real ND Linker B01 says `*** WARNING - Redefinition of SHARED = 1000002314B
  ignored.` and keeps the first.
- `tests/oracle/dcl/QR01`: two `PROGRAM`s in one module (`main`, `main2`). Our text has `.globl planc_start` /
  `planc_start:` twice. G writes two MSA groups (listing lines 5 and 8, at #PCLC 0B and 23B). The real linker
  keeps the first: ND Linker B01 says `*** WARNING - Redefinition of Main Start
  Address = 1000000027B ignored.` (oracle run link log). EXS05 prints 5, the first SHARED.

Cause in our chain: one nd500-as object (a.out) holds one definition per global name, and our start address is
the one global `planc_start` (src/ndtools/ndlink/aorder.h). Neither a second definition of an exported name nor a
second main start address can be said in it. Needs a decision on how to carry them (one object per module, or a
new marker that ndlink reads); the real linker then keeps the first of each, with the warning.

**EXS05/QR01 part CLOSED 2026-12-20** (owner decision: one object per module). The ND-500 back end writes one
assembly text per module (`src/planc/be-nd500/emit.h`, `ND500_OBJECT_SEPARATOR`; `planc -o OUT.s` writes `OUT.s`,
`OUT.2.s` ..., `src/planc/be-nd500/objpath.h`), each assembled into its own object and given to ndlink in module
order (`tests/common/nd500objs.h`, planc-run, the gates): ndlink keeps the first SHARED with B01's warning. A
further PROGRAM of one module is `planc_start_K` (K = 2, 3 ...), which ndlink takes as one more MSA
(`aout_is_start_symbol`, src/ndtools/ndlink/aorder.c); ndlink now prints B01's own text for a second MSA,
`*** WARNING - Redefinition of Main Start Address = 1000000027B ignored.` (measured again 2026-12-20 on QR01: the
number is the address the ignored MSA would have had, #PCLC 23B plus the 4 bytes the program starts at). Both
probes are on tests/bytes/MATCH and tests/ndlink/whole/LIST (real domains made with the pinned clock). Unit tests
be_nd500.one_object_per_module and ndlink "MSA: the message about a second one", each seen failing first; ndlink
aout "start symbols". Learnings from the Unix linkers: docs/ndlink-design.md section 11.

Cause of the crash, in nd500-as (pcc-nd500, `src/nd500-as`; not changed here): `set_symbol` (symtab.c line 170)
calls `yyerror("%s redefined", sym->name)`. `yyerror` (errors.c, line 30 on) is an old-style definition with its
arguments `a1 ... a5` of type int, and passes them to `sprintf(err_start, s, a1, ...)` at line 49. On a 64-bit
host the pointer `sym->name` is cut to 32 bits, and `%s` reads from the cut address: SIGSEGV in strlen (gdb
backtrace on the installed `nd500-as`, all three probes the same). Any assembler message with a `%s` argument
from a pointer goes the same way. The input that reaches it: any label defined twice, e.g.
`SHARED:` written a second time. (The two probes no longer reach it: each module is its own object, see above.
The crash itself stays open, separate work in toolchain/nd500/pcc-nd500.)

## B36 - ND-100: the debugger-view test planc_dap_views_DA3_100 fails now and then with "no initialize" (OPEN, found 2026-12-20)

Probe `tests/oracle100/DA3.PLNC` run on nd100x by planc-run with the debugger attached (`tests/nd100debug/planc_dap_views_test.js`, fixed port 4793 from `ND100_DEBUG_TEST_PORT`, src/planc/run/CMakeLists.txt). The test prints "attach now", then the
debugger gets no answer to its first request (initialize) and the one check fails. Measured 2026-12-20 in
one build, with the same nd100x binary each time: the program-run tool as committed failed once and passed
once; with the one-object-per-module change (ND-500 path only) it failed inside a full gate run and passed
when run alone. So it is not tied to that change. What makes the first request go unanswered was not found;
the wait between "attach now" and the request, how nd100x opens its debugger port, and whether another program held port 4793 at that moment, are not measured yet.
Not hidden: the test stays in the gate set and fails when it fails.

## B37 - Windows: the unit test crashes now and then inside the jump back from a back-end limit (FIXED 2026-12-20, found 2026-12-20)

Seen on GitHub CI, windows-x64 job, ctest `unit` (planc_unit_tests): `***Exception: SegFault` on runs 50610510282
(9d46bc6dc), 50635101651 (42fc5525e), 50643226312 (9f0c181f1) and 50645084264 (1d0751a83); the runs between them
passed with the same test code. The last lines before the crash are the six `nd500 back end: ...` limit
messages, the last one `an operand text is longer than its buffer (source line 6)`.

Measured 2026-12-20 on a local MinGW build (w64devkit gcc 16.2.0, Release -O3, the CI configure line):

- The case is `be_nd500.long_name_is_a_limit` alone: `planc_unit_tests long_name` crashed 20 times in 200 runs
  (`be_nd500.limits`, which takes the same jump back from five other limits, 0 in 60). Exit code 0xC0000005.
- gdb backtrace at the crash: ntdll `RtlVirtualUnwind2` <- `RtlUnwindEx` <- `RtlUnwind` <- msvcrt `_setjmpex`
  (the longjmp) <- `limit_hit` (src/planc/be-nd500/emit.c) <- `operand_fits` <- `var_name`/`sym_text` <-
  `store_same_place`/`val_store` <- ... <- `nd500_emit`. The faulting read is at 0x6000c0, above the top of
  the main thread's stack: the unwinder walked past `nd500_emit` (the frame the jump should stop at) and
  off the stack.
- MinGW-w64's `<setjmp.h>` on x64 with SEH makes `setjmp` = `_setjmp(buf, __builtin_frame_address(0))`, so
  `longjmp` unwinds every frame through ntdll. Built with `__USE_MINGW_SETJMP_NON_SEH` (setjmp with a NULL
  frame: a plain jump, no unwinding) the same case crashed 0 times in 200.
- Ruled out: hot/cold splitting (`-fno-reorder-blocks-and-partition`: still 18 in 200); a missing .pdata
  entry (every return address in the chain has one; `nd500_emit` has frame register rbp, offset 0, and
  passes rbp to `_setjmp`, so the frame numbers agree on paper); a write past a buffer in the chain (ASan
  and valgrind on Linux clean for this case; `var_name` and `sym_text` write with bounded snprintf).
- CAUSE, measured 2026-12-20: the unwind description GCC writes for `nd500_emit` is wrong (a fault of
  GCC 16.2.0, not of our C code). GCC's own assembly (`gcc -S`, CI flags) for the prologue is
  `push %rbp; mov %rsp,%rbp; .seh_setframe %rbp, 0; push` x7`; sub $1704,%rsp; movaps %xmm6,-80(%rbp);
  .seh_savexmm %xmm6, 1680`. The 1680 (0x690) is counted from rsp after the allocation, where xmm6 really
  is (rbp - 0x6e0 + 0x690 = rbp - 0x50). Windows' unwinder counts it from the frame register (rbp - 0),
  so it reads xmm6 from rbp + 0x690. In every run, failing or passing, the stack is at the same address:
  `limit_way_back` holds frame 0x5ffa30, which is `nd500_emit`'s rbp, so the frame numbers do agree and the
  unwinder would stop there. The fault is at 0x6000c0 = 0x5ffa30 + 0x690, in ntdll's code for this
  save (`movzwl` of the offset, `shl $4`, add the frame base), while it unwinds `nd500_emit` itself - it
  does not walk past it. 0x6000c0 is above the top of the main thread's stack; on some runs another
  allocation lies there, on others nothing does. Measured at the `limit_hit` breakpoint in 40 runs under
  gdb: 0x6000c0 readable 29 times, all 29 passed; not readable 11 times, all 11 crashed. When it is
  readable the unwinder reads a wrong xmm6 and goes on; the longjmp then sets xmm6 from the jmp_buf, so
  nothing shows.
- In the whole planc_unit_tests.exe only `nd500_emit` has both a frame register and a saved XMM register
  in its unwind data (objdump -x). It has a frame register because MinGW's `setjmp` passes
  `__builtin_frame_address(0)`, its frame is larger than the 240 bytes a frame offset can name, so GCC sets
  rbp right after `push %rbp`, and -O3 uses xmm6 in it. Not measured: whether other GCC versions do the
  same; why `be_nd500.limits` (0 in 60) does not reach an unreadable address (GUESS, NOT VALIDATED: its
  stack is deeper, so rbp + 0x690 stays inside the stack).

Two fixes were possible: set `__USE_MINGW_SETJMP_NON_SEH` before `<setjmp.h>` (a plain jump, no unwind), or
end a limit without longjmp. FIX CHOSEN (owner, 2026-12-20: "make it work like the PLANC-500 compiler"): no
jump out at all. PLANC-500 G reports an error with its line and goes on, then prints a summary with the count
(tests/oracle/be BE25.diag: five `*** ERROR` lines, `19 LINES COMPILED.       5 DIAGNOSTICS.`). So a limit
of the ND-500 back end is now a compile error of the same kind: `limit_hit` (src/planc/be-nd500/emit.c, "A
LIMIT OF THE BACK END ITSELF IS A COMPILE ERROR") prints and counts the message and RETURNS; the compile goes
on with the next statement (one limit per statement is counted); `nd500_emit` then prints
`nd500 back end: N errors, no code written`, gives back every buffer and returns NULL; `planc --counts` gives
E = the number of limits. Each of the 81 call sites leaves its tables safe: a full table gives its last
entry again (temporaries, descriptor words, the pool of inner parts), a register of the right kind is given
out, a value a caller reads is set to the constant 0, a line that does not fit is not written, and a table
that spans statements (routines inside a routine, local subroutines, more than 64 CASE statements) stops the
rest of that routine. Out of memory stops the whole compile. A routine in which a limit was hit is not put
together (its text is thrown away). `setjmp.h`, `limit_way_back` and the static copies made for `longjmp`
are gone, so nothing reads GCC's wrong unwind entry any more; the GCC fault itself is still there.

Proof, measured 2026-12-20: new test `be_nd500.limits_go_on` (two limits, lines 7 and 9, both reported, count
2) failed on the old code (only line 7) and passes. MinGW w64devkit gcc 16.2.0, Release -O3, the CI configure
line: `planc_unit_tests long_name` 400 runs, 0 crashed (before: 20 in 200); `planc_unit_tests limit` 200 runs,
0 failed; full `planc_unit_tests` 294 of 294. The changed .c files compile clean with `-O3 -DNDEBUG -std=c99
-Wall -Wextra -Wpedantic -Werror`. WSL: Debug -Werror build clean; valgrind on `limit` and `long_name` no
error and no leak; ASan/UBSan full `planc_unit_tests` 294 of 294; Release full ctest 92 of 92. FIXED.

Found in the same hunt and fixed: `val_mon_call` (src/planc/be-nd500/regs.inc) wrote its operand list unset
for the bare name `monitor_call` (no number, no parameter): `call ndlib_MON_P,$0` followed by stack bytes,
which jumps.c refused; and `expect_program` in tests/unit/test_be_nd500.c passed a compile that gave no text,
so `be_nd500.monitor_call_value` passed with the refused program (it fails now without the fix). Also
`a5_operand_parse` (src/planc/fe/asm500.inc) left `letter` unset for a number or a name, read by the AREMB
test in `a5_word_form` (valgrind).

## B38 - nd500-as: two map-file tests fail (OPEN, found 2026-12-20)

`toolchain/nd500/pcc-nd500/tests/assembler/map_files/run_tests.sh` passes 6 of 8. The two failing checks are
"Map file still exists after assembly error" and "Map file format is invalid". They failed the same way before and
after the fix for the redefined-symbol crash (errors.c), so that fix did not cause them. Cause not measured yet.
These scripts are run by hand: `make test` runs only `tests/tools`, so nothing gates on them.

## B39 - Oracle gates: two real-compiler runs at once stop with "cannot write ... .xat" (FIXED in ndmonlib 60587b3, pins pending; found 2026-12-22)

**What fails.** `moncall_nd500` failed on M71, M72 and M76 ("did not compile, link and run
under nd500x") in a full ctest with the gate settings. Run one at a time, all 18 probes compile,
link and run and are equal; with three copies of the test at once, one copy fails on M72 and
another on M71. M76's error text was not seen again; that it is the same cause is a GUESS.

**Error text, measured:**
- M72: `[STOP] MON halt: OpenFile (50B): .../SYSTEM/LINKER-B01.INIT: cannot write .../SYSTEM/LINKER-B01.INIT.xat`
- M71: the linker stopped on `.../SYSTEM/PLANC-LIB.NRF: cannot write .../SYSTEM/PLANC-LIB.NRF.xat`,
  wrote an empty domain, and the run then stopped with `Invalid instruction 0x00 at PC=0x00000000`.

**Cause, read in the code.**
1. `tools/oracle/planc500-oracle.sh` gives every run a private root, but its `SYSTEM` links to
   the one shared `SYSTEM` folder (near line 118).
2. ndmonlib rewrites a file's side file (`.xat`) on every open: it adds to the open count and
   stamps the date (`file_dates_opened`, `src/support/mon_file_table.c`).
3. The rewrite goes through a temporary file whose name never changes, `<file>.xat.tmp`, which
   is then renamed into place (`set_item` / `save_json`, `src/support/mon_xat.c`). Two processes
   opening the same file at once take each other's temporary file, and one open stops.

`tools/run-gates.sh` runs three tests at once (`ctest -j3`), and several of them share that
`SYSTEM` folder (moncall_nd500, e2e_nd500, realnrf_nd500, planc_run_500). That is also a
likely cause of the earlier "realnrf_nd500 fails only in the parallel run" seen 2026-12-22; GUESS,
not measured.

**Not caused by** our compiler or today's commits: this test runs only the real PLANC-500 G
and the real ND Linker inside nd500x.

**Where the fix belongs.** In ndmonlib (its own repository, then the references in nd500x,
nd100x and sintranx): a temporary name of its own per writer, or a lock. Not worked around
here.

**Fixed in ndmonlib 60587b3 (2026-12-23), pins in nd500x and nd100x pending.** Besides the shared
temporary name, the open count was read and written back in separate steps, so two processes
could also lose an open. SINTRAN III lets several processes have one file open (manual
ND-860228.2 EN, 412B: "A file may be connected to several processes simultaneously") and counts
each open. The fix holds one lock per folder over every whole read-change-write of a side file
(`mon_xat_lock`/`mon_xat_unlock`, `src/support/mon_xat.c`: flock on the folder, a named mutex on
Windows), taken in `set_item` and around `file_dates_sync` and `file_dates_opened`. Unit test
`file_info` "two programs open one file at once": two processes, 300 opens each; before the change
2 checks failed (opens refused, count short), after it 0. ndmonlib CI green on 60587b3 (Tests,
YAML copies equal, MON book, Documentation site). To close: the oracle gates with ctest -j3 once
nd100x and nd500x carry 60587b3.

## B40 - ND-500: RETURN before the end of an INLINE body is refused (CLOSED 2026-12-22, found 2026-12-22)

**What fails.** `tests/oracle/be/IL14` (an INLINE routine with `IF t > 9 THEN 9 RETURN ENDIF`
before its last `t + 1 RETURN`) compiles, links and runs on PLANC-500 G (output `7 9 9`). Ours
refuses it by name: "RETURN in an INLINE body other than as its last statement" (`inl_body_refusal`,
`src/planc/fe/lower.c`). IL14 has its .diag/.out and its G object in `tests/bytes/golden`; it is on
no byte list, and its domain file is not kept, until this is built.

**G's rule, measured (IL14 listing).** Every RETURN of the body puts its value into W1 and jumps
to the end of the inline code: the early one `W1 := 11B; GO 6B` (call 1) and `W1 := 11B; GO 10B`
(call 2), the last one `W1 + 1B; GO 2B` and `W2 + 1B; W1 := W2; GO 2B`. The jump goes to the
instruction behind the last GO, where the statement uses W1.

**What is missing in our code.** The value of an inline body on the ND-500 is ONE expression
(`inl_state.value`, IRX `inline_go`), worked out where the statement that uses it is written, after
all the body's statements. An early RETURN needs a value in W1 at a jump inside the body and a
label at the end of the body that every RETURN jumps to, with W1 known to hold the value there.
The IR has no form for "a value that is in W1 at a label" for an expression, so this needs a new
IR shape (or a statement form of the inline value), not a change to the existing one.

**Closed 2026-12-22.** Built as a general rule (RETURN BEFORE THE END OF AN INLINE BODY,
`lower_inline_early_return` in `src/planc/fe/lower.c`; `val_inline_return_stmt` and the
`inline_end` part of `eval_node` in `src/planc/be-nd500/regs.inc`). New IR form, described in
`docs/ir.md` section 4: the statement `IRS_INLINE_RETURN` (value into W1, GO to the end label)
and `ir_expr.inline_end` (the end label, defined behind the GO 2B of the last RETURN, W1 holding
the value). Measured on PLANC-500 G with new probes: IL16 (two early RETURNs), IL17 (in a THEN
with ELSE, of an expression), IL18 (in a FOR), IL19 (no out-value, invoked in a routine), IL20
(the value used inside an expression), IL21 (as IL19 but invoked in the main program: kept in
MANIFEST only, because of the error exit of an OUTPUT in an INLINE body in the main program,
the same open difference as IL03). Two register rules came with it, both read on G: the value
an early RETURN jumps with is used up, its register keeps its stamp (IL17: W2 is the next
register behind the ELSE); a label marked slot 1 whose code in front ends in a GO tells the
label behind it nothing, and that label gets what the first one has (IL14 call 1: W1 still
holds t behind the ENDIF). IL14, IL16 to IL20 equal G byte for byte (tests/bytes/MATCH), their
domain files from the real linker with the clock pinned (tests/ndlink/whole). The ND-100 still
refuses it by name (PLANC-100 F not measured); the host refuses it by name
(`ir_unit.inline_return`).

## B41 - planc_run_100 and planc_run_terminal_100 fail: the nd100x shell stops at 120B, and the SINTRAN fallback of planc100-oracle.sh stops on OUTROOT (FIXED: cause 1 by ndmonlib d3720ca, cause 2 2026-12-22; found 2026-12-22)

**What fails.** `planc_run_100` (HELLO, N100A) and `planc_run_terminal_100` (LIVE1 with --input 21):
"planc-run ended with 6". They fail in the full ctest and again when run alone. Exit 6 is
`planc_run.c`: "the program did not run to its end on the ND-100" (status 1 from the oracle script).

**Measured 2026-12-22 (HELLO by hand, `planc-run --on 100`).** Two causes, one after the other:

1. Outside this repository: the nd100x the gate settings name (`~/repos/nd100x/build/bin/nd100x`,
   built 2026-12-22 17:59; nd100x commit d9bcd24 17:56 moved ndmonlib to 8381046, "the page-table
   switch for the host, 120B after MON 33B stops by name") now stops in `--shell` while PLANC-100
   compiles HELLO: "[STOP] WriteToFile (120B) from an ND-100 program on its alternative page table"
   (`planc100-oracle.sh --batch`, shell-fallback.tsv). So the item falls back to the SINTRAN lane.
   The SINTRAN lane itself is right: compile, load, run ok, output "HELLO, WORLD".
2. In this repository: `tools/oracle/planc100-oracle.sh` line 345 reads `$OUTROOT`, which is set
   only in the --batch form. In the single form (the one planc-run uses) a fallback ends the script
   with "OUTROOT: unbound variable" (set -u) before the status is written, so planc-run sees status
   1. The line is unchanged since 2026-12-14; it was only reached now because of cause 1.

**Not the cause:** the RETURN BEFORE THE END OF AN INLINE BODY work of the same day (B40). It changes
nothing for the ND-100 but the text of one refusal, and HELLO has no INLINE routine.

**Cause 2 FIXED 2026-12-22.** `planc100-oracle.sh` reads OUTROOT only in the --batch form now; the
single form writes shell-fallback.tsv beside its own output. Fresh Release build: `planc_run_100` and
`planc_run_terminal_100` pass (they run through the SINTRAN lane).

**Cause 1 FIXED** by ndmonlib d3720ca (2026-12-22: 120B and 117B from an ND-100 program after MON
33B read the list, its words and the buffer behind page table 2, as lane 2 did; probe LBWA,
UE-INSTALL-C01; test in ndmonlib `test/integration/test_mon_handlers.c`), carried by nd100x 2f396e9
(ndmonlib f9d6099). Measured 2026-12-23 with `~/repos/nd100x/build/bin/nd100x`:
`planc100-oracle.sh tests/oracle100/HELLO.PLNC` printed "shell lane: 1 items in 3.1 s, 0 to
SINTRAN", compile, load and run ok. Fresh Release build, `ctest -R` with `</dev/null`:
`planc_run_100` passed (7 s), `planc_run_terminal_100` passed (64 s, 5 checks). Which lane LIVE1
ran on was not read (its work folder went with the build folder). `planc_run_terminal_100` failed
once in 1.7 s in the first run, while another full ND-100 gate run was going in this tree; its
message was not read, so the cause is not known.

## B42 - ND-100 inline assembly: the forms of round 2026-12-23, and four still refused (OPEN, found 2026-12-23)

Part of A1. Of the `$*` probes in `tests/oracle100` that the real PLANC-100 F compiles with 0
DIAGNOSTICS, 16 were refused by ours before this round (AXS6, IE08, IE09, IE10, IM138, IN26, IN30,
IO24, IQ138, IR01, IX01 to IX04, IZ23, JA25). 23 new probes measured the rules (AXT1 to AXTN, real
PLANC-100 F under nd100x, `tools/oracle/run-probes100.sh`). Built in `src/planc/fe/asm100.inc`,
`src/planc/fe/lower.c` (lower_asm_statement) and `src/planc/be-nd100/emit100_asm.inc`; 33 probes are
now the real object (`e2e_nd100` object list; unit case `be_nd100.asm_round_1223`):

| Form | Real word | Probes |
|---|---|---|
| a scalar of the module of another type (INTEGER1, INTEGER2, INTEGER4, BOOLEAN, REAL) | as for an INTEGER: the word of the list with its address (`LDD ln`, `LDF re` to the first word; flags as usual) | IE08, IE09, AXTC |
| a CONSTANT k behind LDA, ADD, k in -128 to 127 | SAA k, AAA k (as an ordinary statement loads it) | IE10, AXT5, AXTD, AXTF, AXTJ |
| LDA k outside that range; STA k | the word without I to a word of the list holding k | AXT7, AXTE, AXTG, AXTK |
| a CONSTANT behind SAA, SAT, AAA ... | its value, as a number | IE10, AXT6 |
| I or ,X with a local or a parameter | added to the word of its place in the frame (`LDA l,X` 046606B, `LDA I l` 045606B); ,B and `*` change nothing | IX01 to IX04, AXT1 |
| JPL behind a data-element of the module | shares the word of the list with the other uses (not a word of its own as a call) | JA25, IZ23, IR01 |
| JAP .. JXN behind a data-element | the word with I ORed in (JAP n = JAZ I n = 131000B + distance), to the same word of the list | IR01 |
| I or ,X with the name behind a jump; ,B behind a number | ILL. INSTRUCTION/EXPRESSION | AXTL, AXTM, IR02 |
| `*` between two numbers (no blanks) | added, as a blank: `SAA 2*3` 170405B, `SAA 1*2*3` 170406B, `LDA 2*4` LDA * 6; `LDA 2*n` is LDA n | IN26, AXT2 to AXT4, AXTN |
| a negative number, alone, behind a word that adds | added (`WAIT -1` 150777B, `IOF -201` 150200B); behind a shift `-n` is `SHR n` (`SHA -5` 154573B) | AXS6, AXT8, AXT9, AXTA, AXTB, AXTH, AXTI |

Not measured and refused by name: ADD k or another word with k outside -128..127, a constant with
flags, a negative number beside other operands or above 201B, a jump behind a local.

**Still OPEN, refused by name (the real programs do not load, or the rule is not understood):**
- IM138 `RETURN`, IQ138 `RETURN 5`: the real compiler writes a REF RETURN word in place of the
  instruction; the load fails on the undefined RETURN. Which unknown words become outside names
  (others are ILL. REFERENCE(S), IA22) is not known.
- IN30 `SAA 5,`: the real word is 125020B, JMP I to a word holding REF "," - the load fails on ",".
- IO24 `LDA main`: the real word is JMP I to the word holding the address of main (LR 470), the
  instruction name is not kept. **BUILT 2026-12-24** with AU03 (`LDA dbl`), AU04 (`STA main`), AU10 (`ADD
  dbl`), AU08 (with a call of dbl: one word for both), AU11 (two lines, one word) and AU09 (`JPL dbl` is JPL I,
  a call): src/planc/fe/asm100.inc a1_mem (format 103), lower.c lower_asm_statement, emit100_asm.inc
  (`asm_call`: the word is a call word, emit100_regs.inc ref_kind and the list). On the object list of
  e2e_nd100; real-compiler-faults.md. Another word, or I, X, B, `*` or a number with the routine: refused.

**Measured 2026-12-24 for the rest, not built** (tests/oracle100 AU01, AU02, AU05 to AU07, AU12 to AU16, real
objects in tests/nd100-golden): a PLANC word alone as the instruction is a word of its own with REF of that
word - `RETURN` (IM138, AU07), `RETURN 5` (IQ138, AU15: the 5 is dropped), `THEN` (AU12), `ENDIF` (AU13); behind
LDA it is JMP I to a word with that REF (`LDA RETURN`, AU14); a "," behind a number makes the same JMP I with
REF "," (`SAA 5,` IN30, `LDA 5,` AU16; `SAA 5,6` is ILL. REFERENCE(S), AU02). A name the compiler does not know
is ILL. REFERENCE(S) (`FOO`, `JMP FOO`: AU01, AU05); `LDA n,` is ILL. INSTRUCTION/EXPRESSION (AU06). Not built:
the IR has no field for the name of such a word (an IRS_ASM carries a data-element or a finished word), and a
REF "," cannot be written by nd100-as. IM138, IQ138, IN30 stay refused by name.

## B43 - ND-100: FOR over an enumeration IN REVERSE is not PLANC-100 F's loop (FIXED 2026-12-23)

- **What:** PLANC-100 F ends a round of `FOR d IN REVERSE mon:sun` with `LDA I d ; AAA -1 ; STA I d ; SKP DA MLST ;
  JMP top` (tests/oracle100 SU05, listing 561-565; docs/real-compiler-faults.md 1.10a). Ours writes the INTEGER loop
  (`LDX I d ; COPY SX DA ; AAA -1 ; STA I d ; SAT 0 ; SKP DX EQL ST ; JMP`), so SU05 differs.
- **Why not built:** the front end's enumeration loop (for_end_in_place) ends with a relation ">= 0" without sign,
  and the back end writes that relation as F writes it for a BYTE (`JAN`, tests/oracle100 PKN3). A rule that wrote
  SKP DA MLST for every such relation was tried and broke PKN3 (gates 2026-12-23). The IR has no mark that tells the
  end of an enumeration loop from a relation the source wrote; adding one is the fix.
- **Built:** counting up to a constant limit (SU05 513-520, 536-543) is F's loop (lower.c for_choose_mode).
- **Evidence:** tests/oracle100 SU05 with its real object tests/nd100-golden/SU05.BRF.
- **Fixed:** the IR relation that ends such a round carries a mark (ir.h `enum_loop_end`, set in lower.c
  for_end_in_place; for_choose_mode takes FOR_ENUM for IN REVERSE down to the first value), and the back end writes
  `SKP DA MLST ; JMP top` for it only (emit100.c cond_jump). SU05 differed before (6 words, 640 against 636) and is
  equal now; PKN3 keeps its JAN. SU05 is on the e2e_nd100 list (compiled and compared; F's loop never ends, so it is
  not run).

## B44 - ND-100: more than one module in a source file is refused (CLOSED 2026-12-23, found 2026-12-23)

- **What:** ours refused "more than one module in a source file" (emit100.c check_unit); PLANC-100 F compiles
  T1401, T1402, T1405, T1406, T1407 into ONE BRF file with one BEG..END unit per module, the first module first.
- **Measured on F (2026-12-23, tools/oracle/planc100-oracle.sh, brfdump):** T1401.BRF is BEG .. END of module
  COUNTER, straight behind it BEG .. END of module USER, then one EOF; no EOF between the units. The same shape for
  T1405, T1406, T1407 (two modules each). F's units hold AFR groups (T1401: `AFR 1,5` behind BUMP, `AFR 2,23`
  behind RESET) and the second starts with `AFL 455`.
- **What AFR and AFL are (ND-60.066.04 ND Relocating Loader, NDInsight Reference-Manuals):** line 1311, "the loader
  is able to fix words which have already been loaded ... 6 (AFR) ... The second P-group contains an address, and
  the first P-group has contents which will be added to the address"; the table at lines 1336 and 1339:
  `AFR  W1+(W2+(PB))->(W2+(PB))`, `AFL  W1+(CLC)->(CLC), fill zeros`. So F, working in one pass, loads a 0 and adds
  the number later where we load the finished word, and moves over zero words where we load zero words: the loader
  makes the same words of both. brf.h (brf_load_image) already loads them so, and e2e_nd100 compares objects by
  that image, never by groups (head comment of e2e_nd100.c, step 2).
- **Word 3 of BUMP (000000 in F's, 000001 in ours):** not a difference. It is the word at unit word 5 (counted from
  1, brf-decoded.md section 5), F's LNF loads 000000 there and `AFR 1,5` adds 1, so the loaded word is 000001, the
  same as ours. RESET's word 3 is the same with `AFR 2,23` (000002). brf-decoded.md calls such a word in HELLO
  "the number of frame words" (`AFR 0,476`); that BUMP's word is that number too is a GUESS, NOT VALIDATED (not needed:
  the loaded words are equal).
- **Built:** the ND-100 back end writes one text per module joined with ND100_OBJECT_SEPARATOR (emit100.h, the rule
  of the ND-500 back end); the driver cuts it into OUT.s, OUT.2.s ... (objpath.h); `aout2brf A.o B.o -o X.BRF`
  writes one unit per object and one EOF (aout2brf_units in aout2brf.h); brf_unit_at (brf.h) finds unit k;
  e2e_nd100 assembles every text and compares unit k with F's unit k (same_units). Unit tests
  be_nd100.two_modules (seen failing first, on the refusal) and the brf test "several objects become one BRF file".
- **Result:** T1401, T1405, T1406, T1407 equal F, object and program file, and print the same (e2e_nd100 list).
  T1402 stops at D15 (a record stored into a record), its own entry.
- **Left, refused by name:** planc-run `--on 100` refuses a source of several modules (each unit would need its
  own load address and source map); aout2brf `-S` takes one object only. tests/tutorial/nd100-gate.sh assembles the
  first text only; no program of tests/tutorial/ND100 has more than one module.

## F7 - ndlink for the ND-100 (`ndlink --prog`): what is refused (OPEN, found 2026-12-24)

`src/ndtools/ndlink/prog.c` links BRF objects and BRF libraries into a `:PROG` file. The measured rules and the
evidence are in `docs/measurements/ndlink-prog-nd100-2026-12-24.md`. Four parts are not done; each is refused by name
or explained:

- **F7a - groups not built.** A loaded unit with any group but BEG, LONGF, LIBR, ENTR, MAIN, LF, LR, LNF, AFL, AFR,
  SRL, REF, END is refused with the group's name: the COMMON groups (LC, ASF, ADS, INC ...), the other fix-ups (AFF,
  ARF, ARR, SFL), the two-bank groups (PMO, DMO, LRP, LRD) and the rest. Two-bank programs (TB1, TB3 to TB6) stop
  here at DMO; their file layout (bank 2 at 20000H, the data-bank copy at 40000H) is not written. A LIBR group in a
  file loaded outside library mode is refused too: what BRF-LINKER does with it was not measured.
- **F7b - undefined names.** The real BRF-LINKER writes the `:PROG` and says `Undefined entries`; what the REF words
  of an undefined name then hold was not measured, so ndlink writes no file and names them.
- **F7c - no MAIN.** No start address was measured for a program without one: refused.
- **F7d - the bytes behind the last word: EXPLAINED 2026-12-24, nothing left to build.** The real file is
  `512 + 2 * (last + 1)` bytes rounded up to 2048. Measured on the real BRF-LINKER C01 (SINTRAN lane of
  `planc100-oracle.sh`, one session): HELLO.BRF linked as A1, then A2, then N100A, then A3. A1 and A2 are equal in
  every byte and have zero behind the last word; A3 equals A1 up to the last word, and its 1364 non-zero bytes behind
  it equal N100A.PROG byte for byte at the same offsets. So those bytes are the previous program of the session, left
  in the linker's memory; the first link of a session has zero. ndlink makes one program per run and writes zero;
  `ndlink_prog_tutorial` compares every byte up to the last word and checks that the rest is zero. The golden files
  were made many to a session, which is why 1209 of 1441 have non-zero tails (HELLO's 445 bytes are shared by 12
  goldens made on other days).
- **Not measured:** whether BRF-LINKER goes through a library more than once (ndlink goes once, front to back;
  PLANC-1BANK-F00 is ordered so that both give the same result for every program here).

## B45 - 025-S3IRPIT on the real MAC: 4 diagnostics our mac does not give; one empty line in the KILL list (CLOSED 2026-12-25, found 2026-12-25)

- **Seen:** the 025-S3IRPIT text with `K:="0"` takes the real NPL-1896D with 0 errors. Then the real MAC (FMAC-1408D)
  prints RANGE EXCEEDED at 037352, 041245 and 075162 and TABLE FULL / LOCAL at 146504, and writes no word from
  146504 on: 39,232 of 52,224 words are equal to the carved .bin. Our mac assembles the same text with 0 diagnostics
  and all words equal (docs/measurements/real-npl-mac-on-segment-2026-12-25.md, second run).
- **Also:** the real NPL writes an empty line before `)KILL RET` when that UNDEF name is not the first of the
  SUBR's KILL list (text line 15940). Our npl does not. GU01..GU08 have the UNDEF name first only.
- **Next:** for each address, probe the line on the real MAC (`MIN I 165,X` at 075162; the lines at 037352 and
  041245); measure where the local symbol table fills (number of names since the last )KILL); probe an UNDEF label
  that comes later in the hash order of the KILL list. Copy the real MAC into src/mac, or change the reverser's text
  as a general rule.
- **Measured and copied (2026-12-25, docs/real-compiler-faults.md, tests/mac/range, 58 probes on the real MAC):**
  RANGE EXCEEDED is a displacement outside -200..177. With I and with I ,X a number is an address made P-relative,
  so `LDX I 30,X` at 037352 is refused. The table holds 3584 names; a definition and a )MCDEF each take a place, a
  )KILL gives one back, and the 3585th ends the assembly. src/mac does the same now (mac_rel8_word, mac_local_take).
- **The texts:** disk-reverse.py writes `I *+n,X` and, when a text fills the table, `*)KILL` lines for the outside
  names after their last use (the real NPL passes them on, NK01 NK02). **Still open:** with the new src/mac, most
  committed segment texts of every version print TABLE FULL in our own check until they are made again. The ones
  copied in and the ones not yet made are listed on docs/measurements/real-npl-mac-on-segment-2026-12-25.md. The
  empty line before an UNDEF `)KILL` (above) is not looked at yet.
- **Measured 2026-12-25, fourth run:** the committed L07 102-S3SXMFI text (data only) through the real NPL-1896D (0
  errors) and the real MAC: `TABLE FULL / LOCAL` at 063456, 1 diagnostic, BRF byte-equal to our mac -B. The table
  rule is right; the texts must free names. Two tool rules and one mac fix:
  - disk-reverse.py `fit_name_table` (one helper for `whole_line_addresses` and `whole_segment`): when the RBUS kills
    are not enough, `kill_after_last_use(top=True)` kills every outside name whose last line is outside every SUBR,
    eight to a `*)KILL` line, after the line where the eighth had its last use (probe NK03: the real NPL passes the
    line between two declarations, the real MAC gives 0 diagnostics and the same BRF as ours; NK04, NK05).
  - src/mac `cmd_kill`: a `)KILL` of a permanent symbol leaves it with its value (tests/mac/range PK01..PK05: after
    `)KILL DA`, `BSKP ONE 70 DA` is 175275 on the real MAC; ours gave 175270). L07 resident, measured: it declares
    `INTEGER DA:=124000`; with the table fitting but DA killed, our mac wrote 4 wrong words (RAND SX DA 144470 for
    144475), every later proof step of disk-reverse.py was refused and the names went (`ER192:=206`); with the mac
    fix the names stay. Before that, the proof compiles of a text that still filled the table failed the same way.
    L07 022 (ESCER, `D7575=D7574`) and K05 resident (`D6655:=4007`) keep their names after both changes; which of the
    two caused each was not measured apart. M06 resident (`S512: A=:D7112`) is not made again yet.
- **Regeneration part CLOSED (2026-12-25, fifth run, fresh Release build, final tools):** L07 077, 102, 112, 116,
  117, 120, 122; K05 010, 020, 022 and the M06 resident made again; each passes all five checks (all words equal, 0
  npl errors, 0 mac diagnostics with -o and -B, every routine proved, line check 0) and differs from HEAD only in
  `I *+n,X` lines, `*)KILL` lines and reason-code numbers; copied in. The other 123 folders (all three versions,
  residents, RT-loaders) made again: every one passes the five checks and every .npl is equal to the working tree.
  The 55 untouched folders' .json differed only by the new count line "names killed ...: 0"; those .json were copied
  in. Details on the page, section "B45 fifth run".
- **Empty line part CLOSED (2026-12-25, probes UK01..UK12 on the real NPL-1896D):** the empty line comes only when
  the line before the UNDEF name is a full line of 8 names (CRARR in 025 has D12 D17 D21 CARRA D22 D31 L1 L4 before
  RET); after 1 to 7 names there is none. Copied into src/npl (stmt.inc flush_kill, one helper kill_line_end);
  docs/real-compiler-faults.md. Checks on the page, section "B45: the empty line in the KILL list".

## B46 - mac: the -o image file of a text that fills all 65,536 words reads as empty (CLOSED 2026-12-27, found 2026-12-26)

What: for the 9 segment texts that fill a whole 64K-word segment, `mac -o` writes an image file whose header
counts the words in 16 bits, so 65,536 words are written as a count of 0 and the file reads back as empty. The
words themselves are right: `mac -L` lists every one, and they equal the carved segment.

Found while checking the 134 segment texts after the literal-cell change (commit d40bae538). Cause: the word
count field of our image header is 16 bits wide. Not fixed; the image header format is ours, so the fix is a
wider count and a reader that accepts it.

Fixed 2026-12-27. The image file is our own format (src/mac/src/mac.h), not an ND one. The header is now
"MACIM2" with a 4-byte word count; both readers, mac_read_image in src/mac/src/mac_bpun.c and read_macimg in
tools/npl/kernel-match.py (that reader went in with commit 667fa124f), read MACIM2 and the first form "MACIMG"
(2-byte count), and refuse a count over 65,536 or a short file. Tests: test_full_image in src/mac/tests/test_mac.c
(a 65,536-word round trip and an old-form file; 3 checks failed before the fix) and a case in
tools/npl/test_kernel_match.py. All 134 segment texts give an -o image equal to the carved words; the 9 full ones
read back 65,536 of 65,536 words.

## B47 - npl: grew without end on a command after ; in text skipped by a false @LIB (CLOSED 2026-12-27, found 2026-12-27)

What: the input `@LIB OLD` (false) then `;@CR;` - also `A;@DEC;`, `;@MAC`, or the file ending there - made our
npl read the file again and again until it ran out of memory. Found on ND's unit U15 (MP-P2-2) once the `@` that
closes its `@MAC` block was put back (ND's listings never print that `@`).

Cause: the lexer's branch for a command right after a `;` (src/npl/compiler/npl.c) did not record where the next
line starts. Inside a false `@LIB` such a command is thrown away by lose_command, which reads the source again
from that place - 0, the start of the file - so it met the same `@LIB` and command again, forever.

Fixed 2026-12-27: one helper lex_command used by both command branches always records the place; lex_command_mode
holds the @DEC/@OCT/@ICR/@CR switch once. Probes tests/npl/probes LE01..LE05, equal to the real NPL-1896D (the
lost command does nothing; `A:=1;@ELIB` ends the skip; the file ending in the skip gives END OF FILE and no MAC
text). Four of them ran out of memory before the fix.

## B48 - mac: a library mark is a statement, not a line (CLOSED 2026-12-27, found 2026-12-27)

What: the real MAC (FMAC-1408D) ends a `"EXPR` mark condition at the first `;` and assembles the rest of the line
under the new condition: `"8N500; 60 ;"` assembles 60 when 8N500 is a mark, and the line's last `"` closes the
block. A `"` after another statement on a line also opens or closes a block, also inside a block that is off.
Our mac read the whole rest of the line as the condition and skipped every other line inside a block that was off.
In ND's U31 (PH-P2-RESTART) this lost SETPTABL's code (L07 033272-033370).

Fixed 2026-12-27 in src/mac/src/mac_stmt.c: mark_stmt handles one mark statement; line_statements, the one line
splitter, runs each statement (marks always, the rest only while the block is on). Probes tests/mac/mark MM01-MM09
with the real MAC's BRF and logs; test mac_brf_mark. MM04, MM05 and MM09 also show that `-NAME` (NOT) and `)KILL`
already worked as in the real MAC.

## B49 - mac: a macro parameter at a line end, and `*` inside an expression (CLOSED 2026-12-27, found 2026-12-27)

What, measured on the real FMAC-1408D (ND-100 oracle; tests/mac/macro XM06-XM08, XM11-XM15):
1. A macro parameter followed by the line end takes the line end with it (ND-60.096.01 section 4.2.9.2), so the next
   body line is the rest of the same line ("SAA $FLD" then "SWAP SB DX" with 3 gives the one word SAA 3SWAP SB DX,
   XM08). A line still open when the body ends is dropped and writes no word (XM06, XM12, XM14); it does not run into
   the next call's body (XM13). Ours dropped only a following blank and kept the line end.
2. `*` is the location-counter symbol (section 3.2.1.3), not a multiply: 5*10 is 5 + * + 10, and 5* is 5 + * (XM07,
   XM11). Ours read "5*10" as one undefined name; "5 * 10" also reported "undefined instruction: 5".
Found by the probes for the rebuilt L07 build-file macros (docs/measurements/nd-source-build-macros-2026-12-27).
Fixed 2026-12-27: macro_expand with macro_param_value and macro_expand_line (src/mac/src/mac_macro.c); the `*` term
split in eval_expr and one shared mac_is_number (src/mac/src/mac_expr.c, also used by mac_stmt.c). Before the fix
mac_brf_tests gave 3 of 9 pairs different; test mac_brf_macro now 14 pairs, 0 different. Not measured: -5*10, and a
parameter followed by , or ;.

## B50 - U30 (PH-P2-OPPSTART): L07 assembled text under both `*"-8BACS` and `*"8BACS` (OPEN, found 2026-12-27)

What: ND's listing of U30 has code after four `*"-8BACS` lines and after one `*"8BACS` line, and every one of those
regions wrote words in L07 (the listing address and the L07 value of every label PL019..PL034 differ by the same
066; the image holds the `*"8BACS` code at 050304). No line of U30 names 8BACS except those five mark lines, so
nothing in the unit's text makes it a mark at 050216 and not a mark at 052140. The real MAC's rules (tests/mac/mark
MM04: `-` is NOT; a name is a mark only after its first reference) do not give both from this text.
Our build takes 8BACS from the marks file (`^8BACS`), so the `-8BACS` regions are skipped and about 190 words in
U30 differ. Not solved: what in ND's build made both regions assemble. A per-region switch would copy L07's result,
not find the cause, and was not written. Evidence: docs/measurements/nd-source-all-units-2026-12-26.md, section on
the marks file against the listing (2026-12-27).

## B51 - mac: no word for a statement that holds only labels (CLOSED 2026-12-27, found 2026-12-27)

What: ND's U06 has `PIOOUTINT,` alone on its line before `JMP FINI`. The real MAC (FMAC-1408D) writes a word 000000
there; our mac wrote none, so every later word moved up one. The rule, measured on the ND-100 oracle lane
(tests/mac/label XL01-XL13): when a statement holds only labels, they are defined at the location counter and one
word 000000 is put there. Blanks, a `%` comment, a blank line after it, standing before or after a `;`, a name
already defined (ALREADY DEFINED), standing before a mark or before )FILL (the word comes ahead of the pool) all
still put the word; inside a false region nothing is put. Before the fix 10 of the first 10 probes differed.

Fixed 2026-12-27: assemble_after_label() in src/mac/src/mac_stmt.c, used by both label paths. Test: ctest
mac_brf_label (12 pairs).

## B52 - mac: two labels on one line, and ALREADY DEFINED not counted (OPEN, found 2026-12-27)

What, measured on the real MAC (tests/mac/label): (a) `A5, B5,` (XL05): the real MAC gives ILL. EXPRESSION twice and
ends its object file with control byte 022; ours takes both labels. XL05 is left out of the mac_brf_label list.
(b) ALREADY DEFINED (XL12): the real MAC counts it as one diagnostic; ours adds it to st->warnings, which no
diagnostic count reads. XL12 is checked on the object file only.

## B53 - mac: )FILL after a ; was an undefined name, and a literal out of reach wrapped silently (CLOSED 2026-12-27, found 2026-12-27)

What, measured on the real MAC FMAC-1408D (tests/mac/literal LP10-LP20): (a) ND's U15 line
`X:=GOTAB(T); *2BANK; JMP ,X; )FILL`: the real MAC dumps the literal pool at a )FILL after a ; and goes on
with the line; ours read )FILL there as an undefined name, wrote one word 000000 and no pool, so the cells
went to the next )FILL 147 words on. (b) A reference that cannot reach its cell: the real MAC prints RANGE
EXCEEDED, keeps the instruction's first form with no fix-up record, and writes one extra load word holding
the location counter without moving the counter; ours wrapped the distance (*-109) with no error.
Not measured: one cell with references both in and out of reach.

Fixed 2026-12-27: )FILL as a statement after ; in src/mac/src/mac_stmt.c; literal_ref_reaches in
src/mac/src/mac_cmd.c used by the fix-up and the patch loop, the RANGE EXCEEDED error and the uncounted word
(brf_uncounted_word in mac_brf.c). Test: ctest mac_brf_literal, 20 pairs (LP10, LP11, LP14 failed before).

## B54 - mac: a @ shift whose count ends the expression was not made (CLOSED 2026-12-28, found 2026-12-28)

What, measured on the real FMAC-1408D (ND-100 oracle; tests/mac/macro XM23): @ shifts the value so far left by
the octal count after it, also when nothing follows the count: 1@4 = 000020, 1 @4 = 000020, 3@1+1@16 = 140000,
177777@1 = 177776. Ours made the shift only when another term followed, so it wrote 000001, 000001, 000007, 177777.
Checked at the same time, not a defect: a macro body line whose last parameter has nothing after it joins the next
body line, and a line still open at the end of the body is dropped, as B49 says; so a macro whose every body line
ends that way writes no word and no diagnostic on the real MAC too (XM19-XM22, XM24).

Fixed 2026-12-28: eval_expr makes the shift at the @ itself (src/mac/src/mac_expr.c). Test: ctest mac_brf_macro,
23 pairs (XM23 differed before). Not measured: a shift count that is a name, or a count over 17.

B54 reopened 2026-12-28 and closed again: the fix above read no signed count, so `*-1@-12+1@12/` (IP-P2-SEGADM)
gave "undefined symbol in location set" and U13 fell from 2573/2770 to 3/23. Fixed in src/mac/src/mac_expr.c: a
minus count is a logical right shift, a plus count a left shift, counts are octal (real FMAC-1408D: tests/mac/macro
XM25, XM26; tests/mac/origin MO18). The rest of U13's loss was tools/npl/kernel-match.py shift_location_sets, which
let every `*` location set move with the group; a shift lands on the same boundary at every distance, so a `*EXPR/`
with `@` is now written `*-D<EXPR>+D/` (MO18 confirms the form). All 45 units: 71,662 of 77,376; U13 2752/2968.

B52 CLOSED 2026-12-28. Measured on the real MAC FMAC-1408D (tests/mac/label XL05, XL12, XL14-XL20): (a) a second
label after the first on one line ("A5, B5,", "A7,B7, SAA 3", three labels) is ILL. EXPRESSION, one diagnostic for
the line; the first label is defined, the second and later ones are not; the line's word is a failed word and the
BRF ends there. (b) ALREADY DEFINED is one diagnostic each time (three definitions: 2), and the label takes the NEW
location (XL19). Ours took every label, counted ALREADY DEFINED in a counter no count reads, and kept the first
location. Not measured: what the rest of a two-label line assembles to (the real BRF stops); ours puts one word and
skips the rest. Fixed in src/mac/src/mac_stmt.c (label_comma, one helper for both checks). Test: ctest
mac_brf_label, 20 pairs; mac_unit_tests 863.
