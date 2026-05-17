# Large Frame Support (Far-Zone Indirect Access)

---
[< Char Pointer System](11-charptr.md) | [Index](index.md) | [Peephole Optimizer >](13-peephole.md)
---

When a function's stack frame exceeds the ND-100 8-bit displacement limit
(127 words), variables in the **far zone** are accessed via indirect B-relative
addressing (`op i ,b -3`). The frame stays entirely on the stack (re-entrant).

## csav Calling Convention

Every C function uses the csav/cret prologue/epilogue pair.
The caller prepares arguments, then the callee executes a 4-instruction
prologue that calls csav to set up the frame.

### Prologue (caller + callee entry)

| Step | Instruction | Purpose |
|------|-------------|---------|
| 1 | Caller pushes args at B-(NNN+1)..B-(NNN+nargs) | Arguments placed by caller before call |
| 2 | `jpl i [.word _func]` | Call the function (L = return addr) |
| 3 | `ldt [.word NNN]` | Load frame size into T (P-relative, I-space safe) |
| 4 | `copy sl da` | Save return address in A |
| 5 | `jpl i [.word csav]` | Jump to csav (L = addr of .word NNN) |
| 6 | `.word NNN` | Frame size literal (backward compat, skipped by csav) |
| 7 | `jmp Lcode` | Literal fence / jump to function body |

### csav internals

| Step | Code | Effect |
|------|------|---------|
| 1 | `copy sa dd` | D = return address |
| 2 | `lda ,b -1` | A = caller's NNN |
| 3 | A += 3 (3x rinc) | A = caller_NNN + 3 |
| 4 | `copy sb dx; rsub sa dx` | X = old_B - (caller_NNN+3) = new_B |
| 5 | `sta ,x 0` | new_B[0] = old_B (save frame pointer) |
| 6 | `sta ,x 1` | new_B[1] = return address |
| 7 | `sta ,x -1` | new_B[-1] = callee_NNN (frame size) |
| 8 | `copy sx db` | B = new_B |
| 9 | L += 1, exit | Skip .word NNN, resume at jmp Lcode |

### cret (function return)

| Step | Code | Effect |
|------|------|---------|
| 1 | `copy sa dt` | T = return value (save A) |
| 2 | `lda ,b 1; copy sa dl` | L = saved return address |
| 3 | `lda ,b 0; copy sa db` | B = saved old B (restore caller frame) |
| 4 | `copy st da; exit` | A = return value, PC = L |

## Stack Frame Layout

After csav completes, B points to the new frame. All offsets are relative
to B. Positive offsets are arguments (placed by the caller). Negative offsets
are the frame header and local variables.

| Offset | Content | Notes |
|--------|---------|-------|
| B+N+1 | argN | Last argument (rightmost) |
| ... | ... | Additional arguments |
| B+2 | arg0 | First argument (char* args take 2 words) |
| B+1 | saved L | Return address (stored by csav) |
| B+0 | saved B | Previous frame pointer (stored by csav) |
| B-1 | NNN | Frame size in words (stored by csav) |
| B-2 | (reserved) | Overlay number slot (kernel use) |
| B-3 | (scratch) | Spill scratch pointer |
| B-4 | (scratch) | Spill value save |
| B-5 | (scratch) | Spill address save |
| B-6 | local 0 | First user local (NEAR zone, direct `,b N`) |
| B-7 | local 1 | |
| ... | ... | Up to B-128 (8-bit signed limit) |
| B-(spill+6) | far local | FAR zone: redirected to static BSS _ovf |
| ... | ... | |
| B-(NNN+1) | arg area | Outgoing call arguments (stkcallpos) |

**Frame placement:** csav computes `new_B = old_B - caller_NNN - 3`.
This places the callee frame directly below the caller's outgoing argument
area, so callee B+2 = the first argument the caller stored.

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
