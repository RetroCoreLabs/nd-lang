# planc --lint, planc --lsp and npl --lsp

## planc --lint

```text
planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...
```

Runs the PLANC front end on each file and prints every message, then its own lint rules (L001 ...). The full rule
list and the fate of the old `planc-lint.py` rules: [tools/lint-rules.md](../tools/lint-rules.md). Source:
`src/planc/lint/planc_lint.c`.

Run 2026-12-12 on a file whose line 5 is `  x =: y` (both names undeclared):

```text
$ planc --lint bad.PLNC
bad.PLNC:5:3: error: NOT PREVIOUSLY DECLARED "X" [C004]
bad.PLNC:5:5: error: EXPECTS ":" ILLEGAL SYNTAX "=:" [C003]
bad.PLNC:5:5: warning: IDENTIFIER ALREADY SPECIFIED/DECLARED "=:" [C005]
...
$ planc --lint --format json bad.PLNC
[
 {"file":"bad.PLNC","line":5,"column":3,"endLine":5,"endColumn":4,"severity":"error","id":"C004","text":"NOT PREVIOUSLY DECLARED \"X\"","fromCompiler":true},
 ...
]
```

| id | what |
|---|---|
| `Cnnn` | a message with the real compiler's text |
| `Fnnnn` | a message of our front end the real compiler does not have |
| `Lnnn` | a lint rule; always a warning |

Exit status: 0 no errors, 1 at least one error, 2 a file could not be read or the arguments were wrong.

Where the linter differs from `planc` on purpose (`src/planc/lint/planc_lint.c`): it never goes quiet after the fourth
ILLEGAL CHARACTER; a missing `$INCLUDE` file is one error (F1003) and the rest is still checked; `--target` changes
only what `$TARGET-MACHINE` gives and which messages depend on it, the sizes stay the ND-500's. To get the compiler's
behaviour, run `planc`.

## The language servers

`planc --lsp` and `npl --lsp` speak the Language Server Protocol on standard input and output. The VS Code extension
starts them; any other editor with an LSP client can too. Checked 2026-12-12 by sending `initialize` by hand:

| Server | Capabilities it announced |
|---|---|
| `planc --lsp` | full text sync, semantic tokens, hover, definition, document symbols, references, rename, completion, signature help (`(` `,`), formatting |
| `npl --lsp` | full text sync, document symbols, definition, hover, references, rename, completion, semantic tokens |

In VS Code the setting `planc.target` (500 or 100) is "the machine the PLANC source is checked for in the editor"
(`vscode-npl/package.json`). The MAC, MAC listing and
assembly languages are served by the extension's own code, not by a server. Which feature works in which language,
measured: [editor-features.md](../editor-features.md). Notes on the servers: [tools/lsp-notes.md](../tools/lsp-notes.md).
