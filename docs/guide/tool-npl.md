# npl - the NPL compiler

`npl` compiles NPL (NORD PL) to MAC assembly text, the same bytes as the real NPL-1896D writes (1475 of 1475 test
programs on 2026-12-12, README "Status"). It writes text, not an object; [mac](tool-mac.md) assembles the text.
Source of the options: the head comment of `src/npl/compiler/main.c`.

```text
npl [--messages=classic|modern|json] [--list=OUT.list] [--map=OUT.map] IN.npl [OUT.mac [OUT.diag [OUT.map]]]
npl --list-errors     the table of messages: code, the real compiler's text, plain text
npl --grammar         the words of NPL as JSON, for editor colouring
npl --lsp             the language server (tool-lint-lsp.md)
```

`npl --help` prints the usage on standard output and exits 0. An unknown option prints `npl: unknown option ...` and
exits 2. With no file it prints the usage on standard error and exits 2. `npl --tokens IN.npl` prints the tokens of the
lexer as JSON and compiles nothing.

## Examples (run 2026-12-12)

```bash
npl v.npl                         # MAC text to standard output, console text to standard error
npl v.npl v.mac v.diag            # MAC text into v.mac, console text into v.diag
npl --list=v.list --map=v.map v.npl v.mac
echo 'SUBR S' | npl -             # - reads the source from standard input
```

With `tests/npl/tutorial/ch01/T0102.npl` the MAC text is:

```text

V=*;0
LDA           V
)FILL
)KILL V
%
)LINE
%
```

## Options

| Option | What it does |
|---|---|
| `IN.npl` | the source; `-` is standard input. The real compiler wants `@EOF` at the end; `npl` does not |
| `OUT.mac` | the MAC text; without it, standard output |
| `OUT.diag` | the console text; without it, standard error |
| `OUT.map` (fourth name) or `--map=FILE` | the line map: for each MAC line, the NPL line it came from. `mac -n` reads it so the debugger shows NPL lines |
| `--list=FILE` | the listing, the second file of the real compiler's `@DEV` (NAME.LIST): the source with each message under its line |
| `--messages=classic` | the console text of NPL-1896D, byte for byte (the default) |
| `--messages=modern` | one line per message in the shape of gcc: `FILE:LINE:COL: error: TEXT [CODE; NPL-1896D: REAL TEXT]` and `n errors` |
| `--messages=json` | a JSON array, one object per message: file, severity, code, line, column, endLine, endColumn, message, classic, routine, element |
| `--tokens` | prints the lexer's tokens as JSON and compiles nothing (for tests) |

Two of the message forms, for the source `SUBR S` / `A:=Q` / `RBUS` (run 2026-12-12). The message names `A`; the real
NPL-1896D names `Q` here (`-Q-`), so this is a fault of ours, BUGS.md P43:

```text
3 IN S ERROR, ILL. OPERATION  -A-                        (classic)
- END OF COMPILATION
1 ERRORS DETECTED

e.npl:2:4: error: this operation cannot be done with this operand: 'A' (in routine S) [NPL009; NPL-1896D: ERROR, ILL. OPERATION  -A-]
1 error                                                   (modern)
```

Note the classic line number: 3, one more than the source line (NPL tutorial, "Three things to know").
More on the codes: [npl/diagnostics.md](../npl/diagnostics.md).

## Exit status

0 no errors; 1 errors in the source (measured with the example above); 2 an unknown option, no file, or a file that
cannot be read.

## Next steps

- Assemble: [mac](tool-mac.md). The whole way NPL to running program: [NPL guide](lang-npl.md).
- In VS Code: "NDL: NPL: compile / assemble / run in nd100x" and F5 ([VS Code](tool-vscode.md)).
