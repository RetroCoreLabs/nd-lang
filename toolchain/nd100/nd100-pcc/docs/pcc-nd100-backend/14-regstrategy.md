# Register Emulation Strategy

---
[< Peephole Optimizer](13-peephole.md) | [Index](index.md) | [Glossary >](glossary.md)
---

The ND-100 has a non-orthogonal register file: arithmetic is tied to the A
accumulator, byte operations require the TX pair, and long operations need the
AD pair.  PCC's code generator expects general-purpose registers where any
operation can use any register.  This chapter documents the three-layer strategy
that bridges this gap.

## The Three-Layer Strategy

```mermaid
flowchart LR
    A["PCC Register\nAllocator\n(general-purpose)"] -->|"emits liberal\nCOPY instructions"| B["ccom\nCode Generation\n(215 templates)"]
    B -->|"assembly with\nredundant copies"| C["cc2\nPeephole Optimizer\n(6 rules)"]
    C -->|"cleaned assembly"| D["ND-100\nAssembly"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#FFF3E0,stroke:#E65100,color:#000
    style D fill:#E8F5E9,stroke:#2E7D32,color:#000
```

**Layer 1 -- Pretend registers are general-purpose.**  The backend declares
all four single-word registers (A, D, T, X) as equivalent CLASSA temporaries.
PCC's allocator assigns registers freely without knowing that, for example,
only A can be used for arithmetic.

**Layer 2 -- Emit COPY instructions.**  When a value ends up in the wrong
register, the backend emits ND-100 `copy` instructions to swap it into place.
This happens both in templates (32 of 215 contain `copy`) and in `rmove()`
(local2.c:2999), which PCC calls whenever the allocator needs a register-to-register
move.

**Layer 3 -- Clean up in cc2.**  The peephole optimizer removes redundant
copies by converting store-load pairs into direct register moves (optload),
eliminating dead stores (optdead), and removing unnecessary literal fence
jumps (optfence).

## How Registers Are Presented to PCC

The `RSTATUS` array in macdefs.h declares which registers are allocatable
and what class they belong to:

| Register | Number | Class | Role | Allocatable |
|----------|--------|-------|------|-------------|
| A  | 0 | CLASSA | Accumulator (arithmetic) | Yes |
| D  | 1 | CLASSA | Data register (div remainder) | Yes |
| T  | 2 | CLASSA | Tag / char ptr word addr | Yes |
| X  | 3 | CLASSA | Index / char ptr byte offset | Yes |
| L  | 4 | --     | Link (return addr) | No |
| B  | 5 | --     | Frame pointer | No |
| AD | 7 | CLASSB | 32-bit long pair | Yes |
| TX | 9 | CLASSB | char* byte pointer pair | Yes |
| ADT| 8 | CLASSC | 48-bit float triple | Yes |

The `ROVERLAP` table tells PCC which registers conflict: allocating AD
consumes both A and D; allocating TX consumes both T and X.  The critical
constraint is that **2 CLASSB pairs exhaust all 4 CLASSA registers**, leaving
none for scratch values.

## The rmove() Copy Emitter

When PCC's register allocator decides a value must move from one register
to another, it calls `rmove()` (local2.c:2999).  This function
emits the ND-100 `copy` instruction:

| Move Type | Instructions Emitted | Example |
|-----------|---------------------|---------|
| CLASSA to CLASSA | `copy sR dS` | `copy sa dd` (A to D) |
| CLASSB to CLASSB | `copy sM dN` + `copy sL dK` | `copy sa dt` + `copy sd dx` (AD to TX) |
| Frame pointer (B) | *(ignored)* | OREG base, template handles load |

CLASSB pair copies require **two** instructions because the ND-100 `copy`
instruction moves one word at a time.  For AD-to-TX: first copy A to T
(MSW), then copy D to X (LSW).

## Templates That Emit COPY Instructions

Of the 215 code generation templates, **32** contain explicit `copy`
instructions in their assembly strings.  These fall into several categories:

| Category | Count | Why COPY Is Needed |
|----------|-------|-------------------------------|
| ASSIGN (reg-to-reg) | 3 | Value in wrong register for store |
| SCONV (type convert) | 1 | Size change requires different register class |
| PCONV (ptr convert) | 2 | Word ptr (CLASSA) vs char ptr (CLASSB) |
| Arithmetic | 7 | Result in A/D, needed elsewhere |
| OPLTYPE (load) | 4 | Register promotion (A-class to B-class) |

## Accumulator-Only Instructions

The ND-100 performs arithmetic through the A register.  The following
instructions modify A in-place, requiring COPY to move operands and results:

| Instruction | Operation | Result Register | Emitted By |
|-------------|-----------|-----------------|-----------|
| `radd` | A = A + operand | A | hopcode() PLUS |
| `rsub` | A = A - operand | A | hopcode() MINUS |
| `rmpy` | AD = A * operand | A (MSW), D (LSW) | templates |
| `rdiv` | A = A / operand, D = remainder | A (quot), D (rem) | templates |
| `rand` | A = A AND operand | A | hopcode() AND |
| `rora` | A = A OR operand | A | hopcode() OR |
| `rexo` | A = A XOR operand | A | hopcode() XOR |

**17 templates** use these accumulator instructions.  When the result
is needed in a register other than A (or the remainder from D), a `copy`
instruction transfers it.

## COLORMAP -- Register Allocation Feasibility

`COLORMAP()` (local2.c:3031) tells PCC's graph-coloring register allocator
whether a register assignment is feasible given the interference from
neighboring live values:

| Situation | CLASSA Colorable? | CLASSB Colorable? |
|-----------|-------------------|-------------------|
| No neighbors | Yes (4 free) | Yes (2 pairs free) |
| 1 CLASSB neighbor | Yes if <2 CLASSA neighbors | Yes if <=2 CLASSA neighbors |
| 2 CLASSB neighbors | **No** (all 4 AREG consumed) | Only if 0 CLASSA neighbors |
| 1 CLASSC neighbor | Only if 0 others | **No** |

The critical bottleneck: **2 simultaneous CLASSB values** (e.g., two live
char pointers) consume all four CLASSA registers, leaving none for scratch.
This is why `classb_reduce()` in clocal() extracts sub-expressions to
temporaries before register allocation sees them.

## Evaluation Ordering

`setorder()` (order.c:212) controls which side of a binary expression
is evaluated first, reducing register pressure:

| Rule | Direction | Rationale |
|------|-----------|----------|
| Comparison with constant | Right first | Pre-load constant into register for SKP |
| Left is SCONV | Left first | Complete type conversion before using result |
| One side CLASSB | CLASSB first | Claim register pair before CLASSA consumes individuals |

## Peephole Cleanup of Redundant Copies

The cc2 peephole optimizer ([13-peephole.md](13-peephole.md)) removes
redundant code introduced by liberal COPY emission:

| Pass | Pattern | Result |
|------|---------|--------|
| optload | `sta ,b N` then `lda ,b N` | Remove load (value already in A) |
| optload | `sta ,b N` then `ldd ,b N` | Replace load with `copy sa dd` |
| optdead | `sta ,b N` ... `sta ,b N` (no read) | Remove first store |
| optfence | `jmp L` then `L:` (no literals) | Remove no-op fence jump |

## Worked Example

Consider `int x = a + b;` where `a` is in memory and `b` is in D:

**Before cc2** (ccom output):
```
lda ,b -2        ; load a into A
radd sd da       ; A = A + D
sta ,b -3        ; store result to x
lda ,b -3        ; reload x (allocator wants it in A)
```

**After cc2** (optload removes redundant reload):
```
lda ,b -2        ; load a into A
radd sd da       ; A = A + D
sta ,b -3        ; store result to x
```

The store-load forwarding in optload detects that the `lda ,b -3`
immediately follows `sta ,b -3` with the same register and offset,
so the load is redundant and removed.

## Cost Model and Future Directions

PCC's template matching uses a simple cost model based on operand shapes:
register operands (SRDIR, cost 1) are preferred over memory operands
(SROREG, cost 2) which are preferred over operands that need register
allocation (SRREG, cost 3).  The template with the lowest total cost wins.

A more advanced approach would use instruction-level cost modeling,
where each ND-100 instruction has a cycle cost and the allocator finds
the minimum-cost register assignment for entire expression trees.  This
would reduce the number of COPY instructions emitted at the source,
rather than cleaning them up afterward.  However, PCC's architecture
does not support per-instruction cost functions, so the current
approach of liberal copies plus peephole cleanup is the pragmatic choice.

## Summary

| Metric | Count |
|--------|-------|
| Total templates | 215 |
| Templates with COPY | 32 (14%) |
| Templates with accumulator ops | 17 |
| cc2 optimization passes | 6 |
| CLASSA registers | 4 (A, D, T, X) |
| CLASSB pairs | 2 (AD, TX) |
| CLASSC triples | 1 (ADT) |

---
[< Peephole Optimizer](13-peephole.md) | [Index](index.md) | [Glossary >](glossary.md)
