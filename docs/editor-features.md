# Editor features: the same in every ND language

## The rule

Every language the extension handles - NPL, PLANC, MAC, the MAC listing, ND-100 assembly, ND-500 assembly
and ND C - supports the same editor features. A language that lacks one has a work item for it below; a gap is
never "by design" unless it is written here with its reason.

The features: syntax colouring; errors while typing; hover; completion; signature help (the parameter hint
while typing a call); go to definition; find references; outline; rename; workspace symbol search; folding;
semantic colouring; formatting; quick fixes.

Each feature counts only when a test checks a correct answer on a real file. A server that claims a feature and
answers nothing useful counts as missing.

## Where each language stands (measured 2026-11-22)

The language servers (`planc --lsp`, `npl --lsp`) were started with no editor and sent real requests on real
files; the features the extension gives itself were checked by `npm test` (603 checks, 1 failed: BUGS.md P1).
Both servers answer "Method not found" to signature help, folding, formatting, quick fixes and workspace
symbol search; `npl --lsp` also to find references and rename. Updated 2026-11-29: PLANC find references and rename.

| Feature | NPL | PLANC | MAC | MAC listing | nd100asm | nd500asm | ND C |
|---|---|---|---|---|---|---|---|
| Syntax colouring | partial: 2 probes wrong (test FAILS) | yes, no test | yes | yes, no test | yes | yes | VS Code's own C grammar (not ours, not measured) |
| Errors while typing | yes | yes | no | no | no | no | partial: on save / view open only |
| Hover | yes (server + extension words) | yes (server); extension keyword hover not really tested | yes | yes | yes | yes | no (ours) |
| Completion | yes | no | no | no | no | no | no (ours) |
| Signature help | no | no | no | no | no | no | no |
| Go to definition | yes | yes | no | no | no | no | no (ours) |
| Find references | no | yes (open document only) | no | no | no | no | no |
| Outline (symbols) | yes | yes | no | no | yes (labels) | yes (labels) | no (ours) |
| Rename | no | yes (open document only) | no | no | no | no | no |
| Workspace symbol search | no | no | no | no | no | no | no |
| Folding | VS Code indent folding only (not measured) | same | same | same | same | same | VS Code C |
| Semantic colouring | no | yes | no | no | no | no | no |
| Formatting | no | no | no | no | no | no | no |
| Code actions / quick fixes | yes (NPL002 "declare INTEGER") | no | no | no | no | no | no |

## Evidence

- initialize, planc: textDocumentSync, semanticTokensProvider (keyword, variable, number, string, comment, operator, macro),
  hoverProvider, definitionProvider, documentSymbolProvider, referencesProvider, renameProvider. Nothing else.
- initialize, npl: textDocumentSync, documentSymbolProvider, definitionProvider, hoverProvider, completionProvider. Nothing else.
- PLANC diagnostics: didOpen gives 0 diagnostics; didChange with a bad line gives C002 ILLEGAL SYNTAX ")" at line 2 etc.
  run-tests.js: 40 PLANC probes, diagnostics equal planc --lint.
- PLANC outline: module lines with stack, n, total, twice, show ... with correct ranges.
- PLANC hover on total (21:9) -> "INTEGER : n, total"; on twice (21:16) -> "ROUTINE INTEGER,INTEGER : twice".
  Definition of the same -> line 3 col 13 and line 5 col 26, both right. Only module-level names were tried, not
  locals in a routine.
- PLANC semantic tokens: data starts MODULE=keyword, lines=variable, INTEGER/ARRAY=keyword - right.
- PLANC completion: -32601 Method not found.
- PLANC find references and rename (2026-11-29, src/lsp/server.c write_uses: every name of the open document the
  front end binds to the declaration, the same question hover asks): tests/tools/test_lsp.c references_find_every_use
  and rename_writes_every_use (a variable, a routine named in EXPORT, a record component after the point, a standard
  routine gives none; a bad new name and a place with no declared name are refused); run-tests.js on the real probe
  tests/oracle/dcl/DCL09.PLNC: references of i2 at 4:11 5:16 6:19 11:15, rename of e1 at 5:11 9:15 10:6: pass. Not
  found: uses in an included file or in another module. initialize now also offers referencesProvider and
  renameProvider.
- NPL diagnostics: didChange with a bad line gives NPL015 and NPL009 with classic NPL-1896D text. run-tests.js compares
  probe diagnostics (code and line) with the compiler: pass.
- NPL outline: S with V (INTEGER) and TAB (INTEGER ARRAY). Hover on V -> "**V** - INTEGER" + declaration. Definition of
  V and TAB -> lines 2 and 3, right. Completion: 60 items incl. V, TAB, S; second text 62 items incl. LOCV, L1, FIVE, SQ.
- NPL semantic tokens: Method not found.
- NPL quick fix: src/fixes.ts, registered for npl only; run-tests.js fixFor checks (NPL002 insert, no fix for GO/CALL/array): pass.
- NPL colouring: run-tests.js "the colouring grammar differs from the compiler tokens": 1444 probes, 2 numbers coloured
  storage.type.declaration.npl (Y703-HS-A-END.npl:3:4, Y718-HS-2H-EOL.npl:3:4) -> FAIL.
- MAC colouring: same test, "MAC grammar: 8 lines coloured, 0 wrong". MAC and listing hover: run-tests.js hover checks
  ()FILL, )KILL, symbol V on line 3, octal word -> decimal, listing columns): pass.
- PLANC and MAC-listing grammars: no test found that checks them.
- nd100asm / nd500asm: tests/asm-checks.js - every instruction has a hover, hover text equals the source, saved .s
  output in tests/data coloured with no unknown word: pass. No language server for either.
- nd100asm / nd500asm outline: src/asmoutline.ts lists every label (the lexer rules of nd100-as aslex.l and nd500-as lex.l, as
  in the grammars), registered as the document symbols of both languages in src/extension.ts. tests/asm-checks.js compares the
  labels of planc/LINES.nd500-g.s, c/lines.nd500-g.s and c/lines.nd100-g.s with lists taken from the files, and checks
  comments, strings, ";" and the ND-500 size letter after ":": pass. The provider itself is not run inside VS Code.
- ND C: src/cbeside.ts fills a diagnostics set from the ND C compilers when a view is made or the file saved; run-tests.js
  parseCProblems on tests/data/c/*-errors.txt: pass. Not measured inside VS Code.
- ND-500 address listing (PLANC: show ND-500 listing beside, src/asmlisting.ts): a plain text view with the address and
  bytes of every line of the text segment, from the map of nd500-as -am and the text segment of its object; highlight both
  ways through the .stabd marks of the ND-500 view. run-tests.js nd500ListingChecks on planc/LINES.nd500-g.s with the
  saved .map and .o (rows, a row that goes on, every byte once, owners, nd500-as still writes the same files): pass. No
  colouring, hover or other feature on it. There is no ND-100 listing: the map of nd100-as -am names the wrong lines
  (docs/TODO.md B3).
- Not measured: anything inside a running VS Code (extension not installed by rule); WASM and nd100x debug tests not run.
