# From PLANC source to a running program - every variant

This page shows, at a high level, how a PLANC program is compiled and linked on each path:
the three targets of the new compiler, and the two real Norsk Data tool chains that the new
one is checked against. Details are in the documents named under each picture.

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

    subgraph FE["Front end - one library for every tool"]
        direction TB
        LEX["reader + lexer"]:::ours
        PAR["parser + binder<br/>$INCLUDE, $IF, $MACRO"]:::ours
        CHK["types, layout per target"]:::ours
        LEX --> PAR --> CHK
    end

    IR["intermediate form<br/>src/ir/ir.h"]:::ours
    SRC --> LEX
    CHK --> LOW["lowering<br/>refuses what it cannot compile"]:::ours --> IR

    IR --> B500["ND-500 back end"]:::ours
    IR --> BC["host back end (C)"]:::ours
    IR -.-> B100["ND-100 back end"]:::todo

    B500 --> R500["runs on the ND-500 / ND-5000"]:::run
    BC --> RH["runs natively<br/>Linux, Windows, macOS"]:::run
    B100 -.-> R100["runs on the ND-100"]:::run

    CHK --> LINT["planc-lint"]:::ours
    CHK --> LSP["planc-lsp + VS Code"]:::ours

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

One front end serves the compiler, the linter and the language server. The linter and the
language server stop after the checks; only the compiler lowers to the intermediate form.
The driver is `plancc [-I DIR] [--target 100|500] [--emit c] FILE.PLNC -o OUT`.

Read more: `docs/frontend-design.md`, `docs/ir.md`. Which method each box uses, what the
other methods were and why they were not taken: `docs/algorithms.md`.

## 2. ND-500 / ND-5000 - the new compiler

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["plancc<br/>front end + ND-500 emitter"]:::ours
    CC --> ASM["PROG.s<br/>assembly text"]:::file
    ASM --> AS["nd500-as"]:::tool
    AS --> OBJ["PROG.o<br/>a.out object"]:::file
    OBJ --> LD["ndlink"]:::ours
    LIB["PLANC-LIB.NRF<br/>real runtime library"]:::nd --> LD
    MON["MON-CALL-LIB.NRF<br/>only for MONITOR_CALL"]:::nd --> LD
    XMP["XMP-500.NRF<br/>only for XMSG programs"]:::nd --> LD
    LD --> DOM["PROG.DOM<br/>domain file"]:::file
    DOM --> EMU["nd500x<br/>emulator"]:::run
    DOM -.-> REAL["real SINTRAN on an ND-5000<br/>not verified yet"]:::todo

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

- The back end writes assembly **text**, never binary. The existing assembler `nd500-as` turns
  it into an object file.
- `ndlink` reads that object, and reads the real ND libraries in ND's own object format (NRF),
  and writes the domain file SINTRAN runs.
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
  `ndlink` writes the two the real linker has under the nd500x emulator (2 and 3); on a
  real SINTRAN they are 0 and 1, which `--table-segment 0 --file-segment 1` gives
  (`BUGS.md` N14).

Read more: `docs/be-nd500/code-patterns.md`, `docs/ndlink/measurements.md`.

## 3. Native host - the new compiler

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["plancc --emit c<br/>front end + C emitter"]:::ours
    CC --> C["PROG.c"]:::file
    C --> HCC["host C compiler<br/>GCC, MinGW GCC on Windows"]:::tool
    RT["libplanc<br/>runtime library"]:::ours --> HCC
    NDM["ndmonlib<br/>SINTRAN monitor calls"]:::tool --> RT
    HCC --> EXE["a native program"]:::file
    EXE --> OS["Linux / Windows / macOS"]:::run

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

- The program's data lives in one byte array laid out as on the ND-500: the same sizes, the same
  byte order, 4-byte addresses that are offsets into the array. So a program sees the same
  layout on every host.
- `libplanc` does what the PLANC library does on the real machine (OUTPUT, NEW, lists ...).
- A `MONITOR_CALL` goes through `libplanc` to `ndmonlib`, the same library the emulators use.
- Built and run on Linux so far. Windows (MinGW) builds the runtime; macOS is not built.

Read more: `docs/host/design.md`, `docs/host/ndmonlib-review.md`.

## 4. ND-100 - the new compiler (being built)

```mermaid
flowchart LR
    SRC["PROG.PLNC"]:::file --> CC["plancc --target 100<br/>front end + ND-100 emitter"]:::todo
    CC -.-> ASM["PROG.s<br/>assembly text"]:::file
    ASM -.-> AS["nd100-as"]:::tool
    AS -.-> OBJ["object file"]:::file
    OBJ -.-> CONV["converter to BRF"]:::todo
    CONV -.-> BRF["PROG.BRF"]:::file
    BRF -.-> LNK["BRF-LINKER<br/>real ND loader, under nd100x"]:::nd
    LIB["PLANC-1BANK.BRF<br/>real runtime library"]:::nd --> LNK
    LNK -.-> PROG["PROG:PROG<br/>program file"]:::file
    PROG -.-> EMU["SINTRAN III under nd100x"]:::run

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

This path is planned, not proven. The route shown is the candidate; `docs/be-nd100/design.md`
will say which route was found to work, with the evidence. The ND-100 is not a small ND-500:
INTEGER is 16 bits, one-byte types take a whole word, errors and traps behave differently
(`docs/be-nd100/nd100-vs-nd500.md`).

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
        P1 --> N1["PROG.BRF"]:::file
        N1 --> L1["BRF-LINKER C01<br/>real loader"]:::nd
        LIB1["PLANC-1BANK"]:::nd --> L1
        L1 --> D1["PROG:PROG"]:::file --> E1["SINTRAN III under nd100x<br/>on a copy of the pack"]:::run
    end

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

There is one PLANC compiler for the ND-100 and another for the ND-500. Each harness reads the
line the compiler prints when it starts, keeps it in `compiler.txt`, and fails the run if the
wrong compiler answered.

Each run leaves, beside the probe program, what the real tools said: `NAME.diag` (the
compiler's messages) and `NAME.out` (what the program printed). Those files are what the
tests compare against.

Read more: `tools/oracle/README.md`, `tools/oracle/README-ND100.md`.

## 6. How a change is checked

```mermaid
flowchart LR
    P["probe program"]:::file --> REAL["real tool chain<br/>section 5"]:::nd
    P --> OURS["new compiler<br/>sections 2, 3, 4"]:::ours
    REAL --> G1["messages<br/>NAME.diag"]:::file
    REAL --> G2["program output<br/>NAME.out"]:::file
    REAL --> G3["object bytes<br/>NAME.NRF"]:::file
    OURS --> T1{"same messages,<br/>word for word?"}:::run
    OURS --> T2{"same output<br/>when run?"}:::run
    OURS -.-> T3{"same bytes?<br/>being built"}:::todo
    G1 --> T1
    G2 --> T2
    G3 -.-> T3

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef tool fill:#ffedd5,stroke:#ea580c,color:#0f172a
    classDef nd   fill:#ede9fe,stroke:#7c3aed,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

| Check | Test | What it proves |
|---|---|---|
| messages | `diag_text` in `planc_unit_tests` | the front end reports what the real compiler reports |
| output on the ND-500 | `e2e_nd500` | a program compiled, assembled and linked by ours does what the real one does |
| output on the host | `e2e_host` | the same program run natively does what the real one does |
| object bytes | `bytes_nd500` (being built) | our code is the real compiler's code |
| output on the ND-100 | `e2e_nd100` (being built) | the same for the ND-100 |
| MAC text assembled on the host | `mac_unit` (`src/mac`, 756 checks, the assembler that came from the TSS repository) | the host MAC assembler does what the 1978 MAC did on the TSS sources |

A probe that does not pass a check is named in a list with its cause (`tests/oracle/TEXT-OPEN`,
`tests/bytes/OPEN`, `BUGS.md`). A test that lacks a tool says NOT RUN; that is not a pass.

## 7. Who made what

| Part | Where it comes from |
|---|---|
| front end, intermediate form, back ends, `plancc`, `ndlink`, `libplanc`, linter, language server, VS Code extension | this repository |
| `nd500-as`, `nd500-dis` | the pcc-nd500 repository |
| `nd100-as` | the nd100-as / nd100-tools repositories |
| `nd500x`, `nd100x` | the emulator repositories |
| `ndmonlib` | its own repository, here as a submodule under `external/` |
| PLANC-500 G, PLANC-100 F, ND Linker, BRF-LINKER, PLANC-LIB, the Monitor Call Package, the XMSG library, SINTRAN III | Norsk Data, run under the emulators |
