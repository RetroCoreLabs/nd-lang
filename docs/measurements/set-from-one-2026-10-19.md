# A set whose range starts at 1, and the predeclared words that are used again (BUGS.md A3, A6), 2026-10-19

Both compilers: PLANC-500 G on nd500x (`tools/oracle/run-probes.sh`) and PLANC-100 F on nd100x
(`tools/oracle/run-probes100.sh`). The real results are kept next to the probes (`.diag`, `.out`);
for the ND-500 the real object and listing are in `tests/bytes/golden`, the real domain in
`tests/ndlink/order`.

## 1. A set whose range starts at 1 (A3)

Probes `tests/oracle/dcl/SL01` to `SL12` (and `tests/oracle100-fe/SL01` to `SL12`). Types
`INTEGER RANGE (1:20) SET`, `(1:32)` and `(1:31)`; one statement form in each probe, because an
earlier probe with several forms at once made PLANC-500 G stop with a trap. None of the twelve
made it stop; none gave a message on either compiler.

| Probe | Statement | PLANC-500 G output |
|---|---|---|
| SL01 | `NOT a =: b`, `a` is `(1, 20)` | members 0, 2-19 and 21: all 32 bits turned |
| SL02 | `ABS a` | 32 |
| SL03 | `OR`, `AND`, `XOR` with `(3, 5, 20)` | 1 3 5 20 / 20 / 1 3 5 |
| SL04 | `s120 (3, 5) =: b` | 3 5 |
| SL05 | `7 INSERT b`, `1 INSERT b`, `20 REMOVE a` | a = 1; b = 1 7 |
| SL06 | `=`, `><`, `<=`, `<`, `>`, `>=` | as for any set |
| SL07 | `NOT e =: g` with `(1:31)` | 0 to 31, all 32 bits |
| SL08 | `NOT d =: f` with `(1:32)`, 8 bytes | 0 to 33 |
| SL09 | `s120 (0, 21) =: b` | 0 21 (no message) |
| SL10 | `s120 (2:6) =: b` | 2 3 4 5 6 |
| SL11 | `ABS d` for `(1:32)` | 64 |
| SL12 | `5 IN s120 (1:5)`, `0 IN s120 (1, 2)` | 5 (the value 0 is not in it) |

PLANC-100 F gives the same messages and the same output for all of them except SL07, where it
printed 32 as well (the loop goes to 32): not looked into, the F code for a set is not built.

The same programs with the range from 0 (`SM01`, `SM07`, `SM08`): the listing and the object are
equal to the ones of SL01, SL07, SL08 except the start value of `a` (`10000004000B` against
`20000004000B`). So the real compiler lays out and works a set from 1 exactly as a set from 0.

Built (`set_shape` in `src/fe/lower.c`): a range from 0 or from 1 gives the same room and the
same code. `NOT` of a set of numbers that fits in one word is `W INV` alone, with no mask (SL01,
SL07; for an enumeration the mask of CP 9.2 stays). The ND-500 object of SL01-SL07 and SL09-SL12
and of SM01, SM07 is the real one, byte for byte, and so is the domain file (`tests/bytes/MATCH`,
`tests/ndlink/order`, `e2e_nd500`).

Open: SL08 and SM08 (`NOT` of an 8-byte set stored into another). The real frame has 8 bytes more
before the temporaries (`b.0x1C`, ours `b.0x14`); it is the same for the range from 0, so it is not
about the range. In `tests/bytes/OPEN`. Not looked into further.

## 2. INISTACK declared again (A6)

Probes `tests/oracle/dcl/STI01` to `STI15` (G and F). `INTEGER : inistack, n` gives the warning
IDENTIFIER ALREADY SPECIFIED/DECLARED "INISTACK" and then `INISTACK stack` is still the statement
(STI01, STI06), a store into it is ILLEGAL OPERAND FOR STORE OPERATOR "INISTACK" (STI02, STI14),
and every other use gives what it gives when the word is not declared (STI03 against STI07, STI04
against STI09, STI05 against STI08, STI11 against STI13). So INISTACK keeps its meaning, as the 13
words of `predeclared-names-redeclared-2026-10-18.md`: 14 words. G and F agree on all fifteen.

## 3. The words used in a way a statement cannot hold (A6)

Probes `STJ01` to `STJ33` (`w =: n`), `STK01` to `STK33` (`w + 1 =: n`), `STL01` to `STL33`
(`w(n) =: n`) for the 33 predeclared words (not declared), `STM01` to `STM12` (what follows
`INISTACK`), `STN01` to `STN05` (`NEW`), `STP01` to `STP10` (a text in an index list). G and F give
the same messages for every one of the 99 + 27 probes except the `*ELSTR` warning (G only).

Built (`src/fe/parse.c`) and equal to the real messages:
- `INSERT`, `APPEND`, `REMOVE`, `CONVERT`, `FORCE` as the first word of a statement: ILLEGAL
  SYNTAX with the word, one message, in all three forms. `OR`, `AND`, `XOR`, `IN`, `SHIFT`, `MOD` are
  read as an operand there (ILLEGAL SYNTAX "=:" or ILLEGAL DATA TYPE "+").
- `MONITOR_CALL` with no bracket after it: no message (STH12, STJ29, STK29, STL29).
- `new =: n`: ILLEGAL SYNTAX "=:" and the warning EXPRESSION DOES NOT STORE A VALUE. `new + 1 =: n`:
  the error alone. `new(m) =: n`, `new(5) =: n`: ILLEGAL SYNTAX with the word and then ILLEGAL DATA
  TYPE with the TARGET of the store (STN01 names N, STN02 names M).
- `INISTACK n`, `INISTACK (n)`, `inistack(n) =: n`: INVALID ARRAY FOR INISTACK INVOCATION with the
  name, for a global data-element too. `INISTACK +`, `INISTACK -1`: the sign is named and the rest
  of the statement is dropped.
- `INISTACK` as a statement after another statement of the body: MISPLACED STATEMENT "INISTACK"
  (STI12, STI15); two in a row are taken (INI08).
- A store into a standard word that has more than ten letters is named cut to ten: "BIT_POSITI" (STF05).
- G only: a text among the values of the index list of a name that is no array adds the warning
  ILLEGAL DATA TYPE "*ELSTR" before the error (STP01-STP10, STD07, STD11).

Not built, probes kept with the real result and out of the MANIFEST (BUGS.md A6):
- the cascades of `INISTACK` with no array: `INISTACK =: n`, `INISTACK 5`, `INISTACK` alone give four
  messages (EXPECTS "(" ..., ILLEGAL SYNTAX, EXPECTS ")" ..., INVALID ARRAY ... "INISTACK"); ours gives
  the first error of them (STI03, STI07, STJ16, STM02, STM06); `INISTACK (n + 1)`, `INISTACK (stack, n)`,
  `INISTACK stack, stack`, `INISTACK stack(0)` (STM04, STM05, STM07, STM09); `inistack` as a value
  inside brackets (STI11, STI13: ILLEGAL SYNTAX "INISTACK", ours ILLEGAL SYNTAX ")").
- `or(n) =: n`, `xor(n)`, `and(n)`, `in(n)`, `shift(n)`, `mod(n)`: real ILLEGAL DATA TYPE with the word
  (STL01-STL03, STL05, STL09, STL11); `dispose(n)`, `close(n)`, `blocksize(n)`: ILLEGAL DATA TYPE with
  the word (STL24, STL28, STL32); `bit_position(n)`, `open(n)`: INVALID PARAMETER LIST (STL19, STL27).
  Ours says nothing for these. These are the checks of the arguments of the predeclared routines.
- `2 mod 3 =: n` with MOD declared (STD06): real EXPECTS "(" ILLEGAL SYNTAX "" and INVALID PARAMETER
  LIST "MOD"; ours gives two warnings. The rule is not derivable from this one probe.
- Why these 14 words keep their meaning and the others do not is still not known.

Numbers after this step: `planc_unit_tests` 202 of 202; message texts PLANC-500 G 1174 probes
word for word, PLANC-100 F 443; `bytes_nd500` 463 probes, 457 equal to the real
object, 6 open; `domains_nd500` 466 domains equal, 0 failed.
