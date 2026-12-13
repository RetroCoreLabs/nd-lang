# Manual testing in VS Code

How a person tests the ND-lang extension (`vscode-npl`, package `nd-lang`) by hand in VS Code: the setup, where the
emulators are found, and one test per feature with what you should see. The automatic tests (`npm test`,
`tests/vscode`, the `planc_dap_*` ctest groups) check the same things from scripts; this page is for the checks that
need a person at the editor.

All setting names, commands and sample programs below were read from `vscode-npl/package.json` and the test sources
on 2026-11-23.

## 1. What you need

| Part | Where it comes from | Needed for |
|---|---|---|
| VS Code with the `nd-lang` extension | a `.vsix` made by `vscode-npl/scripts/package.js` (section 2) | everything |
| `planc`, `npl`, `mac`, `planc-run`, the PC runtime | inside the package | errors while typing, run on PC, the views |
| a C compiler | MinGW gcc (w64devkit) on Windows, gcc on Linux; setting `planc.tools.cc` | run on PC |
| WSL (Windows only) | the Linux system the emulators run in | everything on the ND-100 and the ND-500 |
| `nd500x`, `nd500-as`, a SINTRAN root, the real `PLANC-LIB.NRF` | the nd500x and pcc-nd500 repositories; the SINTRAN root folder | run and debug on the ND-500 |
| `nd100x`, `nd100-as`, `ndtool`, a pack image with SINTRAN III, BRF-LINKER and PLANC-1BANK | the nd100x and nd100-tools repositories; the pack image | run and debug on the ND-100 |

The Norsk Data files (SINTRAN root, `PLANC-LIB.NRF`, the pack image) are not in this repository.

**The package must be new.** The debugger, the ND-500 debugging and the radix choice were added on 2026-11-22 and
2026-11-23, and the version number in `package.json` is still 0.5.0. A `.vsix` made before that has the same number
but not these features. Make a fresh package before testing.

## 2. Make and install the package

From `vscode-npl/`, after a build of the tools (`build.bat` on Windows writes `build\win\`; a CMake build in WSL on
Linux):

    npm install
    npx tsc -p ./
    node scripts/package.js --target win32-x64 --npl <npl.exe> --mac <mac.exe> --planc <planc.exe> --planc-run <planc-run.exe> --runtime-lib <libplanc.a>

`--target linux-x64` makes the package for VS Code inside WSL or on Linux. Without the program options the script
builds them itself (the options are described at the top of `scripts/package.js`). Install the `.vsix` it writes in VS Code:
Extensions view, the `...` menu, "Install from VSIX...". Reload the window.

Check: the Extensions view shows "nd-lang" by retrocorelabs, and the command palette (Ctrl+Shift+P) finds commands
that start with `NDL:`.

## 3. Tell VS Code where the emulators are

All settings can be set in one form: command **`NDL: settings (compilers, assemblers, emulators and paths)`**. It has a
Browse button per path, Check (marks each row found, not found or not checked) and Save. The same settings can
also be typed into `settings.json`.

**On Windows every emulator path is a path INSIDE WSL** (`/home/...`, not `\\wsl.localhost\...`, not `C:\...`). The
extension starts the WSL copy of `planc-run` through `wsl.exe`, and that program reads the paths. The form's Browse
button turns a picked `\\wsl.localhost\<distro>\...` file into its Linux path.

| Setting | What to put there | Empty means |
|---|---|---|
| `planc.wsl.runProgram` | Windows only: the `planc-run` of a WSL build, for example `~/<build folder>/src/planc/run/planc-run` | the ND-500 and ND-100 commands do not work on Windows |
| `planc.nd500.nd500x` | the nd500x program, for example `~/repos/nd500x/build/bin/nd500x` | the variable `ND500X` |
| `planc.nd500.sintranRoot` | the SINTRAN root folder nd500x runs in (it has a `SYSTEM` folder) | `SINTRAN_ROOT` |
| `planc.nd500.plancLib` | the real `PLANC-LIB.NRF`, normally in the root's `SYSTEM` folder | `NDLINK_PLANC_LIB` |
| `planc.nd500.assembler` | `nd500-as` | `ND500_AS`, then `nd500-as` on the PATH |
| `planc.nd500.libraries` | more `.NRF` libraries, for example `MON-CALL-LIB-A00.NRF` for a program with `MONITOR_CALL` | none |
| `planc.nd500.input` | fixed lines the program reads on the ND-500, one per entry | none: the program reads what you type in the terminal of the run (4.2a) |
| `planc.nd100.nd100x` | the nd100x program, for example `~/repos/nd100x/build/bin/nd100x` | `ND100X` |
| `planc.nd100.image` | the pack image with SINTRAN III, BRF-LINKER and PLANC-1BANK; it is only read, every run uses a copy | `ND100_IMAGE` |
| `planc.nd100.assembler` | `nd100-as` | `ND100_AS`, then `nd100-as` on the PATH |
| `planc.nd100.input` | fixed lines typed at the program on the ND-100 | none: the program reads what you type in the terminal of the run (4.2a) |
| `planc.nd100.keepMachine` | on (the default): run on ND-100 uses one SINTRAN that stays up between runs; off: every run boots SINTRAN | on |
| `npl.tools.nd100x` | the nd100x for NPL: run and NPL debugging | `nd100x` on the PATH |
| `planc.target` | `100` or `500`: the machine the editor checks PLANC for, and the machine F5 debugs on | `500` |
| `ndlang.debug.radix` | `octal`, `decimal` or `hex`: how the debugger shows whole numbers | `octal` |
| `planc.tools.cc` | the C compiler for run on PC | `gcc` |
| `planc.includePaths` | folders searched for `$INCLUDE` files after the file's own folder | none |

The example paths are those the gate script `tools/run-gates.sh` takes when its variables are not set; your folders
may differ. **Press Check in the settings form before the first run.**

## 4. The tests

Each test names the file to open, what to do, and what you should see. Write down any difference, with the text of the
"PLANC run" or "PLANC debug" output panel.

### 4.1 Errors while typing (PLANC)

1. Open `tests/tutorial/ch02/T0201.PLNC`.
2. Type a wrong word into a statement, for example change `OUTPUT` to `OUTPT`.

See: a red line under the word within a second or two, and the compiler's message in the Problems panel (Ctrl+Shift+M).
Change `planc.target` between `100` and `500`: the messages are those of the chosen machine's compiler. Undo the change:
the message goes away.

### 4.2 Run on the PC, the ND-500, the ND-100 and all three

With `T0201.PLNC` open:

| Command | Takes | See |
|---|---|---|
| `NDL: PLANC: run on PC` | a few seconds | in a terminal: `apples 12`, `pears 30`, `both 42` |
| `NDL: PLANC: run on ND-500` | some seconds | the same three lines |
| `NDL: PLANC: run on ND-100` | the first run 18 to 41 s (it boots SINTRAN), every next run about 5 s on the same SINTRAN (`planc.nd100.keepMachine`; off: every run boots) | the same three lines |
| `NDL: PLANC: run on all three (PC, ND-500, ND-100) and compare` | about half a minute | the panel "PLANC run" fills as each machine runs; then a page with the three outputs and, for each pair, "the same" or the first line that differs |

Expected on the page: the three print the same text. The PC has one line end less at the end, which the emulator shell
prints; the page does not count that.

The SINTRAN kept up between ND-100 runs (`planc.nd100.keepMachine` on; `planc-run --keep-machine`):
- Run on ND-100 twice: the first says "the kept SINTRAN on nd100x runs it (the first run boots it)" and takes the
  boot; the second gives the same lines in about 5 s.
- Every run leaves `NAME:BRF` and `NAME:PROG` under the user on the pack; they are deleted after the run, and the
  user's files must then be those right after the first log in, or the machine is stopped and the next run boots.
- Ctrl-C in a run stops the kept machine; the next run boots a new one.
- It stops by itself after an hour (`ND100_KEEP_LIFE`). To stop it at once, inside WSL:
  `ND100_KEEP_MACHINE=<work folder>/nd100-machine tools/oracle/planc100-oracle.sh --stop-kept` (the work folder is
  `planc-run` in the temporary folder unless `--work` is given).
- Changing `planc.nd100.nd100x` or `planc.nd100.image` makes the next run boot a new machine.
- Not the same as a fresh boot: the date and time SINTRAN gives a program. The clock counts instructions run
  (`rtc = ticks`), so a fresh boot gives every run the same time, and the kept machine a later time each run.

### 4.2a A program that reads from the terminal, on the ND-500 and the ND-100

Leave `planc.nd500.input` and `planc.nd100.input` empty. Open `tests/run/LIVE1.PLNC` of this repository (it prints
`NUMBER? ` and reads a number).

| Command | See | Then |
|---|---|---|
| `NDL: PLANC: run on ND-500` | `NUMBER? ` in the terminal of the run, before you type anything | type `21` and Enter: `42` comes, the run ends |
| `NDL: PLANC: run on ND-100` | after the boot (18 to 41 s; a few seconds when SINTRAN is still up from the run before), `NUMBER? ` in the terminal | type `21`: the digits are echoed by SINTRAN as you type them, not by VS Code; Enter: `42` comes on the same line (`2142`, as the real ND-100 prints it, `tests/oracle100/NIN1.out`) |

Also check:
- Backspace on the ND-100 is SINTRAN's own line editing (the keys go to SINTRAN one by one).
- Put `21` into `planc.nd500.input` (or `planc.nd100.input`) and run again: the program reads that line, nothing is
  typed, the output is the same. The fixed lines win over the terminal.
- `NDL: PLANC: run on all three` gives the programs no terminal: a reading program there needs the fixed lines.
- Ctrl-C in the terminal of an ND-100 run stops it, and the terminal echoes typing again afterwards.

### 4.3 The views beside the source

With a PLANC file open, run `NDL: PLANC: show ND-500 assembly beside`, `NDL: PLANC: show ND-100 assembly beside` and
`NDL: PLANC: show C code for the PC beside`. For an NPL file: `NDL: NPL: show MAC text beside` and `NDL: NPL: show
address listing beside`.

See: the generated text opens next to the source. Move the cursor from line to line in the source: the lines of the
view that this source line became are highlighted, and the view scrolls to them. Edit and save the source: the view
follows.

### 4.4 Debugging a PLANC program on the ND-100

1. Set `planc.target` to `100`.
2. Open `tests/oracle100/N100A.PLNC` and put a breakpoint on line 12 (`a * b =: c`): click left of the line number.
3. Press F5 (or run `NDL: PLANC: debug on the ND-100`).
4. Wait. The panel "PLANC debug" shows planc-run's lines; SINTRAN boots and the program is loaded first, which takes
   up to a few minutes. Nothing stops before the line "planc100-oracle: attach now" comes.

See:
- The program stops on line 12. The Call Stack shows the stop.
- Variables, scope Globals: `A`, `B` and `C` with their values in octal (`000007B` style, six digits and B).
- Step Over (F10): the yellow line moves to line 13; `C` changes and VS Code marks it.
- With the ND-100 assembly view open (4.3), the stopped line is lit there too.
- Continue (F5): the program runs to its end. The output in the panel is the text of `tests/oracle100/N100A.out`
  (`307 293 2100 42 ...` ending in `DONE.`); the session ends.

For a program with routines, records and arrays: `tests/oracle100/BE01.PLNC` (Locals of a routine) and
`tests/oracle100/DA3.PLNC` (arrays). Each element opens under its array; check a few values against the program's
printed output.

### 4.5 Debugging a PLANC program on the ND-500

1. Set `planc.target` to `500`.
2. Open `tests/oracle/be/BE01.PLNC`. Breakpoints on line 25 (`IF n <= 1 THEN 1 RETURN ENDIF`, inside `fact`) and line
   59 (`loc(4) =: g`).
3. Add a logpoint on line 60: right-click left of the line number, "Add Logpoint...", message `g at 60 = {G}`.
4. Press F5 (or run `NDL: PLANC: debug on the ND-500`). The program starts only after VS Code has attached.

See:
- The stop on line 25, inside `fact`. The Call Stack shows several `FACT` frames above `MAIN`; click each one: its
  Locals show its own `N`.
- Remove the breakpoint on line 25 and continue: the stop on line 59.
- Step Into (F11): the stop goes into the routine `LOC`; its Locals show its parameter and locals. Step Out
  (Shift+F11): back in `MAIN` on line 60.
- The logpoint writes `g at 60 = ...` into the Debug Console and does not stop.
- Continue: the program ends with "exited", not as a crash; its output equals `tests/oracle/be/BE01.out`.

For REAL values, arrays passed as parameters and records: `tests/oracle/be/DBR1.PLNC`. A REAL shows as an exact decimal
number, cut after 40 digits with `...`.

### 4.6 The radix

During a stopped session (4.4 or 4.5):

1. Run `NDL: debugger radix (octal, decimal or hex)` and pick `decimal`: the Variables, the Call Stack frame names and
   the registers redraw in decimal (for example `7`).
2. Pick `hex`: the same values as `7H`; a number that starts with a letter gets a 0 in front (`0FFFBH`).
3. In the Debug Console type `radix octal`: back to octal. `radix` alone answers the radix in use.
4. Right-click a variable, "View as hex" (where VS Code offers it): that one request is answered in hex.

See: the same value in all three forms, never a different number. A REAL stays decimal in every radix. Set
`ndlang.debug.radix` and start a new session: it starts in that radix.

### 4.7 Debugging a PLANC program on the PC (gdb)

The program is built for this PC (the C back end, `planc -g --emit c`, then the C compiler with `-g -O0`) and runs
under `gdbserver`; VS Code's own C debugger starts `gdb`, which connects to it. What you need besides section 1:

| Part | Where it comes from |
|---|---|
| the extension "C/C++" (`ms-vscode.cpptools`) | the VS Code marketplace; its debugger (type `cppdbg`) drives gdb |
| `gdb` and `gdbserver` | Windows: w64devkit has both beside `gcc.exe` (measured: GNU gdb 17.2); Linux: the system's (measured on Ubuntu 22.04 in WSL: gdb 12.1, `/usr/bin/gdbserver`) |

Settings: `planc.tools.gdb` and `planc.tools.gdbserver`. Left empty, the extension takes the two programs from the folder
of `planc.tools.cc` when that setting is a full path, else the names on the PATH.

Why not the debug protocol built into gdb (`gdb -i dap`): it needs gdb 14 or later with Python, and neither gdb above
has it (gdb 12.1 answers "Interpreter \`dap' unrecognized", the w64devkit gdb 17.2 "Python scripting is not supported
in this copy of GDB"). The C/C++ extension works with both.

1. Open `tests/tutorial/ch10/T1002.PLNC`. A breakpoint on line 14 (`@ + k RETURN`, inside the routine `plus`).
2. Run `NDL: PLANC: debug on PC (gdb)`. (In `launch.json`: the snippet "PLANC: debug on the PC (gdb)", a `planc`
   configuration with `"machine": "host"`; F5 with no `launch.json` still follows `planc.target`, 500 or 100.)
3. The output "PLANC debug" shows the planc-run command line and gdbserver's "Listening on port 4613"; then the
   debug session starts.

See:
- The stop on line 14 of the `.PLNC` file. The Call Stack: `p0_PLUS` on line 14, `p0_MAIN` on line 24, `main` in the
  C file.
- In Variables, open `LOCALS`: `K = 4` (line 24 calls `10 plus(4)`). Open `DATA`: `N = 8` and the array `STACK`. In the
  Debug Console `-exec print LOCALS->K` answers 4.
- Continue: the stop again on line 14 (line 25 calls `plus` too). Remove the breakpoint and continue: the program ends;
  its output in "PLANC debug" is `    10    20     8    10    14    14`, the same as `tests/tutorial/ch10/T1002.out`.

What the names are: the C code keeps all PLANC data in one block of memory in the ND-500's byte order and reaches it by
number, so `-g` adds two views a debugger can read: `DATA`, the data-elements of the module, and `LOCALS`, the named
locals and parameters of the routine (`src/planc/be-c/emit_c.c`, "-g: the names a C debugger shows"). Limits: an array shows
from C element `[0]`, which is the PLANC element of the lowest index; a REAL, a record or a set shows as raw bytes; the
in-value `@` and the frame head (the first 20 bytes) have no name (`pad0`). The other C variables (`B`, `R`, `t`, `rg`)
are the compiler's own. The program reads nothing: its input is closed.

### 4.8 NPL

Open an `.npl` file. `NDL: NPL: compile`, `NDL: NPL: assemble`, `NDL: NPL: run in nd100x`; F5 with the launch
configuration "Debug NPL in nd100x" stops on entry (`stopOnEntry`). The debugger shows numbers in the radix of
`ndlang.debug.radix` here too.

## 5. On Windows, extra checks

The route through WSL is the least tested part (no test runs it end to end):

- A breakpoint set in the Windows file is hit: the extension changes `E:\...` paths into `/mnt/e/...` on the way to the
  emulator and back. If a breakpoint stays grey ("unverified"), write down the file's path.
- Stopping the session (the red square) ends `planc-run` and the emulator inside WSL as well. Check in WSL with
  `ps -eo pid,args | grep -E "nd100x|nd500x"` that no emulator is left after the session.

## 6. Known faults at the time of writing

- `docs/BUGS.md` P1: one NPL colouring fault (a `#` name at the end of a line is coloured on the next line).
- nd100x `BUGS.md` D5: now and then the text sent to SINTRAN is never echoed, so an ND-100 run or debug session waits
  until it times out. Not repeated in 66 runs; a failed run keeps its console trace (`input-trace.txt`) next to
  `session.log`. Run it again, and keep the panel text for the bug.
- nd100x `BUGS.md` D3: after a step that a breakpoint ended, a later Continue may stop at a place with no breakpoint.
- `docs/debug-types.md`, "no text yet": the kinds of variables the debugger does not open yet.
