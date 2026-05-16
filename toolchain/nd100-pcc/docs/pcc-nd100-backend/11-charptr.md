# Char Pointer System

---
[< OREG Formation](10-oreg.md) | [Index](index.md) | [Spill Mechanism >](12-spill.md)
---

The ND-100 is a **word-addressed** machine. Bytes don't have native addresses.
Char pointers require special 2-word representation and runtime helpers.

## char* Representation

```mermaid
flowchart LR
    subgraph CharPtr["char* (2 words)"]
        T["T register\nWord address"]
        X["X register\nByte offset (0 or 1)"]
    end
    subgraph Mem["Memory word"]
        HI["High byte\n(offset 0)"]
        LO["Low byte\n(offset 1)"]
    end
    T -->|"points to"| Mem
    X -->|"selects"| HI
    X -->|"selects"| LO

    style T fill:#E3F2FD,stroke:#0D47A1,color:#000
    style X fill:#E3F2FD,stroke:#0D47A1,color:#000
    style HI fill:#E8F5E9,stroke:#2E7D32,color:#000
    style LO fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Byte Access Instructions

| Instruction | Operation | Description |
|-------------|-----------|-------------|
| `lbyt` | `A = mem[T][X]` | Load byte selected by T (word addr) and X (byte index) |
| `sbyt` | `mem[T][X] = A` | Store byte from A to location selected by T,X |

## Runtime Helpers

| Function | Operation | Description |
|----------|-----------|-------------|
| `cptr_add` | `TX += n` | Add integer to char pointer |
| `cptr_sub` | `TX -= n` | Subtract integer from char pointer |

## Register Pressure Problem

Each char pointer needs a CLASSB pair (TX or AD). With only 2 CLASSB pairs
available, expressions with multiple char pointers can exhaust registers.

**COLORMAP** checks if the register interference graph can be colored. When it
cannot (too many live CLASSB values), compilation fails.

## classb_reduce() Levels

The `classb_reduce()` function in `arch/nd100/local.c` extracts sub-expressions
to TEMPs to reduce register pressure:

- **Level 1** (line 1051): (see source)
- **Level 2** (line 1057): (see source)
- **Level 1** (line 1468): (see source)
- **Level 2** (line 1475): (see source)
- **Level 3** (line 1503): (see source)
- **Level 1** (line 1518): (see source)
- **Level 2** (line 1581): (see source)
- **Level 3** (line 1637): (see source)

---
[< OREG Formation](10-oreg.md) | [Index](index.md) | [Spill Mechanism >](12-spill.md)
