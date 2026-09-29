# nd500-cc - ND-500 C Compiler

**Source:** `src/compiler/driver/cc.c` (driver), `src/compiler/preprocessor/cpp.c`,
`src/compiler/cc1/`, `src/compiler/cc2/`
**Binaries:** `bin/nd500-cc`, `bin/nd500-cpp`, `bin/nd500-cc1`, `bin/nd500-cc2`
**Origin:** ACE PCC for NDIX, driver "Version: 3.1", "Last Modified: 11:51:02 88/08/24"
(`src/compiler/driver/V_pcc.c`)

`nd500-cc` is the driver. It runs the preprocessor, the two compiler passes,
the assembler and the linker in turn. The compiler accepts K&R C (pre-ANSI).

## Synopsis

```
nd500-cc [options] file.c ... [file.s ...] [file.o ...] [other files]
```

## Description

For each `.c` file the driver runs:

| Step | Program | Reads | Writes |
|---|---|---|---|
| 1 | `nd500-cpp` | `file.c` | `/tmp/c684X` (preprocessed C) |
| 2 | `nd500-cc1` | `/tmp/c684X` | `/tmp/c681X` (intermediate code) |
| 3 | `nd500-cc2` | `/tmp/c681X` | `/tmp/c683X` (ND-500 assembly) |
| 4 | `nd500-as` | `/tmp/c683X` | `file.o` in the current directory |
| 5 | `nd500-ld` | start-up file, all `.o` and other files, `-lc` | `a.out` or the `-o` name |

(`cc.c:637-813` passes 1-4, `cc.c:819-904` link step.)

- A `.s` file on the command line skips steps 1-3 and goes straight to the
  assembler (`cc.c:622-625`).
- `.o` files and any argument that is not a recognised option are only passed
  to the linker (`cc.c:529-548`).
- Output files (`.o`, `.s`, `.i`) are always written in the **current
  directory**, named after the source file without its directory:
  `setsuf()` keeps only the part after the last `/` (`cc.c:969-987`).
  `nd500-cc -c src/x.c` writes `./x.o`.
- With more than one source file the driver prints `file.c:` before each one
  (`cc.c:619-620`).
- If exactly one source file was compiled and exactly one `.o` was involved,
  that `.o` is deleted after a successful link (`cc.c:877-878`).

### Temporary files

The driver creates `/tmp/c680a` with `O_CREAT|O_EXCL`; if the name is taken it
tries `c680b`, `c680c` ... up to `c680z` and then fails with
`cc: cannot create temp` (`cc.c:597-608`). The other names are made by
replacing the `0` (`cc.c:610-615`):

| Name | Content |
|---|---|
| `/tmp/c680X` | Lock file, keeps the name reserved |
| `/tmp/c681X` | cc1 output (intermediate code) |
| `/tmp/c682X` | Never written; only deleted |
| `/tmp/c683X` | cc2 output (assembly) |
| `/tmp/c684X` | cpp output |

All of them are deleted on exit, except those kept by `-d` or `-S`
(`dexit()`, `cc.c:916-930`). No temporary files are made with `-E` or `-P`
(`cc.c:597`).

`nd500-cc1` also makes its own temporary file `/tmp/comXXXXXX` (via `mktemp`)
and deletes it on exit (`cc1/code.c:825`, `cc1/temp.c:14`, `cc1/code.c:850`).

## Driver options

Options are parsed in one `switch` on the second character of each argument
(`cc.c:285-550`). An option that takes an argument takes it as the NEXT word,
except where the table shows the value joined to the letter.

### Compile control

| Option | Effect | Source |
|---|---|---|
| `-c` | Compile and assemble, do not link | `cc.c:291-293` |
| `-S` | Stop after cc2; keep `file.s` in the current directory. Does not link. A `.s` input file is still assembled | `cc.c:467-470`, `cc.c:723-726`, `cc.c:782-783` |
| `-E` | Run only cpp; output to standard output. `-E` is also passed to cpp. Every following non-option argument is treated as a source file | `cc.c:425-430`, `cc.c:531-532`, `cc.c:656` |
| `-P` | Run only cpp; output to `file.i` in the current directory. `-P` is passed to cpp, which then leaves out the `# line` lines | `cc.c:458-462`, `cc.c:632-633` |
| `-d` | Keep the intermediate code as `file.i` and the assembly as `file.s` in the current directory; compiling and linking go on as normal | `cc.c:294-295`, `cc.c:628-629`, `cc.c:723-726` |
| `-d1` | As `-d`, but stop after cc1: only `file.i` (intermediate code) is produced | `cc.c:296-300`, `cc.c:717-718` |
| `-o <file>` | Name of the linked output (default `a.out`). Used only by the link step: ignored with `-c` and `-S`. If `<file>` ends in `.c` or `.o` the driver prints `Would overwrite <file>` and exits 8, even with `-c` | `cc.c:339-347`, `cc.c:590`, `cc.c:856-859` |
| `-O` | Accepted, no effect (the optimiser code is commented out) | `cc.c:455-457` |

Note that `-P` and `-d` both write `file.i`, but with different content:
preprocessed C for `-P`, intermediate code for `-d`.

### Options passed to cpp

| Option | Passed to cpp as | Source |
|---|---|---|
| `-D<name>[=<value>]` | same | `cc.c:418-424` |
| `-U<name>` | same | `cc.c:475-481` |
| `-I<dir>` | same | `cc.c:436-442` |
| `-C` | same (keep comments) | `cc.c:411-417` |
| `-F` | `-F`, which cpp rejects as `unknown flag` (a warning only). `-F` also stops the driver adding `-lc` at link time | `cc.c:431-433`, `cc.c:649-650`, `cc.c:867` |
| `-4.2` | `-M`, which cpp rejects as `unknown flag` (a warning only). Any other `-4...` word is treated as a file name | `cc.c:516-521`, `cc.c:651-652` |

`-C`, `-D`, `-E`, `-I`, `-P` and `-U` are passed in command-line order, at
most 1000 of them (`MAXOPT`, error `Too many DIUC options`, `cc.c:80`, `cc.c:131`).

The cpp command line is built as (`cc.c:639-665`):

```
cpp [-F] [-M] [-V] <source> <output> [-Wp args] [-C/-D/-E/-I/-P/-U options] [-DSYSV -I/usr/5include]
```

`<output>` is `-` with `-E`, `file.i` with `-P`, otherwise `/tmp/c684X`.

### Options passed to cc1

| Option | Passed to cc1 as | Effect | Source |
|---|---|---|---|
| `-g` | `-Xg` | Emit DBX symbol-table (stab) records for the debugger | `cc.c:316-318`, `cc.c:684-685` |
| `-p` | `-XP` | Profiling; the link step uses `/lib/mcrt0.o` and `-lc_p` | `cc.c:348-354`, `cc.c:682-683`, `cc.c:586-589` |
| `-pg` | `-XP` | As `-p`, but with `/lib/gcrt0.o` | `cc.c:349-352` |
| `-w` | `-w` to cc1, `-w` to cc2, `-W` to the assembler | cc1 ignores `-w` (its `Wflag` is never set, `cc1/xdefs.c:72`); cc2 suppresses warnings; the assembler turns on its `silent` flag | `cc.c:390-392`, `cc.c:699-701`, `cc.c:730-732`, `cc.c:791-793`, `src/nd500-as/as.c:134-136` |

The cc1 command line is (`cc.c:677-709`):

```
cc1 [-XP] [-Xg] [-w] [-XV] [-W0 args] <cpp output> -o <cc1 output>
```

The cc2 command line is (`cc.c:722-750`):

```
cc2 [-w] [-V] [-W1 args] <cc1 output> -o <assembly output>
```

### Options passed to the assembler

| Option | Effect | Source |
|---|---|---|
| `-L` | Pass `-L` to the assembler (keep labels that start with `L`) | `cc.c:445-447`, `cc.c:794-796` |

The assembler command line is (`cc.c:788-803`):

```
as <assembly file> [-W] [-L] [-V] [-Wa args] -o <file.o>
```

### Options passed to the linker

| Option | Passed to nd500-ld as | Source |
|---|---|---|
| `-l<name>` | `-l<name>`, in its place among the files | `cc.c:329-332` |
| `-e <sym>` | `-e <sym>`; also stops the driver adding `-e start` | `cc.c:302-314`, `cc.c:842-845` |
| `-u <sym>` | `-u <sym>` | `cc.c:375-386` |
| `-y<sym>` | `-y<sym>` | `cc.c:395-398` |
| `-i` | `-i` (IMAGIC output) | `cc.c:320-322`, `cc.c:825-826` |
| `-n` | `-n`. nd500-ld has no `-n` (its case is commented out, `src/nd500-ld/ld.c:645-650`), so the link fails with `bad flag` | `cc.c:336-338`, `cc.c:827-828` |
| `-r` | `-r` | `cc.c:356-358`, `cc.c:835-836` |
| `-s` | `-s` | `cc.c:359-361`, `cc.c:829-830` |
| `-t` | `-t` | `cc.c:370-373`, `cc.c:831-832` |
| `-M` | `-M` | `cc.c:451-453`, `cc.c:833-834` |
| `-X` | `-X`, and the driver no longer adds `-x` | `cc.c:507-509`, `cc.c:823-824`, `cc.c:837-838` |
| `-x` | Accepted, no effect: `-x` is already passed unless `-X` is given | `cc.c:393-394` |

`-e` and `-u` need the symbol AND at least one more argument after it: when the
symbol is the last word on the command line the driver prints
`Illegal -e construct` (or `-u`) and exits 1 (`cc.c:306-313`, `cc.c:378-385`).

### Other driver options

| Option | Effect | Source |
|---|---|---|
| `-V` | Print the driver version line to standard error, and turn on verbose mode: every command is printed to standard output as `<program path>: <arguments>` before it runs, and `-V` (`-XV` for cc1) is passed to every pass so each prints its own version | `cc.c:482-485`, `cc.c:653-654`, `cc.c:702-703`, `cc.c:740-741`, `cc.c:797-798`, `cc.c:839-840`, `cc.c:1009-1013` |
| `-v` | System V mode, NOT verbose: adds `-DSYSV -I/usr/5include` to cpp, links with `/usr/lib/vcrt0.o` and `-lcV` (`-lc_pV` with `-p`) | `cc.c:387-389`, `cc.c:661-664`, `cc.c:841`, `cc.c:868-869` |
| `-m` | Toggles `mflag`, which is not used (the code that passed it on is commented out): no effect | `cc.c:333-335`, `cc.c:686-691` |
| `-B<prefix>` | Take all passes from `<prefix>` (see below) | `cc.c:401-410` |
| `-W<p>,<arg>[,<arg>...]` | Pass extra arguments to one pass (see below) | `cc.c:486-506` |

Any other option (for example `-a`, `-f`, `-q`, `-z`, `-T`, `-Z`, or `-`
alone) is not an error: it goes to the `passa` label and is treated like a file
name, which means it is passed to `nd500-ld` (`cc.c:287-288`, `cc.c:529-548`).

### `-W<p>,<args>`: extra arguments for one pass

The third character selects the pass, the fourth must be a comma, and the whole
word must be at least 5 characters (`cc.c:488`, `getXpass()` at `cc.c:1091-1110`):

| `<p>` | Pass |
|---|---|
| `0` | cc1 |
| `1` | cc2 |
| `2` | Optimiser. Accepted, but no optimiser is built (`PASS2OPT` is not defined), so the arguments are never used |
| `p` | cpp |
| `a` | assembler |
| `l` | linker |

Each comma starts a new argument: `-W1,-e,-m` passes `-e` and `-m` to cc2.
A wrong word gives `invalid option <word>` or `Unrecognized pass name: -W<c>`
(`cc.c:489`, `cc.c:1097`). Both are counted as errors: the driver then does not
link and exits non-zero (`error()`, `cc.c:932-942`).

The forms `-Wc0,...` and `-Wc1,...` do NOT work: the fourth character is not a
comma, so they give `invalid option`.

## The link step

The link step runs when no `-c`, `-S`, `-E`, `-P` or `-d1` was given, no
earlier error happened, and there is at least one file to link
(`cc.c:820`). The command is (`cc.c:821-874`):

```
ld [-x] [-i] [-n] [-s] [-t] [-M] [-r] [-X] [-V] /lib/crt0.o [-e start] [ld options] -o <output> <files...> -lc
```

- `-x` (discard local symbols) is added unless `-X` is given.
- The start-up file is `/lib/crt0.o` (`STARTNAME`, `cc.c:159-161`), or
  `/lib/mcrt0.o` with `-p`, `/lib/gcrt0.o` with `-pg`, `/usr/lib/vcrt0.o`
  with `-v` (`cc.c:159-181`, `cc.c:586-589`, `cc.c:841`).
- `-e start` is added unless `-e` was given. The symbol name is literally
  `start`.
- `-o <output>` is always given: `a.out` unless `-o` was used (`cc.c:590`).
- `-lc` is added last, unless `-F` was given (`-lc_p` with `-p`, `-lcV` /
  `-lc_pV` with `-v`) (`cc.c:867-873`). nd500-ld looks for `libc.a` in `/lib`,
  `/usr/lib` and `/usr/local/lib` (see [ND500-LD.md](ND500-LD.md)).

This repository contains no ND-500 `crt0.o`, `mcrt0.o`, `gcrt0.o` or `libc.a`.
The Makefile does not define `STARTNAME`, so the host path `/lib/crt0.o` is
compiled in. Unless those files exist on the host, link by hand: compile with
`-c` or `-S` and run `nd500-ld` directly.

## Where the passes are found

The pass paths are compiled into the driver. `src/compiler/driver/Makefile`
defines them from `BINDIR`, which defaults to the absolute path of the
repository's `bin/` directory at build time:

| Define | Value from the Makefile | Default in `cc.c` when not defined |
|---|---|---|
| `CPPNAME` | `$(BINDIR)/nd500-cpp` | `/lib/cpp` (`cc.c:147-149`) |
| `PASS1NAME` | `$(BINDIR)/nd500-cc1` | `/lib/pcc1` (`cc.c:139-141`) |
| `PASS2NAME` | `$(BINDIR)/nd500-cc2` | `/lib/pcc2` (`cc.c:143-145`) |
| `ASMNAME` | `$(BINDIR)/nd500-as` | `/bin/as` (`cc.c:151-153`) |
| `LDNAME` | `$(BINDIR)/nd500-ld` | `/bin/ld` (`cc.c:155-157`) |

The prefix `nd500-` comes from `TOOLPREFIX`. These names are used because the
compiler Makefile defines `ND500` (`src/compiler/Makefile`, `-D$(TARGET)` with
`TARGET = ND500`; `cc.c:185-207`). `make install` copies the binaries
elsewhere but does not change the compiled-in paths, so an installed
`nd500-cc` still runs the passes from the repository's `bin/`.

Each path is stored in a 60-byte array (`ALTPASS`, `cc.c:89`, `cc.c:191-204`),
so the full path must be shorter than 60 characters. What happens with a longer
`BINDIR` depends on the host C compiler (not verified).

The driver runs each program with `execve()` using the full path, and the
program's `argv[0]` is the short name (`cpp`, `cc1`, `cc2`, `as`, `ld`)
(`cc.c:1015-1016`). If a program cannot be run the child prints
`Can't find <path>` (`cc.c:1017-1019`).

### `-B<prefix>`

`-B<prefix>` replaces all five paths with `<prefix>` followed by `cc1`, `cc2`,
`cpp`, `as` and `ld` (`cc.c:551-585`). The `nd500-` part is not added, so
give it in the prefix:

```bash
bin/nd500-cc -B/opt/nd500/bin/nd500- -S hello.c   # runs /opt/nd500/bin/nd500-cc1 etc.
```

- `-B` with nothing after it uses the prefix `/usr/c/o` (`cc.c:405-406`).
- A prefix longer than 54 characters gives
  `-B argument string too long`; the driver then does not link and exits
  non-zero (`cc.c:407-409`).
- A second `-B` gives `-B overwrites earlier option` (`cc.c:402-403`).

## cpp options

`nd500-cpp` (`src/compiler/preprocessor/cpp.c`, "Version: 1.8") is called as
`cpp [options] [input [output]]`. Options and file names may be mixed. The
first file name is the input (default standard input), the second the output
(default standard output); a third gives `extraneous name` (`cpp.c:1157-1175`).

| Option | Effect | Source |
|---|---|---|
| `-D<name>` | Define `<name>`; `-D<name>=<value>` gives it a value. Plain `-D` is ignored. At most about 40 | `cpp.c:1124-1131`, `cpp.c:180` |
| `-U<name>` | Remove a predefined name | `cpp.c:1132-1138`, `cpp.c:1231-1235` |
| `-I<dir>` | Search `<dir>` for `#include` files. At most 8; a directory that does not exist, or is not a directory, is ignored with a warning | `cpp.c:1139-1145` |
| `-C` | Keep comments | `cpp.c:1123` |
| `-P` | Do not write `# <line> "<file>"` lines | `cpp.c:1120`, `cpp.c:226` |
| `-E` | Accepted, no effect | `cpp.c:1121` |
| `-R` | Allow recursive macros | `cpp.c:1122` |
| `-V` | Print the cpp version line | `cpp.c:1149-1151` |
| `-` | Accepted, no effect (so the driver's `-` output argument means standard output) | `cpp.c:1152` |

Any other option prints `unknown flag` but is not fatal: the error count is
reset after the options are read (`cpp.c:1153-1155`, `cpp.c:1180`).

- Search order for `#include <...>`: the `-I` directories, then
  `/usr/include` (`cpp.c:1186`). `/usr/include` is the HOST's directory; the
  ND-500 headers under `src/include/` are not searched unless given with `-I`.
  (The `/usr/include` line is inside `# if unix`; the string is present in the
  built `nd500-cpp`, so the host compiler defined `unix`.)
- Predefined names: `nd500`, `ndix`, `NDIX`, and, when built with `unix`
  defined, `unix` and `UNIX` (`cpp.c:1214-1223`). The driver does not add
  `-Dnd500` for the native driver name (only for a driver named `c68`,
  `cc.c:640-641`).
- Exit status: the number of errors after the options were read (`cpp.c:1243`);
  a missing input file or an output file that cannot be created exits 8
  (`cpp.c:1160`, `cpp.c:1172`).

## cc1 options

`nd500-cc1` reads preprocessed C from the first file name (default standard
input) and writes intermediate code to the `-o` file (default standard
output) (`cc1/scan.c:76-143`). It exits 0, or 1 if there were errors
(`cc1/code.c:849-852`).

Options are read by two loops over the whole command line:

1. `main()` in `cc1/code.c:799-823` looks only at words that start with `-X`
   and checks each following letter: `r`, `P`, `g`, `V`.
2. `mainp1()` in `cc1/scan.c:81-143` looks at every word that starts with `-`
   and checks EVERY letter after the `-`, including the `X`. Letters with no
   case are ignored silently.

So `-Xg` is seen by both loops, and letters written after `-X` also act as
the `mainp1()` flags below (`-Xa` equals `-a`).

| Option | Effect | Source |
|---|---|---|
| `-Xg` | Emit DBX stab records (`gdebug`) | `code.c:813-815`, `code.c:317-320`, `stab.c` |
| `-XP` | Profiling code (`proflag`) | `code.c:809-811`, `code.c:299-302` |
| `-XV` | Print the cc1 version line | `code.c:817-819` |
| `-Xr` | Print `Release: NDIX 1.1` (from `main()`) and `Release: ACE cc for nd500 NDIX 1.1` (from `mainp1()`) | `code.c:804-807`, `code.c:23`, `scan.c:90-93` |
| `-o <file>` | Output file. A second `-o` gives `multiple -o options` | `scan.c:121-128` |
| `-a` | Print the intermediate-code names to standard output INSTEAD of writing the intermediate code; `-aa` does both | `scan.c:100-102`, `code.c:39-57` |
| `-A` | Print the node count; `-AAA` also traces node allocation | `scan.c:94-96`, `common/mcommon.c:337-427` |
| `-b` | Trace `buildtree()` calls and the trees built | `scan.c:103-105`, `trees.c:58`, `trees.c:517` |
| `-c` | Trace conversions on assignments | `scan.c:106-108`, `trees.c:1139`, `trees.c:1198` |
| `-d` | Trace declarations | `scan.c:109-111`, `pftn.c:46-525` |
| `-e` | Print each expression tree | `scan.c:112-114`, `trees.c:1680` |
| `-i` | Trace initialisers | `scan.c:118-120`, `pftn.c:792-1145` |
| `-l` | Library mode: write a `lib <name>` line for each exported name | `scan.c:97-99`, `local.c:814-815` |
| `-t` | Trace type matching (`tymatch`) | `scan.c:129-131`, `trees.c:1302` |
| `-x` | Sets `xdebug`, which cc1 never reads: no effect | `scan.c:132-134` |
| `-w` | No effect: cc1 has no `w` case and its `Wflag` is never set | `cc1/xdefs.c:72` |

The trace output goes to standard output. When cc1 writes its intermediate
code to standard output (no `-o`) the two are mixed.

Pass cc1 options through the driver with `-W0`, for example
`nd500-cc -S -W0,-e hello.c`.

## cc2 options

`nd500-cc2` reads intermediate code from the first file name (default
standard input) and writes ND-500 assembly to the `-o` file (default standard
output) (`cc2/reader.c:285-298`, `cc2/reader.c:233-238`). Options are parsed
in `p2init()` (`cc2/reader.c:139-245`), one letter at a time after each `-`.
An unknown letter is fatal: `compiler error: bad option: <c>`, exit 1
(`reader.c:229-230`, `common/mcommon.c:195-220`).

| Option | Effect | Source |
|---|---|---|
| `-o <file>` | Output file. A second `-o` gives `multiple -o options` | `reader.c:187-194` |
| `-w`, `-W` | Suppress warnings | `reader.c:220-223`, `common/mcommon.c:251-255` |
| `-V` | Print the cc2 version line | `reader.c:225-227` |
| `-l` | Before each expression, write `#	line <n>, file <name>` into the assembly | `reader.c:179-181`, `reader.c:356`, `local2.c:89-91` |
| `-e` | Print each expression tree as it is read | `reader.c:175-177`, `reader.c:363`, `reader.c:416`, `reader.c:714` |
| `-m` | Trace template matching | `reader.c:183-185`, `match.c:390-447` |
| `-v` | Trace the `mlinit`/`mlmatch` template table lookups | `reader.c:212-214`, `match.c:621-697` |
| `-s` | Trace shape matching (`tshape`) | `reader.c:200-202`, `match.c:88` |
| `-t` | Trace type matching (`ttype`) | `reader.c:204-206`, `match.c:207` |
| `-r` | Trace register allocation | `reader.c:196-198`, `allo.c:108-497` |
| `-a` | Trace `rallo()` | `reader.c:167-169`, `order.c:524` |
| `-u` | Trace Sethi-Ullman numbering | `reader.c:208-210`, `order.c:250-296` |
| `-O` | Trace `order()` | `reader.c:159-161`, `reader.c:853`, `reader.c:1082` |
| `-S` | Print storage information | `reader.c:163-165`, `reader.c:1170` |
| `-A` | Print the node count; `-AAA` also traces node allocation | `reader.c:151-153`, `common/mcommon.c:337-427` |
| `-x` | Machine-dependent debugging: prints trees, and writes `->N<-` type markers into the assembly output | `reader.c:216-218`, `local2.c:479`, `local2.c:557`, `local2.c:588` |
| `-M` | Sets `mmdebug`, which nothing reads: no effect | `reader.c:155-157` |
| `-c` | Sets `cdebug`, which nothing in cc2 reads: no effect | `reader.c:171-173` |

The trace output (`printf`) goes to standard output; under the driver the
assembly goes to a file, so the traces appear on the terminal. Exit status is
the number of errors (`local2.c:1410-1412`, `reader.c:383`).

Pass cc2 options through the driver with `-W1`, for example
`nd500-cc -S -W1,-e,-m hello.c`. Do not pass `-o` this way: the driver already
gives `-o`, and cc2 would take the following word (the input file) as a second
output file.

## Exit status

The driver exits with `eflag` (`dexit()`, `cc.c:929`):

- 0: everything ran without error.
- Each driver error message (`error()`, `cc.c:932-942`) and each failing cpp,
  cc1, cc2 or assembler run adds 1 (`cc.c:667-670`, `cc.c:711-714`,
  `cc.c:752-755`, `cc.c:809-812`). The status is a count, not the pass's own
  exit code. A failing pass also stops the link step.
- The linker's exit code is OR-ed in (`cc.c:876`).
- 8: a pass was killed by a signal (`<prog>: Fatal error in <path>`,
  `cc.c:1027-1031`), or `-o` named a `.c` or `.o` file (`cc.c:342-345`).
- 1: `Illegal -e construct`, `Illegal -u construct`, too many files, or the
  temporary file could not be created (`cc.c:311-312`, `cc.c:383-384`,
  `cc.c:535-536`, `cc.c:543-544`, `cc.c:604-605`).
- 100: interrupted by SIGINT or SIGTERM (`idexit()`, `cc.c:908-914`).

Driver error messages go to standard output, or to standard error with `-E`
(`cc.c:938-939`).

## Examples

```bash
# Assembly only: writes hello.s in the current directory
bin/nd500-cc -S hello.c

# Object file only: writes hello.o
bin/nd500-cc -c hello.c

# Preprocess to standard output / to hello.i
bin/nd500-cc -E hello.c
bin/nd500-cc -P hello.c

# Keep the intermediate code (hello.i) and the assembly (hello.s)
bin/nd500-cc -d -S hello.c

# Stop after cc1: hello.i holds the intermediate code
bin/nd500-cc -d1 hello.c

# Show every command the driver runs
bin/nd500-cc -V -S hello.c

# Debug information (DBX stabs)
bin/nd500-cc -g -S hello.c

# Macros and include directories for cpp (the directory must exist)
bin/nd500-cc -S -DDEBUG -Isrc/include hello.c

# cc2 expression and match traces
bin/nd500-cc -S -W1,-e,-m hello.c

# Compile, then link by hand (nd500-ld adds no start-up file and no library)
bin/nd500-cc -c hello.c
bin/nd500-ld hello.o -o hello
```

Running the passes by hand:

```bash
bin/nd500-cpp hello.c hello.cpp.i          # preprocess
bin/nd500-cc1 -Xg hello.cpp.i -o hello.ic  # C -> intermediate code
bin/nd500-cc2 hello.ic -o hello.s          # intermediate code -> assembly
bin/nd500-as hello.s -o hello.o
```

## See also

- [Introduction.md](../../../Introduction.md) - compiler internals
- [ND500-AS.md](ND500-AS.md) - assembler
- [ND500-LD.md](ND500-LD.md) - linker
