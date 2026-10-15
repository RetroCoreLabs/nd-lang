# PLANC for Visual Studio Code

Language support for PLANC, the systems language of the Norsk Data computers, from
RetroCore Labs.

- Registers the language `planc` for `*.PLNC`, `*.plnc` and `*.SYMB` files.
- Comment character `%`, brackets `( )`, automatic closing of `'`.
- Basic colouring from a TextMate grammar, which works without the server.
- Starts the `planc --lsp` language server, which gives the compiler's diagnostics as you
  type and exact colouring (semantic tokens).

What the server can and cannot do yet is in `docs/tools/lsp-notes.md` of the repository.

The word rules of the TextMate grammar (`keyword`, `word-operator`, `operator` in
`syntaxes/planc.tmLanguage.json`) are generated from the compiler's own tables, `planc --grammar`:

```
node scripts/gen-grammar.js --planc <the planc program>
```

Do not edit those three rules by hand; the test `planc_grammar` fails when they are not what
the compiler says. The other rules (comments, `$` commands, strings, numbers) are written by hand.

## Settings

| setting | default | meaning |
|---|---|---|
| `planc.serverPath` | `planc` | the planc program; the extension starts it with `--lsp`. A bare name is looked for on the `PATH` |
| `planc.includePaths` | `[]` | directories to look for `$INCLUDE` files in, after the directory of the file itself. A path that is not absolute is taken from the first workspace folder |

Changing either setting restarts the server.

A name after `$INCLUDE` is turned into a host file name like this: a leading `(user)` is
dropped, `:` becomes `.`, the default type is `.SYMB`, and letters are made upper case.
`$INCLUDE (TCP-IP)slib:impt` reads `SLIB.IMPT`.

## Building

The server first, from the top of the repository (CMake and a C compiler):

```
cmake -S . -B build
cmake --build build --target planc_driver
```

The program is `build/planc` (`planc_driver` is its CMake target, because `planc` is the
target of the runtime library). Put it on the `PATH` or set `planc.serverPath` to it.

Then the extension, in this folder (Node.js 20 and npm):

```
npm install
npm run compile
```

`npm run compile` writes `out/extension.js`.

## Installing

Make a package and install it:

```
npm run package
code --install-extension planc-0.1.0.vsix
```

`node_modules`, `out` and `*.vsix` are build output and are not kept in the repository.
