# PLANC, step by step

A tutorial for the PLANC programming language of Norsk Data, from "Hello, world!" to the
whole language. It is for a reader who can program in some language and has never seen PLANC
or a Norsk Data machine.

Published by RetroCore Labs together with the new PLANC compiler of this repository.

## How this tutorial was made and checked

Nothing in these chapters was written from memory of the language. Every program is a real
file under `tests/tutorial/`, and each one was compiled by the **real** Norsk Data compiler,
PLANC-500 version G of 1986, linked by the real ND Linker with the real PLANC library, and
run, all inside the nd500x emulator. Beside each source file lie the compiler's messages
(`.diag`) and, when the program ran, what it printed (`.out`). The chapters do not hold
typed-in copies: a script puts the files themselves into the text
(`tests/tutorial/fill-chapters.py`), and the same script can check that nothing has drifted.
Programs that are *meant* to fail are there too, with the message the real compiler gave.
Where the real compiler does something else than the manual says, the chapter says so and
names the measurement. Where something could not be run, the chapter says that instead of
showing an output.

Three things to know when you read the outputs:

- Empty lines at the end of an output are not shown. (The emulator's shell also prints one
  line end of its own after every program.)
- A program that got any message from the compiler, a warning too, was not linked and run by
  the test harness. Such programs are shown with their messages only.
- The compiler says `LINES COMPILED` with one more than the number of lines in the file.

"RM 5.1" means section 5.1 of the *PLANC Reference Manual*, ND-60.117.5 EN. The compiler
commands are its chapter 10 and the compiler's messages its chapter 11.

## The chapters

| | Chapter | The new idea |
|---|---|---|
| 1 | [Hello world](01-hello.md) | a module, the stack, the main program, `OUTPUT`, the line end |
| 2 | [Numbers and names](02-numbers-and-names.md) | `INTEGER`, decimal and octal, names, comments, lines |
| 3 | [Storing and reckoning](03-storing-and-reckoning.md) | `=:` and `:=:`, the operators, overflow and division by zero |
| 4 | [OUTPUT in depth](04-output.md) | the formats and what they really print; `INPUT` |
| 5 | [Choices](05-choices.md) | `BOOLEAN`, comparisons, `IF`, `IN`, `CASE` |
| 6 | [Loops](06-loops.md) | `DO`, `WHILE`, `FOR`, `EXITFOR`, `EXITWHILE`, `GO` |
| 7 | [The sizes of things](07-sizes-of-things.md) | `INTEGER1/2/4`, `BYTE`, ranges, `CONSTANT`, `ENUMERATION`, `TYPE` |
| 8 | [Arrays and text](08-arrays-and-text.md) | `ARRAY`, two dimensions, `BYTES`, parts of arrays |
| 9 | [Records](09-records.md) | `RECORD`, the dot, `PACKED`, variants, `USING` |
| 10 | [Routines](10-routines.md) | parameters, the in-value and `@`, `RETURN`, `WRITE`, inner routines, `?` |
| 11 | [When things go wrong](11-when-things-go-wrong.md) | `ERRETURN`, `ERRCODE`, `ON ... ENDON`, `ASSERT` |
| 12 | [Pointers and lists](12-pointers-and-lists.md) | `POINTER`, `ADDR`, `IND`, `NEW`, linked lists, routine pointers |
| 13 | [Sets](13-sets.md) | `SET`, `IN`, `INSERT`, the set operators |
| 14 | [Modules](14-modules.md) | several modules, `EXPORT`, `IMPORT` |
| 15 | [The compiler's commands](15-compiler-commands.md) | `$INCLUDE`, `$IF`, `$MACRO`; words that are not reserved |
| 16 | [Real numbers, monitor calls, inline assembly](16-reals-monitor-calls-assembly.md) | what the language offers, and what could not be checked |
| 17 | [Real numbers](17-real-numbers.md) | reals made by `CONVERT REAL`, the operators, the `F`, `E` and `D` formats, `REAL8`, `REAL PRECISION`, `INPUT` of a real |
| 18 | [Monitor calls](18-monitor-calls.md) | `MONITOR_CALL` by number and by name, the parameters, a call that answers, a call that fails |
| 19 | [Files](19-files.md) | `OPEN`, `CLOSE`, `INPUT` and `OUTPUT` on a file, making a file, end of file, append, records at random places, files through monitor calls |
| 20 | [Inline assembly](20-inline-assembly.md) | `$*` lines for the ND-500 and for the ND-100: the forms that were run, the numbers, the messages |
| 21 | [The ND-100 differences](21-the-nd-100.md) | eight programs compiled and run by both real compilers: 16-bit `INTEGER`, one-byte types, `BYTES` addresses, `SIZE`, a failure without a handler, division by zero, `CASE`, `USING` |

For the people who work on the compiler: [new-findings.md](new-findings.md) lists what the
writing of this tutorial turned up about the real compiler that the measurement files of
this repository did not have yet.

## To come

All twenty-one chapters are written. These parts of them are thin, because they could not be
run on this lane, and are to be filled in when they can:

- **Real numbers** (chapter 17). Not run: `CONVERT INTEGER` of a `REAL8`, the border between
  `REAL` and `REAL8` for `REAL PRECISION`, rounding of `CONVERT INTEGER` above one half.
- **Monitor calls** (chapter 18). Eight calls were run. Wanted: the input calls on a real
  SINTRAN.
- **Files** (chapter 19). Run on nd500x and under SINTRAN III (two places where they differ,
  `BUGS.md` B10). Not run: the access codes `RW`, `RC`, `WC`, `D`, `DC`, the default file type,
  a file name with a user, reading numbers other than whole numbers from a file. Our compiler
  does not build `OPEN`, `CLOSE`, `FILESIZE`, `BLOCKSIZE` and the random `INPUT` and `OUTPUT`
  yet (`BUGS.md` B10).
- **Inline assembly** (chapter 20). Only the forms in the measurement documents; the rest is
  refused by our compiler (`BUGS.md` A1).
- **The other machines** (chapter 21). Eight differences were run on PLANC-100 F. Written
  down but not run again: names cut to 7 characters, frames, `FOR` start order, the groups
  of message differences, and everything of PLANC-100 I01.
- **Not covered at all**: routine families (several routines with one name) and `ALIAS`;
  `INLINE`, `STANDARD`, `SPECIAL` and `REFERENCE` routines; nested modules; `BITS`;
  equivalence (`=` in a declaration); the listing and library commands of the compiler.

## Running the programs again

```text
tests/tutorial/run.sh                      run every program in tests/tutorial/MANIFEST
python tests/tutorial/fill-chapters.py     put the files into the chapters
python tests/tutorial/fill-chapters.py --check
```

`run.sh` needs the nd500x emulator and the SINTRAN root that `tools/oracle/README.md`
describes. The programs with `needs=moncalls` in the MANIFEST need the root with the Monitor Call
Package; `run.sh` says how it is named. The programs in `tests/tutorial/ND100` are run on
PLANC-100 F with `tools/oracle/run-probes100.sh`; the chapters 19 to 21 say which files
are from which compiler.
