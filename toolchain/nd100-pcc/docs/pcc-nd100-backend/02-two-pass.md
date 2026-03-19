# Pass 1 / Pass 2 Architecture

---
[< Pipeline](01-pipeline.md) | [Index](index.md) | [Template Matching >](03-matching.md)
---

PCC uses a two-pass compilation model within ccom. Pass 1 is the frontend
(parsing, type checking, tree building). Pass 2 is the backend (template matching,
register allocation, code emission).

## Pass 1: Frontend

```mermaid
flowchart TD
    A["cgram.y\nYacc parser"] --> B["buildtree()\nBuild expression tree"]
    B --> C["optim()\nConstant folding"]
    C --> D["clocal()\nMachine-dependent\ntree transforms"]
    D --> E["ecomp()\nEmit IR to pass 2"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#E0F7FA,stroke:#00838F,color:#000
    style D fill:#FFF3E0,stroke:#E65100,color:#000
    style E fill:#E8F5E9,stroke:#2E7D32,color:#000
```

**Key files**: `cgram.y` (parser), `trees.c` (buildtree), `arch/nd100/local.c` (clocal)

### clocal() Transformations

The `clocal()` function in `arch/nd100/local.c` performs ND-100-specific tree
rewrites before IR emission:

- **CLASSB pressure reduction**: `classb_reduce()` extracts complex sub-expressions
  into TEMPs when char pointer operations would exhaust register pairs
- **PCONV folding**: Folds `PCONV(ICON 0)` to `ICON 0` for char pointer null comparisons
- **FP operand extraction**: Extracts `SCONV(int->double)` in FP arithmetic to TEMP
- **Long conversion splitting**: Splits `long->char` into `long->int->char`

## Pass 2: Backend

```mermaid
flowchart TD
    A["pass2_compile()\nreader.c"] --> B["myreader()\nND100 pre-processing"]
    B --> C["TEMP->OREG\nConvert temps to stack"]
    C --> D["canon()\nOreg formation"]
    D --> E["optimize()\noptim2.c"]
    E --> F["ngenregs()\nRegister allocation"]
    F --> G["emit()\nCode emission"]
    G --> H["gencode()\nTemplate expansion"]
    H --> I["expand()\nAssembly output"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#FFF3E0,stroke:#E65100,color:#000
    style C fill:#E0F7FA,stroke:#00838F,color:#000
    style D fill:#E0F7FA,stroke:#00838F,color:#000
    style E fill:#E0F7FA,stroke:#00838F,color:#000
    style F fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style G fill:#E8F5E9,stroke:#2E7D32,color:#000
    style H fill:#E8F5E9,stroke:#2E7D32,color:#000
    style I fill:#E8F5E9,stroke:#2E7D32,color:#000
```

**Key files**: `mip/reader.c` (pass2_compile, geninsn, gencode, expand), `mip/regs.c` (ngenregs),
`arch/nd100/local2.c` (zzzcode, adrput, prologue)

---
[< Pipeline](01-pipeline.md) | [Index](index.md) | [Template Matching >](03-matching.md)
