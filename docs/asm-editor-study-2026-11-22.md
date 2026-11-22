# What asm-editor teaches nd-lang (study of 2026-11-22)

asm-editor (github.com/Specy/asm-editor) is a browser editor for assembly made for learning, with
emulators for RISC-V, MIPS, 68000, x86 and Z80. Two read-only studies of a clone of it were made
for this repository; they are kept here as written. Each point in them says whether it was checked
in the code, stated in that project's docs, or a guess.

Its licence is AGPL-3.0: take ideas from it, not code.

Part 1 is how it is built; part 2 is what it gives the user.


## asm-editor: architecture and technology, and what nd-lang should take from it

Clone read: a local clone of asm-editor (HEAD `6d8e71b6`). Nothing was built, installed or changed.
Paths below are relative to the clone.

**Marking.** `[V]` = I read it in the code or config, with the place given. `[C]` = a claim written in the
repository's own comments or docs, not checked against running code. `[I]` = my inference.

**Big limit on this read:** the five CPU emulators (the "Cores") are git submodules (`.gitmodules`), and in this
clone they are **not checked out** - `packages/mips`, `packages/risc-v`, `packages/m68k`, `packages/x86`,
`packages/z80`, `packages/decompiler`, `packages/examples` are empty folders `[V]`. So everything about the Cores'
insides (WASM sizes, how TeaVM output looks, their APIs beyond what the editor calls) is only from the editor side
and from docs. To check those, run `git submodule update --init` in a copy you own.

---

### 1. The stack

| Part | What | Evidence |
|---|---|---|
| UI framework | SvelteKit 3 with Svelte 5 (runes: `$state`) | `packages/asm-editor/package.json` devDependencies `@sveltejs/kit ^3.1.1`, `svelte ^5.57.3` `[V]`; `$state.raw` in `src/lib/languages/GenericEmulator.svelte.ts:275` `[V]` |
| Output | fully static site (`@sveltejs/adapter-static`) | package.json `[V]`, `packages/asm-editor/vite.config.ts:1-3` `[V]` |
| Editor component | **Monaco** (VS Code's editor), `monaco-editor ^0.57.0` | package.json `[V]`; providers registered in `src/lib/monaco/assemblyLanguageRegistry.ts:68-118` `[V]` |
| Build tool | Vite (through "Vite+", `vp`), pnpm workspace, `mise.toml` pins Node 24, pnpm, JDK 21, Maven, Rust 1.98 + wasm32 target, wasm-pack | root `package.json`, `pnpm-workspace.yaml`, `mise.toml` `[V]` |
| WASM loading in Vite | `vite-plugin-wasm`; Cores excluded from pre-bundling because they `fetch` their `.wasm` beside the module | `packages/asm-editor/vite.config.ts:4,70-74` `[V]` |
| Hosting | Cloudflare Pages, via `wrangler pages deploy ./build/` from GitHub Actions; production `asm-editor.specy.app`, PR previews `<branch>.asm-editor.pages.dev` | `.github/workflows/ci.yml:3-4,189-215` `[V]` |
| Storage | IndexedDB through Dexie | `src/lib/storage/db.ts:1,62-91` `[V]` |
| Tests | Vitest, two projects: `node` and `jsdom` (DOM tests named `*.dom.test.ts`); CI shards the test run in 3 | `packages/asm-editor/vite.config.ts:111-131`, `ci.yml:106` `[V]`; 416 `*.test.ts` files under `src` `[V]` |
| Other | Orama + onnxruntime-web for search in the browser (a small embedding model), spessasynth for sound, fflate for zip project files, zod | package.json `[V]` |

Size: the service worker comment says the build is about 137 MB and Monaco's workers about 9 MB
(`src/service-worker/index.ts`, comments near `SHELL` and `IMMUTABLE_PREFIX`) `[C]`.

### 2. How the assemblers and emulators run in the browser

#### Each CPU is an existing desktop simulator, ported, in its own repository

`docs/local-emulators.md` table `[V]` (as docs), confirmed by `vite.config.ts:57-98` (root) build tasks `[V]`:

| CPU | Origin | Language -> browser | Build |
|---|---|---|---|
| MIPS | MARS (Java) | Java -> JavaScript with **TeaVM**, plus a WASM build | Maven + TeaVM, then tsup |
| RISC-V (32 and 64) | RARS (Java) | same, TeaVM | same |
| M68K | s68k (Rust) | Rust -> WASM with **wasm-pack** | cargo test, wasm-pack, tsc |
| x86-64 | Blink (C) | C -> WASM with **Emscripten**; the `.wasm` is **checked into git**, rebuilt by hand only | tsdown over the checked-in WASM |
| Z80 | trs80 (TypeScript) | plain TS, its own npm workspace of 20 packages | npm ci + vite |
| Ghidra decompiler | C++ | Emscripten, `.wasm` committed | bundle only |

MIPS and RISC-V have **two back ends for the same Core**: JavaScript and WebAssembly (both from TeaVM `[I]` - the
submodule is not here to confirm). The editor switches to WASM before the first program, falls back to JS silently,
and a `localStorage` key `core-backend=javascript` forces JS for comparing them:
`src/lib/languages/Emulator.ts:12-36` `[V]`. Comment there says WASM is "about twice as fast" `[C]`.

Each Core is **loaded lazily**, one dynamic `import()` per language, the first time a project of that language is
opened: `Emulator.ts:43-59` `[V]`.

#### Execution runs on the MAIN thread, in time slices - not in a worker

This was a surprise and matters for us.

- The run loop is in `GenericEmulator`; it asks the Core to run a slice with an instruction budget worked out from a
  measured "instructions per millisecond" per Core, then yields to the browser. `ExecutionSlice.ts:180-183`
  (budget), `:185-224` (`yieldToHost` via a `MessageChannel` post) `[V]`.
- ADR `docs/adr/0007-generic-emulator-run-scheduling.md` sets targets: yields cost under 5 % of throughput, Stop
  answered within 0.1 s `[C]`.
- The RISC-V adapter carries the measured numbers: 4 800 instructions/ms, 4 ms chunks,
  `src/lib/languages/RISC-V/RISC-VEmulator.svelte.ts` near the top (`RISCV_INSTRUCTIONS_PER_MS`,
  `RISCV_CHUNK_TARGET_MS`) `[V]`.
- `ExecutionController.ts:1-80`: a "generation" counter so a Stop makes any in-flight run obsolete, and Pause taken
  at the next slice boundary `[V]`.
- A long synchronous assemble still blocks the page; they wait for one paint first so a spinner shows
  (`afterNextPaint`, `ExecutionSlice.ts` after `yieldToHost`) - comment says RARS holds the page 1-3 s on a large
  example `[C]`.

**Web workers are used for the language service only** (errors, symbols, references while typing): one worker per
Core family, `src/lib/languages/service/workers/{mars,m68k,x86,z80}.worker.ts` `[V]`. Each worker loads the same
Core and assembles the whole project to produce diagnostics. Message protocol: `service/protocol.ts` (71 lines) -
requests `open` / `update` (file changes) / `dispose`, responses `analysis` (diagnostics, symbols, occurrences,
per-file status) / `failure` / `ready`; the host holds requests until `ready` because a message posted before the
listener exists is lost (`protocol.ts:64-70`) `[V]`. Manager: `service/LanguageWorkerManager.ts:58-75` `[V]`.

So the same Core code is loaded twice: once in a worker for checking, once on the page for running `[I]`.

#### Input and output, step and run

- I/O goes through "peripherals" injected by the page into the Emulator: terminal, screen, keyboard, mouse, clock,
  audio. `startEmulator.ts` and ADRs 0001, 0004 `[V]`. Reading input: the Emulator raises an "Interrupt" (= waiting
  for the user), shown in the terminal (`CONTEXT.md`, entry "Interrupt") `[V]`.
- Step / Step over / Step out / Run to cursor / Pause / **Undo** (step backwards) are all defined in `CONTEXT.md`
  with ADRs 0023 and 0079 `[V]`. Step over ends when the call stack is back to its depth (ADR 0079) `[C]`.
- **Undo is a core feature**: each Core records a back-step journal (MARS/RARS "BackStepper"; the RISC-V adapter
  imports `BackStepAction`, `JsBackStep`) `[V]`. Undo also takes back screen, terminal, file and sound changes
  (ADRs 0005, 0015, 0057, 0059) `[C]`.

#### C and C++ are not compiled in the browser

C/C++ source goes to **Compiler Explorer's public API** (`https://godbolt.org/api`):
`src/lib/sourceCompilation/compilerExplorer.ts:40,694` `[V]`. The answer (assembly lines with source line
locations) becomes "Generated assembly" plus a source map, then is assembled by the in-browser Core. For x86 the
GCC output is translated to NASM in the Core package (ADR 0032) `[C]`. Their own C runtime library
(`packages/runtime`, partly musl) is uploaded as system headers with each request
(`compilerExplorer.ts`, `SYSROOT_INCLUDE` and neighbours) `[V]`. So: offline, C does not build `[I]`.

### 3. How several CPUs sit side by side

The shape is **an abstract base class per Emulator, one subclass per CPU, wrapping one Core** - not a data-only
plugin.

- `CONTEXT.md` glossary: "Emulator" = UI-facing object, "Core" = the engine that knows nothing of the UI; one
  Emulator wraps exactly one Core `[V]`.
- Contract: `src/lib/languages/BaseEmulator.svelte.ts:126-469`, about 25 abstract methods `[V]`:
  `_compile(sources)`, `_checkCode`, `_step`, `_runSlice(request)`, `_undo`, `_canUndo`, `_getPc`, `_getSp`,
  `_getFlags`, `_getRegisterValues`, `_setRegisterValue`, `_readMemoryBytes`, `_writeMemoryBytes`,
  `_getInstructionAt`, `_getNextInstruction`, `_getCallStack`, `_getUndoHistory`, `_hasTerminated`,
  `_getTermination`, `_beginPoke`/`_endPoke`, `_runTestcase`, `_getCompiledCode`, `_dispose`.
- Shared logic (scheduling, panels, memory regions, register files): `GenericEmulator.svelte.ts` (3 601 lines)
  `[V]`. MIPS and RISC-V share a further middle class `MarsEmulator` because both come from the same Java code
  (`RISC-VEmulator.svelte.ts` imports it) `[V]`.
- Per-CPU data the base class needs: register names, sizes, register "files" (integer, FP, CSR), hidden registers
  (`RISC-VEmulator.svelte.ts`, constructor) `[V]`. Addresses are `bigint` everywhere `[V]`.
- Per-language folder `src/lib/languages/<CPU>/`: `-grammar.ts` (Monarch colouring), `-language.ts` (Monaco
  providers), `-documentation.ts`, `Emulator.svelte.ts`, registers, tests `[V]`.
- What each CPU can do (screen, sound, file system, compile, decompile) is a **hand-written table**,
  `languageCapabilities.ts` `[V]`.
- Weak point: the Emulator classes are **Svelte reactive classes** (`.svelte.ts`, `$state`), so the "CPU interface"
  is tied to Svelte and cannot be used from a VS Code extension as is `[V]` (file names and runes) / `[I]` (the
  consequence).

### 4. Language support in the editor

- **Colouring**: Monaco Monarch tokenizers per CPU, e.g. `RISC-V/RISC-V-grammar.ts` (based on Monaco's own riscv
  grammar, line 1). Instruction and register names are **read from the Core's exported instruction list**, not typed
  in again (`RISC-V-grammar.ts:4-14`) `[V]`.
- **Hover, completion, signature help, go to definition, references, rename, formatting, folding, quick fixes,
  links**: all registered through one registry `monaco/assemblyLanguageRegistry.ts:68-118` `[V]`.
- **Error markers**: from the worker's `analysis` snapshot (diagnostics with severity error/warning/suggestion and
  an optional "Hint"), bridged in `service/diagnosticBridge.ts` `[V]` (file present); severity rules in
  `CONTEXT.md` "Diagnostic" `[V]`.
- **Where instruction documentation comes from** (ADR 0051, 0052 `[V]`):
  - The **Core exports facts** at run time: for RISC-V `RISCV.getInstructionSet()` gives name, description, operand
    tokens, example, pseudo flag, expansion, RV64-only (`RISC-V/RISC-V-documentation.ts:10-28`) `[V]`.
  - The **editor adds the teaching words** (long names, summaries, operand legends, row order) in one adapter per
    language under `src/lib/documentation/<language>/`, and one shared view draws every language's page and panel
    (ADR 0052) `[C]`.
  - **Generated tables** for links to official manuals, made by scripts and committed, never edited by hand:
    `RISC-V/generated/riscvManual.ts` from `scripts/riscv-docs-generate.mjs` (RISC-V ISA manual + RISC-V Unified
    Database); x86 flags from Intel XED and SDM page lists in `scripts/x86-docs/` `[V]`.
  - Format: TypeScript modules (`Record<string, ...>`), not JSON `[V]`.
- Documentation search: index built at build time, searched in the browser (ADR 0026) `[C]`.

### 5. Projects, sharing, offline, licence

- **Projects** in IndexedDB (Dexie), schema versions 1-3 with a reader that upgrades old rows on read
  (`storage/db.ts:62-91`) `[V]`. A project is "a record" of files, entry file, settings, testcases (ADR 0013, 0054)
  `[C]`; zip import/export (ADR 0019) `[C]`; 64 MiB limit (ADR 0076) `[C]`.
- **Share/embed links** carry the source in the URL, compressed with lz-string
  (`src/lib/content/embedUrl.ts:1,49-53`) `[V]`. An `/embed` route for putting the editor in an iframe
  (`src/routes/embed/`) `[V]`.
- **Offline**: a hand-written service worker caches only what was used (the build is too big to precache)
  (`src/service-worker/index.ts`) `[V]`. C/C++ needs the network (godbolt) `[I]`.
- **Testcases / exams**: programs checked against expected registers/memory/output, seeded random source
  (ADR 0037, `lib/testcases.ts`, `lib/exam.ts`) `[V]` (files) .
- **Licence: AGPL-3.0** for the whole repository (`LICENSE`, `package.json` "license") `[V]`. `packages/runtime`
  adds a linking exception for programs only (`packages/runtime/LICENSE-EXCEPTION.md`) `[V]`. The Cores have their
  own licences in their own repos; MARS and RARS upstream are MIT `[I - not checked, submodules absent]`.

  **What this means for reuse `[I]`:** copying any editor code into nd-lang's extension or web page makes that work
  AGPL; for a web page, AGPL section 13 means offering the full source to every user of the site. nd-lang should
  **take ideas, not code**. Monaco (MIT), Dexie (Apache-2.0), lz-string (MIT), TeaVM, wasm-pack, Emscripten are
  separate projects and can be used directly.

### 6. What nd-lang should decide EARLY (cheap now, costly later)

Each item is a recommendation `[I]`, tied to what asm-editor shows.

1. **One CPU/debug interface with no UI framework in it.** asm-editor's contract (section 3) is good in content but
   welded to Svelte. nd-lang already has DAP in nd100x/nd500x. Make the **DAP-shaped calls the one interface**:
   `load`, `step`, `run(slice budget)`, `pause`, `readMemory`, `registers`, `stackTrace`, `setBreakpoints`. In VS
   Code it goes over a socket to the emulator; on a web page the same messages go to a Web Worker running nd100x /
   nd500x as WASM. Then the extension and the page share one client. Add Step back only if the emulators can do it -
   asm-editor shows Undo only works because the Cores record it themselves.
2. **Run the emulator in a Worker, not on the page thread.** asm-editor ran on the main thread and then needed
   measured per-Core speed constants, chunk sizes, a MessageChannel yield trick and paint waits (section 2). For a
   C emulator built to WASM, a Worker with a shared "stop" flag is simpler. Input (terminal keys) goes in by message.
3. **Build the compilers for WASI now, as command-line programs** (stdin/stdout/files, exit code). `planc`, `npl`,
   `mac`, `ndlink`, `nd100-as`/`nd500-as` already work that way. Keep them free of `fork`/`exec`, absolute paths and
   threads; keep the driver able to run every step in one process. Then the same `.wasm` runs in the extension (Node
   has WASI) and the page. Add a CI job that builds them with wasi-sdk early so nothing non-portable creeps in.
   asm-editor's choice (godbolt for C) is the thing to avoid: nd-lang owns its compilers, so it can be fully offline.
4. **Make `--lsp` the only language brain, also on the web.** asm-editor writes Monaco providers by hand per
   language plus a worker protocol. nd-lang's `npl --lsp` / `planc --lsp` already answer hover/definition/completion.
   Built to WASM and run in a Worker, they can feed Monaco through an LSP client (monaco-languageclient exists, MIT,
   `[I - not checked]`). One implementation for both front ends.
5. **One instruction-data file per CPU, as JSON, shared by hover, the web page and the assembler's tests.**
   nd-lang has `vscode-npl/data/asm/nd100-hover.json`, `nd500-hover.json`, made by `scripts/gen-asm.js`. Take two
   ideas from asm-editor ADR 0052: (a) facts the tool must agree with (mnemonic, operand kinds, opcode, flags) come
   **from the assembler's own tables**, generated, never typed twice; (b) teaching text from the manuals is a
   separate layer, with its source section. Also generate the colouring word lists from the same file, as asm-editor
   does from `getInstructionSet()`.
6. **Per-target folder layout and a capabilities table** like `src/lib/languages/<CPU>/` and
   `languageCapabilities.ts`: ND-100 and ND-500 differ (word size, addressing, what the emulator supports), and
   writing that as data early stops `if (nd500)` spreading through the UI.
7. **Write down terms in one glossary** (`CONTEXT.md` style: Emulator vs Core, Step vs Step over, Interrupt vs IRQ,
   "Avoid:" words). Cheap, and it keeps the extension and a web page using the same words.
8. **Project format = a plain record of files + entry + settings, with a version number from day one** (asm-editor
   has three Dexie versions and upgrade code). Sharing small programs by an lz-compressed URL is cheap and works
   with a static site.
9. **Static hosting**: everything can be a static site (GitHub Pages fits the org rule) if compilers and emulators
   are WASM. Watch size: asm-editor is about 137 MB `[C]`; lazy-load each toolchain per language as they do.

### 7. What NOT to copy

- **The code**, because of AGPL (section 5).
- **Execution on the main thread** with tuned slice constants (section 2, item 2 above).
- **Calling a public compile service** (godbolt) - makes the page depend on someone else's server and the network.
- **Two builds of one Core** (TeaVM JS and WASM) - only made sense for Java origins; nd100x/nd500x are C, one WASM.
- **Checked-in `.wasm` built by hand** (x86, decompiler) - nd-lang's own rule is that outputs come from builds; build
  the WASM in CI.
- **A UI-framework-bound emulator interface** (`.svelte.ts` classes with `$state`).
- **The scale**: 80 ADRs, a 3 600-line base class, search with an ML model, audio chips. Their goal is a teaching
  product for many CPUs; nd-lang's first web page needs edit, compile, see assembly, run, step.

### 8. Not checked

- The Cores' own code, sizes and licences (submodules not checked out).
- Whether the WASM builds of MIPS/RISC-V come from TeaVM's WASM back end or something else.
- Whether monaco-languageclient fits Monaco 0.57.
- Nothing was run; no claim here about speed is measured by me.

## asm-editor (Specy): what the user gets, and what nd-lang could take

Source read: the clone at a local clone of asm-editor (HEAD `6d8e71b6`). Read only; nothing built
or installed. Paths below are relative to that clone; `pkg/` means `packages/asm-editor/`.

Marks used: **[code]** = seen in the source, **[doc]** = stated in README/ADR/design notes only,
**[pic]** = seen in a screenshot in the repo, **[guess]** = my inference, not checked.

### 1. What it is

A browser IDE (SvelteKit + Monaco, the VS Code editor) for M68K, MIPS, RISC-V, x86 and Z80. Each CPU
is an existing simulator compiled to run in the browser: RARS and MARS (Java -> JS via TeaVM), s68k
(Rust -> wasm), x86 (C -> wasm), a Z80 machine (`README.md`). C/C++ is compiled to assembly by the
public Compiler Explorer (godbolt) service, so C needs the internet [doc] (`docs/content-playgrounds.md`).
Everything else works offline; projects live in browser storage (IndexedDB, `pkg/src/lib/storage/db.ts`) [code].
There is a published paper on it as a teaching tool (`README.md`, EDUCON 2026).

### 2. Features the user sees

| Feature | What it does | Evidence |
|---|---|---|
| Editor | Monaco with completion that offers the valid addressing modes per operand, hover docs with description and example | `README.md`; `pkg/src/lib/monaco/assemblyInsights.ts` [code] |
| Run / Step / Pause / Stop | Normal controls; run is sliced so the page stays live | `pkg/src/components/specific/workbench/ExecutionControls.svelte`; `docs/adr/0007-generic-emulator-run-scheduling.md` [code] |
| Step over / Step out | Ends when the call stack is back to a depth, not "PC at return address" (they say that test fails on leaf routines and odd returns) | `docs/adr/0079-a-step-over-and-a-step-out-end-at-a-call-stack-depth.md` [doc] |
| **Undo (step back)** | Takes back one instruction at a time, up to 200 000 by default; "Undo to here" on a History row | `UNDO_HISTORY_SIZE = 200_000` in `pkg/src/lib/projectSettings.ts:70`; `pkg/src/lib/languages/GenericEmulator.svelte.ts:1166-1215` [code] |
| History panel | Last 20 steps: PC, flags, and in words what each wrote ("Wrote Word to $100E", "Wrote Word to D3") | `VISIBLE_HISTORY_STEPS = 20` (`GenericEmulator.svelte.ts:132`); `user-tools/MutationStep.svelte` [code]; `static/images/ASM-Tools.webp` [pic] |
| Breakpoints | Gutter dots on asm lines, and on C source lines (mapped to asm) | `pkg/src/lib/sourceCompilation/sourceBreakpoints.ts` [code]; blog image `version-12/source-breakpoint.webp` [file name only] |
| Registers | Grouped in files (general, FPU, CSR), size switch B/W/L, hex / float formats, changed value highlighted with the old value in a tooltip | `project/cpu/RegisterFilesPanel.svelte`, `user-tools/ValueDiffer.svelte`, `CONTEXT.md` "Register file", "Format" [code]; ASM-Tools.webp [pic] |
| Flags | Row of 0/1, change highlighted | `project/cpu/StatusCodesRenderer.svelte` [code] |
| Memory view | 16 bytes a row, hex <-> character toggle, selection shown as signed/unsigned, "follow pointer", edit a byte in place ("Poke", recorded in the History and undoable), named regions and data labels | `project/memory/MemoryRenderer.svelte:443,474,518-556` [code] |
| Stack view | Rows of 4 bytes following SP, colour per call frame | `project/memory/StackPointerView.svelte`; `README.md` [doc] |
| Call stack | Built while running, includes exception/IRQ frames | `user-tools/CallStack.svelte`; `CONTEXT.md` "Exception", "IRQ" [code] |
| Console / IO | Terminal with input, plus screen (640x480), keyboard, mouse, sound, a file system - and **all of these are undone too** | `docs/adr/0005`, `0015`, `0057`, `0059` [doc] |
| Speed control | **None.** Runs as fast as the host; programs get "program time" (sleep/time calls). A GUI speed limiter is named as possible later | `docs/adr/0010-program-time-without-clock-pacing.md` [doc]; grep for "speed" in the UI found nothing [code] |
| Errors | Diagnostics as error / warning / suggestion squiggles and a Problems list; a **Hint** with a fix is shown right after the message; runtime errors separate | `CONTEXT.md` "Diagnostic", "Hint"; `user-tools/ProblemsList.svelte` [code] |
| Testcases | Per project: starting registers/memory, input, expected registers/memory/output; pass/fail list | `pkg/src/lib/testcases.ts:204-233`; `project/testcases/` [code] |
| C/C++ beside asm | C on the left, generated asm on the right, coloured bands and connector lines join a C line to its asm lines; the executing line is marked on both sides | `workbench/SourceMapConnections.svelte:13-40`, `lib/sourceCompilation/mappingSelection.ts` [code]; `blog/version-12/source-and-assembly.webp` [pic] |
| Disassemble / decompile / hex | Load an executable, see a listing, pseudocode from a Ghidra-based decompiler package, a hex editor, symbols and notes | `lib/listing/`, `lib/pseudocode/`, `workbench/hex/HexEditor.svelte`; ADR 0048, 0049 [code] |
| Documentation | Built-in page per instruction (flags affected, operand forms, runnable example), searchable from the editor | `components/documentation/instruction/*` [code]; ADR 0052 |
| Courses | General "assembly basics" course and one per CPU, mirroring it; each lesson lists the instructions it uses, linked to their doc page | `pkg/src/content/*`, `components/content/LectureInstructions.svelte`; ADR 0012 [code] |
| Examples | ~30 per CPU (hello world -> snake, flappy bird), open in the editor | `pkg/src/content/risc-v/examples/` [code] |
| Sharing | Link with the compressed program in the URL, options build / build-and-run on open; zip project export | `lib/shareStart.ts`, `lib/projectArchive.ts`, ADR 0019 [code] |
| Embed | The editor can be embedded in other sites with given code | `pkg/src/routes/embed` [code] |
| Exams | Teacher builds an exam: open question, multiple choice, assembly coding, C coding sections | `pkg/src/lib/exam.ts:14-98` [code] |
| AI chat | Coding agent sidebar with tools to read the project and run it | `components/shared/agent/` [code]; how it is backed not checked |
| Themes | Theme per language and customisable colours | `lib/Config.ts:135`, `ThemeProvider.svelte` [code] |
| Mobile | Separate one-column layout for tablet and phone | `workbench/WorkbenchCompact.svelte:1-12` [code] |

### 3. How source lines and addresses are linked

- **Every recorded step carries its own `pc`, `line` and `file`** (`ExecutionStep`,
  `pkg/src/lib/languages/commonLanguageFeatures.svelte.ts:237-265`) [code]. The simulators (RARS, MARS,
  s68k) give the source line per instruction; the editor highlights that line
  (`project/Editor.svelte:1097`, `lib/monaco/currentLineReveal.ts`) [code].
- If the code was changed at run time (self-modifying code, a Poke into code), the step also carries
  a `disassembly` of what really ran, so the line shown is not trusted blindly (same file, :259-265) [code].
- **C -> asm**: Compiler Explorer returns, per asm line, the C line it came from. They keep that map
  with the compiled record (ADR 0028), colour it (`sourceColoring.ts`) and draw connectors between
  the two editors; clicking a connector selects the C line and all its asm sections [code]. This is
  the same idea as our source <-> assembly highlight, plus connector lines and colour bands.

### 4. How step back (Undo) works - relevant to our emulators

**It is a log of changes, not snapshots.** [code]

- Each executed instruction records a list of `MutationOperation`s: `WriteRegister {register, old, new, size}`,
  `WriteMemory {address, old, new, size}`, `WriteMemoryBytes {address, old[], new[]}`, `PopCallStack`, ...
  plus the old and new flag word (`commonLanguageFeatures.svelte.ts:237-375`).
- Undo writes the `old` values back, newest first. For RARS/MARS they use the simulators' own
  "back stepper" and convert its entries into the same shape (`lib/languages/mars/marsUndo.ts`).
- The **same list is what the History panel prints** ("Wrote Word to D3"), so the step-back data
  and the explanation for the learner are one structure.
- Devices keep their own journals lined up to the instruction that caused them: screen (whole image
  only on clear/resize, with its own MB budget), files, terminal, sound
  (`docs/adr/0005`, `0015`, `0057`, `0059`, `0063`). Undo depth is the smallest of all of them, so
  CPU and devices never get out of step (ADR 0005, "History budget") [doc].
- A "Step over" that ran through library code is grouped into one History row that Undo takes back
  as a whole (`GenericEmulator.svelte.ts:148-160`) [code].
- Edits made by the user while paused (Poke) are history entries too (`kind: 'poke'`), so they are undoable.

For nd100x / nd500x this would mean: record old value on every register/memory write inside the CPU
step (a ring buffer, fixed size), expose "step back" over DAP (`stepBack` / `reverseContinue` exist in
DAP and VS Code shows the buttons when the adapter sets `supportsStepBack`) [doc - DAP spec, not this repo].
Device side effects (terminal output, disc) are the hard part; they solved it with a journal per device.

### 5. What makes it good for learning

- **Runnable code inside the lessons.** A fenced block ` ```riscv|playground|memory ` in the lesson
  Markdown becomes a small live editor with the memory panel; `|exercise` gives an empty program with
  `testcase` JSON blocks after it that check the answer (`content/risc-v/examples/bit-tricks/index.md:94-119`) [code].
  Counts in the content: 92 exercise blocks, 96 solution blocks [code, grep count].
- **Every lesson is built and run by a test** (`src/lib/content/contentSuite.ts`, per
  `docs/content-playgrounds.md`) so lesson code cannot silently rot [doc].
- Lessons end with "Instructions in this lesson", each a link to its doc page [code].
- Each change is shown with its old value; the History says in words what an instruction did; the
  stack is coloured by frame. That is the "visualisation" - there are no animated diagrams of the CPU [code/pic].
- Diagnostics come with a Hint that says how to fix it [code].
- Exams and testcases let a teacher check work [code].

### 6. What it does that our VS Code views do not (from `vscode-npl/README.md`)

Our extension already has: assembly beside the source, source <-> assembly line highlight, run on
the emulators, DAP debugging with breakpoints and stepping. Missing compared with asm-editor:

1. Step back / History of what each instruction wrote.
2. Changed registers/memory marked, with the old value shown.
3. Connector lines and colour bands between a source line and its block of assembly (we mark lines only) [guess - from our README section "The source line and its assembly"; I did not run the extension].
4. Hover documentation per ND instruction with flags/skip behaviour and an example.
5. Exercises with testcases that say pass/fail.
6. A stack view coloured by frame.

### 7. Ranked ideas for nd-lang

| # | Idea | Where | Cost / benefit (one line) |
|---|---|---|---|
| 1 | Hover doc per MAC / ND-500 instruction (what it does, registers and skip it touches, example) | extension now, web later | Low cost (a JSON table + hover provider), high value for anyone reading MAC output |
| 2 | Changed-value marking in the Variables view (old value in the tooltip) | extension (DAP adapter in nd100x/nd500x) | Low-medium: adapter keeps last values; VS Code already shows the view |
| 3 | Lessons with runnable, test-checked blocks built from `tests/tutorial` | web page, also a "run this" CodeLens in the extension | Medium; tutorials already exist and are tested, so mainly a renderer |
| 4 | Step back via a change log in the emulators (old value per write, fixed-size ring) + DAP `stepBack` | nd100x/nd500x + extension | Medium-high in C; big learning value; terminal/disc effects need their own journals or Undo must stop at them (say so, do not fake it) |
| 5 | History panel: last N instructions in words ("wrote 001234 to A") | extension webview, web page | Cheap once #4 exists - same data |
| 6 | Exercises: starting registers/memory + expected result, pass/fail | web page, also as unit-test style files for the extension | Medium; good for teaching, needs the oracle-free host run or emulator |
| 7 | Connector lines / colour bands source <-> assembly | web page (easy in Monaco), extension (only decorations, no lines between editors) | Low on the web, low value gain in VS Code over what we have |
| 8 | Share link with the program compressed in the URL | web page | Low, nice for a web page; nothing to do in VS Code |
| 9 | Coloured stack-frame view | extension webview / web page | Medium; needs a reliable frame model per target (they found every core's call stack needed fixing first, ADR 0079) |

**Skip:** the AI chat sidebar, exams, the Ghidra decompiler, sound/screen/mouse devices, multi-CPU
support, Compiler Explorer dependency (we have our own compilers; a web page could run our C compilers
compiled to wasm instead - not checked whether that is feasible). Also skip "no speed control": our
emulators should keep real pacing options where the real machine matters.

**For a future web page, the shape to copy** [guess, from the structure seen]: compiler in wasm
(our C code builds with emscripten - not tried), emulator core in wasm, Monaco for the editors, a
generic "emulator" wrapper with one step/undo/history interface over all targets (their
`GenericEmulator.svelte.ts` over five cores) - for us ND-100 and ND-500 behind one interface.
