# PCC Glossary

---
[< Register Strategy](14-regstrategy.md) | [Index](index.md) | End >
---

| Term | Definition |
|------|------------|
| **CLASSB** | Register class for 32-bit pairs (AD, TX). Used for long and char*. |
| **CLASSA** | Register class for 16-bit singles (A, D, T, X). |
| **CLASSC** | Register class for 48-bit triples (ADT). Used for float/double. |
| **COLORMAP** | Function that checks if register allocation is feasible for a given set of live values. |
| **Cookie** | Bitmask specifying where a result should be computed (FOREFF, INAREG, etc.). |
| **clocal()** | Pass 1 machine-dependent tree transformation hook. |
| **expand()** | Function that interprets template assembly strings and emits actual assembly. |
| **FOREFF** | Cookie meaning compute for side effects only (discard result). |
| **geninsn()** | Recursive function that matches IR trees to templates and generates instructions. |
| **IR** | Intermediate Representation - the tree nodes passed from pass 1 to pass 2. |
| **Literal fence** | A jump instruction that forces the assembler to dump pending .word literal pool entries. |
| **NEEDS** | Template constraint specifying register requirements for an instruction. |
| **OREG** | Offset+Register addressing mode. On ND-100, typically B-relative (`,b offset`). |
| **Rewrite** | Code telling PCC which operand register holds the result after template expansion. |
| **Shape** | Classification of where an operand currently lives (SAREG, SOREG, SNAME, etc.). |
| **SNAME** | Shape for global/static variables accessed by name. |
| **SOREG** | Shape for variables accessed via register+offset (stack variables). |
| **Spill** | Mechanism for handling stack frames larger than 127 words via static overflow area. |
| **Template** | An entry in table.c that maps an IR pattern to ND-100 assembly. |
| **rmove()** | Function that emits COPY instructions when the allocator moves a value between registers. |
| **Register emulation** | Strategy of treating non-orthogonal registers as general-purpose, then cleaning up with a peephole optimizer. |
| **Zzzcode** | Custom code generation routine called from template assembly strings via `ZX` notation. |

---
[< Register Strategy](14-regstrategy.md) | [Index](index.md) | End >
