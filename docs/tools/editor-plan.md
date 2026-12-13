# Editor plan: a better syntax tree, the VS Code extension, user documentation, build and debug

Status: a plan, written 2026-10-13. Nothing here is built unless it says so. The facts about what exists today were
read from the source on that day (`src/planc/lsp/server.c`, `src/planc/fe/parse.c`, `vscode/`). The facts about what VS Code
offers are from my knowledge of VS Code and the Language Server Protocol (LSP) and the Debug Adapter Protocol (DAP);
they were not checked against the VS Code documentation in this session. The todos that carry the work are in
`PLAN.md` phase 1 (numbers 16 to 23). The decisions the owner must make are Q17 and Q18 there.

## 1. What exists today

| Part | State |
|---|---|
| Lexer | `src/planc/fe/lexer.c`. Keeps positions. Can keep comment tokens (`keep_comments`) and stop after tokens (`lexer_only`). |
| Parser | `src/planc/fe/parse.c`, recursive descent. Builds an AST (`fe_node`) and the symbol table in one pass. After an error it skips to the end of the statement (`skip_statement`). |
| Public tree | None. `planc_root` is promised in `docs/frontend-design.md` and not built. The linter and the language server work from tokens, diagnostics and the symbol table. |
| Language server | `src/planc/lsp`. Answers `definition`, `documentSymbol`, `hover`, `semanticTokens/full` and open/change/close. Run once from a script, never in an editor. |
| Extension | `vscode/`. A TextMate grammar, `language-configuration.json`, the client, a `planc-0.1.0.vsix`. Never tested in an editor. |

## 2. What VS Code can do and what each feature needs

| Feature | Mechanism | Needs from the front end | Ours |
|---|---|---|---|
| Colours | TextMate grammar | nothing | yes |
| Brackets, comment keys, indent | `language-configuration.json` | nothing | yes |
| Semantic colours | LSP `semanticTokens` | symbol table; a routine told from a type | partly |
| Errors and warnings while typing | LSP diagnostics | the linter | yes |
| Outline, breadcrumbs, go to symbol | `documentSymbol` | declarations with full ranges | yes |
| Hover | `hover` | symbol and type at a position, the declaration text | yes |
| Go to definition | `definition` | symbol table, include files | yes |
| Find references, rename | `references`, `rename`, `prepareRename` | every use of a symbol with its exact range | no |
| Completion | `completion` | the scope at the cursor in a half-typed file | no |
| Signature help | `signatureHelp` | the call being typed and its parameter list | no |
| Folding | `foldingRange` | ranges of blocks, routines, comments | no |
| Selection grow and shrink | `selectionRange` | a tree of nested ranges | no |
| Formatting | `formatting`, `rangeFormatting` | a tree that keeps every token and comment | no |
| Quick fixes | `codeAction` | diagnostics with an edit range | no |
| Inlay hints | `inlayHint` | types of expressions, parameter names | no |
| Document links | `documentLink` | include file names | no |
| Workspace symbols, call hierarchy | LSP | an index of the whole project | no |
| Snippets | JSON file in the extension | nothing | no |
| Tasks (compile, link) | `tasks.json` contribution, problem matcher | the compiler's message format | no |
| Run and debug | DAP adapter | a map from source line to code address | no |
| Testing view | `TestController` API | optional | no |

## 3. A better syntax tree

The aim is one tree that the compiler, the linter and the language server all read, with these properties.

1. **Lossless.** Every token is in the tree, with the comments and blanks before it (leading and trailing trivia). The
   source text can be written back from the tree byte for byte. This is what formatting, rename and quick fixes
   need.
2. **Error tolerant.** A malformed construct becomes an error node that holds the tokens it swallowed, and parsing goes
   on at the next point where a statement or declaration can start. A file that is being typed still has a tree.
3. **Ranges everywhere.** Each node has a start and end offset, so the language server never recomputes positions.
4. **Uses recorded.** Each use of a name points to its declaration, and each declaration has a list of its uses.
   References and rename then need no second pass.
5. **Stable to walk.** A public read-only API (`planc_root`, a node kind, children, range, text) that does not expose
   `fe_node` itself, so the compiler may change its inside.

### Alternatives for how to build it

| Choice | Good | Bad |
|---|---|---|
| A. Grow the present AST: add trivia, ranges, error nodes and the use lists to `fe_node` | One tree. No second parser to keep in step with the first. Message texts stay where they are. | The compiler parser gets more to carry. Recovery has to be added to a parser written for the compiler's rules. |
| B. A second, lossless parser only for the editor, beside the compiler parser | The editor parser can recover freely and never has to match the real compiler's messages. | Two parsers of one language. They drift. Every language rule is built twice. |
| C. tree-sitter grammar for the editor, the hand parser for the compiler | Mature, fast, error tolerant, incremental. Also runs inside VS Code without our server for colours and folding. | A third description of the language. Macros, directives and inline assembly do not fit a grammar well. A JavaScript tool in a C project. |
| D. Replace the hand parser by a generated one (bison, ANTLR) | One grammar. | The real compiler's messages and positions are the oracle. They are hard to get from a generated parser. A large rewrite of what already matches 495 of 536 message texts. |

Recommended: A, with the work split so the compiler's behaviour cannot change. Step one adds trivia, ranges and error
nodes to the tokens and nodes and proves with the existing unit suite and the byte tests that no output of the compiler
changes. Step two adds the recovery that the editor wants, behind an option the compiler does not set (the same way
`max_chained_illegal_characters` already differs between `planc` and the linter). Step three adds the use lists and
the public API. C stays a later option for colours and folding only. This is Q17.

### Tests for the tree

- The tree written back is the source file, for every file under `tests/` and `tests/corpus` (round trip).
- For every probe that has a real compiler message, the tree path and the old path give the same messages.
- A set of broken files (each probe with a message, cut at every statement) must give a tree and no crash; run under the
  sanitizers.
- Ranges: every node's range lies inside its parent's, and the children do not overlap.

## 4. The extension, step by step

Order follows what the tree allows. Each step ends with the feature working in VS Code and described in the user
guide (section 6).

1. Run what exists in VS Code for the first time and fix what fails: start the server, diagnostics, outline, hover,
   definition, colours. Package the `.vsix` and install it on a clean profile.
2. Features that need no new tree: folding from block ranges the parser already has, snippets, tasks, problem matcher,
   document links for include files, a status bar item with the target (ND-500, ND-100, host).
3. Features that need the tree (section 3): find references, rename, completion, signature help, selection range,
   formatting, quick fixes (for example "add the missing ENDROUTINE"), inlay hints.
4. Settings: the target machine, the include folders, the paths of `planc`, `nd500-as`, `nd100-as`, `ndlink`, the
   option for the number of chained errors, which lint rules are on.
5. WebAssembly build of the front end so the extension also works in VS Code for the Web without a native server
   (plan phase 1 todo 14). The native server stays the main path.
6. Tests: the server is tested by unit tests that send LSP messages (the server already has a frame reader); the
   extension by the VS Code extension test runner for the few things that need an editor.

## 5. Compile and debug

### 5.1 Compile

A VS Code task per target. The task runs the driver (`planc`), then `nd500-as` or `nd100-as`, then `ndlink`, and the
problem matcher turns the compiler's message lines into entries in the Problems view. This works today at the command
line; the task file and the matcher are new. The commands run in WSL on Windows (the assemblers live there), so the
task uses `wsl` and path conversion; this has to be tried, not assumed.

### 5.2 Debug

Debug in VS Code means a Debug Adapter (DAP). The adapter has three jobs: start the program, set breakpoints and step
by source line, and show variables. For PLANC it needs the compiler to write a **debug map**: source file and line to
code address, and variable name to frame offset and type. That is new work in every back end. Without a map no
source-level debugging is possible, only instruction-level.

What the three machines have today (read from the project notes, not re-checked in this session):

| Target | Runs on | DAP today |
|---|---|---|
| Host | the PC, as a native program | a normal native debugger (gdb or lldb) works on the generated C if the C keeps `#line` lines pointing at the PLANC source. This is cheap and works now in principle. |
| ND-100 | nd100x | nd100x has a DAP server for assembly or C code run on the bare CPU with no SINTRAN. Under SINTRAN a PLANC program is a SINTRAN program; the monitor calls need SINTRAN. |
| ND-500 | nd500x | `nd500x --monitor` answers the monitor calls (ndmonlib) with no SINTRAN. The DAP server of nd500x is the one to ask about. |

The owner's idea: debug against nd100x or nd500x started with ndlib's monitor-call layer (ndmonlib), the way
`nd500x --monitor` already runs ND-500 domains. That fits: the program runs under the emulator, the emulator's DAP
server gives stepping and breakpoints on addresses, and our adapter turns source lines into addresses with the debug
map. Open points that I have not verified:

- Which DAP requests nd500x and nd100x implement today (breakpoints on address, step, read memory, registers) and
  whether they can be driven by a second adapter in front, or whether VS Code connects to them directly.
- Whether nd100x can run a PLANC `:PROG` with ndmonlib answering the monitor calls instead of SINTRAN. Today nd100x has
  no ndmonlib and no `--monitor` (PLAN.md phase 9). That work is already planned for after PLANC is validated on the
  ND-500 and the host.
- Which monitor calls the chat programs and the test programs use, since ndmonlib does not have all of them (513B,
  XMSG, is missing).

Three levels, in order of cost:

1. **Host debugging** through the generated C and `#line`. Needs the host back end to emit `#line` and keep names. No new
   adapter; the extension adds a launch configuration for gdb or lldb.
2. **ND-500 under `nd500x --monitor`**: debug map from the ND-500 back end, a thin adapter (or a configuration of the
   existing DAP of nd500x) that maps lines to addresses. Variables are read from frame offsets through the map.
3. **ND-100 under nd100x with ndmonlib**: the same, after nd100x has the monitor layer.

Each level is a separate piece of work, and the first is the cheapest. Whether the ND-500 and ND-100 levels use the
emulators' own DAP servers or an adapter of ours is Q18.

### 5.3 What the debug map must hold

Source files (with include files), line to address ranges, routine names with start and end address, per routine the
local variables (name, type, frame offset, size, register or memory), global variables (name, type, address), type
descriptions (records, arrays, sets, enumerations, pointers) so values can be shown. The format is ours to choose; a
plain JSON file beside the object is the simplest, and DWARF is the standard answer if a standard debugger is wanted
later (more work, and the ND machines have no DWARF tools).

## 6. User documentation for the extension

Written for someone who codes PLANC, not for someone who builds the compiler. A folder `docs/plugin/` and the
extension's own README, with one page per task, each with a screenshot or a short recording taken by a person (I do not
take screenshots of the desktop):

1. Install and first project: install the `.vsix`, choose the target, open a `.PLNC` file.
2. Writing code: colours, completion, signature help, snippets, formatting, folding.
3. Reading code: outline, hover, go to definition, find references, rename, include links.
4. Errors: how messages show up, what a quick fix does, which lint rules exist and how to turn one off, how many chained
   errors are shown and why the compiler stops sooner than the editor.
5. Build: the tasks for host, ND-500 and ND-100, the output files, where the assemblers and libraries are found.
6. Run and debug: for each target, how to start, set a breakpoint, step, look at variables, the limits.
7. Settings: every setting with its default and effect.
8. Troubleshooting: the server does not start, WSL not found, wrong path, no output.
9. A feature table that says per target what works (host, ND-500, ND-100), kept in step with the code by a test that
   reads the server's capability list and the table.

## 7. Order of work and gates

| Step | Content | Exit gate |
|---|---|---|
| 1 | Run the existing server and extension in VS Code, fix what fails, package | The `.vsix` installs on a clean profile and shows diagnostics, outline, hover, definition. |
| 2 | Tree step one: trivia, ranges, error nodes, round trip | Round trip holds for every source in the repository; message texts and byte tests unchanged. |
| 3 | Folding, snippets, tasks, problem matcher, links, settings | Each works in the editor; the user guide pages 1, 4, 5 and 7 exist. |
| 4 | Tree steps two and three: editor recovery, use lists, public API | Broken-file set gives trees under the sanitizers; references and rename agree with the symbol table on the corpus. |
| 5 | Completion, signature help, references, rename, formatting, quick fixes, inlay hints | Unit tests send LSP messages for each; guide pages 2 and 3 exist. |
| 6 | Host debug through `#line` | A breakpoint in a PLANC line stops in gdb or lldb, in a test that can run without the editor. |
| 7 | Debug map from the ND-500 back end and the debug path (Q18) | A breakpoint on a source line stops the program under `nd500x --monitor` at the right address. |
| 8 | ND-100 debug path | After nd100x has ndmonlib (PLAN.md phase 9). |
| 9 | WebAssembly build | The extension runs in VS Code for the Web with diagnostics. |

Steps 1 to 5 do not depend on any back end. Steps 7 and 8 depend on the back ends being done well enough that their
object matches the real one, because a map of code that is later moved would be thrown away.
