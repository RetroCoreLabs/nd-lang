# cc2 Peephole Optimizer

---
[< Spill Mechanism](12-spill.md) | [Index](index.md) | [Register Strategy >](14-regstrategy.md)
---

The peephole optimizer (`cc2/cc2.nd100.c`) is a stdin/stdout filter that
runs between ccom and the assembler. It reads raw assembly, applies
pattern-based optimizations per-function, and outputs improved assembly.

```mermaid
flowchart TD
    A["Read function\n#BEGFTN..#ENDFTN"] --> B["movecon()\nMove literals to pool"]
    B --> C["optfence()\nRemove redundant\nfence jumps"]
    C --> D["optinsfence()\nInsert fences for\nlong literal runs"]
    D --> E["optload()\nStore-load\nforwarding"]
    E --> F["optdead()\nDead store\nelimination"]
    F --> G["printftn()\nOutput optimized asm"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#E0F7FA,stroke:#00838F,color:#000
    style D fill:#E0F7FA,stroke:#00838F,color:#000
    style E fill:#FFF3E0,stroke:#E65100,color:#000
    style F fill:#FFF3E0,stroke:#E65100,color:#000
    style G fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Optimization Passes

### readftn() (line 165)

Read assembly lines between #BEGFTN/#ENDFTN into linked list

### optfence() (line 617)

Remove redundant literal fence jumps where no .word literals pending

### optinsfence() (line 674)

Insert literal fence jumps every ~20 literal references to prevent out-of-range

### optload() (line 815)

Store-load forwarding: remove redundant load after store to same B-relative offset

### optdead() (line 910)

Dead store elimination: remove store if followed by another store to same location with no read

### movecon() (line 328)

Move literal constants from inline .word to end-of-function literal pool

## Important Exclusions

- `std`/`ldd` (double-word instructions) are excluded from store-load forwarding
  because they touch TWO consecutive offsets
- `stf`/`ldf` (triple-word float instructions) are similarly excluded
- Flow control instructions (`jmp`, `jpl`, `skp`, `bskp`) break optimization
  windows

---
[< Spill Mechanism](12-spill.md) | [Index](index.md) | [Register Strategy >](14-regstrategy.md)
