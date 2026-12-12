# EXPORT and IMPORT names: the 7-character limit and the pair check, measured on both real compilers

Measured 2026-10-19 on the real PLANC-500 G (`tools/oracle/run-probes.sh`) and the real PLANC-100 F with
BRF-LINKER C01 (`tools/oracle/run-probes100.sh`). It answers the old lint rules 6, 53, 54 and 55 of
`docs/tools/lint-rules.md` section 2. Probes: `tests/oracle/dcl/EXS01` to `EXS15` and `EXQ01` to `EXQ05` (G),
`tests/oracle100-fe/EXS01` to `EXS15`, `EXQ01`, `EXQ03` (F). Each has `.PLNC` and `.diag`, and `.out` when it
compiled, loaded and ran. The load messages are not in the `.diag`; they are quoted below from `load.log`
(F) and `link.log` (G).

A program of several modules is written as several `MODULE` ... `ENDMODULE` in ONE file, the main program
first, no `$LIBRARY-MODE` (with it, G does not load the library module and the link says
`1 undefined entries`).

## 1. Result in one table

| Question | PLANC-500 G | PLANC-100 F |
|---|---|---|
| two exports equal in their first 7 characters, compile | no message (EXS01, EXS02) | no message |
| same, at load | no limit; the two names are two names (EXS11, EXS12 print 6 and 5, the right variables) | BRF loader: `Brl message: Redefinition. First applies  ABCDEFG....455`; the load goes on |
| import of the second name when the first is also defined | the right variable | the FIRST variable: EXS11 imports `abcdefg2` and prints 5, the value of `abcdefg1` (EXS12 imports `abcdefg1`, prints 6, the value of `abcdefg2`: whichever module comes first) |
| names equal in 10 characters | `IDENTIFIER ALREADY SPECIFIED/DECLARED "ABCDEFGHIJ"` (EXS03) | the same text (EXS03) |
| `EXPORT first ALIAS 'ABCDEFG1'` and `second ALIAS 'ABCDEFG2'` | no message (EXS04) | the loader's `Redefinition` is on `ABCDEFG`: the linked name is the ALIAS text, cut to 7 |
| the same name exported by two modules | no message at compile or at link; the first one applies (EXS05 prints 5) | `Redefinition. First applies  SHARED...`; prints 5 |
| `EXPORT x` and no declaration of `x` in the module | `WARNING - IDENTIFIER IN EXPORT, BUT NO DECLARATION "X"` at the line of the EXPORT, once per name (EXQ01 to EXQ05) | the same text (EXQ01, EXQ03) |
| the same, with `x` declared in ANOTHER module of the file | the same warning (EXS13) | the same warning |
| `IMPORT` of a name no module exports | no compile message; link: `Undefined entries: 1`, `SHAREE` (EXS08) | no compile message; load: `undefined entries: SHAREE.....513 U` |
| `IMPORT (REAL : x)` where `x` is exported as INTEGER | no message at all; prints `0.0000` (EXS06) | no message at all; prints `25.6756` |
| `IMPORT (INTEGER ARRAY : x(0:3))` where `x` is an INTEGER | no message; prints 5 (EXS07) | no message; prints 5 |
| `IMPORT (INTEGER2 : x)` where `x` is an INTEGER | no message; prints 0 (EXS14: reads two words) | no message; prints 5 |
| `IMPORT (ROUTINE ... (INTEGER, INTEGER) : add)` for `add(n)` exported with one parameter | no message; `add(3,4)` prints 4 (EXS15) | no message; prints 4 |

## 2. What each old rule becomes

- **Rule 6 and 53 (7 characters).** True on the ND-100 only, and it is the LOADER that says it, not the
  compiler: nothing in the compiler's messages, so there is nothing to build in `src/fe`. On the ND-500 the
  limit does not exist (the names are told apart to the end; ten characters are significant, EXS03). The rule
  stays a lint rule for the ND-100 target, with this meaning: the name that counts is the ALIAS when there is
  one, cut to 7; the real loader reports a clash inside one program as `Redefinition. First applies` but
  keeps going, and an import of the second name is silently bound to the first (a fault of the loader,
  `real-compiler-faults.md` 2.25). Our ND-100 back end refuses such a module (`mod_check_names`); the
  measurement shows the compiler writes it, and the refusal is recorded in `BUGS.md` PE1.
- **Rule 54 (EXPORT with no declaration).** The real compilers report it, both with the same text, and our
  front end already gives that text word for word (message-text test over EXQ01 to EXQ05, EXS13). The rule is
  dropped as a lint rule: the compiler does it. "Across files" does not change it: the check is per module.
- **Rule 55 (IMPORT differs from the EXPORT).** Neither compiler nor either loader says anything about a
  type, an array bound, a size or a routine parameter list that differs. The program runs and gives a
  wrong answer (rows above). The compiler compares nothing across modules (the manual compares a pair only
  when both are nested in another module; `real-compiler-faults.md` "Looked at and left out", ch14/T1406).
  The rule stays a lint rule and it is a TRUE one: it finds a defect the real tool chain does not report.
  It needs the declarations of both modules (`needed-from-front-end.md`). Not verified: a pair nested in
  another module, and a record or `SET` type that differs.

## 3. Not measured

- The BRF object of EXS01/EXS02: the files are in the probe output but were not decoded or compared with
  ours (not verified whether both entry groups are written).
- Whether the second module's value or only its name is dropped by the loader when it says `First applies`
  (EXS05 and EXS10 print the first module's value; no other case was run).

## 4. Two FILES, compiled on their own (added 2026-12-11)

The probes above put every module in one file. Old rule 53 asks about names in different files, so the
pair was also run as two files: `tests/oracle100-fe/EXF01.PLNC` (module `cmd` with the main program and
`IMPORT (INTEGER : abcdefg2)`, module `lib` exporting `abcdefg1` = 5) and `EXF02.PLNC` (module `lib2`
exporting `abcdefg2` = 6). Run with `tools/oracle/run-probes100.sh` on the argument
`EXF01.PLNC+EXF02.PLNC` (planc100-oracle.sh: each file compiled on its own by PLANC-100 F, the two BRF
files loaded in that order by BRF-LINKER C01, then the library; SINTRAN lane, under nd100x).

- Compile: `13 LINES COMPILED. 0 DIAGNOSTICS.` and `5 LINES COMPILED. 0 DIAGNOSTICS.` (`EXF01.diag`).
- Load (`load.log`): `Brl message: Redefinition. First applies  ABCDEFG....520`; the load goes on.
- Run: prints `   5` (`EXF01.out`): the import of `abcdefg2` is bound to `abcdefg1` of the file loaded first.

So the loader treats two files as it treats two modules of one file. This is what lint rule `L005` rests
on. Not run: the files loaded in the other order, and on PLANC-500 G (no 7-character limit there, EXS11).

## 5. An IMPORT of another type, two FILES (added 2026-12-12)

Old rule 55 across files. `tests/oracle100-fe/EXF03.PLNC` (module `cmd` with the main program and
`IMPORT (REAL : shared)`) and `EXF04.PLNC` (module `lib` exporting `INTEGER : shared := 5`): EXS06 cut
into two files. Run with `tools/oracle/run-probes100.sh` on `EXF03.PLNC+EXF04.PLNC` (each file compiled on
its own by PLANC-100 F, the two BRF files loaded in that order by BRF-LINKER C01, then the library; shell
lane under nd100x, no fallback to SINTRAN).

- Compile: `9 LINES COMPILED. 0 DIAGNOSTICS.` and `5 LINES COMPILED. 0 DIAGNOSTICS.` (`EXF03.diag`).
- Load (`load.log`): no `Brl message` line; the list of undefined entries is empty.
- Run: prints `   25.6756` (`EXF03.out`), the same as EXS06 (the two modules in one file).

So two files behave as two modules of one file here too. This is what lint rule `L007` rests on. Not run:
the other load order, and PLANC-500 G with its linker on two files (the oracle script for G links one
file only), so `L007` is for `--target 100` only.
