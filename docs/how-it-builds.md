# From PLANC source to a running program - every variant

This page shows, at a high level, how a PLANC program is compiled and linked on each path:
the three targets of the new compiler, and the two real Norsk Data tool chains that the new
one is checked against. Details are in the documents named under each picture.

Checked against the code on 2026-10-18: `src/planc/driver/planc.c`, `CMakeLists.txt` and the
`CMakeLists.txt` of each folder, `src/ndtools/ndlink/main.c`, `src/ndtools/brf/`, the header of
`src/planc/be-nd100/emit100.c`, `tools/run-gates.sh` and `tools/oracle/planc*-oracle.sh`. No build
and no test was run for this page. Where a box needs a file or a tool that is not in the
repository, the text says so; where it was not looked up it says "not verified".

Colours in every picture:

- **blue** - a file you write or a file that comes out
- **green** - a part of this repository
- **orange** - an existing tool from a sibling repository, used as it is
- **purple** - real Norsk Data software (compiler, linker, library, SINTRAN)
- **grey** - where the program runs
- a **dashed** box or arrow - not built yet, or not verified

## 1. The whole picture

```mermaid
flowchart LR
    SRC["PLANC source<br/>.PLNC + $INCLUDE files"]:::file

    subgraph FE["Front end - one library, plancfe (src/planc/fe)"]
        direction TB
        LEX["reader + lexer"]:::ours
        PAR["parser + binder<br/>$INCLUDE, $IF, $MACRO<br/>types, layout per target"]:::ours
        LEX --> PAR
    end

    IR["intermediate form<br/>src/planc/ir/ir.h"]:::ours
    SRC --> LEX
    PAR --> LOW["lowering (planc_lower)<br/>refuses what it cannot compile"]:::ours --> IR

    IR --> B500["ND-500 back end<br/>src/planc/be-nd500"]:::ours
    IR --> B100["ND-100 back end<br/>src/planc/be-nd100"]:::ours
    IR --> BC["host back end (C)<br/>src/planc/be-c"]:::ours

    B500 --> T500["assembly text for nd500-as"]:::file
    B100 --> T100["assembly text for nd100-as"]:::file
    BC --> TC["C text"]:::file

    PAR --> LINT["planc --lint<br/>src/planc/lint"]:::ours
    PAR --> LSP["planc --lsp + VS Code<br/>src/planc/lsp"]:::ours

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
```

One front end serves the compiler, the linter and the language server. The linter and the
language server stop after the checks (neither calls `planc_lower` or a back end); only the
compiler lowers to the intermediate form. The compiler writes one TEXT file and stops there:
it does not run the assembler or the linker (`src/planc/driver/planc.c`, header). The steps after
the text file are in sections 2 to 4.

The driver:

```
planc [-I DIR]... [--target 100|500] [--emit c|nd500] [--max-illegal-characters N] FILE.PLNC -o OUT
planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...
planc --lsp
planc --grammar
```

- No `--target`: 500. `--target 100` writes ND-100 assembly (and uses the data sizes of the
  ND-100).
- `--emit c` writes C text for the host. With `--target 100` it is refused: the host back end
  has the ND-500 sizes.
- For `--emit c` the driver runs the ND-500 back end first on the same unit, throws its text
  away and hands the facts about its register memory to the C emitter; when the ND-500 back
  end refuses the program, the host path refuses it too (`planc.c`, `src/planc/ir/ir_facts.h`).
- `--order-shadow` is also accepted by the driver; the source calls it internal and it is
  not in the usage text.

The repository also holds two programs that are not PLANC and are not drawn here: `npl` (the
NPL compiler, `src/npl/compiler`) and `mac` (the MAC assembler, `src/mac`). The NPL compiler shares no
code with the PLANC front end (`CMakeLists.txt`).

Read more: `docs/frontend-design.md`, `docs/ir.md`. Which method each box uses, what the
other methods were and why they were not taken: `docs/algorithms.md`.

## 2. ND-500 / ND-5000 - the new compiler

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["planc<br/>(--target 500, the default)"]:::ours
    CC --> ASM["PROG.s<br/>assembly text"]:::file
    ASM --> AS["nd500-as<br/>(pcc-nd500 repository)"]:::tool
    AS --> OBJ["PROG.o<br/>a.out object"]:::file
    OBJ --> LD["ndlink"]:::ours
    LIB["PLANC-LIB.NRF<br/>real runtime library, -l"]:::nd --> LD
    MON["MON-CALL-LIB.NRF<br/>-l, only for MONITOR_CALL"]:::nd --> LD
    XMP["XMP-500 and other .NRF<br/>-l, only for XMSG and screen programs"]:::nd --> LD
    LD --> DOM["PROG.DOM<br/>domain file"]:::file
    DOM --> EMU["nd500x<br/>emulator"]:::run
    DOM -.-> REAL["real SINTRAN on an ND-5000<br/>not verified"]:::todo
    OBJ --> NRFX["NRF module<br/>ndlink --emit-nrf"]:::ours
    NRFX --> RLD["real ND Linker B01<br/>under nd500x"]:::nd
    RLD --> DOM

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

- The back end writes assembly **text**, never binary. The existing assembler `nd500-as` turns
  it into an object file.
- `ndlink [-v] [--language NAME] [--table-segment N] [--file-segment N] -o PROG.DOM OBJECT ...
  [-l LIBRARY.NRF] ...` loads the files in the order written. It tells an `nd500-as` object
  from an NRF file by the first four bytes, not by the name. It writes the domain file SINTRAN
  runs. The real linker fetches the run-time library by itself; `ndlink` has no job files, so
  the library is named with `-l`.
- Our objects also link together with objects the real compiler made.
- The domain file is compared WHOLE with the one the real chain made (test `domains_nd500`):
  for that the compiler's text says the kind of every outside name (`ndref_`, `nddrf_`)
  and the order it wrote text and data in (`planc_syncN_t`, `planc_syncN_d`), and `ndlink`
  loads the object in that order (`docs/ndlink/aout-object-order.md`).
- A program with names nobody defines is still written, marked "insufficiently loaded";
  `ndlink` lists the names as the real linker lists them and ends with status 2. (The
  listing leaves a mark in the link information, and `ndlink` leaves the same one.)
- A domain that is open because of a written difference of the compiler states its exact
  places in `tests/bytes/DOMAINS`, and the test holds every other byte of the file.
- The link information carries two segment numbers of the linker's own address space.
  `ndlink` writes the SINTRAN III values by default (0 and 1, per the header of
  `src/ndtools/ndlink/main.c`); the real linker had 2 and 3 under the nd500x emulator before
  nd500x 57f6143 and has 0 and 1 since; the domains kept from before are compared with
  `--table-segment 2 --file-segment 3` (`BUGS.md` N14).
- The converter from the a.out object to NRF (`ndlink --emit-nrf -o X.NRF X.o`,
  `src/ndtools/ndlink/emitnrf.c`) lets the REAL ND Linker B01 link our objects: it makes the real
  domain from the NRF of all 203 probes tried (`tools/oracle/link-nrf.sh`,
  `tools/oracle/realnrf-check.sh`, `docs/measurements/emit-nrf-2026-10-20.md`). The NRF is
  the real compiler's file byte for byte in all 203 probes tried, with the marks that
  `src/planc/be-nd500/emit.c` and `jumps.c` write into the assembly text
  (`tools/oracle/emitnrf-bytes-check.sh`, `BUGS.md` N21). `ndlink` stays the linker of
  this path.
- `nd500-as`, `nd500x` and the real libraries are not in this repository. Without them the
  tests that need them say NOT RUN.

Read more: `docs/be-nd500/code-patterns.md`, `docs/ndlink/measurements.md`,
`docs/ndlink-design.md`.

## 3. Native host - the new compiler

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["planc --emit c"]:::ours
    CC --> C["PROG.c"]:::file
    C --> HCC["host C compiler<br/>GCC, MinGW GCC on Windows"]:::tool
    RT["libplanc (src/planc/runtime/)<br/>one static library"]:::ours --> HCC
    NDM["ndmonlib<br/>external/ndmonlib, built into libplanc"]:::tool --> RT
    HCC --> EXE["a native program"]:::file
    EXE --> OS["the host"]:::run

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
```

- The program's data lives in one byte array laid out as on the ND-500: the same sizes, the same
  byte order, 4-byte addresses that are offsets into the array. So a program sees the same
  layout on every host.
- `libplanc` does what the PLANC library does on the real machine (OUTPUT, NEW, lists ...).
  The objects of `ndmonlib` (a git submodule) are built INTO `libplanc`, so the C compiler is
  given one library (`src/planc/runtime/CMakeLists.txt`).
- A `MONITOR_CALL` goes through `libplanc` to `ndmonlib`, the same library the emulators use.
- Beside `libplanc` in `src/planc/runtime/`: `planc_monx.c` (host handlers for monitor calls that
  `ndmonlib` only stubs; a program has them only when this object is on its link line),
  `ndlibxmsg` and `ndlibscreen`.
- Run by the test `e2e_host`, with the C compiler CMake found. Whether it builds and runs on
  Windows (MinGW; `src/planc/runtime/CMakeLists.txt` links `ws2_32` there) or on macOS was not verified
  for this page.

Read more: `docs/host/design.md`, `docs/host/ndmonlib-review.md`.

## 4. ND-100 - the new compiler

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["planc --target 100"]:::ours
    CC --> ASM["PROG.s<br/>assembly text"]:::file
    ASM --> AS["nd100-as<br/>(nd100-as repository)"]:::tool
    AS --> OBJ["PROG.o<br/>a.out object, 16-bit"]:::file
    OBJ --> CONV["aout2brf<br/>src/ndtools/brf"]:::ours
    CONV --> BRF["PROG.BRF"]:::file
    BRF --> LNK["BRF-LINKER<br/>real ND loader, under nd100x"]:::nd
    LIB["PLANC-1BANK.BRF<br/>real runtime library"]:::nd --> LNK
    LNK --> PROG["PROG:PROG<br/>program file"]:::file
    PROG --> EMU["SINTRAN III under nd100x<br/>on a copy of a pack image"]:::run

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
```

- The back end (`src/planc/be-nd100`) is built and covers a part of the language. The list of what
  is covered and what is refused by name is at the top of `src/planc/be-nd100/emit100.c`. Whatever
  it cannot do makes `planc` print "the ND-100 back end does not compile this yet: REASON"
  and leave no output file.
- `aout2brf OBJECT.o -o NAME.BRF` (`src/ndtools/brf`) is the step between `nd100-as` (which writes
  its own 16-bit a.out object) and the real BRF-LINKER, which loads only BRF. `brfdump`
  prints a BRF file.
- There is no ND-100 linker in this repository. The link is done by the REAL BRF-LINKER and
  the real library PLANC-1BANK, on SINTRAN III under `nd100x`, driven by
  `tools/oracle/planc100-oracle.sh`. The test `e2e_nd100` does the whole way for every
  probe. It needs `nd100x`, a pack image with SINTRAN, BRF-LINKER and PLANC-1BANK, `nd100-as`,
  `ndtool` and bash, none of which are in the repository; without them it says NOT RUN.
- The ND-100 BRF reader inside `ndlink` and a `:PROG` writer are not built (`docs/PLAN.md`,
  F7).
- The ND-100 is not a small ND-500: INTEGER is 16 bits, one-byte types take a whole word,
  errors and traps behave differently (`docs/be-nd100/nd100-vs-nd500.md`).

Read more: `docs/be-nd100/design.md`, `docs/be-nd100/nd100-vs-nd500.md`,
`tools/oracle/README-ND100.md`.

## 5. The real tool chains - what ours is checked against

```mermaid
flowchart TB
    subgraph O500["ND-500 oracle - tools/oracle/planc500-oracle.sh"]
        direction LR
        S5["PROG.PLNC"]:::file --> P5["PLANC-500 G<br/>real compiler"]:::nd
        P5 --> N5["PROG.NRF + listing"]:::file
        N5 --> L5["ND Linker B01<br/>real linker"]:::nd
        LIB5["PLANC-LIB"]:::nd --> L5
        L5 --> D5["PROG.DOM"]:::file --> E5["nd500x"]:::run
    end
    subgraph O100["ND-100 oracle - tools/oracle/planc100-oracle.sh"]
        direction LR
        S1["PROG.PLNC"]:::file --> P1["PLANC-100 F<br/>real compiler"]:::nd
        P1 --> N1["PROG.BRF + listing"]:::file
        N1 --> L1["BRF-LINKER C01<br/>real loader"]:::nd
        LIB1["PLANC-1BANK"]:::nd --> L1
        L1 --> D1["PROG:PROG"]:::file --> E1["SINTRAN III under nd100x<br/>on a copy of the pack"]:::run
    end

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
```

There is one PLANC compiler for the ND-100 and another for the ND-500. Each harness reads the
line the compiler prints when it starts, keeps it in `compiler.txt`, and fails the run if the
wrong compiler answered.

Each run leaves, beside the probe program, what the real tools said: `NAME.diag` (the
compiler's messages) and `NAME.out` (what the program printed). Those files are what the
tests compare against. The ND-100 harness takes the program names, the library and the pack
from environment variables (`ND100X`, `ND100_IMAGE`, `ND100_PLANC`, `ND100_LINKER`,
`ND100_PLANC_LIB`; see the head of `tools/oracle/planc100-oracle.sh`).

Read more: `tools/oracle/README.md`, `tools/oracle/README-ND100.md`.

## 6. How a change is checked

```mermaid
flowchart LR
    P["probe program"]:::file --> REAL["real tool chain<br/>section 5"]:::nd
    P --> OURS["new compiler<br/>sections 2, 3, 4"]:::ours
    REAL --> G1["messages<br/>NAME.diag"]:::file
    REAL --> G2["program output<br/>NAME.out"]:::file
    REAL --> G3["object and linked file<br/>(golden files)"]:::file
    OURS --> T1{"same messages,<br/>word for word?"}:::run
    OURS --> T2{"same output<br/>when run?"}:::run
    OURS --> T3{"same bytes?"}:::run
    G1 --> T1
    G2 --> T2
    G3 --> T3

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
```

| Check | Test | What it proves |
|---|---|---|
| messages | `diag_text` cases in `planc_unit_tests` (ctest `unit`) | the front end reports what the real compiler reports |
| output on the ND-500 | `e2e_nd500`, `tutorial_nd500` | a program compiled, assembled and linked by ours does what the real one does |
| output on the host | `e2e_host`, `tutorial_host` | the same program run natively does what the real one does |
| object bytes on the ND-500 | `bytes_nd500` (list `tests/bytes/MATCH`, open ones in `tests/bytes/OPEN`), `bytes_nd500_lengths` | our object, loaded by ndlink's loader, equals the real compiler's |
| whole domain file | `domains_nd500` | the `:DOM` our chain writes equals the one the real chain wrote |
| the linker | `ndlink_unit`, `ndlink_oracle`, `ndlink_chat` | ndlink writes the real domain file from the real compiler's objects |
| ND-100: object, program file, output | `e2e_nd100` | our BRF equals the real compiler's by what it stands for, the `:PROG` equals the real one over the program, and the output is the same |
| the BRF reader and converter | `brf_unit` | `src/ndtools/brf` reads real objects and library bytes right |
| the editor tools | `tools_unit`, `planc_grammar` | linter and language server; the colouring grammar equals `planc --grammar` |
| MAC text assembled on the host | `mac_unit` (`src/mac`, the assembler that came from the TSS repository) | the host MAC assembler does what the 1978 MAC did on the TSS sources |

A probe that does not pass a check is named in a list with its cause (`tests/oracle/TEXT-OPEN`,
`tests/bytes/OPEN`, `BUGS.md`). A test that lacks a tool says NOT RUN (exit status 77, which
ctest shows as "Skipped"); that is not a pass.

How the gates are run: `tools/run-gates.sh [--nd100] [BUILD_DIR]` configures and builds the
whole tree with CMake, then runs ctest. It leaves out the tests whose name has `npl` or `mac`,
and `e2e_nd100` unless `--nd100` is given (the script says it takes about 14 minutes). It
prints by name every gate that was NOT RUN. Exit status: 0 all ran and passed; 1 one failed;
2 all that ran passed but one was NOT RUN; 3 the build failed. The files that are not in the
repository are named by environment variables (`NDLINK_PLANC_LIB`, `NDLINK_MON_LIB`,
`NDLINK_XMP_LIB`, `NDLINK_INTERF_LIB`, `NDLINK_SCREEN_LIB`, `NDLINK_VTM_LIB`, `ND500X`,
`SINTRAN_ROOT`, `ND100X`, `ND100_IMAGE`).

The current number of each gate is in `docs/PLAN.md`.

### Error and warning counts

A build script decides on planc's counts, never on the text of its messages (owner
2026-12-11). `planc --counts` writes one line on standard output after the compile:

    planc-counts errors=E warnings=W

W is the number of warning diagnostics, E the number of error diagnostics; when the compile
fails without an error diagnostic (a back end refuses the unit, the source cannot be read, the
output file cannot be written) E is 1. E is 0 exactly when planc exits 0. planc writes nothing
else on standard output; the messages go to standard error as before (`src/planc/driver/planc.c`).

The rule for every build (`tools/snx/build-snx.sh`, `planc_in`):

- 0 errors and 0 warnings. Errors are never expected: E > 0 or a non-zero exit stops the build.
- An expected warning count exists ONLY for a test program whose whole point is to show the
  real compiler's warning, and there it must match EXACTLY: never "at most N", never "no worse
  than before". In `build-snx.sh` it is `SNX_EXPECT_WARNINGS=N`, for the main source only.
  The one caller that sets it is `tests/snx/gate.sh`, for the five tutorial programs T0204,
  T0211, T0309, T0506 and T0910, each with the count of `*** WARNING` lines in the real
  compiler's `.diag` (the gate checks the two agree). No other caller - a chat build, a tool -
  may set it.

Tests: `driver_counts` and `snx_counts` (`tests/snx/counts-test.sh`).

## 7. Who made what

| Part | Where it comes from |
|---|---|
| front end, intermediate form, the three back ends, `planc`, `ndlink`, `aout2brf`, `brfdump`, `libplanc`, linter, language server, VS Code extension | this repository |
| `nd500-as`, `nd500-dis` | the pcc-nd500 repository |
| `nd100-as` | the nd100-as / nd100-tools repositories |
| `nd500x`, `nd100x`, `ndtool` | the emulator and tool repositories |
| `ndmonlib` | its own repository, here as a submodule under `external/` |
| PLANC-500 G, PLANC-100 F, ND Linker, BRF-LINKER, PLANC-LIB, PLANC-1BANK, the Monitor Call Package, the XMSG library, SINTRAN III | Norsk Data, run under the emulators |

## 8. The first design decisions (2026-10-11) and how they stand

Taken when the project started; kept here because the code is built on them.

| Question | Decision then | Today |
|---|---|---|
| Language of the compiler | C | the same |
| What decides what is right | the PLANC manuals; the real compilers only as oracles | replaced on 2026-10-13 by "copy the real compiler": ours does what the real compiler does, proved by a probe, and the difference with the manual is written down (`docs/real-compiler-faults.md`) |
| How much of the real compiler to read | `PLANC-LIB.NRF` in full, the code generator of PLANC-500 G where needed, PLANC-100 as a second sample; not the whole front end | the ND-500 back end was read from the real compiler (`src/planc/be-nd500/regs.inc`); since 2026-10-15 the front end is being moved onto the real compiler's routines too (`docs/PLAN.md` phase K) |
| Front end | one C library used by the compiler, the linter and the language server | the same (`src/planc/fe`, library `plancfe`) |
| Intermediate form | the contract between front end and back ends: two-exit calls, checked arithmetic as an option, array descriptors, the PLANC stack, layout facts per target | the same (`docs/ir.md`; section 6 is how PLANC errors are modelled) |
| Back ends, in order | ND-500 assembly text, then C for the host, then ND-100 assembly text; LLVM IR text for the host later; MC68000 kept possible in the intermediate form, not built (no PLANC-MC compiler on disk to compare with) | the three are built; LLVM and MC68000 are not |
| Objects for the ND machines | assembly text through `nd500-as` / `nd100-as`, never binary written by the compiler | the same |
| Linker | a new `ndlink` in this repository; first `:DOM` for the ND-500, compared byte for byte with the real ND Linker B01; later BRF in and `:PROG` out | `:DOM` is built; the ND-100 BRF reader and a `:PROG` writer are not (`docs/PLAN.md` F7); the real BRF-LINKER makes the `:PROG` |
| NRF writer | inside `ndlink`, so the real ND Linker can link our objects as a second oracle | built: `ndlink --emit-nrf` (gates `emitnrf_bytes_nd500`, `realnrf_nd500`) |
| Monitor calls | one implementation for every target: ndmonlib (submodule under `external/`), reached from native programs through `src/planc/runtime/planc_mon_ndmon.c`; all PLANC data of a native program lies in one byte array in ND-500 order, so the handlers do not depend on the host's byte order or word size; a call is right when real SINTRAN (lane 2) gives the same answer | the same (`docs/host/ndmonlib-review.md`) |
| Windows tool chain | MinGW GCC (w64devkit) with CMake and Ninja, as nd500x | the same (`build.bat`) |
