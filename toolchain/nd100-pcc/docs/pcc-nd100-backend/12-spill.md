# Spill Mechanism (Large Frame Overflow)

---
[< Char Pointer System](11-charptr.md) | [Index](index.md) | [Peephole Optimizer >](13-peephole.md)
---

When a function's stack frame exceeds the ND-100 8-bit displacement limit
(127 words), the compiler switches to a **static overflow spill** mechanism.

## How It Works

1. `prologue()` detects that `p2maxautooff` exceeds the near-zone limit
2. It allocates a `.bss` static area (`LL<n>_ovf`) for far-zone variables
3. `adrput()` redirects OREG nodes with far B-relative offsets to
   `i [.word LL<n>_ovf+offset]` (P-relative indirect)

## Key Variables

| Variable | Type | Description |
|----------|------|-------------|
| `spill_active` | int | Nonzero when spill mode is active |
| `spill_near_limit` | int | Maximum absolute offset in the near zone |
| `spill_label` | int | Label number for the overflow area |
| `spill_p2max` | int | p2maxautooff when spill was set up |

## Limitations

- **Recursive functions**: Cannot use static spill because the static area would
  be shared between call instances. `is_self_recursive()` detects this.
- **Timing**: `spill_active` must be computed early in `myreader()` so that
  `offstar()` and `notoff()` can accept far-zone OREGs during register allocation.

---
[< Char Pointer System](11-charptr.md) | [Index](index.md) | [Peephole Optimizer >](13-peephole.md)
