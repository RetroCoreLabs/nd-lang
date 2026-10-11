# planc-lsp: what it does and what the protocol names were checked against

`planc-lsp` is a Language Server Protocol server for PLANC in C99 with no dependencies. It
speaks JSON-RPC 2.0 on standard input and output with `Content-Length` frames and takes no
arguments.

| file | holds |
|---|---|
| `src/lsp/json.c` | the JSON reader and writer and the growing text buffer |
| `src/lsp/frame.c` | cutting the input into frames |
| `src/lsp/server.c` | the server: `lsp_handle` takes the text of one message and gives the texts of the answers |
| `src/lsp/main.c` | the loop around standard input and output |
| `tests/tools/test_json.c`, `test_frame.c`, `test_lsp.c` | the unit tests; they call the functions with strings and start no process |

## 1. What is in

| message | what the server does |
|---|---|
| `initialize` | reads `initializationOptions.includePaths` (an array of directory names; entries that are not strings are skipped) and answers with its capabilities: `textDocumentSync` = `{openClose: true, change: 1}` (whole-document sync) and `semanticTokensProvider` = `{legend, full: true}` |
| `initialized` | nothing |
| `shutdown` | answers `null`. After it every request gets error -32600 and notifications are dropped |
| `exit` | the program ends: status 0 if `shutdown` came first, 1 if not |
| `textDocument/didOpen`, `didChange` | keeps the text, runs the front end and the lint rules on it, sends `textDocument/publishDiagnostics` |
| `textDocument/didClose` | forgets the text and sends an empty diagnostics list for it |
| `textDocument/semanticTokens/full` | the tokens of the front end's lexer, comments kept |

**Diagnostics.** One entry for each finding `planc-lint` would print: `range`, `severity`
(1 error, 2 warning), `code` (the id, such as `C011` or `L002`), `source` = `planc`,
`message`. The range starts at the diagnostic's line and column and runs for its length.
A finding inside an included file is shown on the `$INCLUDE` line of the open document
through which the file came in, and its message starts with `file:line:column:`.

**`$INCLUDE` files** are looked for in the directory of the open file (when its URI is a
`file:` one), then in the `includePaths` directories, with the name mapping of
`lint-rules.md`. Included files are read from disk, also when they are open in the editor
with changes that are not saved.

**Semantic tokens.** Types sent, in the order of the legend: `keyword`, `variable` (every
name), `number`, `string` (also `#x` character literals), `comment`, `operator`, `macro`
(a `$` compiler command). No modifiers. Brackets, commas and statement ends are not sent.
A token that runs over a line end (a string can) is sent as one piece per line.

**Positions.** The protocol counts from 0 and counts UTF-16 code units. PLANC source is
7-bit, so one character is one byte and one unit, and the server counts bytes. A file with
multi-byte UTF-8 in it is not PLANC; its columns after such a character would be counted in
bytes.

**Bad input.** Text that is not JSON gets error -32700 with `id` null. JSON that is not a
message (an array, a wrong kind of `id`, no `method`) gets -32600. A request the server
does not know gets -32601; a notification it does not know is dropped. A notification it
knows but cannot use (no `uri`, a change that is not the whole text) is reported with
`window/logMessage`, type 1, and changes nothing. A frame without a usable
`Content-Length` gets -32700 and reading goes on with the next header. A body larger than
64 MB is read and thrown away. The end of the input ends the program with status 1.

## 2. What waits for the front end

`textDocument/hover`, `textDocument/definition`, `textDocument/documentSymbol`. The reason
and the exact functions asked for are in `needed-from-front-end.md`. The capabilities do
not offer them; a request for one is answered with error -32601, "... is not available".

## 3. Where the protocol names come from

Checked on 2026-10-12 against the machine-readable specification of LSP 3.17,
`_specifications/lsp/3.17/metaModel/metaModel.json` on the `gh-pages` branch of the
GitHub repository `microsoft/language-server-protocol` (downloaded that day, 395 147 bytes).
Every name below was looked up in that file, not written from memory.

| where | names |
|---|---|
| methods | `initialize`, `initialized`, `shutdown`, `exit`, `textDocument/didOpen`, `textDocument/didChange`, `textDocument/didClose`, `textDocument/publishDiagnostics`, `textDocument/semanticTokens/full`, `textDocument/hover`, `textDocument/definition`, `textDocument/documentSymbol`, `window/logMessage`, `$/cancelRequest` |
| `InitializeParams` | `initializationOptions` |
| `InitializeResult` | `capabilities`, `serverInfo` (`name`, `version`) |
| `ServerCapabilities` | `textDocumentSync`, `semanticTokensProvider`, and the three not sent: `hoverProvider`, `definitionProvider`, `documentSymbolProvider` |
| `TextDocumentSyncOptions` | `openClose`, `change`; `TextDocumentSyncKind` Full = 1 |
| `SemanticTokensOptions` | `legend`, `full`; `SemanticTokensLegend`: `tokenTypes`, `tokenModifiers` |
| `SemanticTokenTypes` | `keyword`, `variable`, `number`, `string`, `comment`, `operator`, `macro` |
| `DidOpenTextDocumentParams` | `textDocument` (`TextDocumentItem`: `uri`, `languageId`, `version`, `text`) |
| `DidChangeTextDocumentParams` | `textDocument` (`uri`, `version`), `contentChanges` (each `{text}` for the whole document; the other form has `range`) |
| `DidCloseTextDocumentParams`, `SemanticTokensParams` | `textDocument` (`uri`) |
| `PublishDiagnosticsParams` | `uri`, `version`, `diagnostics` |
| `Diagnostic` | `range`, `severity`, `code`, `source`, `message`; `DiagnosticSeverity` Error = 1, Warning = 2 |
| `Range`, `Position` | `start`, `end`; `line`, `character` |
| `SemanticTokens` | `data` |
| `LogMessageParams` | `type`, `message`; `MessageType` Error = 1 |
| `ErrorCodes` | ParseError -32700, InvalidRequest -32600, MethodNotFound -32601, InvalidParams -32602, InternalError -32603, ServerNotInitialized -32002 |

**Not in that file, written from memory of the specification's text - to be checked by
the owner:**

- the base protocol: the header `Content-Length: <bytes>`, the optional `Content-Type`,
  each header line ended by CR LF, an empty line before the body;
- the five numbers of a semantic token: line relative to the token before, start character
  relative to the token before when on the same line, length, index into `tokenTypes`,
  modifier bits;
- a request before `initialize` is answered with ServerNotInitialized and a notification
  is dropped, except `exit`;
- after `shutdown` a request is answered with InvalidRequest;
- the exit status of `exit`: 0 after `shutdown`, 1 without;
- a client without the capability `multilineTokenSupport` must not be sent a token that
  runs over a line end;
- a request whose method starts with `$/` and is not known is answered with
  MethodNotFound, a notification of that kind may be dropped;
- the JSON-RPC 2.0 envelope: `jsonrpc`, `id`, `method`, `params`, `result`, `error`
  (`code`, `message`), and `id` null in an answer when the id could not be read.

## 4. Not verified

- The server was run as a real process once from a Node script (initialize, a broken
  message, a broken header, didOpen, semantic tokens, shutdown, exit: the right answers,
  status 0). It has not been run inside VS Code or any other editor.
- It has only been built with GCC on Linux. `main.c` puts the two streams in binary mode
  under `_WIN32`; that branch has not been compiled.
