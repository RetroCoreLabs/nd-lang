# nd500-as - ND-500 Assembler

**Source:** `src/nd500-as/` (entry point and option parser in `as.c`)
**Binary:** `bin/nd500-as` (the Makefile copies it there, `src/nd500-as/Makefile:35`)
**Origin:** NDIX-C assembler, Release 3 NDIX (`as.c:3`); `-V` prints "Version: 5.0" (`as.c:138`)

`nd500-as` assembles ND-500 assembly source into one relocatable a.out object
file. It runs in two passes: pass 1 parses the source and writes five
temporary files, pass 2 reads them back and writes the object file.

## Synopsis

```
nd500-as [-am] [-L] [-E] [-W] [-V] [-o objfile] [-t tmpdir] [file.s ...]
```

## Description

- Every command-line word that does not start with `-` is an input file
  (`as.c:110-111`).
- With no input file, source is read from standard input and reported as
  `<stdin>` (`as.c:55-62`).
- With several input files, all of them are assembled, in command-line order,
  into ONE object file: the temporary files are opened once
  (`as.c:54`) and each file is parsed into them in turn (`as.c:64-79`). The
  line number restarts at 1 and the segment is set back to text at the start
  of each file (`as.c:228-232`).
- Options and file names can be mixed in any order.

## Options

The parser is `argprocess()` (`as.c:91-168`). Several flag letters may be
joined in one word (`-LE`). `-o` and `-t` take their argument from the NEXT
command-line word; any letters after `o` or `t` in the same word are ignored
(`as.c:146`, `as.c:153-156`).

| Option | Effect | Default | Source |
|---|---|---|---|
| `-am` | Write a map file (see [Map files](#map-files)). `-a` without `m` has no effect; letters after `-a` other than `m` are parsed as further flags | off | `as.c:117-127` |
| `-L` | Keep symbols whose name starts with `L` in the object's symbol table. Without `-L` they are left out | off | `as.c:128-130`, `symtab.c:136-140` |
| `-E` | No error limit. Without `-E` the assembler stops after 30 error/warning messages (`ERRLIM`) | off | `as.c:131-133`, `literals.h:187`, `errors.c:43`, `errors.c:153-154` |
| `-W` | Suppress pass-1 warnings | off | `as.c:134-136`, `errors.c:68-69` |
| `-V` | Print the version line `as  Version: 5.0  Last Modified: 17:00:00 85/10/31` to stderr, then continue normally | - | `as.c:21`, `as.c:137-139` |
| `-o <file>` | Object file name. Missing argument: `-o what?`, exit 1 | `a.out` | `as.c:140-146`, `globals.c:37` |
| `-t <dir>` | Directory for the temporary files. Missing argument: `-t what?`, exit 1 | `/tmp` | `as.c:23`, `as.c:147-156` |

Any other letter prints `flag?: <letter>` on stderr and is otherwise ignored:
assembly continues and the exit status is not changed (`as.c:157-160`,
`as.c:306-313`).

`-W` only affects warnings recorded in pass 1 (`yywarn()`); warnings printed
directly in pass 2 by `warn_msg()` are not suppressed (`errors.c:98-107`).

## Environment variables

Read in `argprocess()` before the command line (`as.c:101-107`):

| Variable | Effect when set to exactly `"1"` |
|---|---|
| `ND500_GENERATE_MAPS` | Same as `-am` (also read by `nd500-ld`, where it acts like `-m`) |
| `ND500_AS_MAP` | Same as `-am` |

Only the exact value `"1"` is tested (`strcmp(env_val, "1") == 0`). Any other
value, including `"0"`, is ignored; it does NOT switch the map off when the
other variable or `-am` switches it on. There is no option to switch the map
off.

## Input

Source is ND-500 assembly as written by `cc2`: labels, instructions, and
directives such as `.text`, `.data`, `.globl`, `.file` and the stab directives
`.stabs`, `.stabn`, `.stabd`. The grammar is `src/nd500-as/parse.y` (the Makefile
builds `y.tab.c` from it, `Makefile:30-31`) and the scanner is the
pre-generated `lex.c` (`Makefile:40-41`). See
[ND500_ASSEMBLER_SYNTAX.md](../assembler/ND500_ASSEMBLER_SYNTAX.md) for the
syntax.

## Output

One object file, `a.out` unless `-o` is given. It is opened with
`fopen(..., "w")`, so an existing file of that name is overwritten
(`pass2.c:253`).

| Part | Content | Source |
|---|---|---|
| Header, 32 bytes | `a_magic` = IMAGIC (0411) | `pass2.c:315` |
| | `a_text`, `a_data`, `a_bss` = segment sizes rounded up to an even number of bytes | `pass2.c:318-320` |
| | `a_entry` = 4, always | `pass2.c:327` |
| | `a_syms` = (symbols + stab entries) x 12 | `pass2.c:322`, `as.c:251`, `stab.c:111,134,155` |
| | `a_trsize`, `a_drsize` = relocation records x 8; rewritten in place after the records are written | `pass2.c:328-331`, `pass2.c:873-878`, `pass2.c:881-897` |
| Text, then data | Machine code bytes | `pass2.c:174-188` |
| Text relocations, then data relocations | 8 bytes each | `pass2.c:195-208`, `pass2.c:866-871` |
| Symbol table | Symbol entries, then stab entries, 12 bytes each | `pass2.c:904-970`, `stab.c:245-303` |
| String table | 4-byte size, symbol names, then `.stabs` strings | `pass2.c:977-1006` |

Byte order:

- The header, relocation records, symbol entries and the string table size
  are written big-endian through the pack helpers in
  `src/include/nd500/a.out.h` (`pass2.c:336`, `pass2.c:868`, `pass2.c:953`,
  `pass2.c:986`, `pass2.c:893`).
- Stab entries are NOT written through `aout_pack_nlist()`: `mk_stab_table()`
  writes the 12-byte struct with a plain `fwrite()` (`stab.c:286-297`). Its
  `n_strx` is set from an integer in host memory (`stab.c:275`), so it is
  written in host byte order. The `n_type`, `n_other`, `n_desc` and `n_value`
  bytes are copied from the stab temporary file (`stab.c:260-271`); their byte
  order in the object file is (not verified).

Symbol table:

- Every symbol the assembler knows is written except names starting with `L`
  (unless `-L`) (`symtab.c:136-140`).
- Symbols still undefined at the end of pass 1 are written as `N_EXT`
  (undefined external) (`as.c:243-249`).
- `n_other` and `n_desc` are always 0 for normal symbols (`pass2.c:913-917`).
- A bss symbol's `n_value` is its bss offset plus `a_data` (`pass2.c:931-932`).

## Temporary files

`init_int_files()` creates five files, mode 0600 (`as.c:170-198`):

```
<tmpdir>/as<n><pid>      n = 1..5, pid = process id, tmpdir = /tmp or -t
```

| n | Content | Source |
|---|---|---|
| 1 | text | `literals.h:225` |
| 2 | data | `literals.h:226` |
| 3 | stab | `literals.h:227` |
| 4 | text relocations | `literals.h:228` |
| 5 | data relocations | `literals.h:229` |

The number and the pid are written with no separator (`"%s/as%d%d"`,
`as.c:179`). All five are removed by `end_assembly()` at the normal end
(`as.c:83`, `as.c:271-280`) and by `as_abort()` on every abort
(`as.c:285`). SIGHUP, SIGINT, SIGQUIT and SIGTERM call `as_abort(1)`, unless
the signal was already ignored when the assembler started (`as.c:200-212`).

## Map files

With `-am` (or one of the environment variables) the assembler writes a map
of source line to text-segment address. The name is the object file name
with everything from its last `.` replaced by `.map`: `-o prog.o` gives
`prog.map`, the default `a.out` gives `a.map` (`pass2.c:264-280`). The
search for `.` covers the whole path, not only the last component
(`pass2.c:273`). While writing the map, pass 2 also prints `[MAP-DEBUG]` lines
on stderr (`pass2.c:549`, `pass2.c:558`).

Format and details: [src/nd500-as/README_MAP_FILES.md](../../../src/nd500-as/README_MAP_FILES.md).
`nd500-ld -m` merges these files; see [ND500-LD.md](ND500-LD.md).

## Exit status and error messages

`main()` exits with the value returned by `pass2()` (`as.c:82`, `as.c:88`),
which is `error_status` (`errors.c:227-243`). Aborts exit through
`as_abort()` (`as.c:282-304`).

| Status | When | Source |
|---|---|---|
| 0 | No error recorded | `literals.h:192` |
| 1 | A fatal error in the source (pass 2 reads an `F` error record from pass 1, or pass 2 itself calls `user_error()`); the object file is removed | `errors.c:171-176`, `errors.c:213-216`, `errors.c:230-236` |
| 1 | Aborted: `-o what?`, `-t what?`, error limit reached (without `-E`), any `INTERNAL ERROR:`, a caught signal, or a `.ABORT` directive in the source | `as.c:143`, `as.c:150`, `errors.c:153-154`, `errors.c:120-130`, `as.c:200-202`, `interface.c:19-34` |
| 2 | File problems: `Can't open source file <f>`, `Can't open file <f> for writing`, cannot create or read a temporary file, `premature end of temp file` | `as.c:70-73`, `pass2.c:257-260`, `as.c:181-189`, `pass2.c:358-364`, `pass2.c:799-801` |

Message format:

- Errors found in pass 1 are stored in the temporary files and printed in
  pass 2. Before the first message the assembler prints `as:` and the input
  file name; before each message it prints the source line; then
  `   Fatal:   <text>` or `   Warning: <text>` (`errors.c:151-163`,
  `errors.c:193-225`).
- Warnings count toward the 30-message limit (`errors.c:104`,
  `errors.c:153`). The abort happens when the 31st message is about to be
  printed.
- Internal errors print `INTERNAL ERROR: <text>` and exit 1
  (`errors.c:120-130`).
- If `yyparse()` fails, `Errors in source file <f>` (or
  `Errors in the source file` for stdin) is printed; this message alone does
  not change the exit status (`as.c:59-61`, `as.c:75-77`).

Files removed on failure:

- `as_abort()` removes the temporary files and the file named by `-o` (or
  `a.out`), even when the abort comes before pass 2 has opened it, for
  example `Can't open source file` (`as.c:285-286`). The map file is removed
  only if it is still open at that point (`as.c:289-301`).
- On a normal end with a fatal source error (status 1), pass 2 closes the map
  file before removing the object file, so the map file is kept
  (`pass2.c:232-240`, `errors.c:230-236`).

## Examples

```bash
bin/nd500-as prog.s                     # writes a.out
bin/nd500-as -o prog.o prog.s           # writes prog.o
bin/nd500-as prog.s -o prog.o           # same; order does not matter
bin/nd500-as -am -o prog.o prog.s       # also writes prog.map
bin/nd500-as -L -o prog.o prog.s        # keep L-labels in the symbol table
bin/nd500-as -o all.o a.s b.s c.s       # three sources, one object
bin/nd500-as -t /var/tmp -o prog.o prog.s
bin/nd500-as -o prog.o < prog.s         # source from stdin
ND500_AS_MAP=1 bin/nd500-as -o prog.o prog.s   # map via environment
```

## See also

- [ND500_ASSEMBLER_SYNTAX.md](../assembler/ND500_ASSEMBLER_SYNTAX.md) - source syntax
- [ND500-LD.md](ND500-LD.md) - linker
- [ND500-DUMP.md](ND500-DUMP.md) - object file inspector
- [AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md) - a.out file format
- [src/nd500-as/README_MAP_FILES.md](../../../src/nd500-as/README_MAP_FILES.md) - map file format
