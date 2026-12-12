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

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#E3F2FD', 'primaryBorderColor': '#0D47A1','secondaryColor': '#E0F7FA', 'secondaryBorderColor': '#00838F','tertiaryColor': '#F3E5F5', 'tertiaryBorderColor': '#7B1FA2'}}}%%
sequenceDiagram
    participant C as Caller
    participant F as Callee Entry
    participant S as csav
    participant B as Function Body
    participant R as cret
    Note over C: Store args at<br/>B-(NNN+1)..B-(NNN+n)
    C->>F: jpl i [.word _func]
    Note over F: ldt [.word NNN]<br/>copy sl da
    F->>S: jpl i [.word csav]
    Note over S: Compute new_B =<br/>old_B - caller_NNN - 3
    Note over S: Store old_B, ret_addr,<br/>callee_NNN in frame
    Note over S: B = new_B
    S->>B: exit (skip .word, jmp Lcode)
    Note over B: Execute function<br/>locals at B-7..<br/>args at B+2..
    B->>R: jmp i [.word cret]
    Note over R: A = return value<br/>Restore B, L from frame
    R->>C: exit (PC = saved L)
```

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#E3F2FD', 'primaryBorderColor': '#0D47A1'}}}%%
block-beta
    columns 1
    block:caller["Caller Frame"]
        columns 3
        ca["arg area"] cb["B-(NNN+1)"]:1 cc["Outgoing args for callee"]:1
    end
    block:header["Frame Header (stored by csav)"]
        columns 3
        h0["saved B"] h1["B+0"]:1 h2["Previous frame pointer"]:1
        h3["saved L"] h4["B+1"]:1 h5["Return address"]:1
        h6["NNN"] h7["B-1"]:1 h8["Frame size word"]:1
    end
    block:near["Near Zone (direct ,b N)"]
        columns 3
        n0["pad"] n1["B-2"]:1 n2["Absorbs STD ,b -3 D word"]:1
        n3["scratch"] n4["B-3..B-5"]:1 n5["Far-access pointer/address/value"]:1
        n9["_ovno"] n10["B-6"]:1 n11["Overlay number (kernel)"]:1
        n6["locals"] n7["B-7..B-127"]:1 n8["User variables (direct ,b N)"]:1
    end
    block:far["Far Zone (indirect: op i ,b -3)"]
        columns 3
        f0["far locals"] f1["beyond -128"]:1 f2["Address computed into B-3, then op i ,b -3"]:1
    end
    block:args["Outgoing Arg Area"]
        columns 3
        a0["call args"] a1["B-(NNN+1)"]:1 a2["Next callee reads as B+2"]:1
    end
    style caller fill:#E3F2FD,stroke:#0D47A1
    style header fill:#E8F5E9,stroke:#2E7D32
    style near fill:#E0F7FA,stroke:#00838F
    style far fill:#FFF3E0,stroke:#E65100
    style args fill:#F3E5F5,stroke:#7B1FA2
```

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
| B-2 | (pad) | Absorbs the D word of `std ,b -3` so it cannot hit _ovno |
| B-3 | far_ptr | Far-access scratch: computed address |
| B-4 | far_addr | Far-access scratch: address save |
| B-5 | far_save | Far-access scratch: value save |
| B-6 | _ovno | Saved overlay number (kernel only) |
| B-7 | local 0 | First user local (NEAR zone, direct `,b N`; AUTOINIT=96) |
| B-8 | local 1 | |
| ... | ... | Direct `,b N` down to -128 (8-bit signed limit) |
| beyond -128 | far local | FAR zone: still on the stack; reached through `op i ,b -3` after an address preamble |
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
