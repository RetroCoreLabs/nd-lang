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
Both servers answered "Method not found" to signature help, folding, formatting, quick fixes and workspace symbol
search; `npl --lsp` also to find references and rename. Updated 2026-11-29: PLANC find references and rename; later the
same day PLANC completion and signature help; NPL find references, rename and semantic colouring; MAC and MAC listing
outline, go to definition and find references, MAC rename and errors while typing; go to definition, find references,
rename and errors while typing in ND-100 and ND-500 assembly (`npm test`: 828 checks, 0 failed). MAC and assembly completion: run-tests.js and asm-checks.js check that the words and the labels or symbols of LINES.mac, LINES.nd100-g.s and LINES.nd500-g.s are offered, each once.

| Feature | NPL | PLANC | MAC | MAC listing | nd100asm | nd500asm | ND C |
|---|---|---|---|---|---|---|---|
| Syntax colouring | partial: 2 probes wrong (test FAILS) | yes, no test | yes | yes, no test | yes | yes | VS Code's own C grammar (not ours, not measured) |
| Errors while typing | yes | yes | yes (our mac) | no | yes (nd100-as) | yes (nd500-as) | partial: on save / view open only |
| Hover | yes (server + extension words) | yes (server); extension keyword hover not really tested | yes | yes | yes | yes | no (ours) |
| Completion | yes | yes (incl. record components behind "." and in USING) | yes (commands, permanent symbols, symbols of the file) | no | yes (assembler words, labels) | yes (assembler words, labels) | no (ours) |
| Signature help | no | yes | no | no | no | no | no |
| Go to definition | yes | yes | yes (in the file) | yes (in the file) | yes (labels, in the file) | yes (labels, in the file) | no (ours) |
| Find references | yes (open document only) | yes (every PLANC file of the workspace folders and the files they $INCLUDE; IMPORT/EXPORT not linked) | yes (in the file) | yes (in the file) | yes (labels, in the file) | yes (labels, in the file) | no |
| Outline (symbols) | yes | yes | yes | yes | yes (labels) | yes (labels) | no (ours) |
| Rename | yes (open document only) | yes (across the workspace as find references; refused when a file would compile otherwise) | yes (in the file) | none by design: the listing is made by mac -L, an edit of it changes nothing | yes (labels, in the file) | yes (labels, in the file) | no |
| Workspace symbol search | no | yes (modules, routines, types, constants, global data of every .PLNC under the workspace folders) | no | no | no | no | no |
| Folding | VS Code indent folding only (not measured) | same | same | same | same | same | VS Code C |
| Semantic colouring | yes | yes | no | no | no | no | no |
| Formatting | no | yes (indent and line ends only) | no | no | no | no | no |
| Code actions / quick fixes | yes (NPL002 "declare INTEGER") | yes (":=", "<>", "=<", C004 "declare INTEGER") | no | no | no | no | no |

## Evidence

- initialize, planc: textDocumentSync, semanticTokensProvider (keyword, variable, number, string, comment, operator, macro),
  hoverProvider, definitionProvider, documentSymbolProvider, referencesProvider, renameProvider, completionProvider,
  signatureHelpProvider, documentFormattingProvider. Nothing else.
- initialize, npl: textDocumentSync, documentSymbolProvider, definitionProvider, hoverProvider, completionProvider,
  referencesProvider, renameProvider, semanticTokensProvider (keyword, type, variable, number, string, operator, macro,
  property). Nothing else.
- PLANC diagnostics: didOpen gives 0 diagnostics; didChange with a bad line gives C002 ILLEGAL SYNTAX ")" at line 2 etc.
  run-tests.js: 40 PLANC probes, diagnostics equal planc --lint.
  Since 2026-12-12 (plan C16) the `code` of a front end message is its PLANCnnn code from the message table
  src/planc/fe/messages.c (C002 above is now PLANC002; the list of codes: docs/tools/message-codes.md); a lint rule keeps its
  L id. tools_unit_tests case lsp.diagnostics_take_code_and_text_from_the_table checks every code and text against the
  table and the front end's own text.
  Since 2026-12-14 (plan M1) the server sends the modern messages by default: the message is the modern text with
  "help: ..." on a line below it where one is known, the `code` is the shown code (C004, the one `planc --explain`
  takes), and knock-on messages are left out (rules: docs/tools/message-codes.md). The setting `planc.messages`
  (`initializationOptions.messages`, "modern" or "nd") gives the real compiler's texts, every message and the PLANCnnn
  code as before; the tests above and run-tests.js use "nd". tools_unit_tests case lsp.modern_messages_by_default
  checks both forms on `B := 1`.
  Lint rule L006 (2026-12-11, an IMPORT whose type differs from the EXPORT in the same file; docs/tools/lint-rules.md):
  reaches the editor as a warning with code L006 on the name in the IMPORT. tools_unit_tests case
  lsp.import_differs_from_export_reaches_the_editor opens the text of probe EXS06 and checks the one diagnostic.
- PLANC outline: module lines with stack, n, total, twice, show ... with correct ranges.
- PLANC hover on total (21:9) -> "INTEGER : n, total"; on twice (21:16) -> "ROUTINE INTEGER,INTEGER : twice".
  Definition of the same -> line 3 col 13 and line 5 col 26, both right. Only module-level names were tried, not
  locals in a routine.
- PLANC semantic tokens: data starts MODULE=keyword, lines=variable, INTEGER/ARRAY=keyword - right.
- PLANC signature help (2026-11-29, src/planc/lsp/server.c do_signature_help): in the brackets of a call of a routine declared in
  the source, its declaration and the argument the place is in. run-tests.js on the real probe tests/oracle/be/BE01.PLNC:
  r3(1,g,|3) is argument 2 of r3; sub( inside OUTPUT( is sub; in the string of OUTPUT nothing (a standard routine);
  sub(sub(9,|1), ..) the inner call, sub(sub(9,1), |sub(5,2)) the outer; fact( inside sub(; r0 with no brackets nothing:
  pass. The parameters are one label, without the range of each.
- PLANC completion (2026-11-29, src/planc/lsp/server.c do_completion, visible_at): the reserved words and every name declared in
  front of the place whose module, routine or program holds it; components of a record are not offered. run-tests.js on
  the real probe tests/oracle/be/BE15.PLNC: on line 25 (in ADD in NEST) k, m, acc, grid, add, the module's names and the
  reserved words, and not la, lb (SLOT's), v (P's), twice (declared later), main; in MAIN no names of NEST: pass.
  Record components (2026-12-11, member_target in server.c, front-end calls `planc_record_components` and
  `planc_using_components`): behind a record and "." only the components of that record; inside USING the
  components of each item are offered alone, once each. tools_unit (tests/tools/test_lsp.c,
  completion_behind_a_record_and_dot, completion_inside_using) on real sources: T1201 `pp.` (a record pointer) and
  `corner.` give px py; T0902 `b1.` title bought pages, `b1.bought.` year month dayno, the same for `shelf(i).` and
  `shelf(i).bought.` (array of records); FWD07 `xa.` pb va, `xa.pb.` vb (pointer to a record declared later); a
  half-typed `pp.` that does not compile gives px py, `n.` (no record) and `q.` (not declared) an empty list; USE02
  inside `USING v1, v2` f g h once each, after ENDUSING none, inside `USING v2` alone f h and no g, behind `v1.` f g;
  T0904 inside `USING store(1)` partname partno instock, after the block none: pass. Not handled: blanks around the
  ".", an operand in front that is no name (a call, `IND(p)`): an empty list.
- PLANC formatting (2026-12-11, src/planc/lsp/server.c do_formatting): sets the blanks at the start of each line to the
  nesting depth, two blanks a step, and takes blanks off line ends; nothing else changes. Rules copied from the
  tutorial programs and the RM's chapter 7 examples: routine body one step in, module body not; IF, CASE, RECORD,
  DO, USING open a block; ELSE, ELSIF, INCASE, EXITFOR, EXITWHILE and the END words one step out. Left as they are:
  lines after a line with '&', `$` lines, macro bodies, lines with a tab in them, lines that would reach 150
  characters; a source with a bad token or block words that do not pair up gets no edits. Measured: of the 227
  tutorial programs, 225 are already in this layout; with every line's blanks taken away, 215 come back byte for
  byte (the other 12: two odd layouts, one '&' line, four macro bodies, five programs with errors on purpose).
  tests/tools/test_lsp.c: formatting_indents_by_blocks, formatting_leaves_a_broken_source, and
  formatting_keeps_the_meaning_of_every_tutorial_program (same tokens on the same lines and same messages for all
  227, and a second formatting changes nothing). A wider check by hand on 5 363 .PLNC files under tests/ and
  src/planc/runtime/ (compiled with `planc --emit c` before and after): 4 313 changed by formatting, all 5 363 give the same C
  and the same messages. The first run of that check found one real change - a tab inside a string turns into
  blanks up to a tab stop counted from the line start (probe LEX86) - so lines with a tab are now left. Not in run-tests.js (no extension check
  for formatting); never tried inside VS Code.
- PLANC find references and rename (2026-11-29, src/planc/lsp/server.c write_uses: every name of the open document the
  front end binds to the declaration, the same question hover asks): tests/tools/test_lsp.c references_find_every_use
  and rename_writes_every_use (a variable, a routine named in EXPORT, a record component after the point, a standard
  routine gives none; a bad new name and a place with no declared name are refused); run-tests.js on the real probe
  tests/oracle/dcl/DCL09.PLNC: references of i2 at 4:11 5:16 6:19 11:15, rename of e1 at 5:11 9:15 10:6: pass. Not
  found: uses in an included file or in another module. initialize now also offers referencesProvider and
  renameProvider.
- PLANC whole workspace (2026-12-14, src/planc/lsp/server.c, the part "the workspace"; front end call planc_file_name
  in planc.h). What a project is, is not decided (docs/plan-nd-dev-extension.md); the server takes every *.PLNC / *.plnc
  under the workspace folders of initialize (workspaceFolders, else rootUri), the open documents, and the $INCLUDE files
  the front end finds for each. Workspace symbol search: modules, routines, programs, types, constants and data at the
  outer or module level of each such file (not parameters, locals, record components, IMPORTs, "?" predeclarations, nor
  what an included .SYMB file declares); a part of the name, capitals and small letters the same. The list is read at
  initialize and again on didSave and workspace/didChangeWatchedFiles (the extension watches `**/*.{PLNC,plnc}`).
  Find references and rename: a name is a use when the front end binds it to the same declaration (a file and the offset
  of its name), in any of those files and the files they include - no text matching. Across files the front end binds
  through $INCLUDE only: IMPORT and EXPORT are NOT linked (an IMPORT is a declaration of its own; the linker joins it to
  the EXPORT), so references of an imported name stay in the importing module and rename of it is refused. Rename runs
  the front end on every file with a use, before and after, and refuses when the messages (code, file, line) differ or
  a name would be bound to another declaration. tests/tools/test_lsp.c on five tutorial programs copied to
  tests/tools/data/ws (T1501, T1502, T15INC1.SYMB from ch15, T1201 from ch12, T1401 from ch14):
  workspace_symbol_lists_every_file, workspace_symbol_follows_file_events (delete, create, didSave),
  references_reach_the_included_file (boxes of T1501 at 6:42 and 6:75 and its declaration in T15INC1.SYMB 3:11; asked
  from T15INC1.SYMB, newline's use in T1501), references_do_not_link_import_to_export (T1401), rename_across_the_included_file
  (two files), rename_refused_when_a_file_would_compile_otherwise (boxes to shelves refused; stack of T1502 accepted with
  its own error unchanged), file_names_of_an_analysis (planc_file_name: source, include, macro text NULL): pass.
  run-tests.js starts a second planc --lsp on tests/tools/data/ws: workspace symbol apples, references of boxes across
  T1501 and T15INC1.SYMB, rename into two files: pass. Not measured: the time of the walk and the index on a large tree
  (initialize waits for it); never tried inside VS Code. A folder added later (didChangeWorkspaceFolders) is not taken in.
- NPL diagnostics: didChange with a bad line gives NPL015 and NPL009 with classic NPL-1896D text. run-tests.js compares
  probe diagnostics (code and line) with the compiler: pass.
- NPL outline: S with V (INTEGER) and TAB (INTEGER ARRAY). Hover on V -> "**V** - INTEGER" + declaration. Definition of
  V and TAB -> lines 2 and 3, right. Completion: 60 items incl. V, TAB, S; second text 62 items incl. LOCV, L1, FIVE, SQ.
- NPL semantic tokens (2026-11-29, src/npl/lsp/npl_lsp.c do_semantic_tokens): the tokens of the compiler's own lexer
  (npl_tokens_json, the classes the colouring grammar is tested against). run-tests.js on tests/data/npl/LINES.npl: SUBR a
  keyword, S a name, INTEGER a type, in "A:=V" A a register (property) and V a name, and every token where npl --tokens
  has it: pass.
- NPL quick fix: src/fixes.ts, registered for npl only; run-tests.js fixFor checks (NPL002 insert, no fix for GO/CALL/array): pass.
- PLANC quick fixes (2026-12-14, src/planc/lsp/server.c fix_of and do_code_action): the server answers
  textDocument/codeAction with a "quickfix" WorkspaceEdit for a diagnostic that carries a fix in its `data`. Fixes:
  `name := value` -> `value =: name` (the text of the help line); `<>` -> `><`; `=<` -> `<=`; NOT PREVIOUSLY DECLARED
  on `NAME := DIGITS` (at most 32767) -> `INTEGER : NAME` on the line after the PROGRAM/ROUTINE heading, kept only when
  the front end run again on the fixed text gives fewer errors and none on the new line. tests/tools/test_lsp.c on
  real files: tutorial ch03/T0312 (`a := 5` -> `5 =: a`; `b =: 7` no fix), ch05/T0503 (`<>` and `=<` on lines 6
  and 7, one fix each also with `--messages nd`; the other errors no fix), tests/tools/data/modern/ASSIGN.PLNC (both
  fixes, the fixed text gives no message on its lines but INISTACK MISSING); no fix for `B := X`, `B := 70000`, a
  line with `;`, a fix made for an older text. run-tests.js asks the real `planc --lsp` for the fixes of T0503:
  pass. Hover on a diagnostic gives the long help of its code (the text of `planc --explain`), test
  hover_on_a_diagnostic_gives_the_long_help: pass. The VS Code client (vscode-languageclient) shows the server's
  code actions; not tried inside VS Code by hand.
- NPL colouring: run-tests.js "the colouring grammar differs from the compiler tokens": 1444 probes, 2 numbers coloured
  storage.type.declaration.npl (Y703-HS-A-END.npl:3:4, Y718-HS-2H-EOL.npl:3:4) -> FAIL.
- MAC colouring: same test, "MAC grammar: 8 lines coloured, 0 wrong". MAC and listing hover: run-tests.js hover checks
  ()FILL, )KILL, symbol V on line 3, octal word -> decimal, listing columns): pass.
- PLANC and MAC-listing grammars: no test found that checks them.
- nd100asm / nd500asm: tests/asm-checks.js - every instruction has a hover, hover text is the source's summary or the
  manual section number and heading (no manual text copied), saved .s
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
- NPL find references and rename (2026-11-29, src/npl/lsp/npl_lsp.c do_references, do_rename): every name token of the
  compiler's own lexer (npl_tokens_json) whose five letters refer, on its line, to the same record definition finds. run-tests.js
  on tests/data/npl/LINES.npl: V at 1:8 5:5 7:6, TAB at 2:14 10:5 (lines and characters from 0), the SUBR local LOCV of a
  second text; rename of V to COUNT edits those three; TAB (a name entered), INTEG (a word), 9X and A (a register) are
  refused: pass.
- ND-100 and ND-500 assembly errors while typing (2026-11-29, src/asmcheck.ts, src/extension.ts): the text is assembled by
  nd100-as -u or nd500-as -L (the flags planc-run gives; the assembler settings ndlang.c.nd100.assembler and
  ndlang.c.nd500.assembler, on Windows inside WSL) in a temporary folder and its messages become problems on their lines.
  tests/asm-checks.js with the real assemblers: none in the four saved .s files of tests/data; "foo 3" gives the two
  nd100-as errors of line 3; two unknown instructions give nd500-as's two Fatal lines: pass. Found while testing: nd500-as
  without -L ended with a segmentation fault on "go L2" with L2 undefined (with -L it gave its messages and stopped);
  nd500-as is not in this repository.
- MAC errors while typing (2026-11-29, src/extension.ts, src/macrefs.ts macProblems): the text is assembled by our mac -u in a
  temporary folder; its ERROR lines and its list of symbols still undefined at the end become problems. An undefined
  operand or instruction is reported by mac at the end of the source, so mac now keeps the line of its first use
  (src/mac/src/mac.h use_line, sym_note_use; the real MAC prints no place) and the error marks the name there.
  run-tests.js: none on tests/data/npl/LINES.mac; on a text with W, ZZ, FOO and BAR undefined, W and ZZ errors at their
  names on lines 2 and 3, FOO and BAR warnings on line 4: pass. mac_unit: the line and file of the first use.
- MAC outline, go to definition, find references, rename (2026-11-29, src/macrefs.ts, the rules of src/mac/src/mac_stmt.c:
  % comments, ; statements, NAME, and NAME= definitions, five-character keys, the first definition kept): run-tests.js on
  tests/data/npl/LINES.mac: the outline V TAB ,0001 ,0003 ,0002 ,0004 ,0005 at their lines; references of V, TAB, ,0001
  (also in )KILL); LDA ,X is no label; RBLOAD is BLOAD; rename refuses a name of the file, more than five characters and a
  number: pass. The MAC listing (the same file, kind listing): the symbol column is a definition, the statement column
  is read as MAC; run-tests.js on tests/data/npl/LINES.lst: the outline, references of V and TAB, the definition of V at
  row 3 column 82: pass. The providers are not run inside VS Code.
- ND-100 and ND-500 assembly go to definition, find references, rename of labels (2026-11-29, src/asmrefs.ts, the name rules
  of nd100-as aslex.l and nd500-as lex.l): tests/asm-checks.js on planc/LINES.nd500-g.s (p_TWICE at 19:0 20:24 69:13, L1 in
  "go L1:b"), planc/LINES.nd100-g.s (Lv1), c/lines.nd100-g.s (_twice, also in .globl and "[.word _twice]"), none in comments,
  strings, /* */ or numbers; rename refuses another label, any word of the file and a bad name: pass. A quoted ND-100 label
  ("q r":) has no references. The providers are not run inside VS Code.
- Crash dumps (2026-12-02, src/planc.ts dumpDescriptor, src/plancrun.ts): the attribute "dump" of debug types npl and planc and
  the page of a .DUMP file start nd100x or nd500x with --dump FILE --dap PORT. run-tests.js: the command line on Linux and
  through wsl.exe, launch sent out as attach, the page and package.json; tests/dump-dap-test.js on a real dump of each machine
  (Linux, and Windows with the emulator in WSL): the stop and its text, the stack, continue refused, the port free after the
  end: pass. The page, the command and the session are not run inside VS Code.
- Not measured: anything inside a running VS Code (extension not installed by rule); WASM and nd100x debug tests not run.
