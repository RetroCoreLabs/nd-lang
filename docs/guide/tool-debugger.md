# The debuggers

There is no debugger program in this repository. Each machine is debugged by a debugger that already exists, and the
tools here give it the line information:

| Program on | Debugger | Line information from | Started by |
|---|---|---|---|
| ND-100 (PLANC) | nd100x's own (libdap, a DAP server) | `planc -g` -> `nd100-as` -> `aout2brf -S` (`NAME.srcmap`) | `planc-run --on 100 --debug PORT` |
| ND-100 (NPL, MAC) | nd100x's own | `npl --map` -> `mac -S ... -n` | VS Code F5, debug type `npl` |
| ND-500 (PLANC) | nd500x's own (DAP) | `planc -g` -> `ndlink -m` (`NAME.map`) | `planc-run --on 500 --debug PORT` |
| PC (PLANC) | gdb | `planc -g --emit c` (`#line`) | `planc-run --on host --debug PORT` |
| a crash dump | nd100x / nd500x `--dump FILE --dap PORT` | the dump | VS Code, "open a crash dump" |

**None of these sessions was run for this guide.** What follows is taken from the head comment of
`src/planc/run/planc_run.c` and from [vscode-npl/README.md](../../vscode-npl/README.md) ("Debugging NPL in nd100x",
"Debugging PLANC on the ND-100", "Looking at a crash dump").

## ND-100

`planc-run --on 100 --debug PORT FILE.PLNC` starts nd100x with `--debugger-no-pause -p PORT`. SINTRAN boots and the
program is loaded; then `planc100-oracle: attach now` comes on standard error with the attach arguments. Attach with
`mapFile WORK/NAME.srcmap`, `sourceFile FILE.PLNC` and `programFromFirstStop`; the program starts when the client
sends `configurationDone`. Attaching earlier lets a breakpoint stop inside SINTRAN's boot (BUGS.md P4). Not with
`--keep-machine`. In VS Code: F5 on a PLANC file (debug type `planc`), default port 4712.

NPL: F5 on an NPL file compiles, assembles, starts `nd100x --boot=bpun --image=NAME.bpun -d -p PORT` (default
`npl.debug.port`, 4711) and connects. Needs an nd100x built with the debugger (`nd100x --help` lists `-d`; the build
used for this guide does).

## ND-500

`planc-run --on 500 --debug PORT FILE.PLNC` compiles with `-g`, links with `-m WORK/NAME.map` and starts nd500x with
`--dap PORT --dap-wait`: nothing runs until a client has attached (with `mapFile` WORK/NAME.map) and sent
`configurationDone`. The line `planc-run: attach now` comes on standard error.

## PC

`planc-run --on host --debug PORT FILE.PLNC` compiles with `-g`, builds with `-g -O0` and runs the program under
gdbserver on `localhost:PORT`. It waits at its first instruction until gdb connects (`file WORK/NAME`,
`target remote localhost:PORT`). The check is `tests/host/gdb_host.sh`.

## What variables look like

`planc -g --target 100` writes a type text for every data-element and local; nd100x opens arrays and records by it.
The text is described in [debug-types.md](../debug-types.md). Numbers are shown in octal by default, as the ND tools
print them; the radix is the setting `ndlang.debug.radix` (octal, decimal or hex).
