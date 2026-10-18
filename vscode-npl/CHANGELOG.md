# Changelog

## 0.2.0

- The package carries the compiler: `bin/<platform>/npl` (`npl.exe` on Windows), one package for each platform. `npl.serverPath`
  is empty by default and then means the program inside the package; a path set there wins. A package with no program inside
  looks for `npl` on the PATH, as 0.1.0 did.
- The language server answers `textDocument/documentSymbol` (outline and breadcrumbs), `definition`, `hover` and `completion`,
  all from the names the compiler entered. About 25 ms for a 5000 line unit.
- Commands NPL: compile, NPL: assemble and NPL: run (compile, `mac -b`, `nd100x --boot=bpun`), the task type `npl`, the problem matcher `$npl`, the
  settings `npl.entry`, `npl.tools.mac` and `npl.tools.nd100x`. `mac` comes inside the package.
- MAC files (`.mac`) get their own language: colouring from `syntaxes/mac.tmLanguage.json`, whose mnemonics, permanent symbols and `)` commands are written by
  `scripts/gen-mac-grammar.js` from `mac --grammar` (ctest `mac_grammar`).
- `scripts/package.js` builds the program with CMake (Release), copies it in and runs `vsce package --target`.
- `npm test` runs headless tests: the word rules against `npl --grammar`, the published diagnostics against the compiler's own
  records for 60 probes, and the four features. They start no VS Code.

## 0.1.0

- Colouring from a TextMate grammar and diagnostics from `npl --lsp`.
