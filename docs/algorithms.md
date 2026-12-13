# Which algorithms the compile chain uses, and why not the others

Written 2026-10-12 from the source code. For every part of the chain this page says which
method the code uses, which data structures, what it costs, where its limits are, which other
methods there were, and why they were not taken.

**The code is the authority.** Where this page and a source file differ, the source file is
right and this page is out of date. Functions are named as `file:function`, never by line:
the files are being edited.

**Numbers refreshed 2026-10-18.** Every count on this page was checked against the source
files on that day; section 17 lists them and says how each was got. Text that describes how
the ND-100 and ND-500 back ends worked on 2026-10-12 was corrected where the files say
otherwise (register memory, CASE table, ND-100 routines); the parts of the page that were
not re-read against the code are marked "not rechecked 2026-10-18" where they are known to
be old.

**How a "why not" is marked.** Every reason is one of three kinds, and the kind is written in
front of it:

- **(a) RECORDED** - the decision is written down; the file and section are named.
- **(b) FOLLOWS** - nobody wrote it down, but it follows from a recorded requirement, which is
  named.
- **(c) NOT RECORDED** - no reason is written anywhere. What comes after "Assessment:" is the
  view of the writer of this page on 2026-10-12, not a decision and not history.

The requirement most reasons of kind (b) rest on is this one (`PLAN.md`, "Requirement: the
final files must match"; the skill file, "The goal is identical files"): for the same source,
the `:DOM` and `:PROG` files this chain makes must be the files the real PLANC-500 G and
PLANC-100 F make with the real linkers, byte for byte. It is called **byte identity** below.

Contents: [1 overview](#1-overview) - [2 the chain](#2-the-chain-with-the-method-in-each-box) -
[3 scanner](#3-the-scanner) - [4 parser](#4-the-parser) -
[5 the tree](#5-the-tree-parse-tree-or-abstract-syntax-tree) - [6 analyser](#6-the-analyser) -
[7 code generation](#7-code-generation) - [8 per target](#8-what-differs-per-target) -
[9 runtime](#9-the-host-runtime-library) - [10 linker](#10-the-linker-ndlink) -
[11 BRF converter](#11-the-aout-to-brf-converter) - [12 linter](#12-the-linter) -
[13 language server](#13-the-language-server) - [14 driver, build, tests](#14-driver-build-and-the-test-method) -
[15 worth changing](#15-worth-changing) - [16 not established](#16-what-could-not-be-established-from-the-code) -
[17 measured numbers](#17-measured-numbers-2026-10-18)

## 1. Overview

| Module | Method | Main data structure | Passes | Where it was documented before this page |
|---|---|---|---|---|
| scanner `src/planc/fe/lexer.c` | hand-written, two layers: a character reader, then a tokeniser that picks a routine by the first character | one growing array of `planc_token` | one pass over each source text, before the parser starts | rules: `docs/frontend-design.md` 3, `docs/measurements/lexer-2026-10-11.md`; method: only the file header |
| macros, `$INCLUDE`, `$IF` `src/planc/fe/macros.inc`, `directives.inc` | done by the parser on the token list: text is built, scanned again, and the new tokens are put in place of the old | the same token array, spliced | on demand, when the parser reaches the token | file headers of `macros.inc`, `directives.inc`, `parse.c` |
| parser `src/planc/fe/parse.c` | hand-written recursive descent; expressions by precedence climbing | cursor into the token array | one pass, one token of lookahead, backs up in one place | `docs/frontend-design.md` 4 (plan), `parse.c` header (as built) |
| tree | an abstract syntax tree of `fe_node`, built for the whole file | `fe_node` with an array of kids | built once; walked once by the lowering | not documented (the design page promises more than is built, see 5) |
| analyser (names, types, constants, layout) | woven into the parser: no pass of its own | scopes as a chain of linked lists of `fe_sym`; types as `fe_type` graphs | none of its own | `types.inc` header, `docs/measurements/types-2026-10-12.md`; structure: not documented |
| lowering `src/planc/fe/lower.c` | one walk over the tree, top down, per module and routine | `ir_unit` / `ir_routine` / `ir_stmt` list / `ir_expr` trees | one | `docs/ir.md` section 0 and 11 |
| intermediate form `src/planc/ir/ir.h` | statement list with labels and jumps; expressions stay trees | see above | - | `src/planc/ir/ir.h`, `docs/ir.md` |
| ND-500 emitter `src/planc/be-nd500/emit.c` | walk of each expression tree with hand-written cases; one working register; no optimiser | text buffers | one per routine body, then the entry line is put in front | file header, `docs/be-nd500/code-patterns.md` |
| ND-100 emitter `src/planc/be-nd100/emit100.c` | the same kind of walk into a list of lines, then a layout loop that places address words and picks jump forms | `item`, `content`, `entry` arrays | walk once; layout repeated until nothing changes | file header, `docs/be-nd100/design.md` 7 and (new) 7a |
| C emitter `src/planc/be-c/emit_c.c` | the same walk; each ND-500 instruction becomes the C statement that does the same | text buffer | one | `docs/host/design.md` |
| runtime `src/planc/runtime/` | the real library's routines written out in C from their machine code; one byte array as memory; a flag for the error exit | `planc_mem` | - | `docs/host/design.md`, `docs/host/measurements.md` |
| linker `src/ndtools/ndlink/` | an interpreter of the NRF loader orders that places bytes as it reads; library modules taken in passes | two segment byte arrays, a symbol array, a list of open references | one over an object; one or more over a library | `docs/ndlink-design.md` (plan and, new, section 10), `docs/ndlink/measurements.md` |
| BRF converter `src/ndtools/brf/` | one pass over the words of an a.out object, word by word into BRF groups | byte buffer | one | `src/ndtools/brf/aout2brf.h`, `docs/be-nd100/design.md` 5 |
| linter `src/planc/lint/` | the front end, then rules that scan the token array | `lint_finding` array | front end once, each rule once | `docs/tools/lint-rules.md` |
| language server `src/planc/lsp/` | whole-document sync; the whole front end runs again for every change and for every hover, definition and outline request | open documents in an array; a JSON value tree per message | - | `docs/tools/lsp-notes.md` |
| driver `src/planc/driver/planc.c` | runs front end, lowering and one emitter in a row; stops at the text file | - | - | file header |
| test method | every rule is measured on the real compilers first, then compared: messages, output, bytes | probe files with golden files beside them | - | the skill file, `docs/how-it-builds.md` 6 |

## 2. The chain, with the method in each box

```mermaid
flowchart TB
    SRC["PLANC source"]:::file

    subgraph FE["front end library - src/planc/fe"]
        direction TB
        RD["character reader<br/>line ends, comments, continuation"]:::ours
        TOK["tokeniser<br/>hand-written, dispatch on the first character"]:::ours
        PAR["parser + analyser in ONE pass<br/>recursive descent, precedence climbing<br/>names, types, constants, layout"]:::ours
        EXP["macro call, $INCLUDE, $IF<br/>text scanned again, tokens spliced in"]:::ours
        TREE["abstract syntax tree<br/>fe_node"]:::file
        RD --> TOK --> PAR
        PAR <--> EXP
        EXP --> TOK
        PAR --> TREE
    end

    SRC --> RD
    TREE --> LOW["lowering<br/>one walk, top down<br/>refuses what it cannot do"]:::ours
    LOW --> IR["intermediate form<br/>statement list + expression trees"]:::file
    IR --> E500["ND-500 emitter<br/>tree walk, one working register"]:::ours
    IR --> E100["ND-100 emitter<br/>tree walk + layout loop"]:::ours
    IR --> EC["C emitter<br/>tree walk, one C statement per instruction"]:::ours
    PAR --> TOOLS["linter and language server<br/>tokens, messages, symbols - no tree"]:::ours

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
```

The picture shows the order of the work inside `planc` and which method each step uses; what
happens after the emitters (assembler, linker, running) is in `docs/how-it-builds.md` and in
section 8 below.

## 3. The scanner

File: `src/planc/fe/lexer.c`. Entry: `fe_lex` for a file, `fe_lex_expansion` for the text of a macro
call. "Scanner" and "lexer" mean the same thing: the part that cuts text into tokens (words,
numbers, operators).

### 3.1 Method

Hand-written, in two layers.

**Layer 1, the character reader** (`rd`, with `raw_at`, `take_eol`, `take_comment`). It hands
out one character at a time, as one of five kinds (`cc_kind`): an ordinary character, a
literal, a line end, the end of the file, or "bad". It does this work so that the tokeniser
never sees it:

- `raw_at` takes the parity bit off every byte.
- CR LF, LF and CR are all one line end (`take_eol`).
- `%` starts a comment to the end of the line; the comment becomes a token of its own for the
  editor (`take_comment`, only when `keep_comments` is set). `%%` is one literal `%`.
- `&` followed only by blanks or a comment joins the next line: exactly one line end is
  swallowed. `&&` is one literal `&`. `&` followed by text is the kind "bad".

Because strings are read through this layer too, a `%` inside a string starts a comment and
the string goes on on the next line. That is what the real compiler does (`lex_string`,
probe LEX20), and it is the reason for the two layers.

**Layer 2, the tokeniser** (`lex_source`). A loop: read one character, look at it, call the
routine for that kind of token.

```mermaid
flowchart TB
    C["next character from rd()"]:::ours
    C --> K{"kind?"}:::run
    K -->|"end of file"| EOF["EOF token, stop"]:::file
    K -->|"line end"| EOS["end-of-statement token"]:::file
    K -->|"bad: ampersand + text"| BAD["illegal_character"]:::ours
    K -->|"literal from a doubled sign"| RUN["lex_run"]:::ours
    K -->|"ordinary"| F{"first character,<br/>folded to upper case"}:::run
    F -->|"blank or tab"| C
    F -->|"control character"| OWN["own_error"]:::ours
    F -->|"letter"| W["lex_word<br/>name or keyword"]:::ours
    F -->|"digit"| N["lex_number"]:::ours
    F -->|"apostrophe"| S["lex_string"]:::ours
    F -->|"hash sign"| CH["lex_char"]:::ours
    F -->|"semicolon"| EOS
    F -->|"dollar"| D{"letter or star next?"}:::run
    D -->|"yes"| DIR["lex_directive"]:::ours
    D -->|"no"| EOS
    F -->|"underscore alone"| BAD
    F -->|"( ) , . @"| P["one-character token"]:::file
    F -->|"anything else"| RUN

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
```

The picture shows `lex_source`: one token is recognised by a chain of `if` tests on its first
character, in the order drawn.

What each routine does:

- **`lex_word`** reads letters, digits and `_`. Two `_` in a row or one at the end make the
  token illegal. The text is folded to upper case with `fold` - 40 octal is taken off every
  character from 140 to 176 octal, not only off letters, as the real compiler does. Then
  `find_keyword` walks the table of 65 keywords and compares the whole word.
- **`lex_number`** reads the digits once and keeps two running values, one as if decimal and
  one as if octal, with unsigned 32-bit arithmetic that wraps. After the digits it looks at
  the next character: `B` makes it octal (an 8 or 9 seen earlier then makes it illegal); `.`
  or `E` makes it a real, whose text is kept and never turned into a number; anything else
  leaves it decimal. A letter, digit, `.` or `_` glued to the end makes it illegal. So the
  radix is decided **after** the digits, by the suffix, which is why both values are carried.
  A `-` is never part of a number.
- **`lex_string`** reads through layer 1 until the closing apostrophe; two apostrophes are
  one. A line end inside the string becomes one carriage return in the value. `$` is kept as
  it is (the OUTPUT routine gives it its meaning when the program runs).
- **`lex_char`** takes the one raw byte after `#`, going past layer 1.
- **`lex_run`** takes the longest run of operator characters as ONE token and looks the whole
  run up in a table (`find_run`). An unknown run (`=-`, `=<`) stays one token and the parser
  reports it. Runs are never cut into known operators.
- **`lex_directive`** reads the command name after `$`, finds it in the `commands` table
  (`find_command`; each part between dashes may be cut short, `names_command`). A command of
  the first kind (`$IF`, `$CONSTANT` ...) is one token and the rest of the line is scanned as
  usual; one of the second kind (`$INCLUDE`, `$MACRO`, `$LIST` ...) takes the rest of its line
  as its text.

**Lookahead.** One character: `peek` saves the reader's state, calls `rd`, and puts the state
back. Layer 1 itself looks one raw byte ahead for `%%` and `&&`, and after a single `&` it
looks along the rest of the line to see whether only blanks or a comment follow.

**State kept.** The struct `lexer`: the position in the text, the line and column, the file
number, the count of lines read before this file, and three flags (`quiet` while peeking,
`stop` after `$EOF` or an error in an included file, `expansion` for the text of a macro
call). There are no start states and no table of states.

**Positions.** Every token carries its byte offset, length, line, column, file number and
`global_line` - the line number the real compiler prints, which counts every line read
through all included files (`stamp`). The tokens of a macro call all get the line and column
of the call (`fe_lex_expansion`). The parser and every message take their position from a
token.

**On a bad character** (`illegal_character`): the rest of the source line is dropped
**together with its line end**, one error token is made, and the message `ILLEGAL CHARACTER`
is recorded. In an included file the scanner then stops reading that file. Cases the real
compiler was never measured on (a control character, `#` at a line end, a string that is not
closed) get an error of our own (`own_error`) and nothing more is dropped. The scanner never
fails and always ends with an end-of-file token.

**What follows a bad token** is not in the scanner. The parser copies the real compiler's
error catchers (`parse.c:catcher_skip` and the functions after it;
`docs/measurements/recovery-2026-10-15.md`): a statement list of a routine body skips to the
next end of statement or ENDROUTINE, a list inside a construct ends, a declaration skips and
passes the error on, the module's list skips only in parse state 3 or 4; a bad token met while
a catcher skips sends the error to the next catcher out. When it goes past the module's, the
real compiler leaves the compile (`parse.c:leave_compile`) and `support.c:order_diagnostics`
takes the later messages out. `planc` does that, the linter and the language server do not.

### 3.2 Data structures and cost

One growing array of `planc_token` per analysis (`support.c:fe_push_token`, doubling). Token
texts are copied into the result's memory blocks (`fe_strndup`). One pass over the text; the
work is linear in its length, with two small exceptions: `find_keyword` walks 65 strings for
every word, and `fe_sort_tokens` is an insertion sort that only ever moves a comment token
that lies inside a string.

### 3.3 Limits

- What follows a malformed token in the real compiler is not understood (`BUGS.md` B1). The
  one rule used here does not fit every probe.
- **The scanner runs over a whole file before the parser decides what is compiled.** So text
  that `$IF` skips, the body of a macro and the parameters of a macro call have already been
  cut into tokens as if they were PLANC. Their messages are thrown away later
  (`directives.inc:drop_diagnostics`), but what the scanner **did** because of them stays: a
  malformed token in a skipped line has still swallowed its line end. Written down in
  `directives.inc:skip_branch`.
- An integer token always carries a 32-bit value; the cut to 16 bits for the ND-100 is not
  made here.
- Not measured, listed in the file header: `%%` and `&&` outside a string, `$` followed by
  something that is no letter, no `*` and no blank, a keyword cut to ten characters.

### 3.4 Alternatives and why not

- **A generated scanner (lex, flex, re2c).** (c) NOT RECORDED. Assessment: against it speak
  three rules of this language that a generator has no simple form for - a comment may start
  inside a string, the longest run of punctuation is one token whatever it is, and one bad
  token takes the rest of its line - and the fact that the build has no dependencies at all
  (`CMakeLists.txt`: "Plain C99, no dependencies"). For it speaks nothing that matters here:
  the scanner is about a thousand lines and is not where time goes.
- **A table-driven automaton written by hand.** (c) NOT RECORDED. Assessment: the measured
  rules are full of exceptions (the file header lists them with their probes); as `if` tests
  each exception stands next to its comment and its probe, in a table it would be a number.
- **No separate scanner: the parser reads characters itself.** (c) NOT RECORDED. Assessment:
  this is the one alternative with something real for it. The real compiler expands macros
  and skips `$IF` text while it reads; ours scans first and repairs afterwards (limit 2
  above). A scanner that the parser calls for one token at a time would remove that repair
  work. See [15](#15-worth-changing).
- **The two layers.** (a) RECORDED in the header of `src/planc/fe/lexer.c`: "Two layers, as in the
  real compiler (the string and comment measurements only make sense with this split)".

### 3.5 Worth changing

Scanning on demand, one token per call, in place of the whole file first (see 15, item 1).

## 4. The parser

Files: `src/planc/fe/parse.c` and the three files it includes, `directives.inc`, `macros.inc`,
`types.inc`, `layout.inc`. Entry: `fe_parse`.

### 4.1 Method

**Recursive descent**: one C function for each kind of thing in the language, and the
functions call each other the way the things contain each other. There is no grammar file and
no table.

```mermaid
flowchart TB
    FP["fe_parse"]:::ours --> MI["parse_module_items<br/>outer level and module level"]:::ours
    MI --> PM["parse_module"]:::ours --> MI
    MI --> DEC["parse_typedef, parse_constant,<br/>parse_import, parse_export,<br/>parse_decl_statement"]:::ours
    MI --> PR["parse_routine"]:::ours
    DEC --> PD["parse_declaration"]:::ours --> PR
    DEC --> PT["parse_type<br/>parse_record_body, parse_routine_type"]:::ours
    PR --> PSS["parse_statements<br/>one block"]:::ours
    PSS --> DEC
    PSS --> PS["parse_statement<br/>IF, CASE, FOR, DO, ON, GO ..."]:::ours
    PS --> PSS
    PS --> PE["parse_expr(min)<br/>precedence climbing"]:::ours
    PE --> PO["parse_operand"]:::ours
    PO --> PE
    PO --> PC["parse_prefix_call"]:::ours --> PE
    PO --> PF["parse_postfix<br/>index list, component, call through a pointer"]:::ours --> PE

    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
```

The picture shows which parser routine calls which; the loops are the recursion (a statement
holds a block, an operand holds an expression).

**Expressions: precedence climbing.** That is one function, `parse_expr(min)`, in place of one
function per priority level: it reads an operand, then loops - as long as the next operator
is at least as strong as `min` it takes the operator and calls itself for the right side with
a higher `min`. The strengths are numbers from 1 to 14, in a table at the top of `parse.c`;
they were measured on the real compiler and several are not what one expects (MOD is stronger
than `*`, `**` goes from the left).

PLANC writes a store to the right: `value =: target`. How that is handled, in
`parse_expr`:

- `=:` and `:=:` have strength 1 on their left side, so everything before them is the value;
- the target on the right is read with `parse_expr(12)`: **one operand**, not a whole
  expression;
- the store then becomes the left operand of whatever follows, and the loop goes on. So
  `a =: b + 1 =: c` stores `a` into `b`, adds 1 to that value and stores the sum into `c`.

A routine call with an in-value is written after the value: `value routine(parameters)`.
Whether a name after a value is such a call is decided by looking the name up in the symbol
table (`infix_routine`) - the reason parser and analyser cannot be two passes
(`parse.c` header). The same strengths stand in three places that must stay in step: the
table in the header, `predeclare` (the word operators) and `binary_strength` (the others).

**Lookahead and backing up.** The parser looks at the current token (`tk`) and at most one
more (`peek1`). It backs up in exactly one place: `parse_init` reads a start value that begins
with `(` as a list, and when it turns out to be an expression in brackets it sets the cursor
back to the `(` and reads it again with `parse_expr`. There is no general backtracking.

**What comes out.** A tree is built (section 5). No code and no intermediate form is made
while parsing; that is the lowering's work, later, and only in the compiler.

**How macros, includes and `$IF` feed tokens in.** The parser works on the token array the
scanner made. `tk`, the one function through which every token is taken, checks each name
token: if the symbol table says the name is a macro, `macros.inc:expand_macro` builds the text
of the call (the body with the parameters put in, taken from the **source text** by the
offsets of the tokens), has it scanned as a source of its own (`lex_text`), and puts the new
tokens in the place of the call (`replace_tokens`). Then `tk` looks again, so a call inside
the new text is carried out too, up to 15 deep. `directives.inc:include_file` does the same
with a whole file, and `conditional` works out the `$IF` test with the expression parser and
skips tokens (`skip_branch`). So expansion is at **text level** (two parameters `INTEGER` and
`2` make the one word `INTEGER2`) but is carried out **by the parser**, because whether a
name is a macro and what a `$IF` test is worth are questions for the symbol table.

**Error recovery.** One flag per statement, `failed`. The first error in a statement is
reported (`error_text`) and the rest of the statement is skipped to its end
(`skip_statement`); later complaints about the same statement are held back. Block ends are
matched (`ends_block`, `missing_end`), so one missing `ENDIF` is one message. A few places
clear the flag on purpose and read on, each with the probe that showed the real compiler does
so (`error_expects`, `missing_end`, `check_condition`, the CASE that is given up).

The recovery is shaped by the real compiler's messages, not by what would be kindest to the
user: `diag_text` in the unit tests compares our messages with the real ones word for word
and in order. That is why the texts are built as the real compiler builds them
(`tok_name`: a number has no name and shows as two quotes with nothing between), why
`order_diagnostics` sorts scanner messages in among parser messages by their place, and why
some odd behaviour is copied (an unknown name is `ILLEGAL SYNTAX`, not "not declared").

### 4.2 Data structures and cost

The `parser` struct: the token array and a cursor, the current scope, the flags, the
built-in types. One pass over the tokens. Splicing an included file or a macro call copies
the token array once per splice (`include_file`) or moves its tail (`replace_tokens`), so a
source with very many macro calls costs the number of calls times the tokens after them.

### 4.3 Limits

- After the first error in a statement the real compiler often says more, sometimes less
  (`BUGS.md` B2). Right today: whether the program is in error, and the line of the first
  error.
- Many commands are read and then ignored without a message, `$*` inline assembly among
  them (`directives.inc:command`, the last case).
- An include file that simply ends is taken; the real compiler needs `$EOF`.

### 4.4 Alternatives and why not

- **A generated parser from a grammar (yacc, bison: LALR).** (c) NOT RECORDED as a choice
  between the two. Two facts that speak against it are recorded: the grammar in the manual
  cannot be used (`docs/frontend-design.md` 4: "Appendix F of the manual is too damaged to be
  the grammar"), and whether a name after a value is a call depends on what the name was
  declared as (`parse.c` header), which a generated LALR parser can only do with a scanner
  that asks the symbol table. Assessment: beyond those two, word-for-word messages in the
  real compiler's order are far easier to match when every error is raised at a known place
  in hand-written code.
- **ANTLR (LL(\*)).** (b) FOLLOWS from the decision that the compiler is written in C with
  no dependencies (`PLAN.md`, "Decisions taken", row "Language of the compiler"; the same
  page asks for a WebAssembly build of the front end): a parser made by ANTLR needs ANTLR's
  own runtime library in the language it writes. Whether today's ANTLR can write C at all
  was not checked for this page.
- **Pratt parsing.** This is, in substance, what is built: precedence climbing and Pratt
  parsing are the same idea, one written as a loop with numbers and one as a table of
  functions. (a) RECORDED: `docs/frontend-design.md` 4, "Recursive descent, with precedence
  climbing ... The climber is given a left and a right binding power per operator."
- **One function per priority level.** (c) NOT RECORDED. Assessment: with 13 strengths (1 to 12 and 14, the table at the top of `parse.c`), word
  operators that are ordinary names a program may declare again, and user routines that are
  operators with a strength of their own, the levels are data that changes while parsing; a
  fixed function per level cannot hold that.
- **PEG / packrat, parser combinators.** (c) NOT RECORDED. Assessment: both rest on trying an
  alternative and going back. This language is read once, forwards, and the messages depend
  on how far the real compiler got; going back would make messages that are later withdrawn.
- **A full syntax tree first, then separate passes for names and types.** (a) RECORDED twice,
  with two different answers. `PLAN.md` ("Decisions taken", row "Front end") says "lexer,
  error-tolerant parser with exact positions, AST, semantic pass, IR". The header of
  `src/planc/fe/parse.c` says "They cannot be two passes: a name written after a value is a routine
  call with that value as in-value, or the next statement, depending on what the name was
  declared as (RM 7953)", and `docs/frontend-design.md` 4: "Hence the parser and binder are
  one pass, as in the real compiler." The code follows the second.

### 4.5 Worth changing

Nothing in the method. The cost of splicing (4.2) only matters if a real source is found that
is slow; none was measured.

## 5. The tree: parse tree or abstract syntax tree

Two words first. A **parse tree** (also "concrete syntax tree") has a node for every rule of
the grammar and keeps every token, brackets and separators too, so the source text can be
written back from it. An **abstract syntax tree** (AST) keeps only what the program means: a
node for each declaration, statement, operator and operand, and nothing for a bracket or a
comma.

### 5.1 What is built

**An abstract syntax tree, for the whole source file, in the same pass that parses.** Not a
parse tree; not "no tree"; not a mix. Every statement and every expression gets nodes, and
nothing is lowered while parsing. The code that walks the tree afterwards runs only in the
compiler.

The node (`src/planc/fe/fe_internal.h`, `struct fe_node`):

| field | holds |
|---|---|
| `kind` | one of the 45 `node_kind` values, `N_ERROR` to `N_LIST` |
| `op` | for `N_BINARY` and `N_UNARY`: which operator |
| `flags` | `NF_` bits: `FOR ... IN REVERSE`, the conditions of an `ON`, `ALIAS`, `IMPORT (SYSTEM)` |
| `tok` | the index of the token the node starts at - **the only position a node has** |
| `kids`, `nkids` | the child nodes, a growing array |
| `sym` | the symbol a name, a call or a declaration is bound to |
| `type` | the type of an expression node, set while it is built |
| `ivalue` | a number: the value of a literal, a count, a second token index |
| `formals` | for a routine with a body: its formal parameters |

Symbols (`fe_sym`) and types (`fe_type`) are declared in the same header; a node points at
them, they are not nodes.

**Memory.** A node comes from `support.c:fe_alloc`: memory is cut from blocks of 64 KiB that
belong to the `planc_result`, and nothing is ever given back one by one. `planc_free` frees
every block at once. A kids array that grows is allocated anew at double the size and the old
one stays in its block (`parse.c:add`).

**Positions.** A node holds no line and no column, only `tok`. The token has the offset,
length, line, column, file and the real compiler's line number. The message for a node is
made with `&p->t[n->tok]`; for an expression `types.inc:expr_token` first walks down to the
token the real compiler would name.

### 5.2 How it is built

Each parser routine makes the node for what it reads (`parse.c:node`) and hangs the nodes of
its parts under it (`add`):

| routine | node |
|---|---|
| `fe_parse` | `N_FILE` |
| `parse_module` | `N_MODULE` |
| `parse_routine` | `N_ROUTINE` (also the `PROGRAM`) with one `N_BLOCK` kid |
| `parse_declaration`, `parse_typedef`, `parse_constant`, `parse_import`, `parse_export` | `N_DECL`, `N_TYPEDEF`, `N_CONSTDEF`, `N_IMPORT`, `N_EXPORT` |
| `parse_statements` | `N_BLOCK` |
| `parse_statement` | `N_IF`, `N_CASE` with `N_INCASE` kids, `N_FOR`, `N_DO`, `N_WHILE`, `N_ON`, `N_GO`, `N_ASSERT`, `N_RETURN`, `N_ERRETURN`, `N_LABELLED`, and `N_EXPR` around an expression that stands as a statement |
| `parse_using` | `N_USING` |
| `parse_operand` | `N_INT`, `N_REAL`, `N_CHAR`, `N_STRING`, `N_BOOL`, `N_NIL`, `N_NAME`, `N_INVALUE`, `N_ERRCODE`, `N_UNARY`, `N_TYPE`, `N_LIST`, `N_ERROR` |
| `parse_postfix` | `N_INDEX`, `N_FIELD`, `N_CALL` (through a routine pointer) |
| `parse_prefix_call`, `parse_expr` | `N_CALL` |
| `parse_expr` | `N_BINARY`, `N_RANGE`, `N_STORE`, `N_CHANGE` |

A store chain becomes nodes like this: for `x =: a =: b`, `parse_expr` has `x` as `left`,
meets `=:`, makes `N_STORE` with kids (`x`, `a`); that store is now `left`; it meets the
second `=:` and makes `N_STORE` with kids (the first store, `b`). The value is always kid 0
and the target kid 1, and the tree leans to the left.

### 5.3 Example

These three statements, from a program that was compiled for this page (the full program and
the code each back end made for it are in [7.3](#73-a-real-example-through-all-three-emitters)):

```
3 =: a
a * 2 + 4 =: b
IF b > 10 THEN
  OUTPUT(1,'I6',b)
ENDIF
```

```mermaid
flowchart TB
    B["N_BLOCK"]:::file
    B --> E1["N_EXPR"]:::file --> S1["N_STORE"]:::file
    S1 --> I3["N_INT 3"]:::file
    S1 --> NA1["N_NAME a"]:::file
    B --> E2["N_EXPR"]:::file --> S2["N_STORE"]:::file
    S2 --> ADD["N_BINARY +"]:::file
    S2 --> NB1["N_NAME b"]:::file
    ADD --> MUL["N_BINARY *"]:::file
    ADD --> I4["N_INT 4"]:::file
    MUL --> NA2["N_NAME a"]:::file
    MUL --> I2["N_INT 2"]:::file
    B --> IF["N_IF"]:::file
    IF --> GT["N_BINARY >"]:::file
    GT --> NB2["N_NAME b"]:::file
    GT --> I10["N_INT 10"]:::file
    IF --> TB["N_BLOCK"]:::file --> E3["N_EXPR"]:::file --> CALL["N_CALL OUTPUT"]:::file
    CALL --> I1["N_INT 1"]:::file
    CALL --> STR["N_STRING I6"]:::file
    CALL --> NB3["N_NAME b"]:::file

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
```

The picture shows the nodes the parser makes for the five lines. **There is no dump option
in the tools**, so it was drawn by reading `parse_statements`, `parse_statement`,
`parse_expr` and `parse_operand`, and checked against what `lower.c` expects to find
(`lower_statement`, cases `N_EXPR` and `N_IF`). Note what is not there: no node for `THEN`,
`ENDIF`, the brackets or the commas.

### 5.4 Every walk over the tree

| who | when | order | what it does |
|---|---|---|---|
| the type checks, `types.inc` (`check_binary`, `check_store`, `check_std`, `check_user_call`, `check_condition` ...) | while parsing, on a node the moment it has its kids | bottom up, each node once | reports the measured type errors and sets `type` |
| `directives.inc:eval` | while parsing, on the small tree of one expression | recursive, bottom up | works out a constant: `$IF` tests, `CONSTANT` values, array bounds, start values |
| `parse.c:member_value`, `check_members` | while parsing | over the kids of one list | values of a set constant or an `INCASE` list |
| `types.inc:ends_routine` | at the end of a routine | the last statements only | the warning that a routine with an out-value needs a `RETURN` |
| `lower.c` (`planc_lower` down to `lower_expr`) | after parsing, **only in the compiler** | top down, one pass per module; inside a module the data first, then every routine | makes the intermediate form; holds a second, smaller constant evaluator, `const_int` |

There is no other walk: no pass that only resolves names, no pass that only checks types, no
visitor.

**The linter and the language server do not use the tree at all.** `planc.h` hands out
tokens, messages, the data layout and the symbol lists (`planc_symbol_count`,
`planc_symbol_get`, `planc_symbol_at`), and since 2026-12-11 the tree too (`planc_root`,
`planc_walk`, `docs/frontend-design.md` 7), which no tool reads yet. The symbol
lists are two flat arrays the parser fills on the side (`sym_record`, `sym_bind`:
"Nothing in the compiler itself reads them"). So the tools keep **more** than the compiler
in one way (comment tokens, and a record of what every name token was bound to) and **less**
in another (no tree).

### 5.5 What is thrown away, and what that costs

| thrown away | when | cost for the editor tools |
|---|---|---|
| comments | never in the tree; kept as tokens only with `keep_comments` | none for colouring; a formatter could not hang a comment on a statement |
| brackets, commas, `THEN`, `ENDIF` and the like | never in the tree; still in the token array | none today |
| the tokens of a macro call | replaced in the token array by the tokens of its text (`replace_tokens`) | the token list no longer shows the call as written; a declaration made by a call has no place of its own (`from_macro` in `planc_symbol_info`) |
| text skipped by `$IF` | its tokens stay, it gets no nodes and no symbols | no outline, hover or go-to for it |
| the uses of a name | never collected as a list | no "find all references", no rename (`docs/tools/needed-from-front-end.md` 2a) |

`docs/frontend-design.md` 4 promises a "full-fidelity AST: every token, including comments
and skipped `$IF` regions, is reachable from the tree (trivia on the following token)" and
section 7 lists `planc_root` in the interface. **The full-fidelity tree is not in the code;**
`planc_root` is (2026-12-11). That page is the
plan; this section is what was built.

### 5.6 Alternatives and why not

- **A full parse tree kept for the editor tools.** (c) NOT RECORDED why it was not built; it
  was planned (`docs/frontend-design.md` 4, quoted above). Assessment: what the tools do
  today - colours, messages, outline, hover, go to definition - needs only tokens and the
  symbol lists. A parse tree is needed for a formatter, for folding and for rename; none is
  built or asked for in `PLAN.md`.
- **An AST with visitor passes** (one pass for names, one for types, one for constants). The
  same answer as in 4.4: (a) RECORDED, `src/planc/fe/parse.c` header - names must be bound while
  parsing. Assessment: type checks could still be a later pass over the finished tree;
  they are done while parsing because the real compiler's messages come in the order it
  reads, and a later pass would have to sort its messages back into that order.
- **One pass with no tree: code written while parsing.** This is what the real compilers
  most likely do. That is an **inference**, not something read in their code; the evidence
  is: a name must be declared before it is used, with `?` to announce one that comes later
  (`docs/spec/`, the skill file); `IMPORT` after the first data declaration is refused
  (skill file); messages come strictly in reading order, also for macro text; and a forward
  jump has its final size in the object file with no later patch (`docs/be-nd500/code-patterns.md`
  6.2). Why ours does not do it: (a) RECORDED - one front end must serve the compiler, the
  linter, the language server and three back ends (`PLAN.md`, "Goal"; `docs/ir.md`: "nothing
  in a back end sees an AST"), which needs something between parser and emitters.
- **A lossless "red-green" tree** (the kind modern language servers keep: an unchanging tree
  that holds every character, shared between versions, with a thin layer on top that knows
  parents and positions). (c) NOT RECORDED. Assessment: it pays when a tree is kept between
  edits and only the changed part is parsed again. This server keeps nothing between
  requests (section 13), and macro expansion on the token array makes it hard to parse a
  part of a file again on its own.

### 5.7 Worth changing

Bring `docs/frontend-design.md` 4 in line with the code (the tree is not full-fidelity), or
build what it promises. That is a decision for the owner;
see 15, item 8.

## 6. The analyser

"Analyser" here means everything between reading the syntax and making code: finding what a
name means, checking types, working out constants, placing data.

### 6.1 A pass of its own, or not

**Not.** All of it happens inside the parser, at the moment the parser has read the thing in
question. `planc_analyse` (`support.c`) runs exactly: the scanner, `fe_parse`,
`fe_symbols_finish` (which only fills in texts for the editor), and `order_diagnostics`.
There is no "checker" phase; a comment in `parse.c:check_store` says so in so many words.

### 6.2 Names and scopes

- A **scope** (`parse.c`, `struct scope`) is a singly linked list of `fe_sym`, newest first,
  and a pointer `up` to the scope around it. Kinds: outer, module, routine, record.
- `fe_parse` opens two scopes to start with: the outermost holds the predeclared names (the
  word operators and standard routines, `predeclare`), the second what the source declares
  outside every module.
- **Lookup** (`lookup`) walks from the current scope outwards and, in each, down the list
  (`find_in`), comparing with `strcmp` the **key**: the name cut to its first ten characters
  (`make_key`). So `verylongname1` and `verylongname2` are one name, as in the real compiler.
- **Declaring** (`declare_how`) first looks the name up in **every** scope around, not only
  its own: PLANC-500 G has no hiding of an outer name. A second data-element of the same
  name is a warning and the new meaning holds; a parameter, constant, type or routine with a
  taken name is an error.
- **Forward references.** A name must be declared before use. `name ?` predeclares it: the
  symbol is entered with `pending` set and completed by the real declaration without a
  message. A name in an `EXPORT` list is kept in a list of its own (`fe_export`) until its
  declaration comes.
- Record components are entered twice: in the record's own list and, as a mark
  (`SY_COMPONENT`), in the scope the record type stands in - which is what makes a component
  named alone the error `QUALIFIER REQUIRED`.
- Macros are symbols too (`SY_MACRO`), so a macro defined in a routine is gone at its
  `ENDROUTINE` with the routine's scope.

Cost: a lookup is linear in the number of names visible. Every name token is looked up at
least once, and once more by `tk` as soon as one macro is defined (with a one-entry cache,
`not_macro`). For a module with N names and T name tokens that is in the order of N times T
string compares. It was not measured on the big chat sources.

### 6.3 Types

A type is an `fe_type` (`fe_internal.h`): a `kind` (`TY_INTEGER`, `TY_POINTER`, `TY_ARRAY`,
`TY_RECORD`, `TY_SET`, `TY_ROUTINE` ...), and by kind a `base` type, a list of components or
enumeration values (`fields`), a routine heading (`in`, `out`, `params`), a range (`lo`,
`hi`), an access mode, a "packed" flag. An array of two dimensions is two `TY_ARRAY` nodes,
one inside the other, as the source has one `ARRAY` word per dimension. A named type is
**copied** when it is used (`copy_type`), and the copies share the same `fields` list.

When are two types the same (`types.inc:same_type`)?

- two integer types: when they take the same number of bytes **on the target** (so the
  answer depends on the layout row);
- two records, two enumerations: when they are one declaration - tested by comparing the
  `fields` pointers (name equivalence);
- pointers, arrays, sets: when their base types are the same (structural, by recursion);
- anything not known is "the same as anything", so an earlier error is never reported twice.

The checks themselves (`value_fits`, `check_binary`, `check_unary`, `check_std`,
`check_user_call`, `check_for`, `check_incase`) sort a type into one of eleven classes
(`class_of`) and look the pair up in rules written out as code. The rule of the file: a
message is given only for a case that was measured on the real compiler or that the manual
forbids in so many words; everything else passes. There is no type inference: every
expression node gets its type from its kids when it is made.

### 6.4 Constants

`directives.inc:eval` works out an expression of literals, `CONSTANT` names, `+ - * / **`,
relations, `AND OR XOR NOT ABS MOD` and `SIZE(type)`. It is used for `$IF`, `CONSTANT`
values, array bounds and start values.

**Width.** The arithmetic is done in unsigned 32-bit C arithmetic and wraps, which is the
ND-500's width. It is 32 bits **whatever the target is**: for the ND-100, where INTEGER is 16
bits, that was not checked against PLANC-100 (the limit is written at `eval`). Three results
are "not known at compile time" on purpose: a divide or MOD by zero, the lowest value divided
by -1, and anything with a REAL - what those give is a fact of the target machine and must
not be taken from the host's C.

**What is not folded.** `eval` is called only where the language needs a constant. An
ordinary expression is **not** folded: `a + 4 * 2 =: b` was compiled for this page and the
ND-500 code multiplies at run time (`w1 := $4`, `w1 * $2`). What the real compiler does with
that line was not looked up for this page. The lowering has a second evaluator,
`lower.c:const_int` (`+ - *` and unary minus only), used for `INCASE` values, bounds and a
negative literal.

### 6.5 Layout

`layout.inc` holds one table row per target (`target_layout`): the size of each simple type as
a data-element and as an array element, the largest alignment, the address unit (1 byte on
the ND-500, one 16-bit word on the ND-100), the set word, and whether records are measured. A
size of 0 means "not measured on this machine": the data-element gets no place and the
compiler refuses to make code for it.

- `fe_layout` picks the row from `planc_options.data_layout`; `fe_parse` does it once.
- `place` gives each module-level data-element its offset as it is declared: round the
  module's running size up to the alignment, put it there, add its size.
- `layout_record` does the same inside a record (no rounding when it is `PACKED`).
- A set is one bit per member in whole words (`type_size_of`).
- Locals of a routine are **not** placed here; the lowering lays out the frame (7.1).

Every number in the rows was read from the real compilers' object files, not from the
manuals' formulas (`layout.inc` header).

### 6.6 Limits

- Checks that were not measured are simply not made (`docs/measurements/types-2026-10-12.md`
  section 8 lists them).
- For the ND-100 the size-dependent type rules use the ND-100 sizes, but what PLANC-100 says
  was not measured (`BUGS.md` D4).
- Messages are stored in an array, and `order_diagnostics` scans the token array from the
  start for each message (messages times tokens). Not measured as a problem.

### 6.7 Alternatives and why not

- **Separate passes over the tree.** See 4.4 and 5.6: (a) RECORDED for names (`parse.c`
  header); for types (c) NOT RECORDED, with the assessment given there.
- **A hash table for names in place of linked lists.** (c) NOT RECORDED. Assessment: for a
  list speaks that it gives scope rules for free (newest first, drop the list at the end of
  the scope) and that `$KILL` and macros unlink entries. For a hash table speaks the cost in
  6.2. Measure first; see 15, item 2.
- **Attribute grammars.** (b) FOLLOWS from the hand-written parser (4.4): there is no
  grammar file to hang attributes on. Assessment: the `type` field set as each node is made
  is the same idea done by hand.
- **A type-inference engine.** (b) FOLLOWS from "the manuals are the specification" (skill
  file, "The three rules"): PLANC declares the type of every name, there is nothing to
  infer.
- **Constants in the width of the host (`long`, `int64_t`).** (a) RECORDED at
  `directives.inc:eval` and in the owner's rule that host types are not the machine's types:
  the result must be what the target gives.
- **One layout for all targets, or sizes from the manuals' formulas.** (a) RECORDED in the
  `layout.inc` header ("Nothing is taken from the manuals' formulas where the two differ")
  and in the skill file ("The ND-100 is not a small ND-500").

### 6.8 Worth changing

One constant evaluator in place of two, and a width that comes from the layout row (15,
items 3 and 4).

## 7. Code generation

### 7.1 Lowering

File: `src/planc/fe/lower.c`, entry `planc_lower`. "Lowering" means turning the tree into a simpler
form that is closer to the machine.

**Method.** One walk over the tree, top down. `planc_lower` refuses a program that has any
error, then calls `lower_module` for each module. That one:

1. collects the `EXPORT` names;
2. `lower_data`: every module-level data-element becomes an `ir_var` with the offset the
   parser gave it, and its start value becomes an image of bytes, most significant byte
   first (`put_be`);
3. `collect_routines`: makes an entry for every routine, also the imported ones, **before**
   any body is lowered, so a call can name a routine that comes later in the text;
4. `lower_routine` for each routine with a body, in source order.

Inside a routine `lower_block` and `lower_statement` turn control structures into labels and
jumps and append statements to one list; `lower_expr` and `lower_place` turn expression nodes
into expression trees of the intermediate form.

What the lowering decides, so that no back end has to:

- **The frame of a routine** (`lay_out_signature`, `frame_alloc`): 20 bytes of head, the
  parameters, one slot for in-value and out-value, the locals, then the areas of routines
  declared inside. This is **the ND-500's frame**, for every target (see section 8).
- **The size of every operation** (`fit`, `unify`, `const_size`): the narrower operand is
  widened, the operation is done in the size of the wider one, a constant takes the size of
  the other operand if it fits. `IRX_WIDEN` nodes are put in here.
- **Which divide and which shift** (`divide`, `shift`): with or without sign, in which size -
  by tables measured case by case on PLANC-500 G, not by what arithmetic would ask for.
- **Control flow**: IF, DO, WHILE, FOR, CASE and GO become `IRS_LABEL`, `IRS_JUMP`,
  `IRS_JUMP_IF`, `IRS_JUMP_UNLESS` and the two loop statements. `lower_case` makes a **chain
  of compares** and puts one `IRS_CASE` statement in front of it, which carries the table
  (`ir.h`, `IRS_CASE`; `lower.c` "THE CASE AS ONE JUMP THROUGH A TABLE"). A back end that
  uses the table (the ND-500 and ND-100 emitters) leaves the compares out; the C emitter
  writes nothing for `IRS_CASE` and runs the compares.
- **Handlers, routines inside routines and the body of a FOR over a list** become "local
  subroutines" inside the same statement list (`IRS_SUB_ENTRY`, `IRS_SUB_CALL`,
  `IRS_SUB_RETURN`), with a jump round them.
- **Which handler a call leaves to**: the `ON ROUTINEERROR` that stands before it in the
  text is noted on the call (`handler`); nothing is looked up when the program runs.
- A value needed twice is stored once into a new frame slot (`once`).

A construct it cannot do is **refused** by name (`refuse`, "not compiled yet: ..."), and then
`planc_lower` gives nothing at all.

### 7.2 The intermediate form

File: `src/planc/ir/ir.h`. In plain words: **a list of statements per routine, where each statement
holds expression trees.** It is not three-address code (values are not put into numbered
temporaries), not a stack code, not SSA, and it has no basic blocks: a routine is one linked
list of `ir_stmt` with labels and jumps in it.

- `ir_unit`: one module - its data-elements, string literals and routines.
- `ir_routine`: name, frame size, where the in-value goes, the statement list.
- `ir_stmt`: 21 kinds (`IRS_EVAL` to `IRS_CASE`) - evaluate, three kinds of OUTPUT, two kinds
  of INPUT, one inline assembly line, label, three jumps, two loop steps, return, error
  return, the four local-subroutine statements, fatal, and the CASE table.
- `ir_expr`: a tree node with a size of 1, 2 or 4 bytes and three flags (`nonneg`,
  `is_bool`, `no_sign`). Places (`IRX_VAR`, `IRX_LOCAL`, `IRX_ELEM`, `IRX_AT`, `IRX_BIT`,
  `IRX_DESC`) name storage; the rest are values and actions.

It carries no source positions beyond a line number per statement, no types beyond the size
and flags, and **no textual form**: the `--emit-ir` switch and the round-trip test of
`docs/ir.md` section 9 are not built.

### 7.3 A real example through all three emitters

The program below was compiled on 2026-10-12 with the built `planc`, once per target. The
emitter texts are what came out, with the data and start-up lines left off.

```
MODULE algo
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
INISTACK stack
3 =: a
a * 2 + 4 =: b
IF b > 10 THEN
  OUTPUT(1,'I6',b)
ENDIF
ENDROUTINE
ENDMODULE
```

**After lowering** (for the ND-500 and the host; written out by hand from `lower.c` and from
the code below, because there is no dump):

```
routine MAIN  is_main  stack = STACK
  EVAL        STORE(4)  value CONST 3          place VAR A
  EVAL        STORE(4)  value ADD(4)           place VAR B
                                MUL(4)  VAR A, CONST 2
                                CONST 4
  JUMP_UNLESS label 1   REL(GT)  VAR B, CONST 10
  OUTPUT_INT  device CONST 1   format = string 0 ('I6')   value VAR B
  JUMP        label 0
  LABEL 1
  LABEL 0
```

**ND-500** (`planc ALGO.PLNC`):

```
        init d_STACK,$20:w,$1204:h
        w move $3,d_A
        w1 := d_A
        w1 * $2
        w1 + $4
        w1 =: d_B
        w comp2 d_B,$10
        if <= go L1
        r := b.8
        w set1 r.20
        by bmove vd_0,r.24,$12
        w move d_B,r.36
        call ndlib_UTI4,$0
        if k ret
        go L0
L1:
L0:
        call 0xf8000000,$0
```

**ND-100** (`planc --target 100 ALGO.PLNC`; `INTEGER` is 16 bits here, so the form after
lowering has size 2 where the one above has 4):

```
        saa 3
        sta i Lp1
        lda i Lp1
        sha 1
        aaa 4
        sta i Lp2
        lda i Lp2
        sat 10
        skp dt lst sa
        jmp Ll1
        saa 1
        ldx ,b -126
        sta ,x 6
        saa 1
        swap cld sa dd
        ldt Lp3
        stf ,x 7
        lda i Lp2
        .word 0154760
        std ,x 10
        jpl i Lp4
        jpl i Lp5
        jmp Ll0
Ll1:
Ll0:
        jpl i Lp6
Lp0:    .word _5INIT
Lp1:    .word Lv1
Lp2:    .word Lv2
Lp3:    .word Lt0
Lp4:    .word _5UTI4
Lp5:    .word _5ERET
Lp6:    .word _5QUIT
```

**C** (`planc --emit c ALGO.PLNC`):

```c
    B = planc_init((D0 + 0x0u), 20u, 1204u);
    planc_st4((D0 + 0x4b4u), 0x3u);
    t[0] = planc_ld4(D0 + 0x4b4u);
    t[1] = planc_z4(t[0] * 0x2u);
    t[2] = planc_z4(t[1] + 0x4u);
    planc_st4((D0 + 0x4b8u), t[2]);
    if (planc_s4(planc_ld4(D0 + 0x4b8u)) <= planc_s4(0xau))    goto J1;
    R = planc_ld4(B + 8u);
    planc_st4(R + 20u, 0x1u);
    planc_st4(R + 24u, (D0 + 0x4bcu));
    planc_st4(R + 24u + 4u, 0u);
    planc_st4(R + 24u + 8u, 0x1u);
    planc_st4(R + 36u, planc_ld4(D0 + 0x4b8u));
    planc_uti4(B);
    /* IF K RET in the main program: a stack underflow, not trapped */
    goto J0;
J1:;
J0:;
    planc_leave();
```

Three things the example shows. The same statement list gives all three texts. Each emitter
loads `b` again right after storing it (`w1 =: d_B` then `w comp2 d_B`; `sta i Lp2` then
`lda i Lp2`): there is no register memory. And the two empty labels and the jump to the next
line (`go L0` / `L1:` / `L0:`) are written as the lowering made them: nothing tidies up.

### 7.4 The ND-500 emitter

File: `src/planc/be-nd500/emit.c`, entry `nd500_emit`.

**How an instruction is chosen.** By a hand-written walk of the expression tree: `gen` is one
`switch` on the kind of node, and each case writes the instruction text that the real
compiler was seen to write for that construct (`docs/be-nd500/code-patterns.md`). There is no
table of patterns and no cost. Around the general cases stand a few special ones, each with
its evidence in a comment:

- `move_to`: a constant or a data-element of exactly the right size goes into a place with
  one instruction and no register (`stz` for 0, `set1` for 1, else `move`);
- in `gen_jump`: a word compared with 0 for `=` or `><` is `w test`, not a compare;
- AND and OR between BOOLEANs as the condition of a jump stop as soon as the answer is known
  (jumps, no value); as a value both sides are worked out;
- in `emit_unit`: no second `ret` after a routine whose last statement is a RETURN.

**How operands are formed.** `is_operand` asks: can this stand in the instruction as it is -
a constant, or storage of exactly the instruction's size at a known place? If yes, `operand`
writes it. A place that needs a register (an array element: index in register 2; storage
behind an address: the address in R) is done in three steps, `place_prepare`,
`place_operand`, `place_release`.

**How registers are chosen.** They are not chosen. The value of every expression ends in
**register 1** (`W1`, or its low part `H1` / `BY1`). Registers 2 to 4 are used only inside one
step (an index, a shift count, a quotient). When a second value has to wait, it is stored into
a **temporary in the frame** (`push_temp`, `pop_temp`), a stack of 4-byte words after the
front end's part of the frame. `gen_binary` picks one of three orders by whether the right
side, the left side or neither can stand in the instruction as it is.

**Jumps and labels.** A label of the intermediate form is written as `Ln`, one made here as
`Mn`; a jump is `go Ln` or `if <relation> go Ln`. The emitter does not work out any distance:
the choice between the one-byte and the two-byte form is left to `nd500-as`. The one place
where it writes the form itself is the loop instruction (`loopi` / `loopd` with `:h`),
because "the assembler does not pick one" (`gen_statement`).

**Strings and descriptors.** Not with the module's data. While a statement is written,
`pool_text` collects the characters of its literals and `pool_desc` its 12-byte descriptors
(address, lowest index, highest index); `pool_flush` puts them out at the end of the
statement - the characters, zero bytes up to a multiple of four, the descriptors. The whole
lot follows the data-elements of the module. That is where the real compiler puts them.

**The stack demand.** The entry instruction (`init`, `ents`, `entm`) states how much stack
the routine needs, which is only known when its body is done. So `emit_unit` writes the body
into a buffer of its own first and then puts the entry line in front. That is the only
"second pass".

**Limits.** Only where the real compiler remembers nothing are the bytes the real ones
(`tests/bytes/MATCH` against `tests/bytes/OPEN`). Whether `nd500-as` picks the short and the
long jump form at the same distances as the real compiler was not established for this page
(the real compiler's switch point itself is "not measured", code-patterns 6.2).

### 7.5 The ND-100 emitter

File: `src/planc/be-nd100/emit100.c`, entry `nd100_emit`. The detail of the layout loop is in
`docs/be-nd100/design.md`, section 7a.

Instruction choice is the same kind of hand-written walk (`eval`, `binary`, `cond_jump`,
`statement`), with the value in the **A register** and a waiting value in a word of the frame
(`temp_get`). It has a few forms by constant, read from the real compiler's code: a constant
from -128 to 127 is loaded with `saa` and added with `aaa`, a multiply by 2, 4 or 8 is a
shift (`sha`), a comparison goes through the T register.

What is different in method from the ND-500 emitter is that it does **not write text as it
goes**. An ND-100 instruction is one word and reaches only 127 words around itself, so a
data-element, a library routine or a big constant is reached through an **address word**
nearby. The emitter therefore:

1. builds a list of lines (`item`: an instruction, an instruction that needs an address word,
   a jump, a label, a "break" between two statements);
2. keeps the set of different address words (`content_of` finds an equal one, so each is
   written once per list);
3. runs `settle`: `lay_out` gives every line its address and every address word its place -
   at the end of the routine, or in the middle with a jump round it when the oldest waiting
   word would go out of reach; then every short jump whose target is more than 127 words
   away is marked long (it then goes through an address word too) and the layout is done
   again, until nothing changes;
4. checks every reach, and only then prints (`print_routine`).

A jump is only ever changed from short to long, never back, so the loop ends.

**Limits.** What is covered, and what is refused by name, is listed at the top of
`emit100.c` ("WHAT IS COVERED", "REFUSED"): on 2026-10-18 that is the main program and
routines with one-word values, locals, calls, FOR, CASE, BOOLEAN, arrays, records, modules,
32-bit values in register pairs and more; refused are, among others, 32-bit AND, OR, XOR,
NOT, shifts, ABS and `**`, routines inside routines, and ON handlers. The list in that file
is the authority; this paragraph was written from it and the open limits are in `BUGS.md`,
section "nd100". (The page said "only the main program, 16-bit arithmetic, IF, DO and
WHILE, GO and OUTPUT" on 2026-10-12.)

### 7.6 The C emitter

File: `src/planc/be-c/emit_c.c`, entry `c_emit`. Design: `docs/host/design.md`.

**Method.** It follows `emit.c` step by step: the same walk, the same order of operands, the
same moment at which storage is read. Where the ND-500 emitter writes an instruction, this
one writes the C statement that does what the manual says the instruction does.

- **Number widths.** No PLANC data-element is a C variable. All data lies in one byte array
  of the runtime, and every read and write is `planc_ld1/2/4` or `planc_st1/2/4`, most
  significant byte first. A register is a C temporary `t[n]` of type `uint32_t`; a result is
  cut to its size with `planc_z1/2/4` and compared with its sign through `planc_s1/2/4`.
  `+ - *` are done on unsigned numbers so they wrap; divide, MOD, `**`, shift and ABS are
  calls of `src/planc/runtime/planc_arith.c`, which give the ND-500's result also where C has none.
- **The two exits.** The error flag K is a global of the runtime, `planc_k`. `RETURN` is
  `planc_k = 0; return;`, `ERRETURN` puts the value in `planc_w1` and is
  `planc_k = 1; return;`, and after every call stands `if (planc_k) return;`.
- **Handlers and routines inside routines** are code inside the same C function. A call sets
  a C variable to the number of the place to come back to and jumps; the return goes through
  one `switch` at the end of the function. No `setjmp`.
- **Jumps** are `goto` and C labels.

**Limits.** A text of 128 characters or more for one expression would be cut without a
message (`txt`, noted in the file); not built or run on Windows, macOS, ARM or a big-endian
host.

### 7.7 The register memory

The real compilers keep track, along straight-line code, of which value a register holds, and
leave out a load when the value is still there (`docs/be-nd500/code-patterns.md` 4.6; for the
ND-100 `docs/be-nd100/emitter-patterns.md` 10). It decides the bytes of most programs.

**On 2026-10-12 neither ND emitter had it; on 2026-10-18 both have.** The ND-500 emitter has
it in `src/planc/be-nd500/regs.inc` (tables W1..W4, a stamp, the real compiler's rule for picking
a register, per its header), the ND-100 emitter in `src/planc/be-nd100/emit100_regs.inc` (A, T, X
and the STZ memory; `BUGS.md` nd100 D1 is marked closed in the header of `emit100.c`). The
example in 7.3 was made on 2026-10-12 and shows code without it: it is **not** what the
emitters write today (not rechecked 2026-10-18). The rest of this section is the measured
behaviour of the real compiler that the two files are built from.

No state diagram is drawn here (the page was written before the code existed; one was not
added on 2026-10-18). What is known is measured behaviour of the real compiler, in code-patterns 4.6: a register is known to hold a
variable after a store into it; values are loaded again after an `IF ... ENDIF` and after a
label; a constant stored into a variable is remembered; which register is picked for a new
value "was not worked out". The rule for building it is recorded (skill file): it may be
copied only where it leaves out work whose result is already there; where it changes what a
program computes (probe BE08) ours follows the manual.

### 7.8 What is deliberately absent

Said plainly, for all three emitters and the lowering:

- **no optimiser** of any kind - no constant folding of ordinary expressions, no removal of
  dead code or empty jumps, no common sub-expressions, no strength reduction as a pass (the
  ND-100's shift for a multiply by 2 is a form copied from the real compiler);
- **no SSA** and no basic blocks;
- **no data-flow analysis** (nothing knows which values are live);
- **no register allocation**: one working register, and frame words for what must wait;
- **no instruction selection by cost or by pattern table**;
- **no peephole pass** over the finished text.

### 7.9 Alternatives and why not

- **An SSA form with an optimiser.** (a) RECORDED for the shape: `docs/ir.md` 1, "The IR is
  a tree of basic blocks inside routines, not SSA ... An SSA form can be derived later for an
  LLVM back end", and the header of `src/planc/ir/ir.h`: "Expressions stay trees ... because the
  first target, the ND-500, is a memory-to-memory machine". (b) FOLLOWS for the optimiser:
  byte identity. An optimiser changes the code by its own rules; the code must be what
  PLANC-500 G and PLANC-100 F write, construct by construct.
- **Linear-scan or graph-colouring register allocation.** (b) FOLLOWS from byte identity:
  which register holds what must be the real compiler's choice, statement by statement
  (code-patterns 4.6: "A back end that must give the same bytes has to copy both the
  remembering and the picking"). A general allocator picks by its own rules.
- **Tree-pattern matching with a generated matcher (BURG style).** (c) NOT RECORDED.
  Assessment: byte identity does not rule it out - the patterns would simply be the real
  compiler's, one per measured construct, and the special cases in 7.4 are patterns written
  as `if` tests. Against it: the patterns of the real compiler depend on state (what a
  register holds), which a matcher on trees does not see, and a generator would be a
  dependency. Not worth changing now.
- **A peephole pass over the text.** (c) NOT RECORDED. Assessment: the register memory
  could be built as one (drop a load when the register is known to hold the value). The rule
  in the ND-100 emitter's header points the other way: "the register memory has to be built
  as the real compiler has it, statement by statement, against the listings" - a pass after
  the fact would get some programs right by chance and hide where it differs.
- **LLVM as the back end.** (a) RECORDED: `PLAN.md`, "Decisions taken" - "LLVM back end for
  ND-500: a separate future project, not on this one's path", and for the host "later: IR ->
  LLVM IR text". (b) FOLLOWS as well: LLVM cannot give the real compilers' bytes.
- **Writing object files directly.** (a) RECORDED: `PLAN.md`, "Object route for ND targets:
  assembly text, never direct binary"; skill file, "Decided - do not reopen".
- **A jump table for CASE.** Built since 2026-10-12: the lowering puts one `IRS_CASE`
  statement with the table in front of the compare chain, and the two ND emitters write
  the table (`ir.h`, `IRS_CASE`; `emit100_case.inc`; `emit.c`). The real compiler's CASE is
  measured in code-patterns 6.3. The C emitter still runs the compares.
- **A textual form of the intermediate form.** (a) RECORDED as wanted (`docs/ir.md` 9) and
  not built. See 15, item 7.

### 7.10 Worth changing

A dump of the intermediate form: 15, item 7. (The register memory, the CASE table and the
frame per target were open on 2026-10-12 and are built, see 7.7, 7.9 and 8.1.)

## 8. What differs per target

Chain pictures for each target are in `docs/how-it-builds.md` sections 2 to 5 and are not
repeated. This section is about **method**: which stage does something else for another
target, and where the switch is.

The switches, all of them:

- `planc_options.target_machine` - only the number `$TARGET-MACHINE` gives in the source;
- `planc_options.data_layout` - which row of `layout.inc` is used (`fe_layout`);
- `planc_options.max_chained_illegal_characters` - not a target switch: compiler against
  tools;
- in `src/planc/driver/planc.c`: `--target 100|500` sets both of the first two and picks the
  emitter; `--emit c` picks the C emitter and is refused together with `--target 100`.

### 8.1 Stage by stage

"same" means: the same code runs and nothing in it asks which target it is.

| Stage | ND-500 | ND-100 | host through C | LLVM, 68k (not built) |
|---|---|---|---|---|
| scanner | same | same. Not built: the summary note `(PARITY ERRORS)` PLANC-100 gives for text without parity bits | same | would be the same |
| macros, includes | same | same | same | same |
| parser | same | same. Not built: a CASE over a range without ELSE is an error in PLANC-100 (noted in `parse_statement`) | same | same |
| tree | same | same | same | same |
| names and types | same | same code, but `same_type` and `force_size` use the ND-100 sizes; what PLANC-100 says was not measured (`BUGS.md` D4) | as ND-500 | same |
| constant evaluation | 32-bit wrapping (`eval`) | **the same 32-bit arithmetic**, not checked against PLANC-100; a literal is not cut to 16 bits by the front end | as ND-500 | - |
| data layout | row 500 of `layout.inc` | row 100: one word per simple data-element, `INTEGER1` and `BYTE` too; what the ND-100 emitter then refuses is in the "REFUSED" list at the top of `emit100.c` (not rechecked 2026-10-18 row by row) | row 500, on purpose (skill file: the host keeps the ND-500's sizes) | a new row; for a 68k PLANC no real compiler is on disk to measure |
| frame and calling rules | `lower.c:lay_out_signature`, 20-byte head | the lowering lays out the frame per machine (`lower.c`, "THE FRAME PER MACHINE"); the ND-100 emitter does routines with one-word values, locals, parameters and calls (`emit100.c` header, `BUGS.md` nd100 D2) | the ND-500 frame, kept inside the runtime's byte array (`planc_ents`) | - |
| lowering | same | same code; the rules in `divide`, `shift` and `const_size` were measured on PLANC-500 G only | same | same |
| intermediate form | same `ir.h`; sizes 1, 2, 4 | same `ir.h`; an `INTEGER` arrives as size 2 | same | see 8.4 |
| instruction choice | `emit.c:gen` | `emit100.c:eval` | `emit_c.c:gen`, mirrors `emit.c` | - |
| registers | register 1, temporaries in the frame | A (T and D inside one step), temporaries in the frame | C temporaries `t[n]` | - |
| register memory | none yet | none yet | not needed: the C compiler decides | - |
| jumps | symbolic; the assembler picks the form | worked out by the emitter (`settle`); long jumps through an address word | `goto` | - |
| address words | none: an instruction holds a full address | a pool, placed by `lay_out` | none | - |
| strings and descriptors | per statement, after the module's data; 12-byte descriptors (`pool_flush`) | texts after the routine, two characters to a word (`text_word`) | text after the data-elements; the three descriptor words are written into the parameter slot | - |
| error exit, ERRETURN | flag K: `retk`, `if k ret` after a call | `jpl i` to `5ERET` after a library call; `ERRETURN` as a statement is refused | `planc_k`, `if (planc_k) return;` | - |
| traps, overflow | none enabled; integers wrap, `/0` gives the largest value | `10/0` gives 0 and `ON OVERFLOW` handlers do run (measured; handlers are refused by the emitter) | runtime routines give the ND-500's results | - |
| runtime library | the real `PLANC-LIB.NRF` | the real `PLANC-1BANK` BRF library | `libplanc`, the real routines written out in C | - |
| monitor calls | a call of `#MON_P` from the real Monitor Call Package | refused | `planc_mon_call` (the same `#MON_P` in C) on top of ndmonlib | - |
| object format | a.out from `nd500-as` | 16-bit a.out from `nd100-as`, then BRF from `aout2brf` | what the host C compiler makes | - |
| linker | `ndlink` (ours) | the real BRF-LINKER under nd100x; no linker of ours | the host linker | - |
| final file | `:DOM` | `:PROG` | a native program | - |

**Truly shared:** scanner, macros and includes, parser, tree, name lookup, the intermediate
form's definition.

**Shared code that is really the ND-500's:** constant evaluation (32 bits), the frame
layout, the divide and shift rules, the size rule for constants. For the host that is right,
because the host is meant to behave as the ND-500. For the ND-100 each of them is either
refused by the emitter or not yet measured.

### 8.2 Measured language differences, and where each lands

The facts are in `docs/be-nd100/nd100-vs-nd500.md` (ND-100 against ND-500) and
`docs/host/design.md` (host); they are not repeated here. Where each lands in the chain:

| difference | stage it belongs to | state |
|---|---|---|
| INTEGER is 16 bits on the ND-100 | data layout (`layout.inc` row 100), then every size in the lowering | built |
| a constant that does not fit 16 bits is cut with no message | scanner or constant evaluation | not built: tokens and `eval` stay 32-bit |
| INTEGER1, BYTE and small ranges take a whole word on the ND-100 | data layout | built |
| `10/0` gives 0 on the ND-100, the largest value on the ND-500 | constant evaluation (kept "not known" on purpose) and the emitter / runtime | ND-500 and host built; ND-100 uses the machine's divide |
| `ON OVERFLOW` handlers run on the ND-100, never on a default ND-500 program | lowering (handlers) and emitter | ND-100: handlers refused |
| a CASE over a range without ELSE is an error on the ND-100 | parser | not built |
| an unhandled ERRETURN ends the program on the ND-100, the ND-500 carries on | runtime library and emitter | ND-100: the real library does it; our emitter writes `ERRETURN` in routines (`emit100.c` header, "routines"; not rechecked 2026-10-18 against a run) |
| the host has no return address and no trap | C emitter and runtime (`docs/host/design.md` 3) | built |

### 8.3 One flow per scenario

Each picture shows only where the **method** changes; the tools and files are in
`docs/how-it-builds.md`.

**(a) ND-500.**

```mermaid
flowchart LR
    IR["intermediate form<br/>sizes 1, 2, 4 - ND-500 frame"]:::file --> G["emit.c<br/>text written as it goes<br/>body first, entry line after"]:::ours
    G --> AS["nd500-as<br/>picks short or long jumps"]:::tool
    AS --> L["ndlink<br/>NRF orders carried out,<br/>library taken in passes"]:::ours
    LIB["real PLANC-LIB.NRF"]:::nd --> L
    L --> DOM["domain file"]:::file

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
```

The ND-500 path: the emitter leaves jump sizes to the assembler, and the linker is ours.

**(b) ND-100.**

```mermaid
flowchart LR
    IR["intermediate form<br/>INTEGER is size 2<br/>frame is still the ND-500's"]:::file --> G["emit100.c<br/>list of lines, then settle():<br/>address words placed, jump forms picked"]:::ours
    G --> AS["nd100-as"]:::tool
    AS --> CV["aout2brf<br/>one pass, word by word"]:::ours
    CV --> L["real BRF-LINKER<br/>under nd100x"]:::nd
    LIB["real PLANC-1BANK"]:::nd --> L
    L --> PROG["program file"]:::file

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
```

The ND-100 path: the emitter must work out addresses itself, a converter stands between
assembler and linker, and the linker is the real one.

**(c) Host.**

```mermaid
flowchart LR
    IR["intermediate form<br/>the ND-500's sizes and frame"]:::file --> G["emit_c.c<br/>one C statement per ND-500 instruction"]:::ours
    G --> CC["host C compiler<br/>optimises as it likes"]:::tool
    RT["libplanc<br/>byte array as memory, flag K,<br/>real library routines in C"]:::ours --> CC
    MON["ndmonlib"]:::tool --> RT
    CC --> EXE["native program"]:::file

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
```

The host path: the only place in the chain where a real optimiser runs, and it is allowed to
because here only what the program prints is compared, not bytes.

**(d) Linter and language server.**

```mermaid
flowchart LR
    SRC["source text"]:::file --> FE["planc_analyse<br/>no limit on chained errors"]:::ours
    FE --> T["tokens"]:::file
    FE --> D["messages"]:::file
    FE --> S["symbol lists"]:::file
    T --> R["lint rules<br/>scan the tokens"]:::ours
    T --> LSP["language server"]:::ours
    D --> LSP
    S --> LSP
    R --> LSP

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
```

The tools path: the front end alone; the tree is built but never read, and no lowering and no
emitter runs.

**(e) WebAssembly build of the front end for the editor: planned, not built.** It is in the
goal (`PLAN.md`, "Goal"; `docs/frontend-design.md` 7), and nothing in `CMakeLists.txt` or in
`vscode/` builds or loads it. The extension starts the native `planc --lsp` program
(`vscode/src/extension.ts`, setting `planc.serverPath`). No picture, because there is nothing
to point at.

**(f) LLVM and other targets: not built.**

```mermaid
flowchart LR
    TREE["tree"]:::file --> LOW["lowering"]:::ours --> IR["intermediate form"]:::file
    IR --> E5["ND-500 emitter"]:::ours
    IR --> E1["ND-100 emitter"]:::ours
    IR --> EC["C emitter"]:::ours
    IR -.-> LL["LLVM IR text for the host<br/>NOT BUILT"]:::todo
    IR -.-> M68["68000 emitter<br/>NOT BUILT, no real compiler to compare with"]:::todo
    LL -.-> NAT["native program"]:::todo

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

Dashed boxes do not exist. Both would plug in after the intermediate form, as the recorded
plan says.

### 8.4 LLVM and later targets: plan, not fact

What is recorded:

- `PLAN.md`, "Decisions taken": "later: IR -> LLVM IR text for the host"; "LLVM back end for
  ND-500: a separate future project, not on this one's path"; "68k: IR kept able, not built
  (no PLANC-MC compiler on disk to compare with)".
- Skill file, "Decided - do not reopen": "LLVM only as a later host exporter"; "68k not built
  (no oracle)".
- `docs/ir.md` 1: "An SSA form can be derived later for an LLVM back end; nothing here
  prevents it."

**The hard limit, which follows from byte identity:** LLVM writes the code its own optimiser
and its own register allocator choose. It cannot give the bytes of PLANC-100 F or
PLANC-500 G. So it can only ever be an **extra** target - the host, or a new CPU nobody has
a real PLANC compiler for - and never take the place of the ND-100 and ND-500 emitters.

Assessment (the writer's, 2026-10-12) of what in today's intermediate form would be in the
way:

- **It is not target-neutral.** A local is an offset from the ND-500's frame base
  (`IRX_LOCAL`), a parameter slot is an ND-500 frame offset (`ir_arg.offset`), every size was
  fixed with one layout row. A 68000 back end would need a frame of its own from the
  lowering - the same work the ND-100 needs (`BUGS.md` D2). So "IR kept able" for the 68k is
  the plan, not the state of `lower.c`.
- **The choices of PLANC-500 G are baked in**: which divide, which shift, which size a
  constant takes. Right for the host, which must compute as the ND-500 does; open for any
  machine with its own real compiler.
- **Local subroutines share a frame** and return through a slot in it (`IRS_SUB_*`). In C
  that became a `switch`; in LLVM IR it would be an `indirectbr` or the same switch.
- **Memory is a byte array with the ND-500's byte order** on the host (a recorded decision).
  An LLVM host back end that keeps it would mostly write calls of `planc_ld4` / `planc_st4`,
  as the C emitter does - and then gains little over handing the C text to a C compiler,
  which already optimises it.
- There is no textual form and no dump of the intermediate form to start from.

## 9. The host runtime library

Files: `src/planc/runtime/`. Design and evidence: `docs/host/design.md`, `docs/host/measurements.md`.

**Method.**

- **Memory:** one byte array, `planc_mem`; a PLANC address is a 32-bit offset into it; every
  access goes byte by byte, most significant first (`planc_rt.h`). The stack and the heap
  arrays are data-elements inside the same array, so frames lie in it too (`planc_ents`,
  `planc_entm` in `planc_core.c`).
- **Number formatting** (`planc_io.c`: `planc_uti4`, `planc_utby`, `planc_utbo`): the
  routines of the real PLANC library, read from its machine code and written out step by
  step - not the manual's description, and not `printf`. Twelve places differ from the
  manual and follow the library.
- **Arithmetic** (`planc_arith.c`): one routine per ND-500 instruction that C cannot do with
  the same result; the cases C leaves undefined are answered before the C operator is
  reached.
- **The heap** (`planc_lib.c:planc_new`, `planc_dispose`): the real library's scheme - a
  header in the array, then 16 free lists picked by `size AND 17B`; a freed block is used
  again only for a request of exactly its size.
- **Errors:** return codes, in the form of the flag `planc_k` (section 7.6). No `setjmp`, no
  signals. Something a native program cannot do ends it with a message (`planc_stop`, exit
  status 3).
- **Monitor calls** (`planc_mon_ndmon.c`): two layers, as on the machine. `planc_mon_call` is
  `#MON_P` of ND's Monitor Call Package written out from its machine code: a table gives, per
  call number, the shape of the parameters; texts are copied and cut; a result is stored
  back. Under it `ndmonlib` does the call, through functions that read and write the byte
  array (`cb_read_byte` and its like). A call that cannot be done properly stops the program
  with its name.

**Limits.** `docs/host/design.md` 9; the cases in `planc_arith.c` that rest on the emulator
alone are listed in its header.

**Alternatives and why not.**

- **C variables for PLANC data, host byte order.** (a) RECORDED: skill file, "Decided later
  by the owner" - "The host runtime keeps the ND-500's memory layout ... no host type touches
  PLANC data directly".
- **`printf` for OUTPUT.** (a) RECORDED: `docs/host/design.md` 5, "The algorithms are the
  real library's, read from its machine code, not the manual's wording".
- **`setjmp` / `longjmp` or C++-style exceptions for ERRETURN.** (a) RECORDED: `docs/ir.md`
  6, "none of them need `setjmp`, signals or a stack unwinder" - a PLANC error is a second
  exit of a routine, decided by text order, not an exception.
- **The runtime's own code for monitor calls, mapping them to POSIX.** (a) RECORDED:
  `PLAN.md`, "Monitor calls - one implementation for every target (ndmonlib)".
- **Passing `MONITOR_CALL` operands straight to ndmonlib.** (a) RECORDED: skill file,
  "Monitor calls are not a pass-through".

**Worth changing.** Nothing in the method.

## 10. The linker, ndlink

Files: `src/ndtools/ndlink/`. The method as built is written out, with a flow chart of the library
passes, in `docs/ndlink-design.md` section 10; the measured facts are in
`docs/ndlink/measurements.md`. In short:

- **An interpreter that places bytes as it reads** (`link.c:exec_group`): an NRF file is a
  list of orders to a loader; ndlink carries them out in order, straight into two byte
  arrays (program segment, data segment), keeping the three pointers the manual names.
- **Symbols:** one array, found by a linear search over name bytes (`find_symbol`).
- **References to a name that is not defined yet** go into a list (`struct fixup`); when the
  definition arrives the list is walked and each waiting field is filled (`define_symbol`).
  That is the only "patch later" there is.
- **Libraries:** a module is taken only if one of its `LIB` names is referenced and not yet
  defined (`do_module`, `wanted`); a library with a fast load vector is gone through in
  passes until a pass loads nothing or no name of the vector is still wanted
  (`load_by_vector`).
- **Our own objects** (a.out from `nd500-as`) are loaded as one module by a second reader
  (`ndl_load_aout`, `aout_relocate`). It turns the object back into the stream of orders
  the real compiler's NRF module is: the global definitions and all relocations are listed,
  sorted into the order the compiler wrote them (the object says how its text and data
  were interleaved with pairs of local labels `planc_syncN_t` / `planc_syncN_d`) and then
  carried out one by one through the same two routines the NRF groups go through. A use of
  an exported or imported name is written by the compiler as `ndref_NAME` (REF) or
  `nddrf_NAME` (DRF), so that the assembler leaves it to the linker by name. Why: the link
  information depends on that order (`docs/ndlink/aout-object-order.md`). The other way,
  definitions first and then the relocations in table order, gives the right program and
  the wrong link information as soon as a name is used before it is defined.
- **Undefined names at close** do not stop the link: the domain is written and marked
  "insufficiently loaded" as ND Linker B01 marks it, and the command ends with status 2
  (`ndl_close`, `dom.c`, `main.c:list_undefined`).
- **Layout:** program and data each grow from byte 4 of segment 1; the data address is
  rounded up to four before each module; a 2000-octal trap area is added at close
  (`ndl_close`).
- **The domain file** (`dom.c:dom_build_header`, `dom_write`): a 4096-byte header, then the
  two segments.

**The link information area** (`linkinfo.c`): the symbol table is kept a second time in the
form ND Linker B01 has it in memory - a byte array with one entry per definition and per
waiting place, 128 chains used by ndlink (B01 has 384; the upper 256 are for symbols of segments linked
to, which ndlink does not have, `linkinfo.c`) picked by the exclusive-or of the name modulo
128 and kept in order of
value, and one list of free blocks per name length - and the area is written out of it the
way B01 does it, 274 bytes moved per entry. The other way, a list of names and values put
into records, gives the right list and the wrong file: the real file holds bytes that
follow only from where each entry lay in the linker's memory
(`docs/ndlink/link-information-format.md`).

**Not written:** debug information, the
`a.out -> NRF` converter of the design (`--emit-nrf` is not in `main.c`), anything for the
ND-100.

**Alternatives and why not.**

- **Use the existing `nd500-ld`.** (a) RECORDED: `PLAN.md`, "Decisions taken", row "Linker" -
  it makes a.out for other systems, not `:DOM`, and cannot read the real NRF libraries.
- **Use the real ND Linker under the emulator for every build.** It is the oracle, not the
  tool. (c) NOT RECORDED as a rejected alternative. Assessment: it works (it is how the
  ND-100 path links today) but needs an emulator and a SINTRAN image for every link.
- **Read everything into a link model first, then lay out and patch** (the usual shape of a
  Unix linker, and the first design here). (a) RECORDED: `docs/ndlink-design.md`,
  "Corrections" - "NRF cannot be turned into a link model before bytes are placed (the
  loader places bytes as it reads; only undefined references wait)"; and the header of
  `link.h`.
- **A hash table for symbols.** (c) NOT RECORDED. Assessment: a link against PLANC-LIB has a
  few hundred names; nothing was measured as slow.

**Worth changing.** Nothing in the method; the open work is what is not written.

## 11. The a.out to BRF converter

Files: `src/ndtools/brf/` (`aout2brf.c:aout2brf`; `brf.c` reads and writes BRF groups). Rules and
reasons: `src/ndtools/brf/aout2brf.h`, `docs/be-nd100/design.md` 4 and 5.

**Method.** One pass over the text words of one object, with the object's relocation word
for each: a word without relocation goes out as it is; a word that holds a text address
becomes an `LR` group with 1 added (the linker counts from 1, the assembler from 0); a word
that refers to an outside name becomes a `REF` group; a global name becomes `ENTR`, or `MAIN`
if a stab names it. One leading underscore is taken off every name. Everything else - a data
segment, an outside name plus a number, a symbol type it does not know - is refused.

**Alternatives and why not.**

- **Write BRF from the compiler.** (a) RECORDED: "assembly text, never direct binary"
  (`PLAN.md`); `docs/be-nd100/design.md` 1.
- **Teach `nd100-as` to write BRF.** (a) RECORDED: `PLAN.md`, row "NRF writer" - "The
  existing assemblers are called, never modified".
- **Make it part of `ndlink`.** (a) RECORDED as the plan (`PLAN.md`: readers for a.out16 and
  BRF in `ndlink`, a `:PROG` writer) and not built; the converter is a tool of its own today.

**Worth changing.** Nothing.

## 12. The linter

Files: `src/planc/lint/`. What it reports: `docs/tools/lint-rules.md`.

**What it is.** The same front end (`lint.c:lint_analyse`) with two switches set the other
way from the compiler: comments are kept, and there is no limit on chained
`ILLEGAL CHARACTER` errors. It stops before the lowering. Every message of the front end is
printed, then three rules of its own run:

- `rule_comment_words` (L001): scans every comment token for a short list of banned words,
  whole words only.
- `rule_output_width` (L002, L003): walks the token array for the shape
  `OUTPUT ( device , 'An' , 'text'` and compares the field width with the length of the
  literal. It runs only if `output_is_standard` finds that every `OUTPUT` in the source is a
  call at the start of a statement - a guard for the case that the program declared an
  `OUTPUT` of its own, which the tokens cannot show.

`sort_findings` then puts messages and rule results in the order the compiler reads the
lines.

**Limit.** The rules see tokens only: not what a name is bound to, not its type.

**Alternatives and why not.**

- **A linter of its own made of regular expressions** (the old `planc-lint.py`). (a)
  RECORDED: `PLAN.md` - "2 900 lines of regex rules - a test oracle for the new front end,
  not a base"; `docs/frontend-design.md` 7.
- **Rules on the tree or the symbols in place of the tokens.** (c) NOT RECORDED. Assessment:
  `output_is_standard` exists only because the token array cannot say what `OUTPUT` is; the
  front end already knows (`planc_symbol_at`). See 15, item 9.

## 13. The language server

Files: `src/planc/lsp/`. What it answers: `docs/tools/lsp-notes.md`.

**Method.**

- **Framing** (`frame.c`): header lines are read up to an empty line, `Content-Length` gives
  the number of body bytes, then exactly that many bytes are read.
- **JSON** (`json.c`): a hand-written recursive descent reader (`read_value`, `read_object`,
  `read_array`, `read_string`, `read_number`) into a tree of `json_value`, at most 100 levels
  deep; answers are written straight into a growing text buffer (`sbuf`), with no tree.
- **Documents** (`server.c`): the open documents are kept in an array, found by their URI
  (`find_document`). Sync is **whole-document**: every change carries the full text
  (`do_did_change`).
- **Re-checking:** after every open and change the whole front end and the lint rules run on
  the text and the findings are sent (`publish_diagnostics`). For every hover, definition
  and outline request the whole front end runs **again** (`analyse_document`); a request for
  semantic tokens runs the scanner alone (`semantic_tokens`, with `lexer_only`). Nothing is
  kept between requests.

```mermaid
sequenceDiagram
    participant E as editor
    participant S as planc --lsp
    participant F as front end + lint rules
    E->>S: didChange, the whole text
    S->>S: set_document keeps the text
    S->>F: lint_analyse on the whole text
    F-->>S: findings
    S-->>E: publishDiagnostics
    E->>S: hover at a position
    S->>F: analyse_document, the whole text again
    F-->>S: symbols
    S-->>E: the declaration as text
```

The picture shows one edit and one request after it: the front end runs on the whole text
both times.

**Alternatives and why not.**

- **Incremental sync and incremental parsing.** (a) RECORDED, as a reason in the code: the
  header of `src/planc/lsp/server.c` - "Nothing is kept between requests ... Simple, and never out
  of date; the cost for the two big chat sources (7 000 and 8 400 lines) was not measured."
  Assessment: parsing only a changed part is hard here in any case, because one changed
  `$MACRO` or `$IF` line changes the tokens of everything after it.
- **Keeping the last analysis between requests** (no incremental parsing, just a cache keyed
  by the document version). (c) NOT RECORDED. Assessment: cheap to do, and it would halve
  the work shown in the picture. See 15, item 10.
- **tree-sitter or a grammar of its own for the editor.** (a) RECORDED: `PLAN.md`, "Goal" -
  "one front end shared by the compiler, a linter and an LSP server"; `PLAN.md` phase 8
  names a TextMate grammar for basic colouring, and `vscode/syntaxes/` has one. Assessment:
  a second grammar would have to copy macro expansion and the ten-character rule to give the
  same answers as the compiler.
- **A JSON library.** (b) FOLLOWS from "C99 with no dependencies"
  (`docs/tools/lsp-notes.md`, first line; `CMakeLists.txt`).

## 14. Driver, build and the test method

**Driver** (`src/planc/driver/planc.c`): reads one source, runs `planc_analyse` with the include
look-up `find_include`, prints the messages, runs `planc_lower`, then one of `nd500_emit`,
`nd100_emit`, `c_emit`, and writes one text file. It does **not** run the assembler or the
linker; the tests and the user do that. If anything is refused no output file is left.

- A driver that runs the whole chain to a `:DOM`: (c) NOT RECORDED. Assessment: wanted
  sooner or later for users; today the end-to-end tests hold that sequence.

**Build** (`CMakeLists.txt` and one per folder): plain C99, no dependencies, `-Wall -Wextra
-Wpedantic -Werror`; the front end is one static library (`plancfe`) that `planc`, the
linter, the language server and the unit tests link. `parse.c` includes its four `.inc` files
so that they share its `static` functions; they are one translation unit.

- C as the language: (a) RECORDED, `PLAN.md` "Decisions taken".
- MinGW GCC and not MSVC on Windows: (a) RECORDED, skill file.

**The test method, as an algorithm of the project.** The steps, in order (skill file, "How
the work is done"):

1. a rule is settled by a small **probe** program run on the real compiler under the
   emulator (`tools/oracle/`), which leaves `NAME.diag` (messages) and `NAME.out` (what the
   program printed) beside the probe;
2. the fact is written into `docs/measurements/`;
3. the code is written;
4. the probe goes into a list, and from then on three comparisons hold it:
   - **messages** word for word and in order (`diag_text` in the unit tests);
   - **output** of our build against `NAME.out` (`e2e_nd500`, `e2e_host`, `e2e_nd100`);
   - **bytes** (`tests/bytes/bytes_nd500.c`): the real compiler's object and ours are each
     loaded by ndlink's own loader, and the loaded segments are compared - a plain byte must
     be equal, an address field must point at the same thing (the loader reports every field
     through `ndl_watch_fields`).
5. a probe that does not pass is named in an open list with its cause, and the test **fails
   when a listed probe starts to pass**, so the list cannot go stale.

The real compiler is called the **oracle**: the thing that is asked, never the thing that is
trusted on its own.

- Comparing with another emulator or with expected output written by hand: (a) RECORDED,
  skill file, "The three rules that are not negotiable" - "The manuals are the
  specification; the real compilers are oracles ... Agreeing with an emulator is not a
  measurement at all".
- A count of tolerated failures: (a) RECORDED, the same place - "No tolerated-failure
  counts, no 'known failures' bucket".
- A test framework: (a) RECORDED, `docs/frontend-design.md` 8 - "a plain C test runner (no
  framework needed beyond assert and a list of cases)".

## 15. Worth changing

Places where the method in the code is the weaker one. None is a defect in the sense of
`BUGS.md`; each says what it would cost.

1. **Scan on demand.** The scanner runs over a whole file before the parser knows what is
   compiled, so skipped `$IF` text, macro bodies and call parameters are scanned as PLANC
   and then repaired (3.3). The real compiler reads as it goes. Cost: the scanner becomes
   "give me the next token", the token array is still filled for the tools; `tk`,
   `include_file`, `expand_macro`, `skip_branch` and `drop_diagnostics` change; every
   `diag_text` probe must still pass. Medium, and in the most-tested part of the code.
2. **Name lookup.** Linear lists, walked for every name token (6.2). Cost of changing: a
   hash table per scope keyed by the ten-character key, with removal for `$KILL`; small.
   Measure the two big chat sources first - nothing shows it is slow.
3. **Two constant evaluators** (`directives.inc:eval`, `lower.c:const_int`) with different
   reach. One would do. Cost: small.
4. **Constant width does not follow the target** (6.4). For the ND-100 the right answer has
   to be measured on PLANC-100 first; then the width comes from the layout row. Cost: one
   probe set, a small change.
5. **The frame per target** (7.1, 8.1). Built since 2026-10-12: the lowering has a frame per
   machine (`lower.c`, "THE FRAME PER MACHINE").
6. **CASE.** The table is built (`IRS_CASE`, 7.9); the C emitter still runs the compares,
   which is right for a native program.
7. **No dump of the tree or of the intermediate form.** The textual form of `docs/ir.md` 9
   would let a back end be tested without the front end and would have made the examples on
   this page a command, not a reading. Cost: a printer, a few hundred lines.
8. **`docs/frontend-design.md` promises a full-fidelity tree**; it does not exist (5.5);
   `planc_root` does (2026-12-11). Either the page or the code should change; the owner decides which.
9. **Lint rules guess from tokens what the symbol lists know** (12). Cost: small; it would
   also open the "symbols" rows of `docs/tools/lint-rules.md`.
10. **The language server analyses the same text twice or more** (13). Keep the last result
    per document version. Cost: small.
11. **Ordinary constant expressions are not folded** (`4 * 2` is multiplied at run time,
    6.4). Whether to fold is not ours to choose: measure what PLANC-500 G writes for it and
    do the same.

## 16. What could not be established from the code

- **The register memory.** Neither ND emitter had any on 2026-10-12 when the files were
  read. Both have one on 2026-10-18 (7.7); how closely each follows the real compiler is in
  `docs/be-nd500/byte-differences.md` and `docs/be-nd100/byte-rules.md`, not here.
- **Short and long jumps on the ND-500.** The emitter leaves the form to `nd500-as`. Whether
  the assembler switches at the same distance as the real compiler was not checked, and the
  real compiler's switch point is itself not measured.
- **The tree and the form after lowering in the examples** were written by reading the code,
  since no tool prints them. The three emitter texts are real output.
- **What the real compilers do inside** (one pass with no tree, a jump table for CASE) is
  inferred from their output and messages, not read in their code.
- **Cost.** No timing was measured for any part; every statement about cost above is read
  from the shape of the loops.
- While this page was written, `a + 4 * 2 =: b` with `--target 100` was refused with
  "arithmetic on 32-bit values": two constants are given size 4 by `lower.c:unify` whatever
  the target. Whether that is a defect or a limit already known was not looked up in
  `BUGS.md` (not rechecked 2026-10-18).

## 17. Measured numbers, 2026-10-18

Every number below was counted on 2026-10-18 in the working tree. No build and no test was
run for this page: a number that comes from a run is marked "recorded" and names where it
was written down; it was not rerun here. A line count is the number of lines in the files
(blank lines and comments included), got by reading each file with .NET `ReadAllLines`
(PowerShell) over every `*.c`, `*.h` and `*.inc` file below the folder, leaving out the
`tests` folders. The numbers will be out of date soon: the source is the authority.

**Size of the code**

| Part | Folder | Lines | Files |
|---|---|---|---|
| front end | `src/planc/fe` | 25 512 | 20 |
| intermediate form | `src/planc/ir` | 1 151 | 2 |
| ND-500 emitter | `src/planc/be-nd500` | 13 133 | 6 |
| ND-100 emitter | `src/planc/be-nd100` | 14 626 | 20 |
| C emitter | `src/planc/be-c` | 2 878 | 3 |
| runtime (with `ndlibxmsg`, `ndlibscreen`) | `runtime` | 9 076 | 30 |
| linker | `src/ndtools/ndlink` | 6 258 | 11 |
| BRF converter and reader | `src/ndtools/brf` | 1 724 | 6 |
| linter | `src/planc/lint` | 1 541 | 4 |
| language server | `src/planc/lsp` | 3 172 | 7 |
| driver | `src/planc/driver` | 459 | 1 |

`src/planc/lsp/server.c` alone is 1 634 lines. `src/mac`, `src/npl/compiler` and `src/npl/lsp` are not part
of this page and are not counted.

**Counts inside the code** (read from the named file)

| Number | Value | Where it was counted |
|---|---|---|
| keywords the scanner knows | 65 | the entries of `kw_names` in `src/planc/fe/lexer.c` (11 rows of 6, less the empty first entry); the comment above the table says 65 too |
| `node_kind` values | 45 | the `N_` names from `N_ERROR` to `N_LIST` in `src/planc/fe/fe_internal.h` |
| strengths in the operator table | 13 (1 to 12 and 14) | the table at the top of `src/planc/fe/parse.c` |
| deepest macro call | 15 | `MACRO_MAX_DEPTH` in `src/planc/fe/macros.inc` |
| memory block of the front end | 64 KiB | `support.c:fe_alloc` (65536) |
| `ir_stmt` kinds | 21 | the `IRS_` names from `IRS_EVAL` to `IRS_CASE` in `src/planc/ir/ir.h` |
| text of one C-emitter expression | under 128 characters | `char s[128]` in `src/planc/be-c/emit_c.c` |
| ND-100 reach of a short jump | -128 to 127 words | `REACH` in `src/planc/be-nd100/emit100.c` |
| frame head on the ND-500 | 20 bytes | the comment near the top of `src/planc/fe/lower.c` (not re-derived) |
| JSON nesting | 100 | `JSON_MAX_DEPTH` in `src/planc/lsp/json.h` |
| symbol chains used by `ndlink` | 128 of the linker's 384 | `linkinfo.c`, comments "WHICH CHAIN A NAME IS IN" and "Limit" |
| bytes moved per link-information entry | 274 | `linkinfo.c`, "WRITING THE AREA AT CLOSE" |
| free lists of the runtime heap | 16 | `size & 15` in `src/planc/runtime/planc_lib.c` |
| places where the runtime follows the library, not the manual | 12 | the header of `src/planc/runtime/planc_io.c` |

**Size of the test data**

| Number | Value | How |
|---|---|---|
| probe sources (`.PLNC`) under `tests/oracle`, all subfolders | 860 | file count |
| probe sources (`.PLNC`) under `tests/oracle100`, all subfolders | 1 294 | file count |
| files in `tests/bytes/golden` | 698 | file count |
| lines in `tests/bytes/MATCH`, `OPEN`, `DOMAINS` | 350, 11, 72 | line count of each file (a line may be a comment) |
| files in `tests/nd100-golden` | 1 143 | file count |
| files in `tests/ndlink/whole` | 206 | file count: 205 packed domains and one LIST file, by extension |
| chat sources | `CHAT.PLNC` 6 401 lines, `CHATSV.PLNC` 7 778 lines | line count in `tests/corpus/ndinsight`; the header of `src/planc/lsp/server.c` still says 7 000 and 8 400 (section 13 quotes it) |
| `add_test` calls | 31 | grep over all `CMakeLists.txt`: `unit`, `e2e_*`, `bytes_*`, `domains_nd500`, `ndlink_*`, `host_unit*`, `brf_unit`, `tools_unit`, the grammar and tutorial tests, `mac_*`, `npl_*` |

**Recorded, not rerun**

- `e2e_nd100`: 293 of 293 probes match the real object and program file; message texts of
  PLANC-100 F: 164 match (`docs/PLAN.md`, the gate table).
- `mac_unit`: 756 checks (`docs/plan-npl-mac-editor.md`).
- The cost statements in sections 3.2, 4.2 and 6.6 are read from the shape of the loops;
  no timing was measured (see section 16).
