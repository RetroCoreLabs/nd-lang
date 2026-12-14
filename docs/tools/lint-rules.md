# planc --lint: what it reports, and what became of the rules of planc-lint.py

`planc --lint` runs the front end library on each file and prints every diagnostic, then runs
a small number of lint rules of its own on the token list and the symbols.

```
planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...
```

Output, by default in the modern form (docs/tools/message-codes.md): for each finding

```
file:line:column: error|warning[id]: modern text
 line | the source line
      | ^~~ under the place
help: how to fix it            (only where one is known)
```

with the knock-on messages left out. With `--messages nd`, one line per finding, every finding,
the real compiler's text:

```
file:line:column: error|warning: text [id]
```

| id | what it is |
|---|---|
| `C<nnn>` | a message with the text of the real compiler, printed exactly as the front end library gives it (`planc_diag.from_compiler` = 1). `nnn` is the `planc_diag_id` in `src/planc/fe/planc.h` |
| `F<nnnn>` | a message of the front end that the real compiler does not have (`planc_diag_id` from 1000 up) |
| `L<nnn>` | a lint rule of `src/planc/lint/lint.c`, listed in section 1. Always a warning |

Lines and columns are 1-based and count bytes. `--format json` prints one array for all
files; each entry has `file`, `line`, `column`, `endLine`, `endColumn` (the position just
after the last character), `severity`, `id`, `text`, `fromCompiler`; in the modern form
`text` is the modern text and there is one more field, `help` ("" when none is known).

`$INCLUDE` files are looked for in the folder of the source first, then in each `-I`
directory in the order given. The name after `$INCLUDE` becomes a host file name like this:
`:` becomes `.`, the default type is `.SYMB`, letters are made upper case. A leading
`(user)` is not dropped: it names a folder. With a user, `DIR/USER/FILE` is tried in every
directory first, then `DIR/FILE` in every one; without one, `DIR/FILE` in every directory,
then `DIR/SYSTEM/FILE`. So `(TCP-IP)slib:impt` is `TCP-IP/SLIB.IMPT`, else `SLIB.IMPT`,
and `screen` is `SCREEN.SYMB`, else `SYSTEM/SCREEN.SYMB` (`planc_include_find` in
`src/planc/fe/support.c`, the rules in `src/planc/fe/planc.h`).

Exit status: 0 no errors, 1 at least one error, 2 a file could not be read or the
arguments were wrong.

## 1. The lint rules

Only tokens and declarations of the file itself are looked at (`L005` and `L007` also compare the
files of one run); an included file is checked
when it is linted on its own.

| id | reports | from which old rule |
|---|---|---|
| `L001` | a comment holds one of the slang words `wedge`, `wedged`, `wedges`, `hosed`, `borked`, `clobbered`, `munged`. Every comment is looked at, also one after a statement (the old rule only saw lines that were nothing but a comment) | 7 |
| `L002` | `OUTPUT(dev, 'An', 'text')` or `'ALn'` where `n` is less than the length of the string: only the first `n` characters are printed | 15, 35 |
| `L003` | `OUTPUT(dev, 'ALn', 'text$')` where `n` is more than the length of the string and the string ends with `$`: the blanks that fill the field are printed after the new line, at the start of the next line | 22, 35 |
| `L004` | only with `--target 100`: two declarations of the file that are named in an `EXPORT` have the same linked name - the `ALIAS` text when there is one, else the name in upper case, either cut to 7 characters. Reported at the later name: `"<name>" is linked as "<LINKED>" on the ND-100, the same as "<first>" at line <n>: the BRF loader keeps the first and binds an import of this one to it`. An `ALIAS` is compared as written (small letters in an `ALIAS` not measured); names in two different files are `L005` | 6 |
| `L005` | only with `--target 100`: the same as `L004`, but the two names are in two different files of one `planc --lint` run. Reported at the name in the file given LATER on the command line: `"<name>" is linked as "<LINKED>" on the ND-100, the same as "<first>" in <file> line <n>: when the files are loaded in this order the BRF loader keeps the first and binds an import of this one to it`. These findings come after those of the last file. The linter does not see the order of the loader's commands; given in the other order, the finding moves to the other file | 53 |
| `L006` | an `IMPORT` whose type is not the type of the declaration another module of the same file exports under that name (the first such export: both loaders keep the first). Reported at the name in the `IMPORT`: `"<name>" is imported as "<import>" but exported as "<export>" at line <n>: neither the compiler nor the loader compares the two`. Both targets; the sizes are those of the target | 55 (inside one file) |
| `L007` | only with `--target 100`: the same as `L006`, but the export is in another file of one `planc --lint` run. The import is bound to the first export of its linked name (the name `L004` and `L005` use) over all files, in the order given on the command line. Reported at the name in the `IMPORT`: `"<name>" is imported as "<import>" but exported as "<export>" in <file> line <n>: neither the compiler nor the loader compares the two`. These findings come after those of `L005`. When the first export is in the import's own file the pair is `L006`'s | 55 (across files) |

**What L006 rests on.** `docs/measurements/export-names-2026-10-19.md` section 1: probes `EXS06`
(REAL against INTEGER), `EXS07` (an array against an INTEGER), `EXS14` (INTEGER2 against INTEGER),
`EXS15` (a routine with two parameters against one), on PLANC-500 G and PLANC-100 F with their
loaders. No compiler or loader says anything. The two types are compared as a key made by the front
end (`planc_symbol_type_key`, `src/planc/fe/symkey.c`, header `src/planc/fe/planc_symkey.h`): INTEGER and REAL
by their size on the target from the measured table in `src/planc/fe/layout.inc`, so `EXS14` is reported
for 500 (four bytes against two; G printed 0) and not for 100 (one word each; F printed 5, the right
value); INTEGER1 is a key of its own; BOOLEAN, BYTE; an array by its number of dimensions and its
element; a routine by its in-type, out-type and parameter types. NOT compared (silence, never a
report): INTEGER RANGE, records, sets, enumerations, pointers (a record or set that differs was not
measured), the bounds of an array, an `ALIAS`, and a pair in two different files (that is `L007`).
Unit tests `lint.rule_l006_import_differs_from_export` (the four probes at both targets, `EXS05`
with equal types, and the tutorial program `tests/tutorial/ch14/T1406.PLNC`) and
`lsp.import_differs_from_export_reaches_the_editor`.

**What L007 rests on.** The same measurement, section 5 (2026-12-12): `EXF03` (main module,
`IMPORT (REAL : shared)`) and `EXF04` (exports `INTEGER : shared := 5`) of `tests/oracle100-fe`,
each compiled on its own by PLANC-100 F and loaded in that order by BRF-LINKER C01. Both compiles
give 0 DIAGNOSTICS, the load gives no message, the program prints 25.6756 - as `EXS06` with both
modules in one file. The types are compared by the same key as `L006`, with the ND-100 sizes.
PLANC-500 G and its linker were not run on two files, so nothing is reported for 500. LIMIT: the
order is the command line's (as `L005`); when an earlier file exports the name and the import's
own file exports it too, both `L006` (against its own file) and `L007` (against the earlier file,
the one the loader keeps) can be reported at the same import. Unit test
`lint.rule_l007_import_differs_across_files_100` runs `planc --lint --target 100` on the pair in
both orders, on one file alone and with `--target 500`. The editor checks one file at a time, so
it does not show `L007`.

**What L004 rests on.** `docs/measurements/export-names-2026-10-19.md`: on PLANC-100 F with
BRF-LINKER C01 the compiler is silent, the loader says `Redefinition. First applies` and an
import of the second name gets the first one's variable (probes `EXS01`, `EXS02`, `EXS04`,
`EXS05`, `EXS11`, `EXS12`). PLANC-500 G has no such limit, so nothing is reported for 500.
Unit test `lint.rule_l004_export_names_100` lints `EXS01`, `EXS04` and `EXS05`.

**What L005 rests on.** The same measurement, section 4 (2026-12-11): the files `EXF01`
(main module, exports `abcdefg1`) and `EXF02` (exports `abcdefg2`) of `tests/oracle100-fe`,
each compiled on its own by PLANC-100 F and loaded in that order by BRF-LINKER C01. Both
compiles are silent, the loader says `Redefinition. First applies  ABCDEFG`, and the import
of `abcdefg2` prints 5, the value of `abcdefg1`. Unit test
`lint.rule_l005_export_names_across_files_100` runs `planc --lint --target 100` on the pair
in both orders, on one file alone and with `--target 500`.

**What L002 and L003 rest on.** Measured 2026-10-12 with the oracle harness
(`tools/oracle/planc500-oracle.sh`: the real PLANC-500 G, the real `PLANC-LIB`, run under
nd500x - an emulator, so this is the real library's code on an emulated machine). Each
`OUTPUT` below was followed by `OUTPUT(1,'A','|$')` to mark where it ended:

| statement | printed |
|---|---|
| `OUTPUT(1,'AL3','HELLO')` | `HEL **` |
| `OUTPUT(1,'AL8','HI')` | `HI` and six blanks |
| `OUTPUT(1,'AL6','AB$')` | `AB`, a new line, then three blanks |
| `OUTPUT(1,'A3','HELLO')` | `HEL` |
| `OUTPUT(1,'A8','HI')` | six blanks and `HI` |
| `OUTPUT(1,'AR6','AB$')` | nothing at all |

The last line is not understood, so no rule says anything about `'ARn'`. A field that is
wider than a string without `$` only fills with blanks, which is what a field is for, so
that is not reported (old rule 35 reported it).

**When L002 and L003 keep quiet.** `OUTPUT` is not a reserved word; a program may declare
its own. The token list does not say what a name is bound to, so the two rules only run
when every token `OUTPUT` in the source and its included files is a call at the start of a
statement (after a statement end, `THEN`, `ELSE` or `DO`, with `(` after it), and no
`$INCLUDE` file was missing. A source that uses `OUTPUT` in any other place gets neither
rule. That is silence, never a wrong report.

## 2. Every rule of planc-lint.py

The old linter is `SINTRAN/XMSG/tools/planc-lint.py` in the NDInsight repository. It has 56
rules; they are numbered here in the order they stand in that file.

Groups:

- **a** - the front end already reports it. The message in the table is what `planc --lint`
  printed for a small sample of the mistake on 2026-10-12.
- **b** - a lint rule here (section 1).
- **c** - not carried over. The reason is one of:
  - **compiler** - the old linter names a message of the real compiler for it. That is the
    front end's work, not a token check. For each of these a small sample was run through
    `planc --lint` on 2026-10-12 and the front end said nothing. The old linter's notes were
    made on an ND-100; what PLANC-500 says for these samples was not measured here.
  - **symbols** - it needs to know what a name is bound to, its type, or its uses in other
    files. The token list cannot say. See `needed-from-front-end.md`.
  - **project** - it is about one program's own helper routines or about the XMSG library,
    not about PLANC.
  - **other** - said in the row.

| # | old rule | group | what happens now |
|---|---|---|---|
| 1 | `ADDR(...) FORCE INTEGER4` or `REAL8` (an address is 16 bits on the ND-100; real compiler: warning `ILLEGAL DATA-ELEMENT TO BE CONVERTED`) | c compiler | front end silent on the sample |
| 2 | `IMPORT` or `EXPORT` after an ordinary declaration (real compiler: `MISPLACED STATEMENT "IMPORT"`) | c compiler | front end silent on the sample |
| 3 | `('literal', n` where `n` is not the length of the literal | c project | a guess about what a routine's second parameter means |
| 4 | a call whose last argument is a number larger than the `BYTES` array given first | c project | a guess about what a routine's last parameter means |
| 5 | a comparison passed where the parameter is `INTEGER` | c compiler | front end silent on the sample |
| 6 | two `EXPORT` names equal in their first 7 characters (the BRF limit on the ND-100) | b | `L004` (one file; across files is rule 53). MEASURED 2026-10-19 (`docs/measurements/export-names-2026-10-19.md`): true on PLANC-100 F only; the compiler is silent, the BRF loader says `Redefinition. First applies` and binds an import to the first name. PLANC-500 G has no such limit. Stays a lint rule for the ND-100 target; the name that is linked is the `ALIAS` when there is one (cut to 7), which `EXPORT` does not show |
| 7 | banned slang word in a comment | b | `L001` |
| 8 | `IMPORT (BYTES : name)` without bounds (real compiler: `ARRAY BOUNDS MISSING`) | c compiler | front end silent on the sample |
| 9 | `name := value` as a statement | a | `EXPRESSION DOES NOT STORE A VALUE` (warning) and `ILLEGAL SYNTAX ":="` |
| 10 | the operator `=<` | a | `EXPECTS "THEN" ILLEGAL SYNTAX "=<"` and `ILLEGAL SYNTAX "=<"` |
| 11 | square brackets | a | `EXPRESSION DOES NOT STORE A VALUE` (warning) and `ILLEGAL SYNTAX "["` |
| 12 | `RETURN value` (the value goes before `RETURN`) | a | only the warning `EXPRESSION DOES NOT STORE A VALUE`, at the value. The old linter says the real compiler gives the error `ILLEGAL DATA TYPE "RETURN"` |
| 13 | `ENDWHILE` | a | `ILLEGAL SYNTAX "ENDWHILE"` |
| 14 | `WHILE cond DO` as a loop header | c compiler | front end silent on the sample (`WHILE a < 3 DO` ... `ENDDO`) |
| 15 | `OUTPUT` text field narrower than its literal | b | `L002` |
| 16 | `CASE` on a name that is not `INTEGER RANGE` (real compiler: warning `OUT OF RANGE`) | c symbols | needs the type of the name; no sample was run |
| 17 | a routine called above its declaration | a | `ILLEGAL SYNTAX "<NAME>"` |
| 18 | a module-level variable used above its declaration | a | `ILLEGAL OPERAND FOR STORE OPERATOR "<NAME>"` when stored to, `ILLEGAL SYNTAX "<NAME>"` when read |
| 19 | a flag set in an `ON ROUTINEERROR` block and never tested | c symbols | needs every use of the name |
| 20 | declaring a name that an included library file already declares | a | `IDENTIFIER ALREADY SPECIFIED/DECLARED "<NAME>"` (warning). Checked with two declarations in one file, not through an include |
| 21 | two declared names equal in their first 10 characters | a | `IDENTIFIER ALREADY SPECIFIED/DECLARED "<first ten>"` (warning), for data names |
| 22 | `OUTPUT` text field wider than its literal: the fill comes after the new line | b | `L003` |
| 23 | `$EOF` in a source that holds a `MODULE` | c other | about the real compiler's command session under SINTRAN, not measured on PLANC-500; and the token list does not say whether the line is in a part skipped by `$IF` |
| 24 | `$INCLUDE` above `MODULE` | c other | the old rule's claim (the module cannot see what was included) is not marked as measured, and the manual gives declarations before the first module a scope of their own (RM 9608) |
| 25 | two routines (or a routine and the program) with one name | c compiler | front end silent on the sample |
| 26 | a name stored to and declared nowhere | a | `ILLEGAL OPERAND FOR STORE OPERATOR "<NAME>"` (the same as the real PLANC-500, probe `lex/LEX08`) |
| 27 | a bare name on a line of its own that is no routine | a | `ILLEGAL SYNTAX "<NAME>"` |
| 28 | XMSG: wrong number of arguments for an `xmp...` routine | c project | XMSG library |
| 29 | XMSG: a receive whose flags argument is a bit position | c project | XMSG library |
| 30 | XMSG: receives on two ports with the wait flag | c project | XMSG library |
| 31 | XMSG: testing a receive status with `> 0` or only `>< XMOK` | c project | XMSG library |
| 32 | XMSG: a polling loop that never mentions `XMXENRU` | c project | XMSG library |
| 33 | a quoted local file name inside a SINTRAN command string | c other | about SINTRAN commands inside a string, not about PLANC |
| 34 | a string literal stored into an element of a `BYTES` array (real compiler: `ILLEGAL DATA TYPE`) | c compiler | front end silent on the sample |
| 35 | `'ALn'` is not the length of the literal after it | b | the two cases with a measured effect are `L002` and `L003`; a wider field without `$` is not reported (section 1) |
| 36 | a constant named `k<Name>` that is declared and never used | c project | a naming habit of one program; in general it needs every use of a name |
| 37 | a name used in a routine that cannot see it | a | `ILLEGAL SYNTAX "<NAME>"` |
| 38 | two routine names equal in their first 10 characters | c compiler | front end silent on the sample (rule 21 is reported for data names only) |
| 39 | storing the result of a `ROUTINE VOID, VOID` (real compiler: `ILLEGAL DATA TYPE`) | c compiler | front end silent on the sample |
| 40 | a parameter with the name of a module-level name that has an initial value | c compiler | front end silent on the sample |
| 41 | a number beside a literal in a call of one of six named helper routines | c project | the helpers of one program |
| 42 | `IMPORT` after the first routine (real compiler: `MISPLACED STATEMENT "IMPORT"`) | c compiler | front end silent on the sample |
| 43 | one name imported twice (real compiler: `ILLEGAL PREDECLARATION`) | c compiler | front end silent on the sample |
| 44 | a block closed by the wrong keyword, never opened, or never closed | a | `MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON` |
| 45 | a local declared with an initial value (real compiler: `INITIAL VALUE ILLEGAL HERE`) | c compiler | front end silent on the sample |
| 46 | a routine header with more parameter names than types | c compiler | front end silent on the sample |
| 47 | a call with the wrong number of arguments, or a literal of the wrong type | c compiler | front end silent on the samples |
| 48 | two routine names that become one after ten characters (the same as 38, written twice in the old file) | c compiler | as 38 |
| 49 | a source line longer than 108 characters (real compiler: `LINE IS TOO LONG`) | c compiler | the limit is not measured (the old rule says so itself); front end silent on a 180-character line |
| 50 | a carriage return that is not part of a line end | c other | bytes, not tokens: the reader of the front end takes CR, LF and CR LF as line ends |
| 51 | `bytdis` given a subarray and a width of 0 | c project | the PLANC-SCREEN library |
| 52 | CR LF and bare LF mixed in one file | c other | bytes, not tokens; as 50 |
| 53 | across files: two modules export names equal in 7 characters | b | as 6, over several files; MEASURED: the loader of PLANC-100 F gives the same `Redefinition` message and binds the import to the first module's variable (probes `EXS11`, `EXS12`); for two separately compiled files too (probes `EXF01` + `EXF02`, 2026-12-11). Built: `L005` |
| 54 | across files: an `EXPORT` of a name nothing in the file defines | a (dropped as a lint rule) | MEASURED: both real compilers give `WARNING - IDENTIFIER IN EXPORT, BUT NO DECLARATION "X"`, per module, also when another module declares the name (`EXQ01` to `EXQ05`, `EXS13`); the front end gives the same text word for word |
| 55 | across files: an `IMPORT` that differs from the exporting module's declaration | b | MEASURED: neither compiler nor loader says anything about a different type, bound or parameter list; the program runs and gives a wrong value (`EXS06`, `EXS07`, `EXS14`, `EXS15`). Built for two modules in ONE file: `L006` (section 1). Across two files (ND-100, probes `EXF03` + `EXF04`, 2026-12-12): `L007` |
| 56 | a `.MODE` build file with two `COMPILE` commands in one compiler session | c other | not PLANC source |

Count: 13 in group a (9, 10, 11, 12, 13, 17, 18, 20, 21, 26, 27, 37, 44), 7 in group b
(6, 7, 15, 22, 35, 53, 55, as seven lint ids), 36 in group c - 17 compiler, 3 symbols, 10 project,
6 other.

The 17 "compiler" rows are a list for the front end: mistakes the old linter saw the real
compiler reject and that the front end accepts without a word today.
