# NPL for VS Code

Language support for NPL (NORD PL), the system language of SINTRAN III on the ND-100.
NPL is its own language. It is not PLANC, and this extension is not the PLANC extension.

- Colouring comes from a TextMate grammar (scope `source.npl`) inside the extension.
- Diagnostics come only from the compiler in its editor mode, `npl --lsp`. The extension computes none itself.
  If the server cannot be started the extension shows one error message and the colouring stays.
- The outline, go to definition, hover and completion also come from the compiler: `npl --lsp` answers `textDocument/documentSymbol`,
  `definition`, `hover` and `completion` from the names the compiler entered (a name is its first five characters, so `INTEGER`
  and `INTEG` are one name; a SUBR, a label, a variable, a SYMBOL constant and a DISP name each have their own kind). The
  server has no parser of its own. A 5000 line unit answers each request in about 25 ms.

- **Errors in a list.** Every compile error is in the Problems panel under the editor (see the FAQ below).
- **Hover text** on NPL words, MAC text and the address listing, written from the manuals.

To learn NPL from the first line, see the tutorial: `docs/tutorial-npl/index.md` in this repository (16 chapters; every example is checked against the real compiler).

## The server it needs

`npl` is built from `src/npl` of this repository; `npl --lsp` speaks the protocol on standard
input and output and takes no arguments. A package made by `scripts/package.js` carries the program for its platform
(`bin/<platform>/npl`, `npl.exe` on Windows) and starts it with no setting. A package without it looks for `npl` on the
PATH; set `npl.serverPath` to use another program.

## The MAC text beside your code

Open an NPL file and press the **Open Preview to the Side** icon in the title bar (or run **NPL: show MAC text beside** from the command palette). A read-only tab
opens to the right with the MAC text the compiler writes for the text in the editor. It updates 250 ms after you stop typing, also for text that is not saved.
If the program has errors, the messages stand at the top of the tab as `%` comment lines. `npl.preview.position` set to `left` opens the tab to the left.

## The address listing beside your code

The second icon in the title bar of an NPL file (or **NPL: show address listing beside**) opens a read-only tab with the address listing of the text in the
editor, made with `mac -L` and updated 250 ms after you stop typing. One row for each MAC line: the address (octal), the words (octal), the two characters of each
word for a text string, the symbol the line defines, and the statement. Instructions have no character column. `examples/strings.npl` is a longer program with
strings to try it on.

## Hover text

Hold the mouse over a word in NPL source (keywords, registers, operators, `@` commands), in the MAC text tab and in the listing tab (the `)` commands such as
`)FILL` and `)KILL`, the built-in symbols such as `LDA` and `EXIT`, the symbols of the program, the signs `=` `*` `;`, the column names, the octal words) and in
PLANC source (the keywords). The texts are in `data/*.json`, written from the manuals with the section they come from; a word without a text gets a short line
saying so.

## Compile, assemble, run

Three commands in the command palette, on the file in the active editor (it is saved first):

| Command | What runs | Writes next to the source |
|---|---|---|
| NPL: compile | `npl --messages=modern --map=NAME.map NAME.npl NAME.mac` | `NAME.mac`, `NAME.map` |
| NPL: assemble | for a `.npl` file compile, then `mac -b NAME.bpun [-e ENTRY] -S NAME.srcmap -n NAME.npl NAME.map NAME.mac`; for a `.mac` file `mac -b NAME.bpun [-e ENTRY] -S NAME.srcmap NAME.mac` | `NAME.bpun`, `NAME.srcmap` |
| NPL: run | compile and assemble, then `nd100x --boot=bpun --image=NAME.bpun` in the terminal | |

The messages of the compiler go to the Problems view (the problem matcher `$npl` reads the gcc shape of `--messages=modern`). A step
that fails stops the chain, so a compile with errors does not go on to the assembler. The same three steps are tasks of the type
`npl` (`{"type": "npl", "command": "compile", "file": "${file}"}` in tasks.json). `NAME.srcmap` is the line table of the emulator's
debugger (plan phase 4c).

`mac` comes inside the package like `npl`. `nd100x` does not: it is taken from the PATH or from `npl.tools.nd100x`.

## Testing inside VS Code

`npm test` runs without VS Code. `npm run test:vscode` starts a separate VS Code (its own empty user-data and extensions folders, the installed VS Code
is used, no key or mouse event goes to any other window), loads the extension from this folder and drives it through the VS Code API: it opens an NPL
file, runs NPL: show MAC text beside, edits the file without saving and reads the preview tab (`tests/vscode/suite.js`, 18 checks, also the position left).
It needs the compiler in `bin/<platform>/` (`node scripts/package.js` puts it there). A window is open for a few seconds.

## Debugging in nd100x

F5 on an NPL file (debug type `npl`) compiles and assembles it, starts `nd100x --boot=bpun --image=NAME.bpun -d -p PORT` and connects
VS Code to the port; the launch request carries `NAME.srcmap`, the line table `mac -S` wrote (NPL lines, through the line map of
`npl`), so breakpoints and stepping are on NPL lines and the stack shows the NPL file. The extension has no adapter of its own: the debugger is
the one inside nd100x (libdap). Attributes of the launch configuration: `program`, `mapFile`, `sourceFile`, `stopOnEntry`, `build`
(false: do not compile and assemble first), `port`.

Needs an nd100x built **with the debugger** and with the map fixes of the nd100x branches `dap-map-only-source` and
`dap-disasm-source-line` (frames named by file and line for a program that has no C debug information; waiting for review there), and with
the line-step fix of the nd100x branch `dap-line-step` (next and step in stay on the line until it ends; before it, one NPL line stopped
three times and a jump such as `IF A<5 GO L1` ran on to the next breakpoint). The session test has only been run on Linux (WSL); the
Windows builds of nd100x list `-d` in `--help` but have not been tried with it. A source map names the file with the path `npl` was given, and
the debugger reads it back, so one system must see all the paths. Set `npl.tools.nd100x` to that program.
`tests/dap-test.js` runs a whole session without VS Code (initialize, launch, stop at the entry on NPL line 2, a breakpoint on line 4,
the registers, four single steps with the line and A checked at each).

## FAQ: errors and debugging

**Is there a list of all the errors, so I can find them in a big file?** Yes: the Problems panel of VS Code (View > Problems, or `Ctrl+Shift+M`). It lists every
error the compiler reports for the open file, with the line; a click goes to it. `F8` goes to the next error in the file and `Shift+F8` to the previous one. The
errors come from the language server (`npl --lsp`) while you type, and from **NPL: compile** (the problem matcher `$npl`). The compiler goes on after an error, so one
run can list several.

**There is an error, but I do not understand the message.** Each message has the classic text of the real compiler in brackets (for example `ERROR, ILL. ELEM`) and a
plain text before it. Hold the mouse over the red line for the same message, and see `docs/tutorial-npl/16-traps.md` in the repository for the common mistakes.

**I pressed Fix on an error and it says "language model unavailable".** That Fix (and Explain) in the light bulb menu belong to VS Code itself, not to this extension: in the
test window the menu for an error had this extension's own entry, "Declare 'E' as INTEGER in this routine", followed by "Fix" and "Explain". The two from VS Code ask a chat
model, and they say "language model unavailable" when that VS Code has none. Use the first entry. The extension has two fixes, both certain ones: declare an unknown name
(NPL002; not offered for a jump target, a called routine or an array use) and remove an ELSE, FI or OD that closes nothing (NPL010; only when it is alone on its line). Press
`Ctrl+.` on the error to open the menu.

**F5 does nothing, or says it cannot connect.** Debugging needs an nd100x built with the debugger and with the branches named in "Debugging in nd100x" above
(`nd100x --help` must list `-d`). Set `npl.tools.nd100x` to that program.

**The breakpoint is grey or never hit.** The line table (`NAME.srcmap`) comes from `mac -S`; only lines that produce words can stop. A line with only a declaration or
a comment makes no code, so move the breakpoint to a statement.

**The listing tab or the MAC tab does not change when I type.** Both follow the text of the NPL file, saved or not. If one stops, close it and press the icon again.

## Settings

| Setting | Default | Meaning |
|---|---|---|
| `npl.entry` | empty | The start address for NPL: assemble (`mac -e`): an octal number or a name, for example `S` for `SUBR S`. |
| `npl.tools.mac` | empty | The mac assembler. Empty: the one inside the package, and when the package has none `mac` on the PATH. |
| `npl.debug.port` | 4711 | The port of the debugger of nd100x when the launch configuration names none. |
| `npl.tools.nd100x` | empty | The nd100x emulator for NPL: run. Empty: `nd100x` on the PATH. |
| `npl.serverPath` | empty | The npl program, started with `--lsp`. Empty: the program inside the package, and when the package has none `npl` on the PATH. A bare name is looked for on the PATH. The server is restarted when this changes. |

## File types

Language id `npl`, extensions `.npl`, `.NPL` and `.SYMB`.

The PLANC extension also claims `.SYMB`. When two extensions claim one file, VS Code picks one of
them. Choose the language yourself with the language picker (the language name in the status bar),
or fix it for good in your settings, for example:

```json
"files.associations": { "*.SYMB": "npl" }
```

## Build, package and install

```
cd vscode-npl
npm install
node scripts/package.js                       builds npl with CMake (Release), copies it into bin/, makes nd-lang-<platform>-<version>.vsix
node scripts/package.js --npl PATH            the same with an npl program that is already built
node scripts/package.js --target linux-x64 --npl PATH    a package for another platform (the program must come from that platform)
code --install-extension nd-lang-win32-x64-0.3.0.vsix
```

`npm run compile` alone gives the extension code without a program inside; `npx vsce package` then makes a
package that needs `npl` on the PATH.

## Tests

`npm test` (from this folder) needs no VS Code and touches no editor. It uses the npl program found by `--npl PATH`, the
`NPL` environment variable, `build/win/npl.exe` or `build/npl` of this repository, or the PATH:

- the word rules of the grammar are what `npl --grammar` says;
- the language server is started as the extension starts it; for 60 probes of `tests/npl/probes` the published diagnostics are
  the records of the compiler (`npl --messages=json`), and the outline, definition, hover and completion answer;
- every probe is coloured by the grammar (the tokenizer of VS Code, `vscode-textmate`) and compared with the token classes the
  compiler's lexer gives the same text (`npl --tokens`): 1368 probes, 23758 tokens. Four known differences are kept in
  `tests/grammar-test.js` with the reason for each.

## MAC files

The language `mac` (extensions `.mac`, `.MAC`) colours the MAC text that `npl` writes and the assembler reads. The mnemonics (memory
reference, 8 bit jump, argument instruction), the permanent symbols and the `)` commands in `syntaxes/mac.tmLanguage.json` are written by
`scripts/gen-mac-grammar.js` from `mac --grammar`, the assembler's own tables (`node scripts/gen-mac-grammar.js --mac PATH [--check]`; the
ctest `mac_grammar` runs the check). An unknown `)` command is marked as illegal. A name of MAC is significant to its last five
characters, so a long name that ends in a permanent symbol is not coloured as that symbol.

## What the grammar is written from

Only `docs/npl/language.md`, `docs/npl/text-format.md` and the function `lex_source` in
`src/npl/npl.c`. Scopes: `comment.line.percentage` (`%` to end of line), `meta.preprocessor`
(`@` commands, with the rest of the line as `string.unquoted.argument`; an `@MAC` block runs to a line
holding only `@`), the MAC text of `*` lines and `@MAC` blocks (its own scopes: `keyword.other.mnemonic.mac`,
`meta.preprocessor.mac` for `)` commands, `comment.line.percentage.mac`, `constant.numeric.mac`,
`variable.other.mac`, `string.quoted.*.mac`), `entity.name.function` (the names after SUBR), `string.quoted.double` (`"NAME"`), `string.quoted.single` (`'text'`),
`constant.numeric` (octal by default, `&octal`, `#xy` characters), `entity.name.function.label` (a scope every theme colours; `entity.name.label` is left white by many),
`keyword.control`, `storage.type` (INTEGER ... SYMBOL), `storage.type.declaration` (DATA BASE ESAB
DISP PSID SUBR RBUS), `keyword.operator.word`, `variable.language.register`, and the operators of
`lex_source`.

## Not sure about (kept here, not in the JSON)

- The MAC text has no grammar of VS Code to lean on, so it has its own small one: the first word of a line is the
  mnemonic, a `)` word is a MAC command, `%` starts a comment. It does not know the real instruction set, so a
  misspelt mnemonic is coloured like a right one.
- The grammar does not know `@DEC`, so it does not tell octal from decimal digits; every digit string
  is `constant.numeric`.
- Reserved words are matched in any case. A word of five or more letters is taken by its first five characters, as
  the compiler does (`INTEGER`, `INTEG` and `INTEGERX` are all `INTEG`); the shorter words must be whole.
  Tested with the tokenizer VS Code uses (vscode-textmate) on units of the SINTRAN source: scopes come out as
  listed; the colours themselves depend on the theme and were not looked at in an editor.
- The register list (A X T B L D P AD TAD K Z Q O C M) is from the manual list in `language.md`; a
  user variable with one of these names (not possible per the compiler, but not checked here) would
  be coloured as a register.
- A label is taken as NAME and a colon at the start of a line or after a `;`. Under `@ICR` a
  statement may start elsewhere; that is not followed.
- Floating-point numbers (`#` as exponent) are not handled as one token.
- A `*` that is the multiply operator at the start of a line under `@ICR` is coloured as a MAC line.
- Nothing in the extension was tried inside a running VS Code at the time of writing.

## The word rules are made by the compiler

The part `repository.words` of `syntaxes/npl.tmLanguage.json` (reserved words by class, registers) is written by
`scripts/gen-grammar.js` from the output of `npl --grammar`, the compiler's own tables. Do not edit it by hand:

```
node scripts/gen-grammar.js --npl path/to/npl            write it
node scripts/gen-grammar.js --npl path/to/npl --check    the ctest npl_grammar: fails when the file is not what npl says
```

The rest of the grammar (comments, `@` commands, `*` MAC lines, `@MAC` blocks, labels, numbers, strings) is the shape of a
line and is kept by hand.

## Compiler messages outside the editor (make, a terminal)

The editor gets the messages as diagnostics. The same compiler prints them in the shape of gcc for a build tool:

```
npl --messages=modern UNIT.npl UNIT.mac UNIT.diag
UNIT.npl:464:12: error: invalid expression: 'S0' (in routine M8OIN) [NPL007; NPL-1896D: ERROR IN EXPR.  -S0-]
```

The text in square brackets carries the fixed code of the message and the words of the real compiler. `--messages=json` gives
the records the editor works from. The default form is the console text of the real compiler, byte for byte.
