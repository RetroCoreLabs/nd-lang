# Large Frame Support (Far-Zone Indirect Access)

---
[< Char Pointer System](11-charptr.md) | [Index](index.md) | [Peephole Optimizer >](13-peephole.md)
---

When a function's stack frame exceeds the ND-100 8-bit displacement limit
(127 words), variables in the **far zone** are accessed via indirect B-relative
addressing (`op i ,b -3`). The frame stays entirely on the stack (re-entrant).

## Stack Frame Layout

```
              Offset from B
  +-----------+---------+--------------------------------------
  | argN      | B + N+1 |  Additional arguments
  | arg0      | B + 2   |  First argument
  | saved ret | B + 1   |  Return address
  | saved B   | B + 0   |  Previous frame pointer
  +-----------+---------+--------------------------------------
  | NNN       | B - 1   |  Frame size (16-bit, stored by csav)
  | _ovno     | B - 2   |  Saved overlay number (kernel)
  | far_ptr   | B - 3   |  Far-access scratch pointer
  | far_save  | B - 4   |  Far-access value save
  | far_addr  | B - 5   |  Far-access address save
  +-----------+---------+-- AUTOINIT boundary (5 words) -------
  | local 0   | B - 6   |  First user local              NEAR
  | local 1   | B - 7   |                                ZONE
  | ...       |         |  (direct ,b N access)
  +-----------+---------+-- spill_near_limit boundary ----------
  | far local | B-K-6   |  Far-zone locals               FAR
  | ...       |         |  (indirect via B[-3])          ZONE
  | last local| B-M-5   |
  +-----------+---------+--------------------------------------
  | arg area  | B-(NNN+1)| stkcallpos (outgoing call args)
  +-----------+---------+--------------------------------------
```

## How Far Access Works

For each far-zone access, the compiler emits a multi-instruction preamble:

1. Compute target address: `copy sb da; add [.word offset]`
2. Store in scratch slot: `sta ,b -3`
3. Access through it: `op i ,b -3`

For loads into T/X (where A might be live), A is saved to B[-4] first
and restored after the address computation.

For stores, the first instruction of the sequence saves the value to B[-3],
then the preamble computes the address into B[-4], restores the value,
and stores through the indirect pointer.

## Key Variables

| Variable | Type | Description |
|----------|------|-------------|
| `spill_active` | int | Nonzero when frame exceeds 127 words |
| `spill_near_limit` | int | Max absolute offset for direct ,b access (typically 119) |
| `spill_p2max` | int | p2maxautooff at spill setup |

## Re-Entrancy

The frame is entirely on the stack. Each function invocation gets its own
copy of all locals (near AND far). If a kernel function calls `sleep()` and
another process enters the same function, both have separate stack frames.
No shared static state. Safe for recursive functions.

## Performance

| Access | Near zone | Far zone |
|--------|-----------|----------|
| Load A | 1 instr | 4 instr |
| Load T/X | 1 instr | 6 instr |
| Store A | 1 instr | 6 instr |
| Store double | 1 instr | 6 instr |

Functions with NNN <= 127 have no far-zone accesses (zero overhead).

## Detection Timing

`spill_active` is computed early in `myreader()` so that `offstar()` and
`notoff()` can accept far-zone OREGs during register allocation. The actual
NNN emission happens later in `prologue()` with the true (unclamped) value.

---
[< Char Pointer System](11-charptr.md) | [Index](index.md) | [Peephole Optimizer >](13-peephole.md)
