# PLAN K4 item (4): the four sites that were not probed (2026-12-13)

The four operation-code read sites of PLANC-500 G that `operation-codes-planc500g-2026-12-13.md` listed as
"not probed", each probed on PLANC-500 G (nd500x, `tools/oracle/run-probes.sh`) and PLANC-100 F (nd100x shell
lane, `tools/oracle/run-probes100.sh`), traced on G with `TRACEF` where the message depends on the path, and
read against `nd500/planc-500-g00.asm`. Not checked on a real ND-500 or ND-100.

## 08006861: MOD in a declaration

The declaration reader `080063D4`, after the name or after the ")" of its bounds (`08006816` -> `08006848`),
reads the next word (`0800BF1A`); a kind 4 symbol with operation code 08 (MOD, entry `080152F2`) goes to
`0800686A`: the value is read by `0800D669`, then when the record flag `08008E44` is 0 the WARNING ILLEGAL
SYNTAX "MOD" (descriptor `08009AD4`, warning printer `080050C9`, `08006886`-`08006893`). Traced on K4P388:
one hit each of `08006861`, `0800686A`, `0800D669`, `08006886`, `08006893`. An error inside the value leaves
the declaration through `080063DC` before the entry is defined: the name is never declared, gives no message
where it is used, and NOT PREVIOUSLY DECLARED "<name>" at the ENDMODULE.

| probe | source line | G and F (the same) |
|---|---|---|
| K4P384 | `INTEGER ARRAY : c(0:2) MOD 4` | 3 W ILLEGAL SYNTAX "MOD" |
| K4P385 | the same inside a record | no message |
| K4P386 | `INTEGER ARRAY : c(0:2) MOD` (line end) | 3 E ILLEGAL SYNTAX "END OF STATEMENT"; 8 W NOT PREVIOUSLY DECLARED "C" |
| K4P387 | `INTEGER ARRAY : c(0:2) + 4` | 3 E MISPLACED STATEMENT "+"; 3 E ILLEGAL DATA TYPE "+" |
| K4P388 | `INTEGER : a MOD 4` | 3 W ILLEGAL SYNTAX "MOD" |
| K4P389 | `INTEGER ARRAY : c(0:2) MOD 4, d(0:1)` | 3 W ILLEGAL SYNTAX "MOD" |
| K4P390 | K4P384 inside the main program | 4/MAIN W ILLEGAL SYNTAX "MOD" |
| K4P391 | K4P384 with a later error | the warning, then the later messages |
| K4P392 | `MOD 2+2` | 3 W ILLEGAL SYNTAX "MOD" |

Built: `declare_finish` in `src/planc/fe/parse.c`.

The first probes of this round put MOD behind ":=" (the site is not there): K4P379, K4P382, K4P383 are equal
and in both MANIFESTs. Three were measured with ours different (K4P378 and K4P381 are built in the second round below; K4P380
is still different):

| probe | source line | G and F (the same) | ours |
|---|---|---|---|
| K4P378 | `INTEGER : a := MOD 3` | 3 E ILLEGAL DATA TYPE "MOD" | refused in the lowering (start value) |
| K4P380 | `INTEGER ARRAY : c(0:2) := MOD 1, 2, 3` | 3 E ILLEGAL SYNTAX "MOD"; 3 E MISPLACED STATEMENT "MOD"; 3 E ILLEGAL DATA TYPE "MOD" | 3 W IDENTIFIER ALREADY SPECIFIED/DECLARED "" |
| K4P381 | `INTEGER : a := MOD 3` in a record | 4 E INITIAL VALUE ILLEGAL HERE "A"; 4 W - IN RECORD SPECIFICATION | no message |

## 0800ABAD: ":" in the IN routine

`0800ABAD` is the test for code 2FH that leads to the ":" checks `0800ABB2`-`0800ABF3`, already built and
probed (`k4-g-routines-2026-12-13.md`, K4P297, K4P298, K4P301, K4P306, K4P307): nothing new behind it.

## 0800D186: the INCASE member walk 0800D12E

The INCASE reader (`0800D2A2`-`0800D32B`) reads each value (`0800E416`), checks its type (`0800D2D8`-`0800D30B`:
a class other than 4 or 7, or a class other than the selector's, is ILLEGAL DATA TYPE named by the type,
descriptor `0800A40C`), then walks it with `0800D12E`: a class 1 node with code "," walks both sides
(`0800D166`, `0800D178`); with code ":" it takes the word +18 of both ends and sets the members from one to
the other (`0800D190`-`0800D1B6`, the bit setter `0800D0EB`); with any other code ILLEGAL SYNTAX named by the
node's entry (`0800D1BE`, descriptor `0800A3F4`); a class 0 leaf of kind 2 (a constant) sets its bit
(`0800D1F4`), any other leaf is ILLEGAL SYNTAX named by its entry (`0800D1FF`, descriptor `0800A400`).

| probe | INCASE | G | F | traced on G |
|---|---|---|---|---|
| K4P393 | `x` | 8/MAIN E ILLEGAL SYNTAX "X" | the same, then 8 REQUIRE ELSE | `0800D1FF` |
| K4P394 | `1 + x` | 8/MAIN E ILLEGAL SYNTAX "+" | the same, then 8 REQUIRE ELSE | `0800D1BE` |
| K4P395 | `1 + 2` | no message | 7 REQUIRE ELSE | `0800D1F4` |
| K4P396 | `1, x` | 8/MAIN E ILLEGAL SYNTAX "X" | the same, then 7 REQUIRE ELSE (the 1 is in the set) | |
| K4P397 | `1 : x` | no message | 8 REQUIRE ELSE (no member set) | `0800D190`, not `0800D1AF` |
| K4P398 | `'A'` | 8/MAIN E ILLEGAL DATA TYPE "*ELSTR" | the same, then 8 REQUIRE ELSE | `0800D30B`, not `0800D12E` |
| K4P399 | `1.0` | 8/MAIN E ILLEGAL DATA TYPE "REAL" | the same, then 8 REQUIRE ELSE | |
| K4P400 | `TRUE` | 8/MAIN E ILLEGAL DATA TYPE "BOOLEAN" | the same, then 8 REQUIRE ELSE | |

(Selector `INTEGER RANGE (0:7) : r`.) Built: `check_incase` in `src/planc/fe/types.inc` and its caller
`parse_case_arms`. Refused by name: a ":" end that is not known at compile time (K4P397; what the word +18
of a data-element holds was not read). K4P398: ours names a text's type "*ELSTR" since the second round below; in both MANIFESTs. Not measured: the order of SET MEMBER OVERLAP warnings of the values before a refused one.

## 08010629: NEW of an array type

`0800EF74` is the NEW reader (frontend-map row 4A). When the type from `080108B5` is of class 9 (`0800F01A`),
"(" is asked for (`0800C67E`), one expression is read and `080105EF` (called at `0800F056`) wants a ":" node
(class 1, code 2FH at `08010629`), both ends through the index check `0800FEC8`; anything else is ILLEGAL
SYNTAX named by the node's entry (`08010665`-`08010675`, descriptor `0800A9BC`). The other caller
(`0800F27E`, an array part `s(1:3)`) calls it only for a ":" node (K4P401, K4P402: no message).

| probe | statement | G and F (the same) | traced on G |
|---|---|---|---|
| K4P404 | `NEW INTEGER ARRAY (1:5) =: ap` | no message | `08010633` |
| K4P405 | `NEW INTEGER ARRAY (5) =: ap` | 7/MAIN E ILLEGAL SYNTAX "" | `08010665` |
| K4P406 | `NEW INTEGER ARRAY (n) =: ap` | 7/MAIN E ILLEGAL SYNTAX "N" | `08010665` |
| K4P407 | `NEW INTEGER ARRAY (n + 1) =: ap` | 7/MAIN E ILLEGAL SYNTAX "+" | `08010665` |
| K4P403 | `s(1)(1:3) =: t` (BYTES) | 8/MAIN E INCONSISTENT DIMENSIONS | `0800F27E` |

Built: `new_index_set_check` in `src/planc/fe/parse.c`. Refused by name: more than one index set, other
operand kinds. K4P403: built in the second round below; in both MANIFESTs.

## Second round (2026-12-13): the five left, with new probes K4P408-K4P424

Probed on PLANC-500 G (nd500x) and PLANC-100 F (nd100x shell lane); every probe below gives the same
messages on both. Read against `nd500/planc-500-g00.asm`; not traced.

### An array part behind a value that is no one-dimension array (`080105EF`)

"(" behind any operand goes to `0800F20C`: the list is read by `0800E416`; one ":" node (class 1, code 2FH,
`0800F255`-`0800F26A`) is an array part and goes to `080105EF` (called at `0800F27E`), anything else to the
index routine `08010075`. `080105EF` counts the index sets it reads (b.30, from 1) and compares the count with
word +28 of the operand's type (`08010714`-`08010719`); when they differ: INCONSISTENT DIMENSIONS with no name
(descriptor `0800A9C8`, w1 = 0, `0801071D`), then the expression catcher.

| probe | statement | G and F | ours |
|---|---|---|---|
| K4P403 | `s(1)(1:3) =: t` (BYTES element) | 8/MAIN E INCONSISTENT DIMENSIONS | equal |
| K4P408 | `ia(1)(1:3) =: ib` (INTEGER element) | 9/MAIN E INCONSISTENT DIMENSIONS | equal |
| K4P409 | `n(1:3) =: ib` (INTEGER) | 9/MAIN E INCONSISTENT DIMENSIONS | equal |
| K4P410 | `m(1:2) =: ib` (INTEGER ARRAY ARRAY, two dimensions) | 9/MAIN E INCONSISTENT DIMENSIONS | equal |
| K4P411 | `ia(1:3)(1:2) =: ib` | no message | refused in the lowering (no MANIFEST) |
| K4P412 | `s(1:3)(1:2) =: t` | no message | refused in the lowering (no MANIFEST) |
| K4P413 | `m(1:2,1:2) =: ib` | 9/MAIN E ILLEGAL DATA TYPE "IB" | equal |

Built: `part_of_no_array` and the check at the end of `postfix_index` in `src/planc/fe/parse.c`. Refused by
name: a part behind a value of a class other than INTEGER or BYTE, an index list behind an indexed element
that is no array.

### A text in a message: "*ELSTR"

PLANC-500 G names the type of a text "*ELSTR", an entry of its own table of predeclared types (the strings
`*ELZER`, `*ELONE`, `*ELART`, `*ELSTR` stand together in the domain file). K4P398 (`INCASE 'A'`) and the
STP probes ('A', 'I4') give it. Built: `type_name` in `src/planc/fe/types.inc`.

### An infix word with nothing on its left

| probe | source line | G and F | ours |
|---|---|---|---|
| K4P378 | `INTEGER : a := MOD 3` | 3 E ILLEGAL DATA TYPE "MOD" | equal |
| K4P414 | `MOD 3 =: n` | 6/MAIN E ILLEGAL DATA TYPE "MOD" | equal |
| K4P415 | `INTEGER : a := OR 3` | 4 E ILLEGAL DATA TYPE "OR" | equal |
| K4P416 | `INTEGER : a := SHIFT 3` | 4 E ILLEGAL DATA TYPE "SHIFT" | equal |
| K4P417 | `INTEGER : a := MOD` | 4 E ILLEGAL SYNTAX "END OF STATEMENT" | equal |
| K4P418 | `INTEGER : a := 1 + MOD 3` | 4 E ILLEGAL DATA TYPE "MOD" | equal |
| K4P420 | `INTEGER : a := MOD (3)` | 4 E ILLEGAL DATA TYPE "MOD" | equal |

The named message is the one of the version selection `0800A1BA` when no version fits and the entry's +9
bit 0 is set (`0800A731`); that this is the site for these probes was not traced. Built: the standard
routine case of `parse_symbol_operand` (a number or "(" behind the word). Not measured: a name behind it.

Measured, ours still different (no MANIFEST): MOD inside the start-value list of an array.

| probe | source line | G and F | ours |
|---|---|---|---|
| K4P380 | `INTEGER ARRAY : c(0:2) := MOD 1, 2, 3` | 3 E ILLEGAL SYNTAX "MOD"; 3 E MISPLACED STATEMENT "MOD"; 3 E ILLEGAL DATA TYPE "MOD" | other messages |
| K4P419 | `INTEGER ARRAY : c(0:2) := 1, MOD 2, 3` | 4 E ILLEGAL SYNTAX ""; 4 E MISPLACED STATEMENT ""; 4 E ILLEGAL DATA TYPE "MOD" | other messages |
| K4P421 | `INTEGER ARRAY : c(0:2) := MOD 1` | 4 E ILLEGAL SYNTAX "MOD"; 4 E MISPLACED STATEMENT "MOD"; 4 E ILLEGAL DATA TYPE "MOD" | other messages |

The list reader `08008F46` (element by class through `08008D5B`, jump table `08009E68`) gives these three; which
of its calls gives each, and why the word is "" in K4P419, was not read.

Read and traced 2026-12-14 (nd500x instruction traces of K4P380 and K4P419 on G): `08008F46` reads one symbol
(`08008F67`; MOD is kind 4, "1" kind 2) and takes a list only for "(" (kind 30H, `08008F73`-`08008F76`). Any other
symbol is put back (`08008FC5`) and a string is asked for (`0800C67E` with kind 3CH, `08008FD2`): the first
message, ILLEGAL SYNTAX "<symbol>"; a number has no name, so "" in K4P419. `0800C67E` puts the symbol back
(`0800C732`) and no error goes up. The element class check (`0800B455` from `08008FE4`) passes INTEGER; the
symbol is taken as a string value (`0800900A`, its length word +20H is 0 in both traces, so the count check at
`080090AF` gives nothing and `080090B1` does not run); the reader returns (`08008D02`), the declaration puts the
symbol back (`08006D6C`) and it starts the next statement: MISPLACED STATEMENT "<symbol>" and the expression
statement's ILLEGAL DATA TYPE "MOD" (the infix word with nothing on its left, above). Built in `declare_init`
(parse.c) for G as F was already built: one level with bounds, plain INTEGER elements, outer level of a module;
`declare_finish` no longer reads ALIAS or the component MOD behind such a start value. K4P380, K4P419, K4P421
equal on G and F, in both MANIFESTs. Not measured on G: other element types, no bounds, inside a routine, the end
of the statement right after ":=".

K4P397 (`INCASE 1 : x`), traced on G 2026-12-14: at `0800D1A3` x's entry (a module-level INTEGER) gives +18H = 0;
the left end's word (`0800D198`, the constant 1; its value not printed in the trace) compares greater
(`0800D1A7`, the jump at `0800D1AA` taken), so `0800D1AF` sets no member. What the word +18H
of a data-element's entry holds (whether it is 0 for every variable) was not read; still refused by name.

### A start value inside a record (`08006202`)

The declaration reader at ":=" (code 38H, `08006B28`) asks `08006202` whether a start value may stand here;
while a record specification is open (`08008E44` set, `0800620A`) the answer is no: INITIAL VALUE ILLEGAL HERE
"<name>" (descriptor `08009B20`, `08006B8E`), with the warning "- IN RECORD SPECIFICATION", and the catcher
`080063DC` skips the rest of the statement.

| probe | component line | G and F | ours |
|---|---|---|---|
| K4P381 | `INTEGER : a := MOD 3` | 4 E INITIAL VALUE ILLEGAL HERE "A"; 4 W - IN RECORD SPECIFICATION | equal |
| K4P422 | `INTEGER : a := 3` | the same | equal |
| K4P423 | `INTEGER : a := 3, b` (then `v.b` used) | the same; 10/MAIN E ILLEGAL SYNTAX "B" | equal |
| K4P424 | `INTEGER : a := MOD 3, b` | the same two | equal |

Built: in the data-element declaration of `src/planc/fe/parse.c`, before `declare_start_value`.

The descriptor `08009B20` has this one reference, so a plain data-element of a routine (MS08, and K4P382
`INTEGER : a := MOD 3` in the main program: INITIAL VALUE ILLEGAL HERE "A" alone) takes the same path: ours
no longer reads the value there (it gave ILLEGAL DATA TYPE "MOD" too). Not measured: a name behind "," there.
