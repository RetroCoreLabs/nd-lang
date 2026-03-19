# ND-100 Register Model

---
[< Operators & Types](08-operators.md) | [Index](index.md) | [OREG Formation >](10-oreg.md)
---

The ND-100 has a small register file with overlapping pairs and triples.
Understanding this overlap is critical for register allocation.

```mermaid
block-beta
    columns 4
    A["A (RegA=0)\nCLASSA"]:1
    D["D (RegD=1)\nCLASSA"]:1
    T["T (RegT=2)\nCLASSA"]:1
    X["X (RegX=3)\nCLASSA"]:1
    AD["AD (RegAD=7) - CLASSB pair\n32-bit long, char*"]:2
    TX["TX (RegTX=9) - CLASSB pair\nchar* byte pointer"]:2
    ADT["ADT (RegADT=8) - CLASSC triple\n48-bit floating point"]:3
    space:1

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style D fill:#E3F2FD,stroke:#0D47A1,color:#000
    style T fill:#E3F2FD,stroke:#0D47A1,color:#000
    style X fill:#E3F2FD,stroke:#0D47A1,color:#000
    style AD fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style TX fill:#F3E5F5,stroke:#7B1FA2,color:#000
    style ADT fill:#FFF3E0,stroke:#E65100,color:#000
```

## Register Details

| Register | Number | Class | Size | Usage |
|----------|--------|-------|------|-------|
| A | 0 | CLASSA | 16-bit | Accumulator, MSW of AD pair |
| D | 1 | CLASSA | 16-bit | LSW of AD pair |
| T | 2 | CLASSA | 16-bit | MSW of TX pair, part of ADT triple |
| X | 3 | CLASSA | 16-bit | Index, LSW of TX pair |
| L | 4 | - | 16-bit | Frame pointer temp (not allocatable) |
| B | 5 | - | 16-bit | Frame pointer (not allocatable) |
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
