# Front end design - one library for the compiler, the linter and the LSP

The front end is a C library (`libplancfe`) with a small C API. Three programs use it: the
compiler driver, `planc --lint`, and `planc --lsp`. It is also built to WebAssembly so the VS Code
extension can run it without a native binary. It produces the IR described in `docs/ir.md`.

Citations: RM = `ND-60.117.5 EN PLANC Reference Manual.md`, UG = `ND-860117-6-EN PLANC - User
Guide and Reference Manual.md`. The BNF is RM Appendix F (lines 14009-14562).

## 1. Phases

```
source text
  -> reader        line structure, CR/LF/CRLF, 7-bit vs parity, $ directive lines
  -> preprocessor  $INCLUDE, $IF/$ELSIF/$ELSE/$ENDIF, $CONSTANT/$KILL, MACRO/ENDMACRO,
                   $TARGET-MACHINE and $CPU-EXTENSION as constants  (RM App. A 0.8-0.11)
  -> lexer         tokens with exact positions
  -> parser        error-tolerant recursive descent -> AST (full fidelity: every token kept)
  -> binder        declare-before-use symbol table, scopes, ? predeclarations, modules,
                   EXPORT/IMPORT matching
  -> checker       types, access modes, constant folding, layout (needs target facts)
  -> lowering      AST -> IR (loops to blocks, handlers, two-exit calls, INLINE expansion)
```

Lint and LSP stop after the checker. The compiler continues to lowering. Every phase appends
to one diagnostics list and **never stops early**: a file with 60 errors still gets a complete
AST with error nodes, so the editor can colour and navigate it.

## 2. Reader and preprocessor

- Line ends: CR LF (SINTRAN), LF, CR all accepted. The parity bit is stripped (SINTRAN text
  files carry it; the real compiler accepts 7-bit too - measured).
- A line whose first non-blank character is `$` is a compiler command (RM 11188: a blank or a
  special character comes before the command, and a space after it). Commands allowed in
  source are the ones marked "Source" in RM 10486-10533. `$*` is an inline assembly line and
  is passed to the IR verbatim (RM 10533, App. A 0.19). The same commands given interactively to
  the real compiler (`COMPILE`, `OPTION`, `LIST`, ...) are command-line options of ours.
- `$INCLUDE file` splices another file; positions keep the real file and line. `$EOF` ends the
  file. Nesting limit matches the compiler's message `TOO MANY NESTED INCLUDES, MACRO/INLINE
  EXPANSIONS`.
- Conditional compilation `$IF expr $THEN ... $ELSIF ... $ELSE ... $ENDIF` evaluates constant
  expressions over `$CONSTANT` names, `$TARGET-MACHINE` and `$CPU-EXTENSION` (UG 3312-3331).
  Skipped text is still *tokenised* for colouring but not parsed.
- `MACRO name(params) ... ENDMACRO` with textual parameter substitution (RM App. A 0.11); a
  statement containing a macro call may be ended by `;` but nothing may follow it (RM App. G 1).
- Column 72 and beyond: to check whether the real compiler ignores it (fixed-format heritage);
  not assumed.

## 3. Lexer

**Built** - `src/planc/fe/lexer.c`, tests `tests/unit/test_lexer.c` and `test_lexer_oracle.c`. The
rules below were each measured on PLANC-500 G; the table with the evidence is
`docs/measurements/lexer-2026-10-11.md`. The scanned manual is wrong or silent on several of
them, so that file wins where the two differ.

Two layers:

1. **Character reader.** Strips the parity bit; knows line ends; turns `%%` and `&&` into a
   literal `%` / `&`; a single `%` drops the rest of the line (also inside a string); a single
   `&` must be followed only by blanks or a comment and then joins the next line.
2. **Tokeniser.**
   - **Case**: 40B is subtracted from every character 140B-176B (so `{` is `[`), except in
     strings and after `#`.
   - **Identifiers**: letter, then letters, digits, `_`; a trailing `_` or `__` is
     `ILLEGAL CHARACTER`; only the first 10 characters count (RM 2.11), 7 across a BRF export
     on the ND-100 (RM App. G), ALIAS names up to 29 (RM 7.1). `@` is the in-value identifier.
   - **Reserved words**: the 71 in RM 2.3. The word operators (`ABS MOD SHIFT AND OR XOR NOT
     IN`) and the standard routines (`OUTPUT`, `SIZE`, ...) are **not** reserved: they are
     predeclared names a program may redeclare (the compiler warns). The lexer returns them as
     identifiers; the binder gives them their meaning.
   - **Numbers**: decimal, octal `777B`/`777b`, real `1.5` `11.` `1.E2` `1E5` `1.32E-4`.
     Integers are taken modulo 2^32 silently. A `-` is never part of a number. Anything glued
     to the end of a number is `ILLEGAL CHARACTER`. Reals are kept as text - the ND real
     formats are not the host's `double`.
   - **Character literal** `#x`: the next source character raw, also a blank.
   - **Strings** `'...'`: `''` is one apostrophe; a line end inside a string adds nothing and
     does not end it; `$` is an ordinary character (OUTPUT gives it its meaning at run time).
   - **Operators**: the longest run of punctuation is one token, looked up as a whole. Known
     runs: `+ - * / ** = >< > < >= <= =: :=: ++ -- : := ?`. An unknown run (`=-`, `<>`, `=<`)
     is one token; the parser reports `ILLEGAL SYNTAX "<run>"`. So `a=-1` is an error and
     `a = -1` is not. `. , ( ) ; " @` never join a run.
   - **`$`** followed directly by a letter or `*` starts a compiler command to the end of the
     line, anywhere on the line; `$` followed by a blank ends the statement.
   - **After `ILLEGAL CHARACTER`** the rest of the line is dropped together with its line end
     (the statement carries on with the next line). The parser must then discard that whole
     statement without a second message.
- Tokens carry byte offset, line, column and length. The lexer never fails and always ends
  with an end-of-file token; a fuzz case in the unit tests holds it to that.

## 4. Parser

Rule tables with citations and the lists of doubtful points: `docs/spec/`. What was settled
on the real compiler: `docs/measurements/` (declarations, expressions). Appendix F of the
manual is too damaged to be the grammar.

Recursive descent, with **precedence climbing** for expressions using
PLANC's 14 priorities (RM ch. 5; table in the `planc-programming` skill `references/operators.md`).
The two things that are unusual and must be right from the start:

1. **Store operators bind differently on each side**: `=:` and `:=:` have priority 1 on the
   left and 12 on the right (RM 5.1), so `2+a =: b` stores `2+a` and `a =: b + 1` stores `a`
   into `b` then adds 1 to the result (`a`). Chaining `5 =: a =: b` works because the value of
   a store is the stored value. The climber is given a left and a right binding power per
   operator.
2. **Routine invocation is postfix on the in-value**: `invalue rtn(p1,p2)` (RM 7953); the
   in-value may be a parenthesised expression (RM 7995); with exactly one parameter the
   parentheses may be omitted (RM 7993); a routine invocation has priority 11 unless it is named
   like an operator (RM 7995). So after parsing a primary, the parser looks for an identifier
   that is bound to a routine with an in-value - which requires the **binder to run during
   parsing** (PLANC is single-pass, declare-before-use; RM 7585 and the `?` predeclaration,
   RM 14138, 14478-14480).

Hence the parser and binder are one pass, as in the real compiler. Statements are
newline-terminated with `;` as an in-line separator; `,` separates actions in an action sequence
(RM 14310).

**Error tolerance.** On a syntax error the parser records the diagnostic (with the compiler's
own text where one exists - the full list is in the PLANC-500 binary and in RM App. B), inserts
an error node, and resynchronises at the next statement start: end of line, or a keyword that
opens or closes a block (`IF ENDIF FOR ENDFOR DO ENDDO CASE ENDCASE ON ENDON ROUTINE ENDROUTINE
MODULE ENDMODULE PROGRAM TYPE`). Block keywords are matched to their closers so one missing
`ENDIF` produces one error, not thirty - the real compiler's `MISSING KEYWORD,
ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON`.

**Full-fidelity AST.** Every token, including comments and skipped `$IF` regions, is reachable
from the tree (trivia on the following token). The LSP needs this for colouring, folding and
formatting; the compiler ignores it.

**As built (2026-10-12; `planc_root` 2026-12-11):** this paragraph is the plan, not the
code. The tree holds no comments, no brackets and nothing for skipped `$IF` text; the tools
work from the token list and the symbol lists. The tree itself is handed out by `planc_root`
and `planc_walk` (section 7), for a file with errors too. What the
parser really builds, node by node, and every walk over it: `docs/algorithms.md` section 5.
The method of each phase as built, and why not the other methods: the same page, sections 3
to 7.

## 5. Binder and checker

- Scopes: compilation (TYPE/CONSTANT before any module, RM 9608), module (nested, RM 9610-9616),
  routine (nested routines see the enclosing routine's locals), record (field names, `USING`
  blocks, dot notation).
- EXPORT/IMPORT: names are matched by **ALIAS** when given (RM 8.4); the 7-character BRF limit
  applies on the ND-100 and the 10-character internal limit everywhere (RM 14719-14721). Types
  of matching EXPORT/IMPORT pairs are checked at compile time only when both are in the same
  compilation (RM 9628).
- Types and layout per `docs/ir.md` sections 2-3; `SIZE`, `BIT_SIZE`, `BIT_POSITION`,
  `MININDEX`, `MAXINDEX` fold to constants where the operand is static.
- Access modes: `READ` parameters and in-values cannot be stored to (UG 6198); `WRITE` without
  `READ` cannot be read; the compiler's text is `INVALID ACTUAL PARAMETER, FORMAL PARAMETER
  DECLARED AS WRITE` for the call side.
- Handlers: record, for every call and every `ASSERT`, which `ON` block (if any) textually
  precedes it in the same routine (RM 7549) - that is the `err:` edge of `docs/ir.md` section 6.
- Warnings the real compiler gives and we must give too: `RANGEERROR`/`STACKERROR` not
  implemented, `EXPRESSION DOES NOT STORE A VALUE`, `FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION`,
  `TEMPORARY STACK SPACE REQUIRED`.

## 6. Diagnostics

One list, each entry: severity, position range, message id, text. The texts are the real
compiler's where they exist (RM App. B and the string table of PLANC-500 G - the compile
diagnostics come out as `   <line>/<routine>  *** ERROR   - <text>`), so the oracle harness can
compare `diagnostics.txt` line for line. Where we report something the real compiler does not
(lint rules), the id says so and the oracle comparison ignores it.

## 7. The C API (what the linter, the LSP and the driver call)

```c
planc_source*   planc_source_from_buffer(const char* name, const char* text, size_t len);
planc_result*   planc_analyse(planc_source*, const planc_options*);   /* read..check */
const planc_diag* planc_diagnostics(planc_result*, size_t* count);
planc_token*    planc_tokens(planc_result*, size_t* count);           /* colouring */
const planc_node* planc_root(const planc_result*);                   /* AST walk */
planc_symbol*   planc_symbol_at(planc_result*, uint32_t offset);      /* hover, go-to */
size_t          planc_record_components(planc_result*, size_t index, int32_t* out, size_t cap);
size_t          planc_using_components(planc_result*, uint16_t file, uint32_t offset,
                                       int32_t* out, size_t cap);     /* completion */
planc_ir*       planc_lower(planc_result*, const planc_target_facts*);/* compiler only */
void            planc_free(planc_result*);
```

The tree as built (`src/planc/fe/planc.h`, "the syntax tree"): `planc_root` gives the FILE node
(NULL with `lexer_only`); `planc_node_get_kind`, `planc_node_kind_name`, `planc_node_token` (an
index into `planc_tokens`), `planc_node_op`, `planc_node_kid_count` and `planc_node_kid` read a
node; `planc_walk` calls a function for every node, a node before its children, with its depth,
and the function can skip a node's children or end the walk. The walk keeps its stack on the
heap. A file with errors gives a tree too: `tree.every_prefix_gives_a_tree` and
`tree.random_words_give_a_tree` (`tests/unit/test_tree.c`) check it on every prefix of eleven
real probe programs and on 6000 random mixes of the language's words, for both machines.

No global state; all memory is owned by the result and freed in one call, so the LSP can re-run
on every keystroke. The same API is exported from the WebAssembly build (emsdk is already in
WSL for nd500x's `build-wasm`).

`planc --lint` is `planc_analyse` plus printing, with extra rule checks ported from
`planc-lint.py` (NDInsight `SINTRAN/XMSG/tools/`) - its 2 900 lines of regex rules are the test
list, not the implementation. `planc --lsp` implements textDocument/publishDiagnostics,
semanticTokens, hover, definition, documentSymbol over the same calls.

## 8. Tests

- **Unit tests only**, with a plain C test runner (no framework needed beyond assert and a
  list of cases). Every lexer rule, every grammar production, every diagnostic text has a case.
- **Golden files**: for each corpus program, the expected diagnostics (from the oracle harness
  `diagnostics.txt`) and the expected IR text (`docs/ir.md` section 9) are checked in.
- **The oracle is the gate**: a corpus program that the real compiler accepts and we reject, or
  the other way round, fails the suite and is either fixed or written into `BUGS.md` by name.
  No "known failures" bucket.
- Fuzz the lexer and parser with random byte strings: they must never crash or hang; they must
  always produce a tree.

## 9. Order of implementation

1. Reader + lexer, tests from RM 14040-14062 and the `planc` skill's rule list. Then run the
   lexer over the whole corpus: zero `ILLEGAL CHARACTER` tokens except where the real compiler
   reports one.
2. Parser + binder for declarations and expressions (the store-operator and in-value rules
   first - they shape everything). Milestone: the corpus parses with the same error count as the
   real compiler.
3. Statements, routines, modules, handlers. Milestone: full corpus, identical diagnostics.
4. Checker and layout with ND-500 target facts; `SIZE`/`BIT_POSITION` checked against `$OBLIST`
   listings.
5. Lowering to IR; IR printer and round-trip test.
6. `planc --lint` CLI; port the `planc-lint.py` rule list as tests.
7. WebAssembly build; `planc --lsp`.
