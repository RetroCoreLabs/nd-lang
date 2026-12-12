# The VS Code extension "ND Languages"

The extension (folder `vscode-npl/`, package `nd-lang`, version 0.5.0) gives NPL, PLANC, MAC, MAC listings, ND-100
and ND-500 assembly and ND C an editor with errors while typing, hover, go to definition and more, and runs and
debugs PLANC and NPL programs. Its full guide - installing, every command, every setting, file types, debugging,
crash dumps, problems - is [vscode-npl/README.md](../../vscode-npl/README.md). This page does not repeat it; it lists
what that guide leaves out, taken from `vscode-npl/package.json` on 2026-12-12.

## Commands and settings the extension guide does not describe yet

| In package.json | What package.json says |
|---|---|
| NDL: PLANC: debug on the ND-500 | debugging under nd500x; see [debugger](tool-debugger.md) |
| NDL: PLANC: debug on PC (gdb) | debugging the PC program with gdb; see [debugger](tool-debugger.md) |
| NDL: debugger radix (octal, decimal or hex) | the radix the PLANC debugger shows numbers in |
| NDL: PLANC: show ND-500 listing beside | addresses and bytes from nd500-as |
| NDL: settings | is in the guide's table, but under the title "NDL: settings" without the words in brackets |
| `planc.tools.gdb`, `planc.tools.gdbserver` | the gdb and gdbserver of "debug on PC"; empty: those in the folder of `planc.tools.cc` |
| `planc.nd100.keepMachine` (default true) | run on ND-100 keeps one SINTRAN up between runs (`planc-run --keep-machine`) |
| `ndlang.debug.radix` (default octal) | the radix of the PLANC debugger on the ND-100 and the ND-500 |

Other points in the extension guide that are out of date: "Learning the languages" says the NPL tutorial has 16
chapters (it has 17), and "Input" says a program on the ND-500 and the ND-100 cannot read the terminal, while
`planc-run --terminal` now can ([planc-run](tool-planc-run.md)); whether the extension uses `--terminal` was not
checked.

## The editor pages

- [plugin/index.md](../plugin/index.md): writing code, reading code, errors and lint rules, what works where.
- [editor-features.md](../editor-features.md): the measured table of features per language.
- [manual-testing-vscode.md](../manual-testing-vscode.md): how to try the extension by hand.

## Tests

`node tests/run-tests.js` in `vscode-npl/` (README "Testing"); 855 checks, 0 failed on 2026-12-12 (README "Status").
Not run for this guide.
