# Changelog

## 0.4.3

- A number of more than 16 bits gets a warning in the editor (NPL026): only its low 16 bits are kept, and the real compiler says nothing about it. The warning is
  not in the console text, the listing or the MAC text, so those stay equal to the real compiler.


## 0.4.2

- Quick fixes in the light bulb menu (Ctrl+.) for two errors: NPL002 declare the unknown name as INTEGER in its routine, NPL010 remove an ELSE, FI or OD that closes
  nothing. Tested in a real VS Code. The "Fix" and "Explain" next to them are VS Code's own chat actions.
- The listing column that holds the symbol a line defines is called symbol (it was label).

## 0.4.1

- Hover text for NPL source (keywords, registers, operators, @ commands), MAC text, the address listing (commands such as )FILL and )KILL, built-in symbols, the
  symbols of the program, signs, column names, octal words) and PLANC source (keywords). The texts are in data/*.json, written from the manuals with their sections.
- The language planc (.plnc, .PLNC): colouring from the keyword table of the compiler (scripts/gen-planc-grammar.js) and hover text.
- README: a FAQ for finding errors (the Problems panel) and for debugging.

- The listing has a column for the symbol a line defines (`S=*` is the label `S`), the mnemonic and its operand stand in fixed columns, and
  the ascii column is only for text (a statement that starts with a quote); instructions and numbers have none. The example
  `examples/strings.npl` in the package is a longer program with strings.

- NPL: show address listing beside (second icon in the title bar of an NPL file, and the command palette): a read-only tab with the address
  listing of the NPL file, made again 250 ms after the last key you press. One row for each MAC line: the address, the words in octal, the two
  characters of each word, and the MAC statement (`mac -L`). Both previews can be open at once; `npl.preview.position` applies to both.

## 0.3.0

- NPL: show MAC text beside (an icon in the title bar of an NPL file, and the command palette): a read-only tab with the MAC text of the NPL
  file, made again 250 ms after the last key you press, from the text in the editor whether it is saved or not. The messages of the compiler stand on
  top as `%` comment lines. The setting `npl.preview.position` puts the tab to the right (default) or to the left.

## 0.2.0

- The package carries the compiler: `bin/<platform>/npl` (`npl.exe` on Windows), one package for each platform. `npl.serverPath`
  is empty by default and then means the program inside the package; a path set there wins. A package with no program inside
  looks for `npl` on the PATH, as 0.1.0 did.
- The language server answers `textDocument/documentSymbol` (outline and breadcrumbs), `definition`, `hover` and `completion`,
  all from the names the compiler entered. About 25 ms for a 5000 line unit.
- Commands NPL: compile, NPL: assemble and NPL: run (compile, `mac -b`, `nd100x --boot=bpun`), the task type `npl`, the problem matcher `$npl`, the
  settings `npl.entry`, `npl.tools.mac` and `npl.tools.nd100x`. `mac` comes inside the package.
- Debugging: the debug type `npl` starts nd100x with the tape and its debugger and connects to it; the line table is the `.srcmap` that `mac -S`
  writes (a Windows path in it is written with slashes). Needs an nd100x with the debugger (Linux or WSL).
- MAC files (`.mac`) get their own language: colouring from `syntaxes/mac.tmLanguage.json`, whose mnemonics, permanent symbols and `)` commands are written by
  `scripts/gen-mac-grammar.js` from `mac --grammar` (ctest `mac_grammar`).
- `scripts/package.js` builds the program with CMake (Release), copies it in and runs `vsce package --target`.
- `npm test` runs headless tests: the word rules against `npl --grammar`, the published diagnostics against the compiler's own
  records for 60 probes, and the four features. They start no VS Code.

## 0.1.0

- Colouring from a TextMate grammar and diagnostics from `npl --lsp`.
