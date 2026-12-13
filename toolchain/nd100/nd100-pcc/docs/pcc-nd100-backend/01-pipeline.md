# How C Becomes Assembly

---
[< Index](index.md) | [Index](index.md) | [Two-Pass Architecture >](02-two-pass.md)
---

The PCC compilation pipeline transforms C source into ND-100 assembly through
several stages. Each stage is a separate program communicating via pipes or
temporary files.

```mermaid
flowchart LR
    subgraph Input
        A["C Source\n.c file"]
    end
    subgraph CPP["Preprocessor"]
        B["nd100-nd-bsd-cpp\ncc/cpp/"]
    end
    subgraph CCOM["Compiler (ccom)"]
        C["Pass 1: Frontend\ncc/ccom/ + arch/nd100/"]
        D["Pass 2: Backend\nmip/ + arch/nd100/"]
        C -->|"IR trees"| D
    end
    subgraph CC2["Peephole"]
        E["nd100-nd-bsd-cc2\ncc2/cc2.nd100.c"]
    end
    subgraph Output
        F["Assembly\n.s file"]
    end

    A -->|"C text"| B
    B -->|"preprocessed C"| C
    D -->|"raw asm"| E
    E -->|"optimized asm"| F

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#E0F7FA,stroke:#00838F,color:#000
    style D fill:#E8F5E9,stroke:#2E7D32,color:#000
    style E fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style F fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Stage Details

| Stage | Binary | Source | Input | Output |
|-------|--------|--------|-------|--------|
| Preprocessor | nd100-nd-bsd-cpp | cc/cpp/ | C source | Preprocessed C |
| Compiler | nd100-nd-bsd-ccom | cc/ccom/ + arch/nd100/ + mip/ | Preprocessed C | Raw assembly |
| Peephole | nd100-nd-bsd-cc2 | cc2/cc2.nd100.c | Raw assembly | Optimized assembly |
| Assembler | nd100-as | (external) | Assembly | Object file (.o) |
| Linker | nd100-ld | (external) | Object files | Executable (.out) |

---
[< Index](index.md) | [Index](index.md) | [Two-Pass Architecture >](02-two-pass.md)
