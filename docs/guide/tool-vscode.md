# The VS Code extension "ND Languages"

The extension (folder `vscode-npl/`, package `nd-lang`, version 0.5.0) gives NPL, PLANC, MAC, MAC listings, ND-100
and ND-500 assembly and ND C an editor with errors while typing, hover, go to definition and more, and runs and
debugs PLANC and NPL programs. Its full guide - installing, every command, every setting, file types, debugging,
crash dumps, problems - is [vscode-npl/README.md](../../vscode-npl/README.md). This page does not repeat it.

For the debuggers behind the debug commands, see [debugger](tool-debugger.md); for the runs, [planc-run](tool-planc-run.md).

## The editor pages

- [plugin/index.md](../plugin/index.md): writing code, reading code, errors and lint rules, what works where.
- [editor-features.md](../editor-features.md): the measured table of features per language.
- [manual-testing-vscode.md](../manual-testing-vscode.md): how to try the extension by hand.

## Tests

`node tests/run-tests.js` in `vscode-npl/` (README "Testing"); 855 checks, 0 failed on 2026-12-12 (README "Status").
Not run for this guide.
