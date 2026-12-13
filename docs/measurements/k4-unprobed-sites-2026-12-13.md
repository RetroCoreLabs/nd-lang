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
and in both MANIFESTs. Three are measured but ours differs, so they are in no MANIFEST:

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
of a data-element holds was not read). K4P398 is in no MANIFEST: ours cannot name a string type yet and
says so. Not measured: the order of SET MEMBER OVERLAP warnings of the values before a refused one.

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
operand kinds. K4P403 is in no MANIFEST: ours gives EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX ":".
