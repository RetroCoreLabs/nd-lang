# TODO: PCC-ND500 Development Roadmap

**Goal**: Compile BSD 2.11 source code to run on ND-100 minicomputer systems

**Status**: Compiler builds and generates basic assembly. Major architectural challenges remain.

**Last Updated**: 2025-10-09

---

## Table of Contents

1. [Current Status](#current-status)
2. [Critical Path Tasks](#critical-path-tasks)
2a. [Legacy Format Support: NRF / DESC (nd500-dis, nd500-dump)](#legacy-format-support-nrf--desc-nd500-dis-nd500-dump)
3. [Phase 1: Core Functionality](#phase-1-core-functionality)
4. [Phase 2: Advanced Features](#phase-2-advanced-features)
5. [Phase 3: BSD 2.11 Compatibility](#phase-3-bsd-211-compatibility)
6. [Phase 4: Testing & Validation](#phase-4-testing--validation)
7. [Phase 5: Documentation & Release](#phase-5-documentation--release)
8. [Testing Strategy](#testing-strategy)
9. [Known Issues](#known-issues)

---

## Current Status

### ✅ Working
- [x] Compiler builds with modern GCC/Clang
- [x] Basic C syntax parsing (K&R C)
- [x] Type checking and symbol tables
- [x] AST construction and optimization
- [x] Intermediate code generation
- [x] Template matching system
- [x] Basic code generation for ND-500/ND-100
- [x] Register allocation framework
- [x] Debug flags for both passes

### 🚧 In Progress
- [ ] Byte pointer implementation (17-bit: 16-bit word + 1-bit byte offset)
- [ ] Stack frame layout finalization
- [ ] Calling convention edge cases
- [ ] Instruction template expansion

### ❌ Not Yet Implemented
- [ ] Linker (ld) for multi-file programs
- [ ] Full byte pointer arithmetic normalization
- [ ] Complex expression register spilling
- [ ] Structure/union member byte access
- [ ] Floating point support (if needed)
- [ ] Library support (libc)
- [ ] Comprehensive test suite

---

## Critical Path Tasks

These are the **must-have** tasks blocking BSD 2.11 compilation:

### 🔴 **CP-1: Complete Byte Pointer Implementation**
**Priority**: CRITICAL
**Blocker**: Required for all string operations, I/O, system calls

**Subtasks**:
- [ ] **CP-1.1**: Implement byte pointer representation in `local2.c`
  - [ ] Two-register pair (T=word address, X=byte offset in bit 15)
  - [ ] Allocate/free register pairs atomically
  - [ ] Track paired registers in `allo.c`

- [ ] **CP-1.2**: Add byte pointer arithmetic templates to `table.c`
  - [ ] PLUS with TCHAR pointer: `char *p; p += n;`
  - [ ] MINUS with TCHAR pointer: `char *p; p -= n;`
  - [ ] Pointer difference: `char *p, *q; int n = p - q;`
  - [ ] Pre/post increment: `*p++`, `*++p`, `*p--`, `*--p`

- [ ] **CP-1.3**: Implement normalization in `local2.c:zzzcode()`
  - [ ] Normalize after arithmetic (byte offset 2+ → word offset + byte offset)
  - [ ] Handle overflow/underflow
  - [ ] ZZZ codes: `ZN` (normalize), `ZW` (word part), `ZB` (byte part)

- [ ] **CP-1.4**: Test byte pointer operations
  - [ ] Write test cases: `test_char_ptr.c`
  - [ ] String copy: `strcpy()`, `strlen()`
  - [ ] Array access: `char s[10]; s[5] = 'a';`

**Files to modify**:
- `src/local2.c` - zzzcode(), byte pointer helpers
- `src/table.c` - PLUS/MINUS/INCR/DECR templates for TCHAR
- `src/allo.c` - Register pair allocation
- `src/macdefs.h` - Byte pointer constants

**Success Criteria**:
```c
// This should compile and work correctly:
char buf[100];
char *p = buf;
*p++ = 'H';
*p++ = 'i';
*p = '\0';
```

---

### 🔴 **CP-2: Finalize Calling Convention**
**Priority**: CRITICAL
**Blocker**: Required for function calls, system calls, library functions

**Subtasks**:
- [ ] **CP-2.1**: Define parameter passing convention
  - [ ] Decide: Stack-only vs register+stack
  - [ ] Document in `docs/CALLING_CONVENTION.md`
  - [ ] Implement in `code.c:bfcode()` (Pass 1)
  - [ ] Implement in `local2.c` (Pass 2 prologue)

- [ ] **CP-2.2**: Define return value convention
  - [ ] Small values (≤32 bits): Return in A register
  - [ ] Large values (structs): Return via hidden pointer parameter?
  - [ ] Implement in `code.c:efcode()` and `local2.c`

- [ ] **CP-2.3**: Caller/callee saved registers
  - [ ] Document which registers caller must save (A, D, T?)
  - [ ] Document which registers callee must save (B, X, L?)
  - [ ] Generate save/restore code in prologue/epilogue

- [ ] **CP-2.4**: Stack frame structure
  - [ ] Finalize layout (params, return addr, saved regs, locals)
  - [ ] Implement frame setup in `local2.c:prolog()`
  - [ ] Implement frame teardown in `local2.c:epilog()`

- [ ] **CP-2.5**: Test calling convention
  - [ ] Simple calls: `int add(int a, int b)`
  - [ ] Many parameters: `int sum(int a, int b, int c, int d, int e)`
  - [ ] Nested calls: `foo(bar(baz()))`
  - [ ] Recursive calls: `factorial(n)`

**Files to modify**:
- `src/code.c` - bfcode(), efcode()
- `src/local2.c` - prolog(), epilog()
- `src/pftn.c` - Parameter offset calculation
- `docs/CALLING_CONVENTION.md` - NEW: Document convention

**Success Criteria**:
```c
// This should compile and work:
int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    return factorial(5);  // Should return 120
}
```

---

### 🔴 **CP-3: Implement Linker**
**Priority**: CRITICAL
**Blocker**: Required for multi-file programs, libraries, BSD 2.11

**Subtasks**:
- [ ] **CP-3.1**: Design object file format
  - [ ] Study BSD 2.11 a.out format
  - [ ] Adapt for ND-100 or create custom format
  - [ ] Define relocation entries
  - [ ] Define symbol table format

- [ ] **CP-3.2**: Modify assembler to output object files
  - [ ] Work with `../norsk_data/nd100-as/` assembler
  - [ ] Add relocation record generation
  - [ ] Add external symbol tracking
  - [ ] Generate `.o` files instead of executable `.s`

- [ ] **CP-3.3**: Implement linker (`ld`)
  - [ ] Read multiple `.o` files
  - [ ] Resolve external symbols
  - [ ] Perform relocations
  - [ ] Combine text/data/bss sections
  - [ ] Generate executable

- [ ] **CP-3.4**: Library support
  - [ ] Create standard library archive format (`.a`)
  - [ ] Implement selective linking (only needed functions)
  - [ ] Link with `libc.a`

- [ ] **CP-3.5**: Test linker
  - [ ] Two-file program: `main.c` + `utils.c`
  - [ ] Library linking: link with `printf()` from libc
  - [ ] Complex multi-file: 10+ source files

**Files to create**:
- `src/ld.c` - NEW: Linker implementation
- `src/objfile.h` - NEW: Object file format definitions
- `src/reloc.c` - NEW: Relocation logic
- `src/symtab_ld.c` - NEW: Linker symbol table

**Success Criteria**:
```bash
# This should work:
./cc -c main.c -o main.o
./cc -c utils.c -o utils.o
./ld main.o utils.o -o program
./emulator program  # Runs successfully
```

---

## Legacy Format Support: NRF / DESC (nd500-dis, nd500-dump)

**Goal**: extend the existing toolchain to understand two vintage ND-500(0) formats it
currently cannot read at all - `:NRF` (relocatable object code) and `DESCRIPTION-FILE:DESC`
(the old domain format's per-user index) - so real vintage files (compiler output,
installer floppies) can be inspected the same way `.o`/`.dom`/`.pseg` already are.

**Format specs now exist** (2026-08-10) in NDInsight, both prose and machine-readable JSON:
- `<drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\NRF-FILE-FORMAT.md` + `nrf-format.json`
- `<drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\DESCRIPTION-FILE-FORMAT.md` + `desc-format.json`
- `<drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\DOM-FILE-FORMAT.md` + `dom-format.json`
  (DOM was already supported by this toolchain - `src/include/nd500/dom.h` was in fact the
  primary source used to write that doc; listed here since the JSON companion is new)

### Architecture decision: extend the EXISTING lib-per-format pattern, no new binary

This repo already has a clean, consistent convention for exactly this: `src/lib/aout/`
(`aout_utils.h/.c` -> `libaout.a`) and `src/lib/dom/` (`dom_utils.h/.c` -> `libdom.a`),
each consumed by both `nd500-dis` and `nd500-dump`. NRF and DESC should follow the same
shape:

- **`src/lib/nrf/nrf_utils.h/.c`** -> `libnrf.a`. Walks NRF control groups (BEG/END/LIB/
  DEF/REF/LDI/PMO/DMO/.../EOF per `nrf-format.json`), giving two capabilities:
  1. A **symbol/structure walk** (module names, LIB/DEF/REF symbol table, MSG banners) -
     this is what `nd500-dump` needs.
  2. A **linear code/data reconstruction** (apply LDI/REF/PMO/DMO/AJS in order to rebuild
     what NLL would have written to `:PSEG`/`:DSEG`) - this is what `nd500-dis` needs
     before it can disassemble NRF-embedded code at all. Blindly disassembling raw NRF
     bytes (tried by hand this session against `nd-500-apf-lib-e.nrf`) decodes header/name
     text as garbage instructions - the walk has to happen first.
- **`src/lib/desc/desc_utils.h/.c`** -> `libdesc.a`. Parses Process/Domain/Segment/Symbol
  entries per `desc-format.json`. NOTE: several Segment Entry field offsets (PLB/PSIZE/
  DLB/DSIZE onward) are marked `unverified` in that JSON - see "Verify DESC field offsets"
  below before trusting this library's segment-size/address output.

### Tool-decision: which tool gets which capability (the "nd500-dump vs nd500-dis vs new
tool" question)

Decided by matching each format's content to each tool's existing mission - no new binary
needed:

- **`nd500-dump`** gets NRF and DESC support. Its mission is already "nm/readelf for
  a.out" (headers, symbol table, relocations) - NRF's module/symbol structure and DESC's
  process/domain/segment/symbol entries are the same *kind* of thing, just different
  formats. Add `-N` (NRF mode) and a DESC mode (flag TBD, e.g. `-D` or auto-detect by
  filename/magic) that print human-readable listings: module names, defined/referenced
  symbols with their CW flags (NRF), and domain/segment trees with names, sizes, and
  which fields are unverified (DESC) - `nd500-dump` should surface the `verified: false`
  markers from `desc-format.json` in its own output, not silently present guessed offsets
  as fact.
- **`nd500-dis`** gets NRF support for the actual CODE bytes: use `libnrf`'s linear
  reconstruction to turn an NRF file's LDI/immediate-load payload into a flat buffer,
  then run the EXISTING PSEG-format disassembly path against that buffer. No new
  disassembly logic needed - only the NRF-to-linear-buffer step is new.
- DESC has no disassembly angle (it's pure metadata) - `nd500-dis` does not need DESC
  support.

### Tasks

- [x] `src/lib/nrf/nrf_utils.{h,c}` - control-group walker, symbol table builder, linear
      buffer reconstruction. Control-number table transcribed into `src/include/nd500/nrf.h`
      directly from `nrf-format.json` (2026-08-11). Builds clean (`-Wall -Wextra`, no
      warnings) as `libnrf.a`; `src/lib/nrf/nrf_test.c` is a standalone sanity-check demo
      run against the real `nd-500-apf-lib-e.nrf` (18173 bytes) - correctly extracts all
      53 modules and real symbol names (VADDXXX, VSUBXXX, VMULXXX, VSQRTXX, RFFTXXX,
      CFFTXXX, ...), matching the .md's byte-level ground-truth trace exactly for the
      first ~50 bytes. Caveats on the reconstructor (`nrf_reconstruct()`), documented in
      `nrf_utils.h`'s file header comment:
        - No symbol resolution: REF/DRF/LRF reserve space (BP advances correctly) but the
          reserved bytes are left zero, not patched with a resolved value.
        - MIS ADD/SUB/MUL/DIV (symbol arithmetic) are recognized and skipped, not applied.
        - A REP wrapping a whole compound group (MIS CGR0..CGR1) is not expanded - only
          REP wrapping a single simple group is. Inner groups of an unrepeated compound
          group are still walked/applied once.
        - LBB/LMB (fast-load vector) entries are recognized and skipped (belong to a later
          loader pass, not PSEG/DSEG content).
        - ADI (add-into-existing-bytes) and APA/ADA (store PP/DP+offset into ADL bytes) are
          approximated (ADI writes the raw value instead of adding into existing content;
          APA/ADA are flagged unhandled and only advance BP) - both counted in
          `nrf_reconstructed_t.unhandled_count` so callers can see how much of a given file
          was approximated. Against `nd-500-apf-lib-e.nrf`: 384 groups flagged unhandled
          (mostly REF/DRF-under-FMO-mode and ADI), reconstructed PSEG=2106 bytes,
          DSEG=1115012 bytes (the large DSEG reflects real DMO/SLA target addresses in the
          file, not a bug - this library does not rebase to a zero page).
- [x] `src/lib/desc/desc_utils.{h,c}` - Process/Domain/Segment entry reader (Symbol Entry
      layout has zero verified fields beyond ELINK/SL, so no reader was added for it - see
      below). Deliberately exposes ONLY the fields confirmed byte-exact against the real
      sample (`seglink`+`dname` for Domain Entry, `seglink`+`sname` for Segment Entry) -
      every other documented field (childDomains/mother/.../dbitmap, segtype/PLB/PSIZE/
      DLB/DSIZE/the cross-domain-ref array) is left OUT of the structs entirely rather than
      exposed with a guessed offset, since `desc-format.json` marks them all
      `verified: false` and a prior static byte-scan already failed to pin down PLB/PSIZE/
      DLB/DSIZE (see "Verify DESC field offsets" below - still open). Builds clean as
      `libdesc.a`; `src/lib/desc/desc_test.c` parses the real
      `description-file.desc` (22528 bytes) and asserts both domain names
      (`SCRATCH-DOMAIN`, `LINKAGE-LOAD-H02`) and both segment SNAMEs
      (`(210319H02:FLOPPY-USER)SCRATCH-SEG-01`, `(210319H02:FLOPPY-USER)LINKAGE-LOAD-H02`)
      come out correct - PASS, 0 failures.
      **Spec finding surfaced this pass, not yet fixed in NDInsight**: Domain Entry's
      `dname` field uses the SAME undocumented `0x27` (apostrophe) terminator-then-zero-pad
      convention already known for Segment Entry's `sname` - real bytes for the
      `SCRATCH-DOMAIN` entry are `... 44 4f 4d 41 49 4e 27 00` ("DOMAIN" + 0x27 + one zero
      pad byte). This was missed before because the only previously-checked `dname`
      example (`LINKAGE-LOAD-H02`) is exactly 16 characters, leaving no room for a
      terminator to appear. `desc-format.json`/`DESCRIPTION-FILE-FORMAT.md` should be
      updated to note this (currently they only document the terminator for `sname`).
      `libdesc` itself already handles it correctly (`desc_domain_entry_t.dname_terminated`).
- [x] Real `assert()`-based regression tests for both libraries (2026-08-11), replacing the
      earlier print-and-eyeball demos: `src/lib/nrf/nrf_test.c` asserts the exact
      control-byte decode of the first 4 groups against `NRF-FILE-FORMAT.md`'s Validation
      trace (MSG NL=0 SL=17 "ND-500-APF-LIB-E$", BEG NL=2 priority=0/language=0, LIB
      SL=7 "VADDXXX", DEF SL=10 "#(+PROG0+)" hidden), asserts module count == 53 and that
      VADDXXX/VSUBXXX/VMULXXX are found as DEF symbols, and asserts the reconstructor runs
      to completion with a non-empty PSEG. `src/lib/desc/desc_test.c` asserts the 56/192
      byte entry-size spacing between the two real domain/segment entries, the exact two
      domain names + seglinks + the `dname_terminated` finding, and the exact two segment
      SNAMEs + seglinks. Both run via `make test` in their respective directories and exit
      non-zero on any assertion failure (verified by actually running them - see report).
- [x] `nd500-dump`: add NRF mode (`-N` flag, also auto-detected from a `.nrf` extension).
      Prints the FULL per-group decode from `nrf_read_group()` (control name, NL, raw
      bytes, signed value, symbol) for every group in the file, not a filtered subset -
      plus extra sub-decode for BEG (priority/language/ADL), END (checksum size), MSA
      (resolved start address, computed via a small BP/PP/DP tracker duplicated in the CLI
      layer for display purposes only - libnrf itself was not touched), and MSG (rendered
      text with `$` shown as a line break). Also prints the module/symbol summary (same as
      the old demo) and a reconstruction-summary section. Tested against
      `nd-500-apf-lib-e.nrf`: 53 modules, correct symbol names, 5716 total groups.
- [x] `nd500-dump`: add DESC mode (auto-detected: `.desc` extension or "DESCRIPTION-FILE"
      in the filename, no flag needed). Prints ALL confirmed fields (seglink+dname for
      every Domain Entry, seglink+sname for every Segment Entry) with an explicit one-line
      note that PLB/PSIZE/DLB/DSIZE etc. are not decoded because they are unverified.
      **Caveat, load-bearing for correctness**: since libdesc deliberately does not know
      where the Domain/Segment Entry blocks start in an arbitrary file (see desc_utils.h),
      this CLI mode locates them with a HEURISTIC byte scan (look for a plausible printable
      name field, lock onto the stride, walk until the first empty slot). This heuristic
      needed two real bug fixes during testing against the real sample (both in the CLI's
      own scanning code, NOT in libdesc - libdesc's actual field reader was already correct,
      confirmed by desc_test.c passing throughout): (1) an over-strict check requiring the
      SNAME field to be fully zero-padded after its terminator - a real check against
      SCRATCH-SEG-01 (a much shorter name than the .md's only worked example,
      LINKAGE-LOAD-H02) showed the bytes after the terminator are NOT reliably zero, they
      already look like the start of the next (unverified) field; (2) unbounded tolerance
      for empty/zero slots while walking forward, which let the scan drift out of the
      domain block entirely and misread fragments of segment SNAME text as bogus extra
      "domain" entries. Fixed by stopping at the first empty slot and requiring a minimum
      plausible name shape (segment SNAME must contain "(...)" with a filename after the
      close-paren, not just a bare directory:user fragment). After both fixes: correctly
      finds exactly 2 domains and 2 segments in the real sample, matching desc_test.c.
      Explicitly labeled as a heuristic (not a verified offset) in the tool's own output.
- [x] `nd500-dis`: NRF support via `libnrf`'s linear reconstruction + existing PSEG path
      (2026-08-11). Auto-detected by `.nrf` extension once DOM/SEG/a.out magic checks fail
      (NRF has no fixed magic to sniff - see the code comment on `detect_file_type()`).
      Prints a module summary in the header comment (language + primary DEF symbol per
      module, from `nrf_scan_modules()`) and a CAUTION note when `unhandled_count > 0`
      warning that some instructions may disassemble from approximated/zero bytes. Per-
      instruction annotation of exactly which bytes are unresolved was NOT implemented -
      libnrf currently only tracks a running `unhandled_count`, not per-offset locations,
      and extending it to do so was judged out of scope for this CLI-wiring pass (would be
      a real libnrf.c change, not just wiring). Tested against `nd-500-apf-lib-e.nrf`:
      produces 640 lines of real-looking ND-500 disassembly (recognizable mnemonics like
      `entf`, `fconv`, `shl`, `call ... ; MON 500742424B`), terminates cleanly.
- [x] Verify DESC field offsets - **marked UNABLE TO DETERMINE (2026-08-11)** after five
      independent methods (static byte scanning, two rounds of disassembly carving of both
      `CONVERT-DOM-A03` and NLL itself, live DAP breakpoint tracing of a real conversion run,
      and a systematic NDInsight documentation/source search that surfaced an unresolved
      conflict with `SINTRAN-DOMAIN-SETUP-DEEP-DIVE.md`) all failed to produce a confirmed
      offset for `PLB`/`PSIZE`/`DLB`/`DSIZE`. Full writeup of everything tried:
      `DESCRIPTION-FILE-FORMAT.md` section 4 status block. `desc-format.json`'s
      `unverified: false` markers for these fields stand as-is - do not fill them in without
      new primary evidence (a full interactive single-step trace through NLL's
      `WRITE-SEGMENT-STATUS` handler, or an authoritative NLL symbol/listing file not
      currently in this repository).
- [ ] Regression fixture: `nd-500-apf-lib-e.nrf` (`<drive-E>/Dev\Ronny\ND500\Microcode\`, a real
      compiler-produced APF vector-math library - `VADDXXX`/`VSUBXXX`/`VMULXXX`/... - used
      to hand-verify the NRF control-byte bit order this session) and
      `LINKAGE-LOAD-H02` (`<drive-E>/Dev\Ronny\ND500UC\Floppy\210319H02-XX-01D\` - real
      `:PSEG`/`:DSEG`/`:LINK`/`DESCRIPTION-FILE:DESC` set, successfully converted to
      `:DOM` by `CONVERT-DOM-A03` in `nd500x` on 2026-08-10, so a known-good `.DOM` exists
      to cross-check `libdesc`'s segment-size output against once PLB/PSIZE are verified).

### Follow-up finding: converted LINKAGE-LOAD-H02.DOM runs, confirms the conversion is
correct

2026-08-10, same session: ran the `LINKAGE-LOAD-H02.DOM` produced above directly under
`nd500x` (not this repo, but relevant context for anyone touching NRF/DOM/DESC here). It
placed at the correct start address and reached its own live `Nll:` command prompt before
stopping on `[STOP] Unimplemented MON 405B (USTRK) with 2 args` - a real, fully documented
MON call (`<drive-E>/Dev\Ronny\NDInsight\Developer\MON\calls\405B_SwitchUserBreak.yaml` -
`SwitchUserBreak`, registers an ESCAPE-key handler, 2 INTEGER2 params: on/off flag +
handler address).

**RESOLVED same day.** The real handler (`external/ndmonlib/src/handlers/mon_405B_SwitchUserBreak.c`)
already existed but was registered with `MON_STATUS_NOT_IMPLEMENTED` in
`external/ndmonlib/src/core/mon_registry.c` line 2087, which forces a STOP regardless of
the handler's actual code - fixed to `MON_STATUS_IN_PROGRESS` (the handler records
on/off+address but doesn't deliver the async ESCAPE transfer, so `IN_PROGRESS` is accurate,
not `VALIDATED`). Rebuilt and re-tested via `ND500X_MONLOG=1`: MON 405B now returns
SUCCESS, and `Nll:` commands (`WRITE-DOMAIN-STATUS`, `EXIT`) run to completion at
`MON 0B LEAVE` instead of stopping. Full details and the next open question (why
`WRITE-DOMAIN-STATUS`/`LIST-DOMAIN` produce no visible console text - traced to a
DESC-file-persist vs. terminal-print distinction) in
`<drive-E>/Dev\Ronny\NDInsight\SINTRAN\ND500-APPS\CONVERT-DOM-A03\userguide.md`.

### Stretch: generic browser/TypeScript viewer

`nrf-format.json`/`dom-format.json`/`desc-format.json` were written as a
single-source-of-truth for a possible future TypeScript viewer (parse+label any of these
three formats in a browser or standalone tool, no C build needed) - same idea as
`<drive-E>/Dev\Ronny\ND500UC\docs\microcode-500-def.json` driving the ND-500 microcode
disassembler web app. Not started; the JSON exists, no viewer code does yet.

---

## Phase 1: Core Functionality

### P1.1: Basic Data Types ✅ (Mostly Done)
- [x] **P1.1.1**: int (32-bit, 2 ND-100 words) - WORKING
- [x] **P1.1.2**: char (8-bit, half word) - WORKING
- [x] **P1.1.3**: short (16-bit, 1 word) - WORKING
- [x] **P1.1.4**: long (32-bit, 2 words) - WORKING
- [ ] **P1.1.5**: unsigned variants - NEEDS TESTING
- [ ] **P1.1.6**: pointers (32-bit for data, 17-bit for char*) - PARTIAL (see CP-1)

### P1.2: Arithmetic Operations ✅ (Mostly Done)
- [x] **P1.2.1**: Addition (+) - templates in `table.c`
- [x] **P1.2.2**: Subtraction (-) - templates in `table.c`
- [x] **P1.2.3**: Multiplication (*) - templates in `table.c`
- [x] **P1.2.4**: Division (/) - templates in `table.c`
- [x] **P1.2.5**: Modulo (%) - templates in `table.c`
- [ ] **P1.2.6**: Unary minus (-x) - NEEDS TESTING
- [ ] **P1.2.7**: Increment/decrement (++/--) - PARTIAL (see CP-1 for char*)

### P1.3: Logical and Bitwise Operations ✅ (Mostly Done)
- [x] **P1.3.1**: AND (&) - templates in `table.c`
- [x] **P1.3.2**: OR (|) - templates in `table.c`
- [x] **P1.3.3**: XOR (^) - templates in `table.c`
- [x] **P1.3.4**: NOT (~) - templates in `table.c`
- [x] **P1.3.5**: Left shift (<<) - templates in `table.c`
- [x] **P1.3.6**: Right shift (>>) - templates in `table.c`
- [x] **P1.3.7**: Logical AND (&&) - templates in `table.c`
- [x] **P1.3.8**: Logical OR (||) - templates in `table.c`
- [x] **P1.3.9**: Logical NOT (!) - templates in `table.c`

### P1.4: Comparison Operations ✅ (Mostly Done)
- [x] **P1.4.1**: Equal (==) - templates in `table.c`
- [x] **P1.4.2**: Not equal (!=) - templates in `table.c`
- [x] **P1.4.3**: Less than (<) - templates in `table.c`
- [x] **P1.4.4**: Greater than (>) - templates in `table.c`
- [x] **P1.4.5**: Less or equal (<=) - templates in `table.c`
- [x] **P1.4.6**: Greater or equal (>=) - templates in `table.c`

### P1.5: Control Flow 🚧 (Needs Testing)
- [ ] **P1.5.1**: if/else - NEEDS COMPREHENSIVE TESTING
  - [ ] Write `test_if.c` with nested conditions
  - [ ] Test short-circuit evaluation

- [ ] **P1.5.2**: while loops - NEEDS TESTING
  - [ ] Write `test_while.c`
  - [ ] Test break/continue

- [ ] **P1.5.3**: for loops - NEEDS TESTING
  - [ ] Write `test_for.c`
  - [ ] Test empty initializer/condition/increment

- [ ] **P1.5.4**: do-while loops - NEEDS TESTING
  - [ ] Write `test_do_while.c`

- [ ] **P1.5.5**: switch/case - NEEDS TESTING
  - [ ] Implement jump table generation
  - [ ] Write `test_switch.c`
  - [ ] Test default case, fall-through

- [ ] **P1.5.6**: goto/labels - NEEDS TESTING
  - [ ] Write `test_goto.c`

### P1.6: Functions 🚧 (See CP-2)
- [ ] **P1.6.1**: Function definitions - PARTIAL
- [ ] **P1.6.2**: Function calls - PARTIAL (need CP-2)
- [ ] **P1.6.3**: Return statements - PARTIAL
- [ ] **P1.6.4**: Parameter passing - BLOCKED by CP-2
- [ ] **P1.6.5**: Recursive functions - BLOCKED by CP-2

### P1.7: Arrays 🚧 (Needs Work)
- [ ] **P1.7.1**: Array declarations - WORKING
- [ ] **P1.7.2**: Array indexing - NEEDS TESTING
  - [ ] int arrays: `int a[10]; a[5] = 42;`
  - [ ] char arrays: `char s[10]; s[5] = 'x';` - BLOCKED by CP-1
  - [ ] Multi-dimensional: `int m[5][10];`

- [ ] **P1.7.3**: Array initialization - NEEDS IMPLEMENTATION
  - [ ] `int a[] = {1, 2, 3};`
  - [ ] `char s[] = "Hello";`

- [ ] **P1.7.4**: Pointer-array equivalence - NEEDS TESTING
  - [ ] `a[i]` equivalent to `*(a + i)`

### P1.8: Pointers 🚧 (See CP-1)
- [ ] **P1.8.1**: Pointer declarations - WORKING
- [ ] **P1.8.2**: Address-of operator (&) - NEEDS TESTING
- [ ] **P1.8.3**: Dereference operator (*) - NEEDS TESTING
- [ ] **P1.8.4**: Pointer arithmetic - BLOCKED by CP-1 for char*
- [ ] **P1.8.5**: Pointer comparison - NEEDS TESTING
- [ ] **P1.8.6**: Null pointers - NEEDS TESTING
- [ ] **P1.8.7**: Function pointers - NOT IMPLEMENTED

### P1.9: Structures and Unions 🚧 (Needs Work)
- [ ] **P1.9.1**: Structure declarations - WORKING
- [ ] **P1.9.2**: Structure member access (.) - NEEDS TESTING
- [ ] **P1.9.3**: Structure pointer access (->) - NEEDS TESTING
- [ ] **P1.9.4**: Nested structures - NEEDS TESTING
- [ ] **P1.9.5**: Union declarations - NEEDS TESTING
- [ ] **P1.9.6**: Bit fields - NOT IMPLEMENTED (may not be needed)
- [ ] **P1.9.7**: Byte-aligned members - BLOCKED by CP-1
  - [ ] `struct { char a; int b; }` - alignment issues

### P1.10: Storage Classes 🚧 (Needs Testing)
- [ ] **P1.10.1**: auto - DEFAULT, NEEDS TESTING
- [ ] **P1.10.2**: static - NEEDS TESTING
  - [ ] Static locals
  - [ ] Static globals (file scope)

- [ ] **P1.10.3**: extern - BLOCKED by CP-3 (linker)
- [ ] **P1.10.4**: register - NOT SUPPORTED (NOREGVARS defined)

---

## Phase 2: Advanced Features

### P2.1: Preprocessor Enhancements 🚧
- [ ] **P2.1.1**: #include - WORKING
- [ ] **P2.1.2**: #define - WORKING
- [ ] **P2.1.3**: #ifdef/#ifndef - WORKING
- [ ] **P2.1.4**: #if (expression) - NEEDS TESTING
- [ ] **P2.1.5**: #elif - NEEDS TESTING
- [ ] **P2.1.6**: #pragma - NEEDS TESTING
- [ ] **P2.1.7**: Macro stringification (#) - NEEDS TESTING
- [ ] **P2.1.8**: Token pasting (##) - NEEDS TESTING

### P2.2: Type System Extensions 🚧
- [ ] **P2.2.1**: typedef - NEEDS TESTING
- [ ] **P2.2.2**: enum - NEEDS TESTING
- [ ] **P2.2.3**: const - NOT IMPLEMENTED (K&R C doesn't have it)
- [ ] **P2.2.4**: volatile - NOT IMPLEMENTED (K&R C doesn't have it)
- [ ] **P2.2.5**: Type qualifiers - NOT NEEDED for BSD 2.11

### P2.3: Advanced Expressions 🚧
- [ ] **P2.3.1**: Ternary operator (?:) - NEEDS TESTING
- [ ] **P2.3.2**: Comma operator (,) - NEEDS TESTING
- [ ] **P2.3.3**: sizeof operator - WORKING (likely)
- [ ] **P2.3.4**: Cast expressions - NEEDS TESTING
- [ ] **P2.3.5**: Complex assignments (+=, -=, etc.) - NEEDS TESTING

### P2.4: Register Allocation Improvements 🚧
- [ ] **P2.4.1**: Aggressive spilling for complex expressions
- [ ] **P2.4.2**: Live range analysis
- [ ] **P2.4.3**: Register coalescing
- [ ] **P2.4.4**: Better heuristics for 3-register machine

**Files to modify**:
- `src/allo.c` - Allocation algorithm improvements
- `src/order.c` - Better Sethi-Ullman handling

### P2.5: Optimization Passes 🚧
- [ ] **P2.5.1**: Constant folding - WORKING (`optim.c`)
- [ ] **P2.5.2**: Strength reduction - PARTIAL
- [ ] **P2.5.3**: Dead code elimination - PARTIAL
- [ ] **P2.5.4**: Common subexpression elimination - NOT IMPLEMENTED
- [ ] **P2.5.5**: Peephole optimization - PARTIAL (`local2.c`)
- [ ] **P2.5.6**: Loop optimization - NOT IMPLEMENTED

**Files to modify**:
- `src/optim.c` - Tree-level optimizations
- `src/local2.c` - Peephole optimizations

---

## Phase 3: BSD 2.11 Compatibility

### P3.1: System Call Interface ❌ (Not Started)
- [ ] **P3.1.1**: Analyze BSD 2.11 system call convention
  - [ ] Document in `docs/SYSCALL.md`
  - [ ] System call numbers
  - [ ] Parameter passing (likely trap instruction)

- [ ] **P3.1.2**: Implement system call wrapper generation
  - [ ] Inline assembly for trap instruction?
  - [ ] Or library wrappers?

- [ ] **P3.1.3**: Test basic syscalls
  - [ ] `read()`, `write()`
  - [ ] `open()`, `close()`
  - [ ] `exit()`

### P3.2: Standard C Library (libc) ❌ (Not Started)
- [ ] **P3.2.1**: Port BSD 2.11 libc to ND-100
  - [ ] String functions: `strcpy()`, `strlen()`, `strcmp()`
  - [ ] Memory functions: `memcpy()`, `memset()`, `malloc()`
  - [ ] I/O functions: `printf()`, `scanf()`, `fopen()`, `fclose()`
  - [ ] Math functions: Limited (no FPU on ND-100?)

- [ ] **P3.2.2**: Implement ND-100 specific runtime
  - [ ] `crt0.o` - C runtime startup
  - [ ] Stack initialization
  - [ ] Global variable initialization
  - [ ] Call `main()` with argc/argv

- [ ] **P3.2.3**: Create library archive
  - [ ] Build `libc.a`
  - [ ] Test linking with user programs

**Files to create**:
- `lib/crt0.s` - NEW: C runtime startup
- `lib/libc/` - NEW: Standard library source
- `lib/Makefile` - NEW: Library build system

### P3.3: Header Files ❌ (Not Started)
- [ ] **P3.3.1**: Port BSD 2.11 standard headers
  - [ ] `stdio.h`
  - [ ] `stdlib.h`
  - [ ] `string.h`
  - [ ] `unistd.h`
  - [ ] `sys/types.h`
  - [ ] `sys/stat.h`

- [ ] **P3.3.2**: Create ND-100 specific headers
  - [ ] `machine/types.h` - Machine-dependent types
  - [ ] `machine/endian.h` - Endianness (ND-100 is big-endian)

**Files to create**:
- `include/` - NEW: Standard headers directory

### P3.4: BSD 2.11 Utilities Compilation ❌ (Future)
- [ ] **P3.4.1**: Tier 1 - Simple utilities
  - [ ] `cat` - Concatenate files
  - [ ] `echo` - Print arguments
  - [ ] `true`, `false` - Exit with status

- [ ] **P3.4.2**: Tier 2 - String processing
  - [ ] `wc` - Word count
  - [ ] `grep` - Pattern matching
  - [ ] `sed` - Stream editor

- [ ] **P3.4.3**: Tier 3 - System utilities
  - [ ] `ls` - List directory
  - [ ] `cp`, `mv`, `rm` - File operations
  - [ ] `sh` - Shell (MAJOR effort)

- [ ] **P3.4.4**: Tier 4 - Development tools
  - [ ] `make` - Build automation
  - [ ] `lex`, `yacc` - Parser generators
  - [ ] `ar` - Archive utility

### P3.5: Kernel Compilation ❌ (Ultimate Goal - VERY FUTURE)
- [ ] **P3.5.1**: Analyze BSD 2.11 kernel requirements
- [ ] **P3.5.2**: Port kernel to ND-100 architecture
  - [ ] Memory management
  - [ ] Process scheduling
  - [ ] Device drivers
  - [ ] File system

- [ ] **P3.5.3**: Boot loader for ND-100
- [ ] **P3.5.4**: Test kernel on emulator

---

## Phase 4: Testing & Validation

### P4.1: Unit Test Suite 🚧 (In Progress)
- [ ] **P4.1.1**: Create test framework
  - [ ] `tests/Makefile` - Build all tests
  - [ ] `tests/run_tests.sh` - Run and validate

- [ ] **P4.1.2**: Core language tests
  - [ ] `test_arithmetic.c` - All arithmetic ops
  - [ ] `test_logic.c` - Bitwise and logical ops
  - [ ] `test_control.c` - if/while/for/switch
  - [ ] `test_functions.c` - Calls, recursion
  - [ ] `test_pointers.c` - Pointer operations
  - [ ] `test_arrays.c` - Array indexing
  - [ ] `test_structs.c` - Structure access

- [ ] **P4.1.3**: Edge case tests
  - [ ] `test_edge_cases.c` - Overflow, underflow, null pointers
  - [ ] `test_types.c` - Type conversions, casts

- [ ] **P4.1.4**: Integration tests
  - [ ] Multi-file compilation
  - [ ] Library linking
  - [ ] System calls

**Files to create**:
- `tests/` - NEW: Test suite directory
- `tests/Makefile` - NEW: Test build system
- `tests/run_tests.sh` - NEW: Test runner

### P4.2: Assembler Integration Testing 🚧
- [ ] **P4.2.1**: Validate generated assembly syntax
  - [ ] Parse with `nd100-as` assembler
  - [ ] Check for syntax errors

- [ ] **P4.2.2**: Test instruction selection
  - [ ] Verify optimal instruction choice
  - [ ] Check for illegal instruction combinations

- [ ] **P4.2.3**: Assemble and link test programs
  - [ ] Generate executables
  - [ ] Run on emulator

### P4.3: Emulator Testing 🚧
- [ ] **P4.3.1**: Set up nd100x emulator
- [ ] **P4.3.2**: Load and run compiled programs
- [ ] **P4.3.3**: Validate program behavior
  - [ ] Return codes
  - [ ] Output correctness
  - [ ] Memory access patterns

- [ ] **P4.3.4**: Performance benchmarking
  - [ ] Measure compilation time
  - [ ] Measure code size
  - [ ] Measure execution speed

### P4.4: Regression Testing 🚧
- [ ] **P4.4.1**: Establish baseline
  - [ ] Current working test cases
  - [ ] Known failures

- [ ] **P4.4.2**: Automated regression suite
  - [ ] Run on every commit
  - [ ] Report new failures immediately

- [ ] **P4.4.3**: Continuous integration
  - [ ] GitHub Actions or similar
  - [ ] Build + test on push

---

## Phase 5: Documentation & Release

### P5.1: Technical Documentation 🚧 (In Progress)
- [x] **P5.1.1**: the old project notes - Project overview ✅
- [x] **P5.1.2**: `Introduction.md` - Deep technical guide ✅
- [x] **P5.1.3**: `FindingSolution.md` - Challenge analysis ✅
- [x] **P5.1.4**: `Challenges.md` - Email discussions ✅
- [ ] **P5.1.5**: `docs/CALLING_CONVENTION.md` - NEW
- [ ] **P5.1.6**: `docs/SYSCALL.md` - NEW
- [ ] **P5.1.7**: `docs/BYTE_POINTERS.md` - NEW
- [x] **P5.1.8**: `docs/architecture/ND100_REGISTERS.md` - COMPLETED

### P5.2: User Documentation ❌ (Not Started)
- [ ] **P5.2.1**: `README.md` - Getting started guide
- [ ] **P5.2.2**: `INSTALL.md` - Build and installation
- [ ] **P5.2.3**: `USAGE.md` - Compiler usage guide
- [ ] **P5.2.4**: `FAQ.md` - Frequently asked questions
- [ ] **P5.2.5**: `CONTRIBUTING.md` - Contributor guide

### P5.3: Code Quality ❌ (Not Started)
- [ ] **P5.3.1**: Code review
  - [ ] Review critical paths (CP-1, CP-2, CP-3)
  - [ ] Check for memory leaks
  - [ ] Validate error handling

- [ ] **P5.3.2**: Coding standards
  - [ ] Consistent indentation
  - [ ] Comment quality
  - [ ] Function documentation

- [ ] **P5.3.3**: Refactoring
  - [ ] Remove dead code
  - [ ] Simplify complex functions
  - [ ] Extract common patterns

### P5.4: Release Preparation ❌ (Future)
- [ ] **P5.4.1**: Version tagging
  - [ ] Semantic versioning (e.g., v0.1.0)
  - [ ] Release notes

- [ ] **P5.4.2**: Binary distribution
  - [ ] Prebuilt compiler for common platforms
  - [ ] Installation packages

- [ ] **P5.4.3**: Community engagement
  - [ ] GitHub repository public
  - [ ] Announce on relevant forums
  - [ ] Solicit feedback

---

## Testing Strategy

### Test Pyramid

```
                   /\
                  /  \
                 /    \
                / E2E  \  (BSD utilities, kernel)
               /--------\
              /          \
             / Integration\  (Multi-file, linking)
            /--------------\
           /                \
          /   Unit Tests     \  (Individual C features)
         /--------------------\
        /                      \
       /   Compiler Unit Tests  \  (Internal functions)
      /--------------------------\
```

### Test Levels

1. **Compiler Unit Tests**: Test internal functions (allo.c, match.c)
2. **Language Unit Tests**: Test individual C features (arithmetic, control flow)
3. **Integration Tests**: Test multi-file programs, linking
4. **End-to-End Tests**: Compile real BSD utilities, validate behavior

### Test Execution

```bash
# Build compiler
cd src
make clean
make

# Run test suite
cd ../tests
make clean
make all
./run_tests.sh

# Manual testing
../src/cc test_arithmetic.c -o test_arithmetic.s
nd100-as test_arithmetic.s -o test_arithmetic.o
nd100-ld test_arithmetic.o -o test_arithmetic
nd100x test_arithmetic
```

---

## Known Issues

### High Priority Issues

1. **ISSUE-1: Byte Pointer Normalization Not Implemented**
   - **Status**: CRITICAL
   - **Impact**: String operations don't work
   - **Files**: `local2.c`, `table.c`
   - **Resolution**: See CP-1

2. **ISSUE-2: Calling Convention Incomplete**
   - **Status**: CRITICAL
   - **Impact**: Function calls unreliable
   - **Files**: `code.c`, `local2.c`
   - **Resolution**: See CP-2

3. **ISSUE-3: No Linker**
   - **Status**: CRITICAL
   - **Impact**: Single-file programs only
   - **Files**: Need to create `ld.c`
   - **Resolution**: See CP-3

4. **ISSUE-4: Limited Register Spilling**
   - **Status**: HIGH
   - **Impact**: Complex expressions fail to compile
   - **Files**: `allo.c`, `order.c`
   - **Resolution**: Improve spilling algorithm

5. **ISSUE-5: Index Register Conflicts**
   - **Status**: HIGH
   - **Impact**: Arrays + byte pointers conflict
   - **Files**: `allo.c`, `table.c`
   - **Resolution**: Better register allocation heuristics

### Medium Priority Issues

6. **ISSUE-6: Switch Statement Not Tested**
   - **Status**: MEDIUM
   - **Impact**: Can't compile code with switch
   - **Resolution**: Implement jump table, write tests

7. **ISSUE-7: Structure Byte Members Not Tested**
   - **Status**: MEDIUM
   - **Impact**: Structs with char members may not work
   - **Resolution**: Test and fix byte member access

8. **ISSUE-8: No Floating Point Support**
   - **Status**: MEDIUM (may not be needed)
   - **Impact**: Can't compile FP code
   - **Resolution**: Decide if needed for BSD 2.11, implement if so

### Low Priority Issues

9. **ISSUE-9: No Inline Assembly**
   - **Status**: LOW
   - **Impact**: Can't use inline asm
   - **Resolution**: May not be needed

10. **ISSUE-10: No Function Pointers**
    - **Status**: LOW (but may be needed for BSD)
    - **Impact**: Can't use callbacks
    - **Resolution**: Implement when needed

---

## Dependencies and Blockers

### Critical Path Dependencies

```mermaid
graph TD
    CP1[CP-1: Byte Pointers] --> P1.8[P1.8: Pointers Complete]
    CP1 --> P1.7[P1.7: Char Arrays]
    CP1 --> P1.9[P1.9: Struct Byte Members]

    CP2[CP-2: Calling Convention] --> P1.6[P1.6: Functions Complete]
    P1.6 --> P3.1[P3.1: System Calls]

    CP3[CP-3: Linker] --> P1.10[P1.10: Extern Storage]
    CP3 --> P3.2[P3.2: libc]

    P3.1 --> P3.4[P3.4: BSD Utilities]
    P3.2 --> P3.4
    P1.8 --> P3.4
    P1.6 --> P3.4

    P3.4 --> P3.5[P3.5: Kernel]

    style CP1 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style CP2 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style CP3 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style P1.6 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.7 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.8 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.9 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.10 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P3.1 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.2 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.4 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.5 fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
```

**Key Blockers**:
- **BSD Utilities** blocked by: CP-1, CP-2, CP-3, P3.1, P3.2
- **Kernel** blocked by: Everything in BSD Utilities path
- **All P3.x tasks** blocked by critical path completion

---

## Next Actions (Immediate)

### For Ronny (Compiler Developer)

**This Week**:
1. **Start CP-1.1**: Implement byte pointer representation
   - Read Anders' latest guidance in `Challenges.md`
   - Design register pair allocation in `allo.c`
   - Sketch out zzzcode() extensions in `local2.c`

2. **Write Test Case**: `tests/test_char_ptr.c`
   - Simple string operations to validate CP-1

3. **Document Progress**: Update `Challenges.md` with findings

**Next Week**:
1. **Complete CP-1**: Byte pointer templates
2. **Start CP-2.1**: Document calling convention decision
3. **Coordinate with Anders**: Discuss register allocation strategy

### For Anders (Architect)

**Review Needed**:
1. **CP-1 Design**: Approve byte pointer representation approach
2. **CP-2 Design**: Finalize calling convention
3. **CP-3 Scope**: Linker vs using existing GNU ld?

**Guidance Needed**:
1. **Register Allocation**: Best strategy for 3-register machine?
2. **Optimization Priority**: Which optimizations matter most?
3. **BSD 2.11 Kernel**: Realistic goal or too ambitious?

---

## Estimated Timeline

**Note**: These are ROUGH estimates and subject to change.

| Phase | Duration | Completion Date |
|-------|----------|-----------------|
| **CP-1: Byte Pointers** | 2-3 weeks | ~2025-11-01 |
| **CP-2: Calling Convention** | 1-2 weeks | ~2025-11-15 |
| **CP-3: Linker** | 3-4 weeks | ~2025-12-15 |
| **Phase 1: Core Functionality** | 4-6 weeks | ~2026-01-31 |
| **Phase 2: Advanced Features** | 6-8 weeks | ~2026-03-31 |
| **Phase 3: BSD 2.11 Utilities** | 8-12 weeks | ~2026-06-30 |
| **Phase 4: Testing & Validation** | Ongoing | Ongoing |
| **Phase 5: Documentation** | Ongoing | Ongoing |
| **Phase 3.5: Kernel** | 12-24 weeks | ~2026-12-31? |

**Total Estimated Time to BSD Utilities**: ~6 months
**Total Estimated Time to Kernel**: ~12-18 months

---

## Conclusion

The path to compiling BSD 2.11 for ND-100 is well-defined but challenging. The critical path is:

1. **Byte Pointers** (CP-1) - 2-3 weeks
2. **Calling Convention** (CP-2) - 1-2 weeks
3. **Linker** (CP-3) - 3-4 weeks
4. **Core Language Features** (Phase 1) - 4-6 weeks
5. **BSD Compatibility Layer** (Phase 3.1-3.3) - 6-8 weeks
6. **Compile BSD Utilities** (Phase 3.4) - 8-12 weeks

**Success Metrics**:
- ✅ All unit tests pass
- ✅ Can compile multi-file programs
- ✅ Can compile and run basic BSD utilities (cat, echo, wc)
- ✅ Can compile complex BSD utilities (grep, sed, sh)
- 🎯 **Ultimate Goal**: Compile BSD 2.11 kernel

**Current Status**: ~20% complete (compiler builds, basic code generation works)

**Next Milestone**: Complete CP-1 (Byte Pointers) - enables string operations

---

*This TODO was generated for the PCC-ND500 project by an assistant Code*
*Goal: Compile BSD 2.11 source code to run on ND-100 minicomputer systems*
*Last Updated: 2025-10-09*
