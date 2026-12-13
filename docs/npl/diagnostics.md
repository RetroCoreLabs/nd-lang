# NPL compiler: messages, codes and editor support

The compiler (`src/npl/compiler`) has one central place that makes every message: the table `ERR[]` and the functions `report()`,
`console_toolong()`, `console_eof()` and `console_end()` in `src/npl/compiler/npl.c`. A message is raised by its enum (`E_...`), never
by its text. Each message becomes a record (`npl_diag` in `src/npl/compiler/npl.h`) and the console text is written from the record.

## Three forms of the console text

| Form | Option | For |
|---|---|---|
| classic | `--messages=classic` (the default) | The text of the real compiler NPL-1896D, byte for byte. The tests compare this form with the oracle. It never changes with an option. |
| modern | `--messages=modern` | `file:line:col: error: plain words [code; NPL-1896D: real text]`, and `n errors` at the end. gcc shape: editors and make-style tools read it. |
| json | `--messages=json` | A JSON array, one object per message, for the editor extension and other tools. |

The MAC text is the same in all three forms. In C: `npl_compile_ex(src, len, &opt, &res)` with
`opt.modern_messages = 1` for the modern text; `res.diags[0 .. res.ndiags-1]` holds the records in every form.

## The record

`code` (fixed, `NPL001` ...), `severity` (error, warning, note), `line`, `col`, `end_line`, `end_col` (1-based; `end_col` is
one past the last character, 0 means "to the end of the line"), `message` (plain text), `classic` (the real compiler's text
without its line number), `routine` (the SUBR), `element` (the name the real compiler shows after the text).

The range runs from the token the compiler blames to the end of its statement. The line is the physical line of that token.
The line number in the classic text is different on purpose: the real compiler has read one line ahead, and that number is
kept in the classic form only. After a source line of more than 127 characters the real compiler's own counting differs from
the physical line; the record keeps the physical line.

## The codes

`npl --list-errors` prints this table (code, tab, real text, tab, plain text); `npl_error_info_at()` gives it to a program. `npl --grammar` prints the same table with the words of NPL as JSON (`npl_grammar_json()`), for the editor colouring.

| Code | NPL-1896D text | Plain text |
|---|---|---|
| NPL001 | ERROR, ILL. STATEMENT | this is not a statement NPL understands here |
| NPL002 | ERROR, ILL. ELEM | unknown name or element used here |
| NPL003 | ERROR IN DECL | invalid declaration |
| NPL004 | ERROR IN DATA EXPR | invalid expression in a data or initial value |
| NPL005 | ERROR, DOUBLE DEF | the name is defined twice |
| NPL006 | ERROR IN JUMP | invalid jump target |
| NPL007 | ERROR IN EXPR. | invalid expression |
| NPL008 | ERROR, ILL. RELATION | invalid comparison in a condition |
| NPL009 | ERROR, ILL. OPERATION | this operation cannot be done with this operand |
| NPL010 | ERROR, ILL. ELSE/FI/OD | ELSE, FI or OD with no IF or DO open |
| NPL011 | ERROR IN ELSE/FI | ELSE or FI does not match the construct that is open |
| NPL012 | ERROR, ILL. WHILE | WHILE with no DO or FOR open |
| NPL013 | ERROR, ILL. DISP | DISP needs a constant value |
| NPL014 | ERROR IN FOR | invalid FOR statement |
| NPL015 | ERROR IN ELEMENT | invalid element |
| NPL016 | ERROR, NO FI/OD | an IF or DO is still open at the end of the routine (FI or OD is missing) |
| NPL017 | ERROR, NO ) | a right parenthesis is missing |
| NPL018 | ERROR, ILL. OD (IMPROPER IF-FI/DO-OD NESTING) | OD does not close a DO or FOR: an IF or ELSE is still open |
| NPL019 | ERROR IN IF | invalid condition in the IF statement |
| NPL020 | ERROR IN WHILE | invalid condition in the WHILE statement |
| NPL021 | ERROR, ILL. CONDITION | invalid condition in the @LIB command |
| NPL022 | ***** TOO LONG INPUT LINE | input line longer than 127 characters: the rest of the line is not read |
| NPL023 | END OF FILE | the file ended inside text skipped by a false @LIB or inside an @MAC block |
| NPL024 | ERROR, BUFFER FULL | the statement is longer than the 128 bytes the compiler keeps for it; the rest of the line and the whole next line are lost |
| NPL025 | WARNING: SUBROUTINE ENTRYPOINT CHANGED TO | the SUBR name is also a MAC word: the entry point gets a comma in front and is cut to five characters (a warning, not counted as an error) |
| NPL026 | (none: the real compiler says nothing) | a number does not fit in 16 bits; only its low 16 bits are kept. An editor warning only: it is not in the console text, the listing or the MAC text, and not counted as an error |

The plain texts are short and general. Where the real compiler's rule is only partly known, the plain text says no more
than is known. Improving them does not touch the classic form or the tests.

## Editor support (VS Code)

NPL is its own language and has nothing to do with PLANC: it has its own language server and its own extension, and shares
nothing with the PLANC ones (`src/planc/lsp/server.c`, `vscode/`). The only things used from `src/planc/lsp` are two libraries with no
language in them: the JSON reader and writer (`json.h`) and the frame reader (`frame.h`, the Content-Length framing of the
protocol, moved out of `lsp.h` for this).

| Part | Where | What |
|---|---|---|
| compiler library | `src/npl/compiler` | makes the records (`npl_diag`); the only source of diagnostics |
| language server (`npl --lsp`) | `src/npl/lsp` | one message in, messages out (`npl_lsp_handle`); on every open and change it compiles the whole text and sends `textDocument/publishDiagnostics` from the records. Whole-document sync. Tests: `tests/npl/test_lsp.c` |
| extension | `vscode-npl` | language `npl` (`.npl`, `.NPL`, `.SYMB`), a TextMate grammar, and the start of `npl --lsp`; setting `npl.serverPath` |

A record becomes a diagnostic like this: the range is `line`/`col` to `end_line`/`end_col` (1-based in the record, 0-based in
the protocol; an `end_col` of 0 is the end of that line); `severity` 1 error, 2 warning, 3 information; `code` is the code
string; `source` is `npl`; `message` is the plain text, the element in quotes, and the real compiler's text in
brackets; `data` carries `classic`, `routine` and `element`. Positions are byte counts, which is right for 7-bit text (NPL
source is 7-bit).

Not done: hover, outline, go to definition, completion, incremental sync. The server has not been run inside VS Code yet,
only through its protocol (`tests/npl/test_lsp.c` and a framed session on a pipe).

A task that needs no server also works: `npl --messages=modern FILE.npl` with a problem matcher pattern
`^(.+):(\d+):(\d+): (error|warning|note): (.*)$`.

## Adding a message

Add the enum and the table entry in `src/npl/compiler/npl.c` (the next free code), raise it with `error_at(c, E_NEW, element, token)`,
and add a probe whose golden `.diag` comes from the real compiler. `test_error_table` in `tests/npl/test_npl.c` checks that
the codes run in order and have both texts.
