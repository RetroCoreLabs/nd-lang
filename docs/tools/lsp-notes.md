# planc --lsp: what it does and what the protocol names were checked against

`planc --lsp` is a Language Server Protocol server for PLANC in C99 with no dependencies. It
speaks JSON-RPC 2.0 on standard input and output with `Content-Length` frames and takes no
arguments.

| file | holds |
|---|---|
| `src/planc/lsp/json.c` | the JSON reader and writer and the growing text buffer |
| `src/planc/lsp/frame.c` | cutting the input into frames |
| `src/planc/lsp/server.c` | the server: `lsp_handle` takes the text of one message and gives the texts of the answers |
| `src/planc/lsp/main.c` | the loop around standard input and output |
| `tests/tools/test_json.c`, `test_frame.c`, `test_lsp.c` | the unit tests; they call the functions with strings and start no process |

## 1. What is in

| message | what the server does |
|---|---|
| `initialize` | reads `initializationOptions.includePaths` (an array of directory names; entries that are not strings are skipped) and answers with its capabilities: `textDocumentSync` = `{openClose: true, change: 1}` (whole-document sync), `semanticTokensProvider` = `{legend, full: true}`, `hoverProvider`, `definitionProvider` and `documentSymbolProvider` = `true` |
| `initialized` | nothing |
| `shutdown` | answers `null`. After it every request gets error -32600 and notifications are dropped |
| `exit` | the program ends: status 0 if `shutdown` came first, 1 if not |
| `textDocument/didOpen`, `didChange` | keeps the text, runs the front end and the lint rules on it, sends `textDocument/publishDiagnostics` |
| `textDocument/didClose` | forgets the text and sends an empty diagnostics list for it |
| `textDocument/semanticTokens/full` | the tokens of the front end's lexer, comments kept |
| `textDocument/hover` | the declaration of the name under the cursor, as a `Hover` whose `contents` is a `MarkupContent` of kind `plaintext`; `null` if the name is bound to nothing that is declared in the source |
| `textDocument/definition` | a `Location`: the URI of the file the declaration is in and the range of the name there; `null` as for hover |
| `textDocument/documentSymbol` | the outline as a tree of `DocumentSymbol` |
| `textDocument/codeAction` | the quick fixes of the diagnostics in the request's context that carry a fix in `data` (`:=`, `<>`, `=<`, a declaration for NOT PREVIOUSLY DECLARED; server.c fix_of), each a `CodeAction` of kind `quickfix` with one `TextEdit`; a fix whose old text no longer stands at its place is left out. On a diagnostic, hover starts with the long help of its code (the text of `planc --explain`) |

**Hover.** The first line is the declaration as one line of source text (`type_text` of
`planc_symbol_get`): `INTEGER ARRAY : stack(0:200)`, `ROUTINE VOID,INTEGER (INTEGER) :
bump(step)`, `TYPE node = RECORD`. Lines that follow, each only when it applies: `ALIAS
'x'`; `parameter NAME` or `enumeration value NAME`; `predeclared with ?`; `imported`;
`exported`; `FILE:LINE` when the declaration is in an included file; `declared by the macro
call at FILE:LINE`.

**Go to definition.** A name in the open document gives that document's URI as the editor
wrote it; a name declared in an included file gives a `file:` URI made from the path the
file was read from (every byte that is not a letter, a digit, `-`, `.`, `_`, `~` or `/` as
`%XX`). A declaration made by a macro call is answered with the place of the call and an
empty range. A name used before its `?` predeclaration is completed goes to the real
declaration.

**The outline.** One entry for each declaration of the open document: modules, routines and
the program (`SymbolKind` Function), data (Variable), constants (Constant), types (Struct),
components (Field), enumeration values (EnumMember), labels (Key), macros (Function). Under a
module stand its declarations, under a routine its locals and the routines declared inside
it, under a `TYPE` its components or values. Not listed: parameters, `?` predeclarations (the
real declaration is), what `IMPORT` declares, and what an included file or a macro call
declares. `range` is the whole declaration (heading to the end of `ENDROUTINE` /
`ENDMODULE`); when the end is missing it stops at the end of the name. `selectionRange` is the
name, `detail` the hover line.

All three run the whole front end on the document for every request (no result is kept
between requests), with no limit on chained `ILLEGAL CHARACTER` errors.

**Diagnostics.** One entry for each finding `planc --lint` would print: `range`, `severity`
(1 error, 2 warning), `code`, `source` = `planc`, `message`. The `code` of a message of the
front end is its code in the message table `src/planc/fe/messages.c` (such as `PLANC011`; the
list: [message-codes.md](message-codes.md)); a lint rule of ours keeps its id (such as
`L002`). `planc --lint` still prints the C... and F... ids of `lint-rules.md`. The message
text is the front end's own, made from the same table; the server writes no text of its own (only the place in front
for a finding in an included file, below). The range starts at the diagnostic's line and column and runs for its length.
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

## 2. What is not in

Find all references, rename, completion, and semantic tokens that tell a routine from a
type or a constant (every name is `variable`). References need the uses of a name, which the
front end does not hand out (`needed-from-front-end.md` section 2a).

## 3. Where the protocol names come from

Checked on 2026-10-12 (the names of hover, definition and the outline in a second download
the same day, the same 395 147 bytes) against the machine-readable specification of LSP 3.17,
`_specifications/lsp/3.17/metaModel/metaModel.json` on the `gh-pages` branch of the
GitHub repository `microsoft/language-server-protocol` (downloaded that day, 395 147 bytes).
Every name below was looked up in that file, not written from memory.

| where | names |
|---|---|
| methods | `initialize`, `initialized`, `shutdown`, `exit`, `textDocument/didOpen`, `textDocument/didChange`, `textDocument/didClose`, `textDocument/publishDiagnostics`, `textDocument/semanticTokens/full`, `textDocument/hover`, `textDocument/definition`, `textDocument/documentSymbol`, `window/logMessage`, `$/cancelRequest` |
| `InitializeParams` | `initializationOptions` |
| `InitializeResult` | `capabilities`, `serverInfo` (`name`, `version`) |
| `ServerCapabilities` | `textDocumentSync`, `semanticTokensProvider`, `hoverProvider`, `definitionProvider`, `documentSymbolProvider` |
| `HoverParams`, `DefinitionParams` (both `TextDocumentPositionParams`) | `textDocument` (`uri`), `position` (`line`, `character`) |
| `Hover` | `contents`, `range` (optional, not sent); `MarkupContent`: `kind`, `value`; `MarkupKind` PlainText = `plaintext` |
| result of `textDocument/definition` | `Definition` (a `Location`: `uri`, `range`) or null |
| `DocumentSymbolParams` | `textDocument` (`uri`) |
| `DocumentSymbol` | `name`, `detail`, `kind`, `range`, `selectionRange`, `children` |
| `SymbolKind` | Module = 2, Field = 8, Function = 12, Variable = 13, Constant = 14, Key = 20, EnumMember = 22, Struct = 23 |
| `TextDocumentSyncOptions` | `openClose`, `change`; `TextDocumentSyncKind` Full = 1 |
| `SemanticTokensOptions` | `legend`, `full`; `SemanticTokensLegend`: `tokenTypes`, `tokenModifiers` |
| `SemanticTokenTypes` | `keyword`, `variable`, `number`, `string`, `comment`, `operator`, `macro` |
| `DidOpenTextDocumentParams` | `textDocument` (`TextDocumentItem`: `uri`, `languageId`, `version`, `text`) |
| `DidChangeTextDocumentParams` | `textDocument` (`uri`, `version`), `contentChanges` (each `{text}` for the whole document; the other form has `range`) |
| `DidCloseTextDocumentParams`, `SemanticTokensParams` | `textDocument` (`uri`) |
| `PublishDiagnosticsParams` | `uri`, `version`, `diagnostics` |
| `Diagnostic` | `range`, `severity`, `code`, `source`, `message`, `data` (3.16, kept between publishDiagnostics and codeAction); `DiagnosticSeverity` Error = 1, Warning = 2 |
| code actions (looked up 2026-12-14 in the same file, again 395 147 bytes) | method `textDocument/codeAction`; `ServerCapabilities.codeActionProvider` = `CodeActionOptions` (`codeActionKinds`); `CodeActionParams`: `textDocument`, `range`, `context` (`CodeActionContext`: `diagnostics`); `CodeAction`: `title`, `kind`, `diagnostics`, `isPreferred`, `edit`; `CodeActionKind` QuickFix = `quickfix`; `WorkspaceEdit`: `changes` (DocumentUri to `TextEdit` list: `range`, `newText`) |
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
  (`code`, `message`), and `id` null in an answer when the id could not be read;
- that the `selectionRange` of a `DocumentSymbol` must lie inside its `range` (the server
  keeps to it);
- the form of a `file:` URI for a path (RFC 8089), which go to definition writes for an
  included file.

## 4. Not verified

- The server was run as a real process once from a Node script (initialize, a broken
  message, a broken header, didOpen, semantic tokens, shutdown, exit: the right answers,
  status 0). It has not been run inside VS Code or any other editor.
- It has only been built with GCC on Linux. `main.c` puts the two streams in binary mode
  under `_WIN32`; that branch has not been compiled. The Windows tool chain of the project
  is MinGW GCC (w64devkit), which has `_setmode`; no other Windows compiler is supported.
- Hover, go to definition and the outline are tested through `lsp_handle` with strings
  (`tests/tools/test_lsp.c`); they have not been tried in an editor.
