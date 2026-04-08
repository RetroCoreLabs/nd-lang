# How PCC Picks Templates (Matching Algorithm)

---
[< Two-Pass Architecture](02-two-pass.md) | [Index](index.md) | [Template Reference >](04-templates.md)
---

When pass 2 needs to generate code for a tree node, it searches `table.c`
for the best matching template. This section explains that algorithm.

## The qtable Fast Path

At build time, `mip/mkext.c` generates `qtable[]` -- an index that maps each
operator code to the subset of templates that handle it. This avoids scanning
all ~213 templates for every node.

## Matching Entry Points

Five functions in `mip/match.c` handle different node categories:

| Function | Node Type | Example |
|----------|-----------|--------|
| `findops()` | Binary operators | PLUS, MINUS, MUL, AND |
| `findasg()` | Assignments | ASSIGN |
| `findumul()` | Dereferences | UMUL |
| `findleaf()` | Leaf nodes | NAME, ICON, REG, OREG |
| `finduni()` | Unary operators | SCONV, UMINUS, COMPL |

## Matching Algorithm

```mermaid
flowchart TD
    A["Node arrives with\noperator + cookie"] --> B["Look up qtable[op]\nGet candidate list"]
    B --> C{"For each\ncandidate"}
    C --> D["Check cookie\n(FOREFF/INAREG/etc)"]
    D -->|"no match"| C
    D -->|"match"| E["Check types\nttype(left) + ttype(right)"]
    E -->|"no match"| C
    E -->|"match"| F["Check shapes\ntshape(left) + tshape(right)"]
    F -->|"no match"| C
    F -->|"match"| G["Score: SRDIR=1\nSROREG=2, SRREG=3"]
    G --> H["Pick lowest\nscore template"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#FFF3E0,stroke:#E65100,color:#000
    style D fill:#E0F7FA,stroke:#00838F,color:#000
    style E fill:#E0F7FA,stroke:#00838F,color:#000
    style F fill:#E0F7FA,stroke:#00838F,color:#000
    style G fill:#E8F5E9,stroke:#2E7D32,color:#000
    style H fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Shape Scoring

Templates are scored by how much work is needed to make operands fit:

| Score | Constant | Meaning |
|-------|----------|---------|
| 1 | SRDIR | Direct match (operand already in right shape) |
| 2 | SROREG | Can convert to OREG (call offstar) |
| 3 | SRREG | Must load into register (call geninsn recursively) |

## Shape Conversion

When a template needs an operand in a shape it's not currently in:

- **SRREG**: `geninsn()` is called recursively to compute the operand into a register
- **SROREG**: `offstar()` (in `arch/nd100/order.c`) converts UMUL addresses to OREG form
- **NEEDS constraints** are checked during register allocation, not during matching

---
[< Two-Pass Architecture](02-two-pass.md) | [Index](index.md) | [Template Reference >](04-templates.md)
