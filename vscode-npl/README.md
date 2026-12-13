# ND Languages for VS Code

Write **NPL**, **MAC** and **PLANC** - the programming languages of the Norsk Data ND-100 and ND-500 computers - in a
modern editor, and see what your program prints on the real machines' emulators without leaving it.

| Language | What it is | What the extension gives you |
|---|---|---|
| **PLANC** | ND's high-level systems language (PLANC-100, PLANC-500) | errors as you type, the ND-500 assembly, ND-100 assembly or C code beside your source, and **run on the PC, the ND-500 and the ND-100**, one at a time or all three compared |
| **NPL** (NORD PL) | the system language SINTRAN III is written in, on the ND-100 | errors as you type, outline, go to definition, hover, completion, the MAC text and the address listing beside your source, compile / assemble / run, **debugging with breakpoints** in nd100x |
| **MAC** | the ND-100 assembler | colouring and hover help |

NPL and PLANC are two different languages; the extension knows each one separately.

## Why it exists

The ND compilers ran on the ND machines themselves. To try one line of PLANC you had to boot SINTRAN, start the
editor, run the compiler, load the result and run it - in an emulator that is several minutes of typing at a terminal.

This extension does that chain for you, from one button, with **new compilers** written to behave exactly like the
real ones:

- `planc` (this repository) gives the same error messages as the real PLANC compilers and makes code for the ND-500,
  the ND-100 and the PC.
- `npl` and `mac` (this repository) give the same output as the real NPL compiler and MAC assembler, checked against
  them byte for byte.
- The runs on the ND-500 and the ND-100 use the **real ND libraries and the real ND linker** (PLANC-LIB, BRF-LINKER,
  PLANC-1BANK) under the emulators `nd500x` and `nd100x`, so what you see printed is what the machine prints.

## Commands

Everything is in the command palette (`Ctrl+Shift+P`). Most commands also have a button on the editor's title bar when
a file of that language is open.

### PLANC

| Command | Button | What it does | Needs |
|---|---|---|---|
| NDL: PLANC: run on PC | play | Compiles the file to C, builds it with your C compiler and runs it in a terminal. It prints what the real PLANC-500 program prints on the ND-500. | a C compiler (see Dependencies) |
| NDL: PLANC: run on ND-500 | yes | Compiles for the ND-500, assembles with `nd500-as`, links with the real PLANC-LIB and runs it under `nd500x` in a SINTRAN folder of its own. | WSL on Windows, the ND-500 tools |
| NDL: PLANC: run on ND-100 | yes | Compiles for the ND-100, assembles with `nd100-as`, boots SINTRAN III on `nd100x` from a copy of the pack image, loads the program with the real BRF-LINKER and PLANC-1BANK and runs it. With `planc.nd100.keepMachine` on (the default) the first run boots SINTRAN and leaves it up; the next runs use it and do not boot (`planc-run --keep-machine`). With it off, every run boots SINTRAN. | WSL on Windows, the ND-100 tools |
| NDL: PLANC: debug on the ND-100 (F5, debug type `planc`) | | The same run with the debugger of nd100x on: breakpoints and stepping on PLANC lines, the assembly view follows the stopped line. See "Debugging PLANC on the ND-100". | the ND-100 tools; tried on Linux / WSL |
| NDL: PLANC: debug on the ND-500 | | Starts a `planc` debug session on the ND-500 (port 4512): `planc-run --on 500 --debug PORT` compiles with `-g`, links with a source map and starts nd500x with its debugger waiting; VS Code attaches with that map. Breakpoints and stepping on PLANC lines. The settings are those of run on ND-500 (`planc.nd500.*`). | WSL on Windows, the ND-500 tools |
| NDL: PLANC: debug on PC (gdb) | | `planc-run --on host --debug 4613` builds the program with `planc -g` and the C compiler with `-g -O0` and starts it under gdbserver; when gdbserver listens, a session of VS Code's C debugger starts gdb and connects. Output goes to the output "PLANC debug"; the program reads nothing (its input is closed). One session at a time. | the C/C++ extension (`ms-vscode.cpptools`), gdb and gdbserver (`planc.tools.gdb`, `planc.tools.gdbserver`) |
| NDL: debugger radix (octal, decimal or hex) | | Switches the PLANC debug session that is running to octal (`177773B`), decimal (`-5`) or hex (`0FFFBH`). Only that session; a new session starts in `ndlang.debug.radix`. | a running PLANC debug session |
| NDL: PLANC: run on all three (PC, ND-500, ND-100) and compare | yes | The three runs one after the other. The output panel **"PLANC run"** shows each one live as it goes; at the end one page shows the three outputs and, for each pair of machines, "the same" or the first line that differs. | all of the above |
| NDL: PLANC: show ND-500 assembly beside | yes | The ND-500 assembly planc makes from the text in the editor, in a view beside it, made with `planc -g`: the cursor in the source lights up its assembly lines, and the other way round. Updated as you type, saved or not. | nothing extra |
| NDL: PLANC: show ND-500 listing beside (addresses and bytes from nd500-as) | | The ND-500 assembly of the view above, assembled with `nd500-as` (`planc.nd500.assembler`) in a temporary folder: every line with its address and its bytes. Made again 250 ms after you stop typing. The cursor in the source lights up its listing lines. | WSL on Windows, nd500-as |
| NDL: PLANC: show ND-100 assembly beside | yes | The same for the ND-100, made with `planc -g`: the cursor in the source lights up its assembly lines, and the other way round (see "The source line and its assembly" below). | nothing extra |
| NDL: PLANC: show C code for the PC beside | yes | The C code that "run on PC" builds, made with `planc -g --emit c`: its `#line` lines give the same highlight as the assembly views. | nothing extra |

| NDL: open a crash dump in the debugger | on the page of a `.DUMP` file | Opens the dump of an ended ND-100 or ND-500 program where it stopped. See "Looking at a crash dump". | nd100x or nd500x built with the debugger |

Errors appear in the **Problems panel** (`Ctrl+Shift+M`) while you type, from `planc --lsp`. `F8` / `Shift+F8` go to
the next / previous error. Hover over a keyword for its explanation.

**Input:** on the PC the program reads from the terminal. On the ND-500 and the ND-100 it reads the terminal of the run
too (`planc-run --terminal`), unless the settings `planc.nd500.input` / `planc.nd100.input` give fixed lines: then it
reads those lines. Run on all three reads no terminal: the PC program reads nothing, the ND runs read the lines of
those settings.

### C for the ND-100 and the ND-500

| Command | Button | What it does | Needs |
|---|---|---|---|
| NDL: C: show ND-100 assembly beside | yes | Compiles the saved C file with the ND-100 C compiler, stopped at assembly text, and shows the text in a read-only view beside the C file. Made again each time you save. | WSL on Windows, the ND-100 C compiler |
| NDL: C: show ND-500 assembly beside | yes | The same with the ND-500 C compiler (pcc-nd500). | WSL on Windows, the ND-500 C compiler |

The compiler's errors and warnings go to the **Problems panel** with their line, marked "ND-100 C" or "ND-500 C". When
the compiler writes no assembly, the view shows its messages and the command line it ran.

The command lines, run in a new temporary folder (on Windows inside WSL, with the paths written as WSL paths):

    nd100-nd-bsd-pcc -S -g /path/to/FILE.c  # writes FILE.s in the current folder
    nd500-cc -S -g /path/to/FILE.c          # writes FILE.s in the current folder; it ignores -o together with -S

`-g` puts the line marks into the text, so the cursor in the C file lights up its assembly lines and the other way
round (next section).

### The source line and its assembly

In the views made with line information, the line the cursor is on lights up on the other side, in the theme's colour
for a highlighted range (`editor.rangeHighlightBackground`):

- the cursor in the source: the assembly lines its code became are lit, and the first of them is scrolled into view;
- the cursor in the assembly: the source line that assembly line belongs to is lit, and so is all of that line's code.

When a view is made again (typing, a save), its highlight is set again from the cursor that set it last, in the source
or in a view, whichever editor has the focus. Without that, VS Code moves the old highlight along with the change of
text, onto lines that are not the code of the cursor line.

Which views have it:

| View | Line information | Highlight |
|---|---|---|
| NDL: PLANC: show ND-100 assembly beside | `planc -g --target 100`: `.stabn 68,0,LINE,LgN` | yes |
| NDL: C: show ND-100 assembly beside | `nd100-nd-bsd-pcc -g -S`: `.stabn 68,0,LINE,LLn`, LINE in decimal | yes |
| NDL: C: show ND-500 assembly beside | `nd500-cc -g -S`: `.stabd 0104,0,LINE`, LINE in **octal** | yes |
| NDL: PLANC: show ND-500 assembly beside | `planc -g --target 500`: `.stabd 0104,0,LINE`, LINE in **octal** (the form of `nd500-cc`) | yes |
| NDL: PLANC: show C code for the PC beside | `planc -g --emit c`: `#line N "FILE"` in front of every C line of source line N | yes |
| NDL: NPL: show MAC text beside | none in the MAC text (it is the text of the real compiler); `npl --map=FILE` writes the NPL line of every MAC line into a file of its own, and the view reads it | yes |
| NDL: NPL: show address listing beside | each row of `mac -L` starts with `FILE:LINE`, the MAC line it came from, and that line has its NPL line from the map | yes |

How the lines are matched: the code of source line N is the assembly from a mark of line N to the line before the next
mark. One source line can have several marks (the line of a FOR: its start, and its step at the end of the loop), so several pieces of assembly. Code
before the first mark of a function belongs to no line, and nothing is lit for it: that is the setup code of the
function (the call of `csav` on the ND-100, `ents` on the ND-500, the `_5ENTR` call of a PLANC routine). A piece also
stops where the next function or its data starts (`#ENDFTN` on the ND-100 C, `.set LFUn` on the ND-500 C, `LpN:`, `LtN:`,
`LrN:` and `.globl` in the PLANC ND-100 text, `planc_syncN_t:` and `.data` in the PLANC ND-500 text), so the last line
of one function does not take in the head of the next.
A source line with no mark (an empty line, or a line that makes no code, such as a declaration) lights
up nothing.

The C text for the PC has a `#line` in front of **every** C line of a source line, not one in front of the first: the
C compiler numbers the line after a `#line` with its number and counts on from there, so the second C line of one
statement would otherwise count as the next PLANC line (for gdb too). After the body of each routine stands a `#line`
back to the C file itself (its number is the line after it): the exit of the routine and the head of the next one belong
to no PLANC line. The `#line` lines name the temporary copies the view runs planc on. A PLANC line whose only code is
labels no jump names (an `ENDFOR`, often) has no C line, so it lights up nothing there.

The NPL views have no marks to read: the view runs `npl --messages=modern --map=FILE -` and takes the line of each MAC
line from FILE (one number per MAC line; 0, or no number, for none). The empty first line and the `%`, `)LINE`, `%` end
that the view leaves out are taken out of the list too, and the message lines on top belong to no line.

The mark lines stay in the view: you read the assembly as the compiler wrote it, with every symbol and stab. Each mark
line belongs to the piece it starts.

The compiler names come from `ndlang.c.nd100.compiler` and `ndlang.c.nd500.compiler`. The ND-500 C compiler only takes
the old C form of function heads (`int add(a, b) int a, b; { ... }`): a head with types in the brackets gives
"syntax error". What was measured: `docs/measurements/c-compilers-assembly-and-lines-2026-11-21.md`.

**Only in folders you mark as ND C.** Every C project on the computer uses the same language, C, so the extension does not
put these commands on every C file. They appear in the command palette and on the title bar of a C file only when the
open folder says it holds ND C programs: set `ndlang.c.ndFolder` to true in the folder's settings
(`.vscode/settings.json`: `"ndlang.c.ndFolder": true`), or pick "yes" for "This folder holds ND C programs" in the
settings window, which writes it there. A setting was picked over a language of its own for ND C because a C file then
keeps the C colouring and the C tools you already have; a language of its own would have had no colouring and would have
taken those tools away from the file.

### NPL and MAC

| Command | Button | What it does |
|---|---|---|
| NDL: NPL: show MAC text beside | yes | The MAC text the compiler writes for the text in the editor, in a read-only view. Updated 250 ms after you stop typing, saved or not. Errors stand at the top as `%` comment lines. |
| NDL: NPL: show address listing beside | yes | The address listing (`mac -L`): for each MAC line the octal address, the octal words, the characters of a text string, the symbol and the statement. |
| NDL: NPL: compile | | `npl --messages=modern --map=NAME.map NAME.npl NAME.mac`; writes `NAME.mac` and `NAME.map` next to the source. |
| NDL: NPL: assemble (compile first for an NPL file) | | then `mac -b NAME.bpun [-e ENTRY] -S NAME.srcmap ...`; writes `NAME.bpun` and `NAME.srcmap`. |
| NDL: NPL: run in nd100x (compile and assemble first) | | then `nd100x --boot=bpun --image=NAME.bpun` in a terminal. |
| F5 (debug type `npl`) | | compiles, assembles, starts nd100x with its debugger and connects: breakpoints and stepping on NPL lines. See "Debugging NPL in nd100x". |

The three NPL steps are also tasks of the type `npl` (`{"type": "npl", "command": "compile", "file": "${file}"}` in
`tasks.json`). Their messages go to the Problems panel; a step that fails stops the chain.

### Settings

| Command | Button | What it does |
|---|---|---|
| NDL: settings (compilers, assemblers, emulators and paths) | gear | The compilers, assemblers, emulators and paths the extension uses, in one window, each with Browse and Check. See "How to configure". |

## Dependencies

### Inside the package (nothing to install)

| Program | Used for |
|---|---|
| `planc` | PLANC errors as you type, and the three "show ... beside" views |
| `planc-run` and the PLANC runtime library | PLANC: run on PC |
| `npl` | NPL errors, outline, hover, completion, the MAC view, NPL: compile |
| `mac` | the address listing, NPL: assemble |

### Installed by you

| What | For | Where it comes from |
|---|---|---|
| A C compiler of the same kind the runtime library was built with: **MinGW gcc** on Windows (for example w64devkit), on the PATH or in `planc.tools.cc` | PLANC: run on PC | w64devkit or another MinGW-w64 gcc |
| **WSL** (Windows only) | the ND-500 and ND-100 runs: their tools are Linux programs, started through `wsl.exe` | Windows: `wsl --install` |
| A build of **this repository inside WSL** (its `planc-run`, with `planc`, `ndlink` and `aout2brf` beside it) | the ND-500 and ND-100 runs | `cmake -S . -B BUILD` then `cmake --build BUILD` inside WSL. `planc-run` remembers where its tools were built, so leave the build folder where it is. |
| **nd500-as** | assembling for the ND-500 | the ND-500 assembler, on the PATH inside WSL |
| **nd500x** | running on the ND-500 | the nd500x repository (RetroCoreLabs) |
| A **SINTRAN folder** for nd500x and the real **PLANC-LIB.NRF** | running on the ND-500 | a SINTRAN III file tree with the PLANC-500 library from an ND system |
| **nd100-as** | assembling for the ND-100 | the ND-100 assembler, on the PATH inside WSL |
| **nd100x** | running on the ND-100, and NPL: run / debugging | the nd100x repository (RetroCoreLabs). For NPL debugging it must be built with its debugger (see below). |
| An ND-100 **pack image** with SINTRAN III, BRF-LINKER and PLANC-1BANK on it | running on the ND-100 | an ND-100 disk image. It is only read: every run works on a copy. |

What you need depends on what you use: errors, views and NPL work with the package alone; run on PC needs gcc; the
ND-500 and ND-100 runs need their row of tools.

## How to configure

### The settings window

Open it with the **gear button** on the title bar of any PLANC, NPL or MAC file, or `Ctrl+Shift+P` -> **ND-lang:
settings**.

- The settings are in groups by what they are for: NPL, MAC assembler, PLANC compiler, Run on the PC, the program
  inside WSL (Windows only), Run on the ND-500, Run on the ND-100, and C compilers. The buttons at the top jump to a group.
- Every row has a plain name, the setting's name in small grey text, one line on what it is, the value, and while
  the field is empty, what is used instead (the program inside the package, a name on the PATH, an environment variable).
- A setting marked **WSL path** holds a Linux path inside WSL. Its button is **Browse WSL...**: the file dialog opens
  in the WSL share of the distribution `wsl.exe` starts (`\\wsl.localhost\<distribution>\`), and the window fills in
  the Linux path (`/usr/...`). A file picked on a drive gets its `/mnt/<drive>/...` path. A file in the share of
  another distribution is refused, because `wsl.exe` would not find it there. Other paths get **Browse...**, which
  gives the Windows path.
- **Check** tests every row that names a program, file or folder, and marks it: a tick and **found**, a cross and
  **not found**, or a dash and **not checked** (with the reason, for example "read from the environment variable
  SINTRAN_ROOT"). A Windows path is tested on the disk, a program name on the PATH of this computer; a WSL path is
  tested inside WSL (`test -e`), a program name there with `command -v`, all in one start of `wsl.exe`. An empty
  field is checked by what it falls back to, where the window can find it.
- **Save** writes only the settings you changed, to your user settings. A value equal to the default, or an emptied
  field, removes the setting instead of writing it, so the default applies. **Cancel**, or closing the window,
  throws the changes away.
- When the settings of the open folder set a value too, the row says so: that value wins over the user settings.
- **Open settings.json** opens the settings file itself.

The normal VS Code settings page (`Ctrl+,`, search for `planc` or `npl`) shows the same settings.

### Setting up on Windows, step by step

1. Install the package: `code --install-extension nd-lang-win32-x64-0.5.0.vsix`, then reload VS Code. For VS Code windows
   opened INSIDE WSL (Remote - WSL), install the Linux package there too, from a WSL shell:
   `code --install-extension nd-lang-linux-x64-0.5.0.vsix`. In a WSL window everything runs on the Linux side, so the
   ND-500 and ND-100 runs need no `planc.wsl.runProgram`.
2. **Errors and views:** open a `.PLNC` or `.npl` file. Nothing else is needed.
3. **Run on PC:** put MinGW gcc on the PATH, or set `planc.tools.cc` to it. Press the play button on a PLANC file.
4. **Run on ND-500 and ND-100:** in WSL, build this repository and install nd500-as, nd500x, nd100-as and nd100x
   (see Dependencies). Then open the settings window and fill in:
   - `planc.wsl.runProgram` - the `planc-run` of the WSL build;
   - `planc.nd500.nd500x`, `planc.nd500.sintranRoot`, `planc.nd500.plancLib`;
   - `planc.nd100.nd100x`, `planc.nd100.image`.

   Press **Check**: every one must say found. Press **Save**.
5. Try it: open a PLANC program and run **PLANC: run on all three**. The "PLANC run" panel shows the three runs as
   they happen, then the comparison page opens.

On Linux the same settings are plain Linux paths and no WSL is involved; `planc.wsl.runProgram` is not used.

### All settings

**PLANC in the editor**

| Setting | Default | Meaning |
|---|---|---|
| `planc.serverPath` | empty | The planc program, started with `--lsp`. Empty: the one inside the package, else `planc` on the PATH. |
| `planc.target` | 500 | The machine the source is checked for in the editor: 500 or 100. It sets what `$TARGET-MACHINE` gives. |
| `planc.includePaths` | empty | Folders for `$INCLUDE` files, after the folder of the file itself. A relative folder is taken from the first workspace folder. |

**PLANC: running programs**

| Setting | Default | Meaning |
|---|---|---|
| `planc.tools.run` | empty | The planc-run program for run on PC. Empty: the one inside the package, else `planc-run` on the PATH. |
| `planc.tools.cc` | gcc | The C compiler run on PC builds the program with. |
| `planc.tools.gdb` | empty | The gdb of PLANC: debug on PC. Empty: the gdb in the folder of `planc.tools.cc` when that is a path (w64devkit has `gdb.exe` beside `gcc.exe`), else gdb on the PATH. |
| `planc.tools.gdbserver` | empty | The gdbserver the program runs under in PLANC: debug on PC. Empty: the one in the folder of `planc.tools.cc` when that is a path, else gdbserver on the PATH. |
| `planc.wsl.runProgram` | empty | Windows only: the planc-run program inside WSL, for run on ND-500 and run on ND-100. Required for those two on Windows. |

**PLANC on the ND-500** (on Windows: paths inside WSL)

| Setting | Default | Meaning |
|---|---|---|
| `planc.nd500.nd500x` | empty | The nd500x emulator. Empty: the environment variable `ND500X`. |
| `planc.nd500.sintranRoot` | empty | The SINTRAN folder nd500x runs in; each run gets a new, empty user folder. Empty: `SINTRAN_ROOT`. |
| `planc.nd500.plancLib` | empty | The real `PLANC-LIB.NRF`. Empty: `NDLINK_PLANC_LIB`. |
| `planc.nd500.assembler` | empty | nd500-as. Empty: `ND500_AS`, else `nd500-as` on the PATH. |
| `planc.nd500.libraries` | empty | More libraries, linked before PLANC-LIB (for example `MON-CALL-LIB-A00.NRF` for MONITOR_CALL). |
| `planc.nd500.input` | empty | The lines the program reads on the ND-500, one per entry; after them it reads EXIT. |

**PLANC on the ND-100** (on Windows: paths inside WSL)

| Setting | Default | Meaning |
|---|---|---|
| `planc.nd100.nd100x` | empty | The nd100x emulator. Empty: `ND100X`. |
| `planc.nd100.image` | empty | The pack image with SINTRAN III, BRF-LINKER and PLANC-1BANK. Only read; every run works on a copy. Empty: `ND100_IMAGE`. |
| `planc.nd100.assembler` | empty | nd100-as. Empty: `ND100_AS`, else `nd100-as` on the PATH. |
| `planc.nd100.input` | empty | The lines typed at the program on the ND-100, one per entry. |
| `planc.nd100.keepMachine` | true | Run on ND-100 uses one SINTRAN that stays up between runs (`planc-run --keep-machine`): the first run boots it, the next ones do not. After every run the files it left are deleted; a machine that is not as it was after its log in is stopped and the next run boots a new one. It stops by itself after an hour. Off: every run boots SINTRAN from a copy of the pack. Debugging always boots a machine of its own. |

**The PLANC debugger**

| Setting | Default | Meaning |
|---|---|---|
| `ndlang.debug.radix` | octal | The radix the PLANC debugger shows whole numbers in on the ND-100 and the ND-500 (variables, registers, addresses, frame names, logpoints): octal with the B suffix (`177773B`), decimal (`-5`) or hex with the H suffix (`0FFFBH`). A REAL is always decimal. NDL: debugger radix switches a running session. |

**NPL and MAC**

| Setting | Default | Meaning |
|---|---|---|
| `npl.serverPath` | empty | The npl program, started with `--lsp`. Empty: the one inside the package, else `npl` on the PATH. The server restarts when this changes. |
| `npl.tools.mac` | empty | The mac assembler. Empty: the one inside the package, else `mac` on the PATH. |
| `npl.tools.nd100x` | empty | The nd100x emulator for NPL: run and debugging. Empty: `nd100x` on the PATH. |
| `npl.entry` | empty | The start address for NPL: assemble (`mac -e`): an octal number or a name, for example `S` for `SUBR S`. |
| `npl.preview.position` | right | Where the MAC view opens: `right` or `left`. |
| `npl.debug.port` | 4711 | The port of nd100x's debugger when the launch configuration names none. |

**C compilers** (on Windows: paths inside WSL, or names on the PATH there). No command uses these yet; compiling a
`.c` file for the ND-100 and the ND-500 comes next. The defaults are the names the tools have when installed in WSL.

| Setting | Default | Meaning |
|---|---|---|
| `ndlang.c.nd100.compiler` | nd100-nd-bsd-pcc | The C compiler for the ND-100 (the pcc driver that runs ccom). |
| `ndlang.c.nd100.assembler` | nd100-as | The assembler for the ND-100 C compiler's output. |
| `ndlang.c.nd500.compiler` | nd500-cc | The C compiler for the ND-500 (pcc-nd500). |
| `ndlang.c.nd500.assembler` | nd500-as | The assembler for the ND-500 C compiler's output. |
| `ndlang.c.ndFolder` | false | The open folder holds ND C programs: the two C commands are offered on its C files. Kept in the folder's settings. |

## File types

| Language | Extensions |
|---|---|
| PLANC | `.plnc`, `.PLNC` |
| NPL | `.npl`, `.NPL`, `.SYMB` |
| MAC | `.mac`, `.MAC` |
| MAC address listing | `.lst` |
| ND-100 assembly (nd100-as) | `.s`, `.asm`, `*.nd100.s` |
| ND-500 assembly (nd500-as) | `*.nd500.s`, `.s500` |

The old separate PLANC extension (0.1.0) also claimed `.SYMB`. It is replaced by this one; if it is still installed,
uninstall it, or fix the language in your settings: `"files.associations": { "*.SYMB": "npl" }`.

**The old ND-100 assembly extension (`vscode-nd-dev`, language `ndasm`) must be uninstalled.** Its colouring and hover
are now part of this extension, and both claim `.s` and `.asm`, so with both installed VS Code picks one of them for
each file. ND-500 assembly has its own endings and never takes a plain `.s` file; a plain `.s` file is ND-100 assembly.

The assembly views beside the source (PLANC: show ND-100 / ND-500 assembly beside, C: show ND-100 / ND-500 assembly
beside) open in these two languages, so they are coloured and have the hover too.

What the hover shows:

- **ND-100**: every instruction of `nd100-definitions` (153) with its one-line summary, its register-transfer
  formula, opcode, category, flags, the code of its examples and the manual and page that describe it (the
  manual's own text is not copied); the register words of the register instructions (`sa`, `dd` ...), the internal registers of TRA / TRR
  (`sts`, `pcr` ...), the skip conditions (`eql`, `lss` ...) and the shift and bit words. A word that nd100-as
  knows but `nd100-definitions` does not describe (`halt`, `ad1`, `adc`, `cld`, `cm1`, `cm2`, `shr`, the
  directives) shows only its class and value in nd100-as and the line of the table it comes from.
- **ND-500**: every instruction the ND-500 Reference Manual (ND-05.009.4) describes shows the number and heading
  of its section, and the operation as a short formula where the manual gives one (the manual's own text is not
  copied: read the section). Every instruction also shows what nd500-as accepts: the data types allowed in front
  of it, the kind of each operand (nd500-as literals.h) and the class nd500x gives it. The data type words (`bi` `by` `h` `w` `f` `d`) have their
  meaning. The hover says when there is no description; nothing is made up.

## Debugging NPL in nd100x

F5 on an NPL file (debug type `npl`) compiles and assembles it, starts `nd100x --boot=bpun --image=NAME.bpun -d -p PORT`
and connects VS Code to the port. The launch request carries `NAME.srcmap`, the line table `mac -S` wrote, so
breakpoints and stepping are on NPL lines and the stack shows the NPL file. The debugger is the one inside nd100x
(libdap); the extension has no adapter of its own. Launch configuration attributes: `program`, `mapFile`,
`sourceFile`, `stopOnEntry`, `build` (false: do not compile and assemble first), `port`.

Needs an nd100x built **with the debugger**, from the `main` branch of nd100x with libdap at commit `aa33549` or later.
The session test has only been run on Linux (WSL); the Windows builds of nd100x list `-d` in `--help` but have not been
tried with it. A source map names the file with the path `npl` was given and the debugger reads it back, so one system
must see all the paths. Set `npl.tools.nd100x` to that program.

## Debugging PLANC on the ND-100

F5 on a PLANC file (debug type `planc`), or **PLANC: debug on the ND-100**, runs the program under SINTRAN III on nd100x
with the debugger of nd100x on, and stops on your breakpoints in the PLANC source. What happens:

1. `planc-run --on 100 --debug PORT` compiles the file with the line entries (`planc --target 100 -g`), assembles it,
   makes the BRF object and the source map (`aout2brf -S`: each source line and the address of its first word),
   and starts nd100x with its debugger on PORT (default 4712, attribute `port`). The CPU waits at address 0.
2. VS Code connects and attaches with that map, the source, and "the program of the first stop": from the first
   breakpoint that stops on, breakpoints and steps belong to that program only (its level and page table), so a step
   does not end in SINTRAN or in another program.
3. The extension tells the CPU to go: SINTRAN boots (about half a minute), the program is loaded with the real
   BRF-LINKER and PLANC-1BANK, and started. It stops on the first breakpoint it reaches.
4. On every stop the ND-100 assembly view beside the source (PLANC: show ND-100 assembly beside) lights the code of the
   stopped line, as the cursor does.

The addresses: the map holds the offsets in the unit plus where the linker put it. The program is the first unit the
BRF-LINKER loads, and the first unit is loaded at 0 (measured, `docs/measurements/nd100-debug-path-2026-11-21.md`);
after the load `planc-run` reads the linker's own text again and stops with an error if the unit was put elsewhere.
What the program prints is in the output "PLANC debug". The settings are those of run on ND-100 (`planc.nd100.*`).

Limits: Linux, or VS Code in WSL, is the way that was tried (one breakpoint and two steps, `tests/nd100debug/`). On
Windows the session goes through `wsl.exe` and changes the file paths between the Windows and the WSL form; that was
not tried. One source file only, as for run on ND-100.

## Looking at a crash dump

A program that a fault ended in the shell of nd100x or nd500x leaves a dump, `NAME-001.DUMP`. Opening that file in VS
Code shows a page with a link that opens it in the debugger; the explorer's menu and **NDL: open a crash dump in the
debugger** do the same. Registers, memory, the stack and the text of the stop are there; nothing runs and nothing can be
changed. The extension starts `nd100x --dump FILE --dap PORT` or `nd500x --dump FILE --dap PORT` (the first line of the
dump says which machine) and stops it when the session ends. In `launch.json` it is the attribute `dump`, in debug type `npl`
(`launch`, an ND-100 dump in the nd100x of `npl.tools.nd100x`) and `planc` (`attach`, both machines, the emulators of
`planc.nd100.nd100x` and `planc.nd500.nd500x`, on Windows inside WSL; empty: the name on the PATH). `mapFile` and
`sourceFile` give an ND-500 dump its names and lines.

## Using the editor

What the editor does while you write and read code, one page per task:
[writing code](../docs/plugin/writing-code.md) (colours, completion, the parameter hint, formatting),
[reading code](../docs/plugin/reading-code.md) (outline, hover, go to definition, references, rename),
[errors and lint rules](../docs/plugin/errors-and-lint.md), and
[what works in which language](../docs/plugin/features.md).

## Questions and problems

**Is there a list of all the errors?** Yes: the Problems panel (View > Problems, `Ctrl+Shift+M`). A click goes to the
line; `F8` and `Shift+F8` go to the next and previous error. The compilers go on after an error, so one run lists
several.

**I do not understand an NPL message.** Each message has the classic text of the real compiler in brackets (for
example `ERROR, ILL. ELEM`) and a plain text before it. See also `docs/tutorial-npl/16-traps.md` in this repository.

**I pressed Fix on an error and it says "language model unavailable".** Fix and Explain in the light bulb menu belong
to VS Code itself, not to this extension; they need a chat model. Use this extension's own entry, the first one (for
example "Declare 'E' as INTEGER in this routine"). Its two fixes: declare an unknown name (NPL002) and remove an ELSE,
FI or OD that closes nothing (NPL010). `Ctrl+.` opens the menu.

**Run on ND-500 or ND-100 says it needs planc.wsl.runProgram.** On Windows those two runs need the `planc-run` of a
build inside WSL. Set it in the settings window and press Check.

**Run on ND-500 / ND-100 worked yesterday and now says NOT FOUND.** If the WSL build was in `/tmp`, WSL empties it
when it restarts. Build into a folder that lasts, for example in your WSL home folder, and point the setting there. Use a
build folder of its own: `tools/run-gates.sh` turns any folder it is given into a Debug build.

**Run on all three seems to do nothing.** Look at the output panel "PLANC run": the ND-100 boots SINTRAN first, about
half a minute with no output from the program.

**F5 does nothing, or cannot connect.** Debugging needs an nd100x built with the debugger (`nd100x --help` must list
`-d`). Set `npl.tools.nd100x` to it.

**The breakpoint is grey or never hit.** Only lines that make code can stop; a declaration or a comment makes none.

**A view beside the source stopped changing.** Close it and press its button again.

## Learning the languages

- NPL: `docs/tutorial-npl/index.md` in this repository, 17 chapters, every example checked against the real compiler.
- PLANC: the tutorial programs in `tests/tutorial/` in this repository, by chapter; most have a `.out` file with what they print.

---

# For developers

## Build, package and install

```
cd vscode-npl
npm install
node scripts/package.js                       builds npl with CMake (Release), copies it into bin/, makes nd-lang-<platform>-<version>.vsix
node scripts/package.js --npl PATH            the same with an npl program that is already built
node scripts/package.js --npl PATH --planc PATH --planc-run PATH --runtime-lib FILE   with the PLANC programs already built
node scripts/package.js --target linux-x64 --npl PATH    a package for another platform (the programs must come from that platform)
code --install-extension nd-lang-win32-x64-0.5.0.vsix
```

`npm run compile` alone gives the extension code without the programs inside; `npx vsce package` then makes a package
that needs `npl` and `planc` on the PATH.

## Releases and the VS Code Marketplace

The `vscode` job in `.github/workflows/build.yml` makes the packages for linux-x64, win32-x64 and darwin-arm64 on every
run, from the programs the three build jobs made and tested. They are kept as the run's `vscode-extension` artifact and,
on a `v*` tag, attached to the GitHub release. The same job publishes them to the Marketplace on a tag, but only when the
repository has a secret named `VSCE_PAT`; without it that step is left out.

Setting up the Marketplace, once (it needs the owner's Microsoft account):

1. Sign in at <https://marketplace.visualstudio.com/manage> and create the publisher with the ID `retrocorelabs`, the
   name `publisher` in `package.json`.
2. At <https://dev.azure.com>, with the same account, open User settings, Personal access tokens, New token:
   organisation "All accessible organizations", scope Custom defined, Marketplace, Manage. Copy the token.
3. In the GitHub repository: Settings, Secrets and variables, Actions, New repository secret, name `VSCE_PAT`, the token
   as the value.
4. The next `v*` tag publishes. A version can be published once: raise `version` in `package.json` before each release
   that changes the extension.

The token expires (one year at most); when it does, the publish step fails with an authentication error and a new
token goes into the same secret.

## The language servers

`npl --lsp` and `planc --lsp` (both built from this repository) speak the protocol on standard input and output. The
extension computes no diagnostics itself: everything comes from the compilers. If a server cannot be started the
extension says so once and the colouring stays. `npl --lsp` answers `documentSymbol`, `definition`, `hover` and
`completion` from the names the compiler entered (a name is its first five characters, so `INTEGER` and `INTEG` are one
name); a 5000 line unit answers each request in about 25 ms. The hover texts are in `data/*.json`, written from the
manuals with the section they come from.

## Tests

`npm test` (from this folder) needs no VS Code and touches no editor. It uses the npl program found by `--npl PATH`,
the `NPL` environment variable, `build/win/npl.exe` or `build/npl` of this repository, or the PATH, and planc the same
way (`--planc`, `PLANC`):

- the word rules of the grammar are what `npl --grammar` says;
- the language server is started as the extension starts it; for 60 probes of `tests/npl/probes` the published
  diagnostics are the records of the compiler (`npl --messages=json`), and the outline, definition, hover and
  completion answer;
- every probe is coloured by the grammar (`vscode-textmate`, the tokenizer of VS Code) and compared with the token
  classes the compiler's lexer gives the same text (`npl --tokens`); four known differences are kept in
  `tests/grammar-test.js` with the reason for each;
- PLANC: the diagnostics of `planc --lsp` against `planc --lint`, the command lines of the run commands, the
  comparison page of run on all three, the three views, and the path conversion of the settings window; run on PC,
  ND-500 and ND-100 are run for real when their tools are found (on Windows through WSL, with the `WSL_`-prefixed
  environment variables).

`npm run test:vscode` starts a separate VS Code (its own empty user-data and extensions folders; no key or mouse event
goes to any other window), loads the extension from this folder and drives it through the VS Code API
(`tests/vscode/suite.js`). It needs the compiler in `bin/<platform>/`. A window is open for a few seconds.

`tests/dap-test.js` runs a whole NPL debugging session without VS Code. `tests/dump-dap-test.js` opens a crash dump; `npm test` runs it
with `ND100X` and `ND100_DUMP`, and with `ND500X` and `ND500_DUMP` (on Windows `WSL_` in front, the paths inside WSL).

## Compiler messages outside the editor

The same compiler prints its messages in the shape of gcc for a build tool:

```
npl --messages=modern UNIT.npl UNIT.mac UNIT.diag
UNIT.npl:464:12: error: invalid expression: 'S0' (in routine M8OIN) [NPL007; NPL-1896D: ERROR IN EXPR.  -S0-]
```

The text in square brackets carries the fixed code of the message and the words of the real compiler.
`--messages=json` gives the records the editor works from. The default form is the console text of the real compiler,
byte for byte.

## The grammars

**NPL.** The part `repository.words` of `syntaxes/npl.tmLanguage.json` (reserved words by class, registers) is written
by `scripts/gen-grammar.js` from `npl --grammar`, the compiler's own tables. Do not edit it by hand:

```
node scripts/gen-grammar.js --npl path/to/npl            write it
node scripts/gen-grammar.js --npl path/to/npl --check    the ctest npl_grammar: fails when the file is not what npl says
```

The rest (comments, `@` commands, `*` MAC lines, `@MAC` blocks, labels, numbers, strings) is the shape of a line and is
kept by hand, written only from `docs/npl/language.md`, `docs/npl/text-format.md` and the function `lex_source` in
`src/npl/compiler/npl.c`. Scopes: `comment.line.percentage` (`%` to end of line), `meta.preprocessor` (`@` commands, with the
rest of the line as `string.unquoted.argument`; an `@MAC` block runs to a line holding only `@`), the MAC text of `*`
lines and `@MAC` blocks (its own scopes: `keyword.other.mnemonic.mac`, `meta.preprocessor.mac` for `)` commands,
`comment.line.percentage.mac`, `constant.numeric.mac`, `variable.other.mac`, `string.quoted.*.mac`),
`entity.name.function` (the names after SUBR), `string.quoted.double` (`"NAME"`), `string.quoted.single` (`'text'`),
`constant.numeric` (octal by default, `&octal`, `#xy` characters), `entity.name.function.label` (a scope every theme
colours; `entity.name.label` is left white by many), `keyword.control`, `storage.type` (INTEGER ... SYMBOL),
`storage.type.declaration` (DATA BASE ESAB DISP PSID SUBR RBUS), `keyword.operator.word`, `variable.language.register`,
and the operators of `lex_source`.

**MAC.** The mnemonics (memory reference, 8 bit jump, argument instruction), the permanent symbols and the `)` commands
in `syntaxes/mac.tmLanguage.json` are written by `scripts/gen-mac-grammar.js` from `mac --grammar`, the assembler's
own tables (`node scripts/gen-mac-grammar.js --mac PATH [--check]`; the ctest `mac_grammar` runs the check). An unknown
`)` command is marked as illegal. A MAC name is significant to its last five characters, so a long name that ends in a
permanent symbol is not coloured as that symbol.

**ND-100 and ND-500 assembly.** `syntaxes/nd100asm.tmLanguage.json`, `syntaxes/nd500asm.tmLanguage.json`,
`data/asm/nd100-hover.json` and `data/asm/nd500-hover.json` are written by `scripts/gen-asm.js`; do not edit them.
The sources:

- the ND-100 descriptions: the git submodule `external/nd100-definitions` (`git submodule update --init
  external/nd100-definitions`), read with `js-yaml`: `specs/instructions/*.yaml`, `specs/cpu.yaml` (registers, the
  operand options of the instruction classes), `specs/internalregisters/*.yaml`;
- the words nd100-as knows: `data/asm/nd100-as-table.json`, read out of the nd100-as source (`nd100-instr.awk`,
  `directives.c`, `aslex.l`);
- the words nd500-as knows: `data/asm/nd500-as-table.json`, read out of the nd500-as source of pcc-nd500
  (`instrtab.h`, `oprndtab.h`, `literals.h`, `lex.l`) and nd500x (`docs/instructions/instructions.json`).

Every entry of the two tables carries the file and line it came from. The assembler sources are not in this
repository, so the tables are read again only when an assembler changes:

```
node scripts/gen-asm.js                                   write the grammars and hover files
node scripts/gen-asm.js --check                           npm test: fails when one of them is not what the script makes
node scripts/gen-asm.js --import-nd100as DIR              DIR: the nd100-as source folder
node scripts/gen-asm.js --import-nd500as DIR --nd500x DIR2  DIR: pcc-nd500/src/nd500-as, DIR2: the nd500x repository
```

The line rules follow the two lexers: `#` starts a comment (nd100-as also `//`, nd500-as also `/* */`), `;` ends a
statement, `NAME:` is a label. The old `ndasm` grammar took `;` as a comment; nd100-as does not (aslex.l), so this one
does not either. A word in the place of the instruction that the assembler does not know is marked as illegal. npm test
colours the saved output of planc and both C compilers in `tests/data` and fails on any such word.

### Known limits of the NPL colouring

- The grammar does not know `@DEC`, so it does not tell octal from decimal digits; every digit string is
  `constant.numeric`.
- Reserved words are matched in any case. A word of five or more letters is taken by its first five characters, as the
  compiler does (`INTEGER`, `INTEG` and `INTEGERX` are all `INTEG`); the shorter words must be whole.
- The register list (A X T B L D P AD TAD K Z Q O C M) is from the manual list in `language.md`; a user variable with
  one of these names (not possible per the compiler, but not checked here) would be coloured as a register.
- A label is taken as NAME and a colon at the start of a line or after a `;`. Under `@ICR` a statement may start
  elsewhere; that is not followed.
- Floating-point numbers (`#` as exponent) are not handled as one token.
- A `*` that is the multiply operator at the start of a line under `@ICR` is coloured as a MAC line.
