# ND-100 Large Frame Support

## The Problem

The ND-100 instruction word encodes memory addressing with an 8-bit signed
displacement field (range: -128 to +127).  Local variables are accessed
relative to the B register (frame pointer) using `,b N` addressing.  The
frame layout is:

```
B+2:     arg0
B+1:     saved return address
B+0:     saved old B
B-1:     NNN (frame size)
B-2:     local 0
...
B-NNN:   last local
B-(NNN+1): outgoing args (stkcallpos)
```

With `stkcallpos = -(NNN+1)`, NNN=127 gives displacement -128, the
absolute minimum 8-bit signed value.  NNN=128 would require -129, which
cannot be encoded.  Therefore **127 words is the hard frame size limit**.

Three BSD 2.11 libc functions exceed this limit:
- `fstab.c`: ~143 words (`char subline[256]` = 128 words + locals)
- `getwd.c`: ~326 words (`char pathname[256]` + `char buf[256]` + locals)
- `ctime.c`: ~400 words (multiple arrays + struct tm)

## Current Implementation: Static Overflow Spill (Option B)

When a function's frame would exceed 127 words, the compiler promotes the
overflow portion to static `.bss` storage.  The near zone (B-2 through
B-127) stays in the stack frame as normal; the overflow words are allocated
in a per-function `.comm` block.

### How It Works

1. **Detection** (`prologue()` in `arch/nd100/local2.c`):
   When `p2maxautooff + maxargsz > 127`, spill mode activates.

2. **Static allocation**:
   A `.comm LL<label>_ovf,<words>` directive allocates the overflow block
   in BSS.

3. **Access rewriting** (`adrput()` in `arch/nd100/local2.c`):
   OREG nodes with B-relative offsets beyond -127 are rewritten to use
   P-relative indirect addressing:
   ```
   ; Instead of:  lda ,b -150   (impossible: -150 < -128)
   ; Emit:        lda i [.word LL<label>_ovf+<adjusted>]
   ```

4. **Recursion guard**:
   Static storage is shared across all invocations of the function.  If
   the function calls itself (direct recursion), two active frames would
   corrupt each other's spilled locals.  The compiler detects self-calls
   by walking the function's IR tree and emits an error:
   ```
   frame too large (NNN words) for recursive function
   ```
   Indirect recursion (A calls B calls A) is not detected.

### Limitations

- **Non-reentrant**: Static spill storage is per-function, not per-call.
  Recursive functions that exceed 127 words are rejected at compile time.
- **Char arrays > ~240 elements**: A pre-existing pass2 tree rewriting bug
  causes "Cannot generate code" for char array loop access patterns when
  the array is large enough.  Test 276 (char[256] with loops) remains
  XFAIL due to this unrelated issue.
- **Integer arrays only**: The current spill mechanism works for scalar
  locals and integer arrays.  Char arrays use byte pointer arithmetic
  (PCONV/cptr_sub/LBYT/SBYT) which has different code generation paths.

### Test Coverage

- Test 275 (`275_frame_limit_128`): 128-word frame with char[252] +
  locals.  Exercises static spill with byte pointer access.  PASS at
  compile/assemble/run levels.
- Test 276 (`276_frame_limit_143`): 143-word frame with char[256] +
  loops.  XFAIL due to pre-existing char array code gen bug (not spill
  related).

---

## Future Enhancement: APT-Based Dynamic Overflow

The ND-100/ND-110 supports an **Alternative Page Table (APT)** mechanism
that could enable dynamic per-process overflow areas, lifting the static
spill limitation for recursive functions.

### APT Overview

The ND-100 memory management unit provides two page tables:
- **Normal Page Table (PT)**: The standard 64-entry page table mapping
  virtual pages 0-63 (128 KW virtual address space).
- **Alternative Page Table (APT)**: A second 64-entry page table,
  activated per-page via the `STS_PTM` (Page Table Mode) bit.

Each page table entry (PTE) is 20 bits:
```
Bits 19-17: Protection (read/write/fetch)
Bit  16:    Write Protect
Bits 15-6:  Physical page number (10 bits = 1024 pages = 512 KW physical)
Bits  5-0:  (reserved)
```

### How APT Could Solve Large Frames

1. **Dedicated overflow pages**: Reserve one or more virtual pages
   (e.g., pages 60-63) with APT mappings pointing to dynamically
   allocated physical pages.

2. **Per-call allocation**: On function entry, when NNN > 127:
   - Allocate a physical page (256 words) from a free page pool
   - Map it into the APT entry for the overflow virtual page
   - Set `STS_PTM` bit for that virtual page
   - Store the overflow locals at the fixed virtual address

3. **On function exit**: Unmap the APT entry and return the physical
   page to the free pool.

4. **Recursion safe**: Each call gets its own physical page, so
   recursive functions work correctly.

### APT Advantages

- **Reentrant**: Each function invocation gets its own overflow storage.
- **Large frames**: Each page is 256 words; multiple pages could support
  frames of 1000+ words.
- **Hardware-supported**: No software address translation overhead for
  data access once the page is mapped.

### APT Challenges

- **Requires SINTRAN/OS support**: APT management is normally an OS
  function.  A bare-metal or BSD environment would need custom page
  management.
- **Page granularity**: Minimum allocation is 256 words (512 bytes),
  wasteful for small overflows.
- **TLB-like effects**: Changing APT entries may require invalidation
  on ND-110 (which has a TLB).
- **ND-100 only**: Not portable to other PCC targets.
- **Runtime complexity**: Requires a page allocator in the C runtime,
  adding significant complexity vs. the static spill approach.

### APT Implementation Sketch

```asm
; csav_large: called instead of csav when NNN > 127
csav_large:
    ; ... normal csav frame setup with NNN=127 ...
    ; Allocate overflow page:
    mon 12              ; SINTRAN: allocate physical page
    ; Map into APT:
    copy sa dt          ; T = physical page number
    lda [.word apt_entry]
    ora [.word 0160000] ; set RWF protection bits
    iox apt_reg         ; write APT entry
    ; Store APT virtual base in near frame slot:
    lda [.word ovf_vaddr]
    sta ,b -2           ; B-2 = overflow base pointer
    ; ... function body uses (B-2)+offset for far locals ...

; cret_large: called instead of cret
cret_large:
    ; Free overflow page:
    lda ,b -2
    mon 13              ; SINTRAN: free physical page
    ; ... normal cret cleanup ...
```

### Recommendation

The static spill (Option B) is sufficient for the immediate goal of
compiling BSD 2.11 libc.  All three failing functions (fstab, getwd,
ctime) are non-recursive, so the static approach works.

APT-based overflow should be considered if:
- Recursive functions with large frames become necessary
- A full SINTRAN-compatible runtime is available
- Performance of page allocation/deallocation is acceptable

The APT approach would require changes to:
- `lib/nd100/csav.s` / `cret.s` (or new `csav_large.s` / `cret_large.s`)
- `arch/nd100/local2.c` (prologue/epilogue to emit different call sequences)
- Runtime: page allocator and APT management routines
