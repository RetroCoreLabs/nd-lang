# ND100 Stack Frames and Calling Convention

How the PCC compiler creates, uses, and tears down stack frames on the
ND100, and why the L register is free for general-purpose use.

---

## Table of Contents

1. [Overview](#1-overview)
2. [Hardware vs Software Stack Frames](#2-hardware-vs-software-stack-frames)
3. [The Prologue Sequence Step by Step](#3-the-prologue-sequence-step-by-step)
4. [Stack Frame Layout](#4-stack-frame-layout)
5. [How the Frame is Used During Execution](#5-how-the-frame-is-used-during-execution)
6. [The Epilogue and Return](#6-the-epilogue-and-return)
7. [Proposed csav and cret Implementation](#7-proposed-csav-and-cret-implementation)
8. [Why L is Free Inside a Function](#8-why-l-is-free-inside-a-function)
9. [Register Pair Save via L -- Hardware Verification](#9-register-pair-save-via-l----hardware-verification)
10. [Enabling L as a General-Purpose Register](#10-enabling-l-as-a-general-purpose-register)
11. [Appendix: Instruction Reference](#11-appendix-instruction-reference)

---

## 1. Overview

The ND100 has **no hardware stack pointer register**. The stack pointer
lives in a memory location. The B register serves as the **frame pointer**,
and all local variables and arguments are accessed via B-relative
addressing (e.g., `,b -1`, `,b 2`).

Function calls use **JPL** (Jump and Link), which saves the return
address in the **L register**. Return from a subroutine uses **EXIT**
(`copy sl dp`), which copies L back to P (program counter).

Since JPL/EXIT only save/restore one return address (in L), nested calls
need a software mechanism to save and restore the full frame context.
This is the job of **csav** (call save) and **cret** (call return) --
runtime library routines that manage stack frames.

---

## 2. Hardware vs Software Stack Frames

The ND100 actually has **hardware** stack frame instructions: ENTR
(enter), LEAVE, and ELEAV (error leave). However, the PCC compiler
does **not** use them. Here is why:

### Hardware ENTR/LEAVE Frame Layout

The ENTR instruction creates a stack frame with this layout:

```
                Offset from B
                (decimal)
    +-----------+---------+
    | LINK      | B - 128 |  Return address
    | PREVB     | B - 127 |  Previous frame pointer
    | STP       | B - 126 |  Next stack frame pointer
    | SMAX      | B - 125 |  Stack limit address
    | (reserved)| B - 124 |  System use
    | ERRCODE   | B - 123 |  Error code (set by ELEAV)
    | ...       |         |
    | (122 unused words)  |
    | ...       |         |
    | locals    | B + 0   |  User variables start here
    | locals    | B + 1   |
    +-----------+---------+
```

Each ENTR frame reserves **128 words of overhead** below B for system
bookkeeping. On a machine with 64K words of memory, this is wasteful
for small C functions that only need a few words of local storage.

Source: `~/repos/nd100x/src/cpu/cpu_instr.c` lines 1562-1588

### Software csav/cret Frame Layout (Used by PCC)

The PCC compiler uses a compact frame inspired by the Nova's csav/cret:

```
                Offset from B
    +-----------+---------+----------------------------------------
    | argN      | B + N+1 |  Additional arguments (caller-placed)
    | arg0      | B + 2   |  First argument
    | saved ret | B + 1   |  Return address
    | saved B   | B + 0   |  Previous frame pointer
    +-----------+---------+  <-- B points here
    | NNN       | B - 1   |  Frame size (16-bit, stored by csav)
    | (pad)     | B - 2   |  Padding (absorbs STD ,b -3 D spill)
    | far_ptr   | B - 3   |  Far-access scratch pointer
    | far_addr  | B - 4   |  Far-access address save
    | far_save  | B - 5   |  Far-access value save
    | _ovno     | B - 6   |  Saved overlay number (kernel only)
    +-----------+---------+  <-- AUTOINIT boundary (6 words reserved)
    | local 0   | B - 7   |  First user local variable
    | local 1   | B - 8   |  Second user local variable
    | ...       |         |
    | local M   | B - M-6 |  Last local variable
    | arg area  | B-(NNN+1) = stkcallpos (outgoing call args)
    +-----------+---------+
```

Overhead: **6 words** per frame (return address, saved B, NNN, padding,
3 far-access scratch slots, _ovno).  The padding word at B[-2] absorbs
the D register spill from `std ,b -3` during far-zone double-word stores.
For functions with NNN <= 127, all locals are in the "near zone" and
accessed via single-instruction `,b N`.  For larger frames, far-zone
locals use indirect B-relative (see
[nd100-large-frames.md](nd100-large-frames.md) for details).

Source: `toolchain/nd100/nd100-pcc/arch/nd100/local2.c` prologue(),
`toolchain/nd100/nd100-pcc/arch/nd100/macdefs.h` AUTOINIT,
Nova model in `toolchain/nd100/nd100-pcc/arch/nova/README`

### Why Not ENTR/LEAVE?

| Aspect | ENTR/LEAVE | csav/cret |
|--------|-----------|-----------|
| Frame overhead | 128 words | 2 words |
| Stack overflow check | Built-in (SMAX) | Must be manual |
| Error handling | ELEAV sets ERRCODE | Not built-in |
| Speed | Single instruction | ~10 instruction routine |
| Memory efficiency | Poor for small functions | Excellent |
| C compatibility | Awkward -- locals at B+0 up | Natural -- locals at B-1 down |

The ENTR model was designed for ND100's native programming environment
(SINTRAN III, Nord-PL). The csav/cret model is standard for C compilers
targeting word-addressed machines (PCC Nova, PCC PDP-10).

---

## 3. The Prologue Sequence Step by Step

Every function generated by the PCC compiler begins with this
three-instruction sequence:

```asm
_funcname:
    copy sl da                  ; Step 1
    jpl i [.word csav ]        ; Step 2
    .word NN                    ; Step 3 (inline parameter)
```

Let us trace through exactly what happens at each step.

### Step 1: `copy sl da`

**What it does:** Copies the L register into the A register.

**Why:** The calling function used JPL to call us. JPL set L to the
return address (the address of the instruction after the JPL in the
caller). We need to save this return address, but the next instruction
(JPL to csav) will **overwrite L**. So we stash it in A first.

**Register state after Step 1:**
```
A = caller's return address (was in L)
L = caller's return address (unchanged, about to be overwritten)
B = caller's frame pointer (unchanged)
```

### Step 2: `jpl i [.word csav ]`

**What it does:** JPL (Jump and Link) performs two actions atomically:
1. Saves the current P (program counter) into L
2. Jumps to the address stored at the word following the instruction
   (indirect addressing via `i [.word csav]`)

After this instruction executes, P points into the csav routine, and
L points to the `.word NN` line (the instruction after the JPL).

**Register state after Step 2:**
```
A  = caller's return address (preserved from Step 1)
L  = address of the .word line (csav's "return address")
B  = caller's frame pointer (unchanged)
P  = start of csav routine
```

### Step 3: `.word NN` (inline parameter)

This is **not an instruction** -- it is data. It is the number of words
to allocate below B for local variables and outgoing call arguments.
csav reads this value by dereferencing L (which points to it after the
JPL).

**How csav reads it:** csav copies L to a register that supports
memory addressing (e.g., T), then loads the word at that address:
```asm
; Inside csav:
    copy sl dt          ; T = L (address of .word)
    lda ,t 0            ; A_temp = Mem[T] = frame size NN
```

After reading the inline parameter, csav increments past it so that
when execution returns from csav, it resumes at the first real
instruction of the function body (L+1 past the .word).

---

## 4. Stack Frame Layout

Here is the complete layout, using `_putstr` from
`toolchain/nd100/nd100-pcc/tests/nd100/hello.expected` as the example.
putstr has frame size `.word 03` (3 local words) and takes a `char *`
argument (2 words: T=word base at B+2, X=byte offset at B+3).

```mermaid
block-beta
    columns 3
    block:header:3
        columns 1
        h["Stack Frame Layout for _putstr (frame size = 3)"]
    end
    space:3
    a1["B + 3"] a2["X component of char* s"] a3["arg word 1 (byte offset)"]
    b1["B + 2"] b2["T component of char* s"] b3["arg word 0 (word base)"]
    c1["B + 1"] c2["Saved return address"] c3["From A register (caller ret addr)"]
    d1["B + 0"] d2["Saved old B"] d3["Caller frame pointer"]
    e1["B - 1"] e2["local / temp 1"] e3["Used by compiler for temporaries"]
    f1["B - 2"] f2["local / temp 2"] f3["Used for T,X pair save"]
    g1["B - 3"] g2["call arg space"] g3["Outgoing arg for _putch"]

    style a1 fill:#E3F2FD,stroke:#0D47A1
    style a2 fill:#E3F2FD,stroke:#0D47A1
    style a3 fill:#E3F2FD,stroke:#0D47A1
    style b1 fill:#E3F2FD,stroke:#0D47A1
    style b2 fill:#E3F2FD,stroke:#0D47A1
    style b3 fill:#E3F2FD,stroke:#0D47A1
    style c1 fill:#E8F5E9,stroke:#2E7D32
    style c2 fill:#E8F5E9,stroke:#2E7D32
    style c3 fill:#E8F5E9,stroke:#2E7D32
    style d1 fill:#E8F5E9,stroke:#2E7D32
    style d2 fill:#E8F5E9,stroke:#2E7D32
    style d3 fill:#E8F5E9,stroke:#2E7D32
    style e1 fill:#FFF3E0,stroke:#E65100
    style e2 fill:#FFF3E0,stroke:#E65100
    style e3 fill:#FFF3E0,stroke:#E65100
    style f1 fill:#FFF3E0,stroke:#E65100
    style f2 fill:#FFF3E0,stroke:#E65100
    style f3 fill:#FFF3E0,stroke:#E65100
    style g1 fill:#F3E5F5,stroke:#7B1FA2
    style g2 fill:#F3E5F5,stroke:#7B1FA2
    style g3 fill:#F3E5F5,stroke:#7B1FA2
    style h fill:#E0F7FA,stroke:#00838F
```

### How the Sizes are Calculated

From the compiler source (`toolchain/nd100/nd100-pcc/arch/nd100/local2.c`
line 56):

```c
printf("    .word 0%o\n", p2maxautooff + maxargsz);
```

- **p2maxautooff**: Number of words needed for local variables and
  compiler temporaries.
- **maxargsz**: Maximum number of words needed for arguments in any
  function call made by this function.
- The frame size is their sum.

**Verification with hello.expected:**

| Function | p2maxautooff | maxargsz | Frame size | Explanation |
|----------|-------------|----------|------------|-------------|
| `_putch` | 1 | 0 | `.word 01` | 1 local (tv), no outgoing calls with args |
| `_putstr`| 2 | 1 | `.word 03` | 2 temps (for char* ops), 1 word for putch arg |
| `_main`  | 0 | 2 | `.word 02` | 0 locals, 2 words for putstr char* arg |

### Offset Convention

From `toolchain/nd100/nd100-pcc/arch/nd100/macdefs.h`:
```c
#define AUTOINIT    96      /* 6 words reserved: NNN, pad, 3 scratch, _ovno */
#define ARGINIT     32      /* args start at offset 32 bits = 2 words from B */
```

- **ARGINIT = 32** (bits) = 2 words. Arguments start at B+2 because
  B+0 and B+1 are used by the saved frame info.
- **AUTOINIT = 96** (bits) = 6 words. Six words are reserved below B
  for the frame header (NNN at B[-1], padding at B[-2], three far-access
  scratch slots at B[-3] through B[-5], and _ovno at B[-6]).  User local
  variables start at B[-7] and grow downward.  The padding word at B[-2]
  absorbs the D register spill when `std ,b -3` is used for far-zone
  double-word stores (long, char*).

---

## 5. How the Frame is Used During Execution

### Accessing Arguments

Arguments from the caller are at **positive** offsets from B, starting
at B+2:

```asm
; In _putstr: loading the char* argument (s)
    ldt ,b 2            ; T = word base of s (first word of arg)
    ldx ,b 3            ; X = byte offset of s (second word of arg)

; In _putch: loading the int argument (d)
    lda ,b 2            ; A = d (single word arg)
```

### Accessing Local Variables

Locals are at **negative** offsets from B:

```asm
; In _putch: store to local variable tv
    sta ,b -1           ; Mem[B-1] = A (store int to first local)

; In _putstr: save a char* temp (2 words)
    std ,b -2           ; Mem[B-2],Mem[B-1] = A,D (store AD pair)
```

### Storing Outgoing Call Arguments

Before calling another function, arguments are placed in the
**pre-allocated call argument space** at the bottom of the frame.
The position is calculated as `stkcallpos + arg_offset` where
`stkcallpos = -(p2maxautooff + maxargsz)`.

From `toolchain/nd100/nd100-pcc/arch/nd100/local2.c` lines 387-398
(zzzcode cases 'B' and 'C'):

```asm
; In _putstr: storing the char argument for _putch call
    stt ,b -3           ; Store T (char value) at call arg position

; In _main: storing the char* argument for _putstr call
    std ,b -2           ; Store AD pair (char* value) at call arg position
```

### Making a Function Call

```asm
    jpl i [.word _putch]    ; Call _putch
```

JPL saves the return address in L, then jumps to _putch. The called
function's prologue (`copy sl da` + `jpl i [.word csav]`) sets up a
new frame where B+2 points to the argument space we just filled.

---

## 6. The Epilogue and Return

Every function ends with:

```asm
    jmp i [.word cret ]
```

This is a **JMP** (unconditional jump), **not** a JPL. It does not
modify L. It simply transfers control to the cret routine.

cret's job:
1. Restore the previous B register from B+0
2. Restore the return address from B+1
3. Transfer control to that return address (via L and EXIT, or via
   indirect jump)

After cret completes, execution resumes in the caller at the
instruction following the original JPL call.

### Why JMP and Not JPL?

Using JPL to call cret would overwrite L with a return address pointing
back into the function -- but we do not want to return back into the
function. cret is a one-way trip back to the caller. JMP is correct
because cret does not need to return to us.

---

## 7. Proposed csav and cret Implementation

The ND100 PCC repository does not include csav and cret -- they must be
provided as part of the runtime library (crt0.s). Here is a proposed
implementation based on the Nova model and the compiler's expectations.

### csav (Call Save)

```asm
; csav - Function prologue routine
;
; On entry:
;   A  = caller's return address (saved by "copy sl da" in prologue)
;   L  = address of the .word frame_size (set by JPL to csav)
;   B  = caller's frame pointer
;
; On exit:
;   B  = new frame pointer (pointing to new frame)
;   L  = address past the .word (so execution resumes in function body)
;   A, D, T, X = undefined (scratch)
;
; Stack pointer (in memory) is adjusted downward by frame_size words.
;
csav:
    copy sl dt          ; T = L (address of inline .word)
    lda ,t 0            ; A_temp... wait, A has the return address!
```

The challenge is that A holds the return address and we need A to
read memory. Here is a version that resolves this:

```asm
csav:
    ; On entry: A = caller's return address, L = addr of .word, B = old frame
    ;
    ; Step 1: Save A (caller's return addr) temporarily to D
    copy sa dd          ; D = A (save caller's return address)

    ; Step 2: Read the frame size from the inline .word at address L
    copy sl dt          ; T = L (address of .word parameter)
    lda ,t 0            ; A = frame size (read inline parameter)

    ; Step 3: Calculate return point (L + 1, past the .word)
    ;         This is where the function body starts
    rinc dl             ; L = L + 1 (skip past .word)

    ; Step 4: Get the current stack pointer
    ;         SP lives in a fixed memory location (e.g., _sp)
    ldt [.word _sp ]    ; T = current stack pointer

    ; Step 5: Calculate new stack pointer (SP = SP - frame_size - 2)
    ;         The -2 is for the saved return addr and saved old B
    copy sa dx          ; X = frame_size (from A)
    aax 2               ; X = frame_size + 2
    rsub sx dt          ; T = T - X = old_SP - (frame_size + 2) = new_SP

    ; Step 6: Store new stack pointer
    stt [.word _sp ]    ; Update SP in memory

    ; Step 7: Set new B = new_SP + frame_size
    ;         So that B+0 = saved_old_B, B+1 = saved_ret, B+2 = first arg
    copy st dx          ; X = new_SP
    copy sa dt          ; T = frame_size (still in A)
    radd sx dt          ; T = new_SP + frame_size = new_B

    ; Step 8: Save old B at new_B + 0
    stb ,t 0            ; Mem[new_B + 0] = old B   ... WAIT: no STB exists!
```

**Problem:** There is no STB instruction on the ND100. We cannot
directly store the B register to memory. Similarly, there is no LDB.

This means we need to use COPY to move B to another register first:

```asm
csav:
    ; On entry: A = caller return addr, L = addr of .word, B = old frame
    ;
    ; Save return address to D
    copy sa dd          ; D = caller's return address

    ; Read frame size
    copy sl dt          ; T = addr of .word
    lda ,t 0            ; A = frame_size

    ; Advance L past the inline .word
    rinc dl             ; L = L + 1

    ; Get stack pointer, compute new frame position
    ; (Implementation depends on where SP is stored and exact layout)
    ; ... details depend on SP management convention ...

    ; Save old B: copy B to a register, then store
    copy sb da          ; A = old B (but we just lost the frame_size!)
```

This reveals why csav is tricky: **we have only 4 general registers
(A, D, T, X) and need to juggle 4 values** (caller return addr, old B,
frame size, stack pointer) with no spill space yet available.

### Practical csav Using the Stack Pointer

A workable approach uses the stack pointer (in memory) and builds the
frame incrementally:

```asm
; Memory locations (defined in crt0.s):
;   _sp:  .word 0     ; Stack pointer (grows downward)

csav:
    ; On entry: A = caller ret addr, L = addr of .word, B = old B
    ; Step 1: Push caller's return addr to stack
    ;         (decrement SP, store A)
    sta i [.word _sp ]  ; Mem[--SP] = A (caller's return address)

    ; Step 2: Push old B to stack
    copy sb da          ; A = old B
    sta i [.word _sp ]  ; Mem[--SP] = old B

    ; Step 3: Read frame size from inline parameter
    copy sl dt          ; T = L (addr of .word)
    lda ,t 0            ; A = frame size

    ; Step 4: Advance L past inline parameter
    rinc dl             ; L++ (now points to first real instruction)

    ; Step 5: Set new B = current SP (top of saved area)
    ;         B+0 = saved old B, B+1 = saved return addr
    ldt [.word _sp ]    ; T = SP (points to saved old B)
    copy st db          ; B = T = new frame pointer

    ; Step 6: Allocate local space (SP -= frame_size)
    copy sa dt          ; T = frame_size
    lda [.word _sp ]    ; A = SP
    rsub st da          ; A = SP - frame_size
    sta [.word _sp ]    ; SP = SP - frame_size

    ; Step 7: Return to function body (address is in L)
    exit                ; P = L (resume at instruction after .word)
```

**Register state on exit from csav:**
```
B = new frame pointer
L = address of first instruction in function body
A, D, T, X = destroyed (available for function body to use)
```

### Practical cret

```asm
cret:
    ; On entry: B = current frame pointer
    ;   Mem[B+0] = saved old B (caller's frame pointer)
    ;   Mem[B+1] = saved return address (caller's return point)
    ;
    ; Step 1: Load return address
    lda ,b 1            ; A = saved return address

    ; Step 2: Load old B
    ldt ,b 0            ; T = saved old B

    ; Step 3: Restore stack pointer
    ;   New SP = B + 2 (deallocate our frame, point past saved area)
    ;   Actually, need to restore to caller's SP position
    copy sb da          ; A = current B ... wait, A has return addr

    ; Alternative approach:
    ; Step 1: Restore old B first (need T for this)
    ldt ,b 0            ; T = saved old B
    lda ,b 1            ; A = saved return address
    copy sa dl          ; L = return address
    copy st db          ; B = old B (restored!)

    ; Step 2: Restore SP (SP = old B - caller's frame size)
    ;   Actually, we need to set SP to where it was before our frame
    ;   SP should point to B_old - (old frame's total size)
    ;   But the caller already knows its own stkcallpos, so SP
    ;   management may differ.

    ; Simplest: SP = new B value's frame bottom (already correct
    ; if the caller pre-allocated all space in its own csav)

    ; Step 3: Return
    exit                ; P = L (jump to caller's return point)
```

### Simplified View

The exact csav/cret implementation depends on stack pointer management
conventions that are not yet defined for this port. The key contract is:

**csav must:**
1. Read the inline `.word` parameter (frame size) from address L
2. Save old B at the new frame's B+0
3. Save the return address (from A) at the new frame's B+1
4. Set B to the new frame pointer
5. Allocate frame_size words below B
6. Return to L+1 (past the .word)

**cret must:**
1. Load the saved return address from B+1
2. Load the saved old B from B+0
3. Restore B to the old value
4. Deallocate the frame (restore stack pointer)
5. Jump to the saved return address

---

## 8. Why L is Free Inside a Function

This is the critical question for enabling L as a general-purpose
register. Let us trace L's value through the entire function lifetime:

### L Timeline

```mermaid
graph TD
    A["Caller executes:<br/><b>jpl i [.word _func]</b><br/>L = return address in caller"]
    B["Function entry:<br/><b>copy sl da</b><br/>A = L (return addr saved to A)<br/>L = still return addr"]
    C["Prologue call:<br/><b>jpl i [.word csav]</b><br/>L = addr of .word (csav return)<br/>A = caller return addr"]
    D["csav executes:<br/>Saves A (return addr) to frame B+1<br/>Saves old B to frame B+0<br/>Sets new B"]
    E["csav returns via EXIT:<br/>L = addr past .word<br/>(function body starts)"]
    F["<b>FUNCTION BODY</b><br/>L is NO LONGER NEEDED<br/>Return addr is safely in frame at B+1<br/>L can be used freely!"]
    G["Function calls:<br/><b>jpl i [.word other]</b><br/>L = our return addr (clobbered)<br/>Called func saves it, then restores"]
    H["Epilogue:<br/><b>jmp i [.word cret]</b><br/>Does NOT touch L (JMP, not JPL)"]
    I["cret executes:<br/>Loads return addr from B+1 into L<br/>Restores old B<br/>EXIT returns to caller"]

    A --> B --> C --> D --> E --> F
    F --> G --> F
    F --> H --> I

    style A fill:#E3F2FD,stroke:#0D47A1
    style B fill:#E3F2FD,stroke:#0D47A1
    style C fill:#E3F2FD,stroke:#0D47A1
    style D fill:#E0F7FA,stroke:#00838F
    style E fill:#E0F7FA,stroke:#00838F
    style F fill:#E8F5E9,stroke:#2E7D32
    style G fill:#FFF3E0,stroke:#E65100
    style H fill:#F3E5F5,stroke:#7B1FA2
    style I fill:#F3E5F5,stroke:#7B1FA2
```

### Key Insight

**Once csav has saved the return address to the stack frame (B+1), the
L register is no longer needed for return purposes.** The return address
lives safely in memory and will be restored by cret when the function
exits.

During the function body:
- L contains the address past the `.word` (from csav's EXIT), but
  **nothing in the function body depends on this value**.
- If the function calls another function via JPL, L gets overwritten
  with the return address for that call. The called function saves it
  and restores it. But **our** function does not need L after that
  either.
- At the epilogue (`jmp i [.word cret]`), L's current value is
  **irrelevant**. cret loads the return address from B+1 into L and
  then does EXIT.

### The Answer: L is Already Saved

The `copy sl da` + csav sequence **already saves L** (as the return
address) into the stack frame at B+1. And cret **already restores it**
from B+1 back to L before returning. This is exactly the save/restore
cycle needed for a callee-saved register.

However, for the register allocator, L should be **TEMPREG** (caller-
saved / scratch), not PERMREG (callee-saved), because:
- JPL to any function clobbers L (the called function uses L for its
  own return address mechanism)
- The register allocator must assume L is destroyed across any call
- TEMPREG means "free to use, but re-load after any function call"

This is the correct semantic: L is usable as a scratch register between
function calls, just like A, D, T, and X.

---

## 9. Register Pair Save via L -- Hardware Verification

In section 8.3 of `toolchain/nd100/nd100-pcc/docs/nd100-challenges-explained.md`,
the idea of using L as a "register pair save slot" for fast T,X swaps
was proposed. Here is the hardware analysis.

### What COPY Operations Exist

The ND100 register-to-register COPY instruction uses 3 bits for source
and 3 bits for destination. **All 7 registers can be both source and
destination:**

| Code | Source | Destination |
|------|--------|-------------|
| 0 | ZERO | (invalid) |
| 1 | SD (D) | DD (D) |
| 2 | SP (P) | DP (P) |
| 3 | SB (B) | DB (B) |
| 4 | SL (L) | DL (L) |
| 5 | SA (A) | DA (A) |
| 6 | ST (T) | DT (T) |
| 7 | SX (X) | DX (X) |

Source: `~/repos/nd100x/src/cpu/cpu_instr.c` regop function
(lines 1691-1774), `~/repos/nd100x/docs/cpu_documentation.md`
lines 2466-2535

**All combinations are valid**, including:
- `copy st dl` -- save T to L (1 instruction)
- `copy sl dt` -- restore T from L (1 instruction)
- `copy sx dl` -- save X to L (1 instruction)
- `copy sl dx` -- restore X from L (1 instruction)
- `copy sb dl` -- save B to L (1 instruction)
- `copy sl db` -- restore B from L (1 instruction)

### The Limitation: L Holds Only One Value

L is a single 16-bit register. You can save **one** register to L
at a time. To save both T and X (as needed before LBYT), you would
need two save slots:

```asm
; Want to save both T and X, but L can only hold one:
    copy st dl          ; L = T (saved)
    ; Now how do we save X? L is occupied.
    stx ,b -N           ; Must spill X to memory anyway
```

So the "T,X swap via L" idea works for **one register** but not for
a T,X pair simultaneously.

### When Single-Register Save via L Helps

It is useful in specific patterns where only one register needs
temporary saving:

```asm
; Scenario: T has a live value, but we need T for a memory load
    copy st dl          ; Save T to L (1 cycle, no memory access)
    ldt ,b 2            ; Load new value into T
    ; ... use T ...
    copy sl dt          ; Restore T from L (1 cycle, no memory access)
```

Compare to the memory spill alternative:
```asm
    stt ,b -N           ; Save T to stack (1 instruction, memory write)
    ldt ,b 2            ; Load new value
    ; ... use T ...
    ldt ,b -N           ; Restore T (1 instruction, memory read)
```

Both approaches use **2 overhead instructions**. The COPY approach
avoids memory bus access, which may be faster depending on memory wait
states, but the instruction count is identical.

### What Instructions L CANNOT Do

This is critical for understanding L's limitations:

| Category | Instructions | L Support |
|----------|-------------|-----------|
| Memory load | LDA, LDT, LDX, LDD | **None for L** (no LDL) |
| Memory store | STA, STT, STX, STD | **None for L** (no STL) |
| Add immediate | AAA, AAB, AAT, AAX | **None for L** (no AAL) |
| Set immediate | SAA, SAB, SAT, SAX | **None for L** (no SAL) |
| Register ops | COPY, RADD, RSUB, RAND, RORA, REXO | **Fully supported** |
| Inc/Dec | RINC, RDCR | **Supported** (`rinc dl`, `rdcr dl`) |
| Compare | SKP | **Supported** (`skp dl ...`) |
| Memory increment | MIN | **None for L** (no MIL) |

Source: `~/repos/nd100x/src/cpu/cpu_instr.c` instruction
registration (lines 3240-3530)

**Bottom line:** L can participate in any register-to-register operation
but cannot directly access memory. To load a value from memory into L,
you must go through another register (2 instructions). To store L to
memory, same (2 instructions).

### Verdict on Register Pair Save Slot

The "fast T,X swap via L" idea is **partially valid but limited**:

- **Single register save**: Works, same instruction count as memory
  spill but avoids memory bus. Minor speed improvement.
- **Register pair save**: Does not work -- L can only hold one value.
  The second register must still be spilled to memory.
- **Better approach**: Make L a fully allocatable register and let the
  register allocator decide when to use it. The allocator naturally
  handles the constraint that L cannot do memory ops -- it will route
  values through A/D/T/X when memory access is needed.

---

## 10. L as a General-Purpose Register -- Analysis and Decision

### The Idea

Since L is provably free during the function body (section 8), make
it allocatable as a 5th CLASSA register by changing RSTATUS in
`toolchain/nd100/nd100-pcc/arch/nd100/macdefs.h` from:

```c
    SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, \
    0, 0, 0, ...
    /* A=alloc      D=alloc      T=alloc      X=alloc      L=blocked */
```

to:

```c
    SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, \
    SAREG|TEMPREG, 0, 0, ...
    /* A=alloc      D=alloc      T=alloc      X=alloc      L=alloc */
```

### What Would Need to Change

| File | Change | Effort |
|------|--------|--------|
| `arch/nd100/macdefs.h` RSTATUS | Position 4: `0` to `SAREG\|TEMPREG` | 1 line |
| `arch/nd100/local2.c` COLORMAP | CLASSA threshold `< 4` to `< 5`, adjust CLASSB/C interaction | ~10 lines |
| `arch/nd100/macdefs.h` ROVERLAP | No change needed -- `{ -1 }` is correct (L does not overlap AD, TX, or ADT) | None |
| `arch/nd100/table.c` NOTL | No change needed -- already prevents L in AAL/STL patterns | None |
| `arch/nd100/local2.c` rmove | No change needed -- `copy sl dX` / `copy sX dl` are valid | None |
| csav/cret runtime | No change needed -- return addr already saved/restored via A and frame | None |

### Pros

1. **One more scratch register.** Goes from 4 to 5 CLASSA registers.
   Helps when register pressure is highest:

    | Scenario | Without L | With L |
    |----------|-----------|--------|
    | Byte ops (T,X locked) | A, D free | A, D, **L** free |
    | Long ops (A,D locked) | T, X free | T, X, **L** free |
    | Float ops (A,D,T locked) | X free | X, **L** free |
    | Byte + Long simultaneously | 0 free, must spill | **L** free |

2. **No overlap with compound registers.** L is independent of AD, TX,
   and ADT. So when compound register pairs consume their component
   registers, L is always the "extra one" still available.

3. **Low implementation risk.** The NOTL constraints in table.c already
   prevent L from being used in instructions that do not support it.
   rmove already generates valid COPY instructions for L.

4. **Correct save/restore semantics.** csav saves the return address
   (originally in L) to the stack frame. cret restores it. The register
   allocator treats L as TEMPREG (clobbered by any JPL call). The
   existing prologue/epilogue mechanism is fully compatible.

### Cons

1. **L cannot access memory.** No LDL, STL, AAL, or SAL instructions
   exist. Every value going into or out of L must transit through
   another register via COPY:

    ```asm
    ; Load from memory into L (2 instructions):
        lda ,b 2            ; A = Mem[B+2]
        copy sa dl          ; L = A

    ; Store from L to memory (2 instructions):
        copy sl da          ; A = L
        sta ,b -1           ; Mem[B-1] = A
    ```

    A memory spill costs the same -- 1 store + 1 load = 2 instructions.
    **L does not reduce instruction count; it replaces a memory
    round-trip with a register COPY.** The COPY is faster (no memory
    bus) but the instruction count is identical.

2. **Limited use cases.** L only helps when a value is both **produced
   by** and **consumed by** register-to-register operations without
   ever touching memory. In typical C code, most intermediate values
   come from or go to memory (variables, arguments, array elements).

3. **Register allocator may generate worse code.** The allocator might
   assign a value to L that later needs a memory store, forcing an
   extra COPY that would not have been needed if the value had been
   assigned to A/D/T/X in the first place. The allocator cannot know
   this in advance with PCC's graph-coloring approach.

4. **Complicates COLORMAP.** The current COLORMAP logic is straightforward
   because all 4 CLASSA registers overlap uniformly with CLASSB and
   CLASSC. Adding L (which does NOT overlap) creates asymmetric coloring
   rules that are harder to get right and harder to verify.

5. **Testing difficulty.** With no runnable output yet (csav/cret not
   implemented, no linker, no runtime), there is no way to verify that
   L allocation produces correct code. Bugs in COLORMAP or constraint
   interactions would be silent until much later.

### The Real Comparison

The core question is whether L avoids register spills. Here is the
honest comparison:

```
Without L (spill to stack):          With L (use L as scratch):
    sta ,b -N       ; 1 instr           copy sa dl      ; 1 instr
    ; ... work ...                      ; ... work ...
    lda ,b -N       ; 1 instr           copy sl da      ; 1 instr
    ────────────                        ────────────
    2 instructions                      2 instructions
    2 memory accesses                   0 memory accesses
```

Same instruction count. The only gain is avoiding memory bus traffic,
which matters on slow memory but not on the ND100 emulator and is
marginal on real hardware where memory is typically zero-wait-state for
stack accesses.

### Decision: Not Implementing L as GP Register

**We decided not to pursue this optimization.** The effort-to-benefit
ratio is unfavorable:

- The implementation changes are small, but the benefit is marginal
  (faster spills, not fewer instructions).
- Other optimizations provide dramatically larger wins:
  - **16-bit byte pointers** would eliminate the entire 32-bit char
    pointer overhead (~17 instructions per `*s++` down to ~5).
  - **Hand-written MOVB/BFILL string ops** would replace per-byte
    loops with single block instructions.
  - **Peephole optimization** (eliminating double LBYT in null-check +
    dereference) saves ~4 instructions per string loop iteration.
  - **Writing csav/cret** is a prerequisite for any runnable code.
- L should be revisited **after** those higher-impact changes are done
  and real code can be compiled and measured. If profiling shows that
  register spills are a significant bottleneck, L becomes worthwhile.

### If Revisited Later

The changes are well-understood and low-risk. If L is ever enabled:

1. Change RSTATUS position 4 in `macdefs.h`
2. Update COLORMAP thresholds in `local2.c` (accounting for L's
   independence from CLASSB/CLASSC)
3. Test with real compiled code and compare instruction counts
4. Verify that the allocator does not generate pathological COPY chains

---

## 11. Appendix: Instruction Reference

### Instructions That Work With L

| Instruction | Example | Effect |
|-------------|---------|--------|
| COPY | `copy sl da` | A = L |
| COPY | `copy sa dl` | L = A |
| RADD | `radd sl da` | A = A + L |
| RSUB | `rsub sl da` | A = A - L |
| RAND | `rand sl da` | A = A AND L |
| RORA | `rora sl da` | A = A OR L |
| REXO | `rexo sl da` | A = A XOR L |
| RINC | `rinc dl` | L = L + 1 |
| RDCR | `rdcr dl` | L = L - 1 |
| SKP | `skp dl ueq 0` | Skip if L == 0 |
| EXIT | `copy sl dp` | P = L (return from subroutine) |

### Instructions That Do NOT Have L Variants

| Category | Available | Missing |
|----------|-----------|---------|
| Load from memory | LDA, LDT, LDX, LDD | LDL |
| Store to memory | STA, STT, STX, STD | STL |
| Add address | AAA, AAB, AAT, AAX | AAL |
| Set constant | SAA, SAB, SAT, SAX | SAL |
| Memory increment | MIN | (MIN only works on memory) |
| Store zero | STZ | (STZ only works on memory) |

### Function Prologue/Epilogue Summary

```
; === PROLOGUE ===
_func:
    copy sl da              ; Save return address: A = L
    jpl i [.word csav ]    ; Call csav: L = addr of .word, jump to csav
    .word NN                ; Frame size (read by csav)
    ; ... function body ...  ; L is free for GP use here

; === EPILOGUE ===
    jmp i [.word cret ]    ; Jump to cret (does NOT use L)
    ; cret restores B, loads return addr to L, does EXIT
```

### All Three hello.c Functions Annotated

Source: `toolchain/nd100/nd100-pcc/tests/nd100/hello.expected`

```asm
; ============================================================
; _putch(int d)  --  Frame size: 1 word
; ============================================================
_putch:
    copy sl da              ; A = return address
    jpl i [.word csav ]    ; L = &(.word 01); jump to csav
    .word 01                ; 1 word: local var tv at B-1
    ;--- function body ---
L259:
    iox 0306                ; I/O: read char from device -> A
    sta ,b -1               ; tv = A (store to local at B-1)
    lda ,b -1               ; A = tv (load from local)
    sat 010                 ; T = 8 (mask constant)
    rand st da              ; A = A AND T (mask to 8 bits)
    jaz L259                ; if A == 0, loop (device not ready)
    lda ,b 2                ; A = d (load argument from B+2)
    iox 0305                ; I/O: write A to device
    ;--- epilogue ---
    jmp i [.word cret ]    ; return to caller

; ============================================================
; _putstr(char *s)  --  Frame size: 3 words
; ============================================================
_putstr:
    copy sl da              ; A = return address
    jpl i [.word csav ]    ; L = &(.word 03); jump to csav
    .word 03                ; 3 words: 2 temps + 1 call arg
    ;--- function body ---
L269:
    ldt ,b 2                ; T = s.word_base (arg word 0)
    ldx ,b 3                ; X = s.byte_offset (arg word 1)
    lbyt                    ; A = byte at T,X (the *s dereference)
    copy sa dd              ; D = A (copy for null test)
    skp dd ueq 0            ; skip next if D == 0 (null byte)
    jmp L271                ; jump to exit if null
    ldd ,b 2                ; AD = s (load both words of char*)
    std ,b -2               ; save copy of s to temp (B-2, B-1)
    copy sb dx              ; X = B (for B-relative MIN)
    min ,b 3                ; s.byte_offset++ (the s++ part)
    ldt ,b -2               ; T = saved s.word_base (pre-increment)
    ldx ,b -1               ; X = saved s.byte_offset (pre-increment)
    lbyt                    ; A = byte at old s position
    copy sa dt              ; T = A (char value for putch arg)
    stt ,b -3               ; store arg at call arg space (B-3)
    jpl i [.word _putch]   ; call putch(char)
    jmp L269                ; loop back
L271:
    ;--- epilogue ---
    jmp i [.word cret ]    ; return to caller

; ============================================================
; _main()  --  Frame size: 2 words
; ============================================================
_main:
    copy sl da              ; A = return address
    jpl i [.word csav ]    ; L = &(.word 02); jump to csav
    .word 02                ; 2 words: call arg space for char* arg
    ;--- function body ---
    lda [.word L281]        ; A = address of "Hello World\n"
    rclr dd                 ; D = 0 (byte offset = 0 = first byte)
    std ,b -2               ; store char* arg (AD pair) at B-2, B-1
    jpl i [.word _putstr]  ; call putstr(&"Hello World\n")
    ;--- epilogue ---
    jmp i [.word cret ]    ; return to caller

    .data
L281:
    .ascii "Hello World\012\0"
```
