# ND-100 Register Model

---
[< Operators & Types](08-operators.md) | [Index](index.md) | [OREG Formation >](10-oreg.md)
---

The ND-100 has 7 programmer-visible registers. PCC can allocate 4 of them
(A, D, T, X) for expression evaluation. B and L are reserved for the
stack frame. P is the program counter. The 4 allocatable registers form
overlapping pairs and triples that are critical for register allocation.

```mermaid
block-beta
    columns 7
    A["A"]:1
    D["D"]:1
    T["T"]:1
    X["X"]:1
    B["B"]:1
    L["L"]:1
    P["P"]:1
    AD["AD pair\n32-bit long"]:2
    TX["TX pair\nchar* ptr"]:2
    BLP["B, L, P\nframe + PC"]:3
    ADT["ADT triple\n48-bit float"]:3
    space:4

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style D fill:#E3F2FD,stroke:#0D47A1,color:#000
    style T fill:#E3F2FD,stroke:#0D47A1,color:#000
    style X fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F2F1,stroke:#00695C,color:#000
    style L fill:#E0F2F1,stroke:#00695C,color:#000
    style P fill:#E0F2F1,stroke:#00695C,color:#000
    style AD fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style TX fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style BLP fill:#E0F2F1,stroke:#00695C,color:#000
    style ADT fill:#FFF3E0,stroke:#E65100,color:#000
```

**Color key:** Blue = CLASSA (allocatable singles), Purple = CLASSB (allocatable pairs), Orange = CLASSC (allocatable triple), Teal = non-allocatable (frame/PC).

## Register Details

| Register | Number | Class | Size | Usage |
|----------|--------|-------|------|-------|
| A | 0 | CLASSA | 16-bit | Accumulator, MSW of AD pair |
| D | 1 | CLASSA | 16-bit | LSW of AD pair |
| T | 2 | CLASSA | 16-bit | MSW of TX pair, part of ADT triple |
| X | 3 | CLASSA | 16-bit | Index, LSW of TX pair |
| L | 4 | - | 16-bit | Return address / link (not allocatable) |
| B | 5 | - | 16-bit | Frame pointer (not allocatable) |
| P | 6 | - | 16-bit | Program counter (not allocatable) |
| AD | 7 | CLASSB | 32-bit | Long words (A=MSW, D=LSW) |
| ADT | 8 | CLASSC | 48-bit | Float/double (T,A,D) |
| TX | 9 | CLASSB | 32-bit | Char pointer (T=word addr, X=byte offset) |

## Register Overlap

Allocating a pair/triple **consumes** its component registers:

- Allocating **AD** locks out A, D, and ADT
- Allocating **TX** locks out T, X, and ADT
- Allocating **ADT** locks out A, D, T, AD, and TX
- **2 CLASSB pairs = all 4 CLASSA registers consumed** -> zero free

This is why char pointer expressions can cause COLORMAP failures.

## Return Registers

| C Type | Return Register |
|--------|----------------|
| int, unsigned, pointer | A (RegA) |
| long, unsigned long | AD (RegAD) |
| float, double | ADT (RegADT) |
| char* | TX (RegTX) |

---
[< Operators & Types](08-operators.md) | [Index](index.md) | [OREG Formation >](10-oreg.md)
