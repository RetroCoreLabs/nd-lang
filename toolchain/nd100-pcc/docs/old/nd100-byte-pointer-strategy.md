# ND100 Byte Pointer Strategy

This document analyses the char pointer challenge in the ND100 PCC backend,
explores the ND100 memory architecture, and evaluates seven options for byte
access.  The goal is to inform a future implementation decision without
committing to code changes now.

**Source files referenced (read-only):**

| File | Purpose |
|------|---------|
| `arch/nd100/macdefs.h` | SZPOINT, register classes, type sizes |
| `arch/nd100/table.c` | Code generation templates |
| `arch/nd100/code.c` | mycallspec, function prologues |
| `arch/nd100/local.c` | offcon, PCONV, clocal |
| `arch/nd100/local2.c` | COLORMAP, gclass, adrput, zzzcode |
| `arch/nova/macdefs.h` | Nova SZPOINT=16 for all types |
| `arch/nova/README` | Nova lbyte/sbyte subroutine approach |
| `tests/nd100/hello.expected` | Current compiler output baseline |
| (nd100x) `src/cpu/cpu_instr.c` | LBYT/SBYT implementation |
| (nd100x) `src/cpu/cpu_mms.c` | MMU page table implementation |
| (nd100x) `src/cpu/cpu.c` | Addressing mode -> PT/APT selection |
| (nd100x) `docs/cpu_documentation.md` | Instruction reference |

---

## 1. The Problem

### Root Cause

A single macro in `arch/nd100/macdefs.h:48` controls pointer sizes:

```c
#define SZPOINT(t)  ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR) ? 32 : 16)
```

All pointers are 16 bits **except** `char *` and `unsigned char *`, which are
32 bits.  This exists because the ND100 is word-addressed: a 16-bit pointer
identifies a word, not a byte.  To address individual bytes, the compiler
packs T (base) and X (byte offset) into a 32-bit pair.

For comparison, the Nova backend (`arch/nova/macdefs.h:48`) uses:

```c
#define SZPOINT(t)  16
```

All pointers are 16 bits.  The Nova handles byte access through runtime
subroutines instead.

### Impact: 17 Instructions for `*s++`

The `putstr` loop in `tests/nd100/hello.expected` (lines 29-46) compiles
`while (*s) { putch(*s++); }` into 17 instructions per iteration:

```asm
L269:
    ldt ,b 2          ;  1 - load T (MSW) from char* arg on stack
    ldx ,b 3          ;  2 - load X (LSW) from char* arg on stack
    lbyt              ;  3 - load byte -> A
    copy sa dd        ;  4 - copy A to D for condition test
    skp dd ueq 0      ;  5 - skip/test for null terminator
    jmp L271          ;  6 - exit loop
    ldd ,b 2          ;  7 - reload 32-bit char* into AD pair
    std ,b -2         ;  8 - save pre-increment copy to temp
    copy sb dx        ;  9 - frame pointer to X (address calc)
    min ,b 3          ; 10 - increment X value on stack (s++)
    ldt ,b -2         ; 11 - restore saved T from temp
    ldx ,b -1         ; 12 - restore saved X from temp
    lbyt              ; 13 - reload byte (pre-increment value)
    copy sa dt        ; 14 - byte value -> T (stage for putch arg)
    stt ,b -3         ; 15 - store putch argument to stack
    jpl i [.word _putch]  ; 16 - call putch
    jmp L269          ; 17 - loop back
```

Key observations:

- **LBYT appears twice** per iteration (once for the condition, once for the
  body), because the 32-bit pointer is spilled to the stack between uses and
  must be reloaded into T/X each time.
- **7 instructions** are pure overhead from 32-bit pointer management (lines
  7-12): save, increment, restore.
- **3 words of stack locals** are needed (`.word 03`) for temporary storage
  of the 32-bit pointer.

### Register Pressure

`char *` uses CLASSB -- the same register class as `long` and `unsigned long`:

```c
/* arch/nd100/macdefs.h:157 */
#define PCLASS(p) \
    (p->n_type == LONG || p->n_type == ULONG) ? SBREG :  \
    (p->n_type == FLOAT) ? SCREG : \
    (p->n_type == (PTR|CHAR) || p->n_type == (PTR|UCHAR)) ? SBREG : SAREG
```

CLASSB has only two register pairs: AD and TX.  A function that uses both a
`char *` and a `long` immediately exhausts CLASSB, forcing spills to the
stack.  The COLORMAP function in `arch/nd100/local2.c:760` reflects this
tight constraint -- any CLASSC (float) allocation blocks all of CLASSB.

### The `szty` Amplifier

The `szty` macro (`arch/nd100/macdefs.h:114`) returns 2 for char pointers,
meaning they consume two words everywhere: stack slots, argument passing,
temporaries.  This doubles the cost of every `char *` local variable and
function parameter compared to a normal 16-bit pointer.

```c
#define szty(t) ((t) == DOUBLE ? 3 : \
    ((t) == LONGLONG || (t) == ULONGLONG) ? 4 : \
    ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR)) ? 2 : \
    ((t) == LONG || (t) == ULONG) ? 2 : 1)
```

---

## 2. ND100 Memory Architecture and MMU

### What the Compiler Sees

The compiler operates on **16-bit virtual addresses**.  Each address
identifies one 16-bit word, giving a virtual address space of 64K words
(128K bytes).  The compiler never deals with physical addresses -- the MMU
handles translation transparently.

### How the MMU Works

The ND100 MMU (Memory Management System) translates 16-bit virtual addresses
to physical addresses.  Two variants exist:

| Feature | MMS1 | MMS2 |
|---------|------|------|
| Page tables | 4 | 16 |
| Physical address bits | 19 (512K words) | 24 (16M words) |
| PTE format | 16-bit | 32-bit |
| Page size | 1024 words | 1024 words |
| Entries per table | 64 | 64 |

Virtual address decomposition (from `cpu_mms.c:422-424`):

```
15                    10 9                    0
+----------------------+----------------------+
|   VPN (6 bits)       |   DIP (10 bits)      |
+----------------------+----------------------+
```

- **VPN** (Virtual Page Number): selects one of 64 page table entries
- **DIP** (Displacement In Page): offset within the 1024-word page

Physical address = `(PPN << 10) | DIP`, where PPN comes from the page table
entry.

### PT vs APT: Two Page Table Sets

The ND100 maintains two independent page table pointers in the PCR (Paging
Control Register):

- **PT** (Program Table): used for instruction fetch and PC-relative data
- **APT** (Alternative Page Table): used for data access

This allows code and data to reside in **separate** 64K-word virtual address
spaces, effectively doubling the usable memory.

Which table is used depends on the addressing mode (from `cpu.c:136-183`):

| Addressing Mode | Encoding | Effective Address | Page Table |
|----------------|----------|-------------------|------------|
| P-relative | 0 | (P) + disp | **PT** |
| B-relative | 1 | (B) + disp | **APT** |
| Indirect P-relative | 2 | ((P) + disp) | **APT** |
| Indirect B-relative | 3 | ((B) + disp) | **APT** |
| X-relative | 4 | (X) + disp | **APT** |
| B+X indexed | 5 | (B) + disp + (X) | **APT** |
| Indirect P+X | 6 | ((P) + disp) + (X) | **APT** |
| Indirect B+X | 7 | ((B) + disp) + (X) | **APT** |

**Only mode 0 uses PT.  All other modes -- including all data access -- use
APT.**

### LBYT/SBYT and the MMU

The LBYT and SBYT instructions compute a word address internally
(`T + (X >> 1)`) and access memory through the normal MMU path **with APT**.
From the emulator (`cpu_instr.c:1629`):

```c
ushort memval = MemoryRead(gT + offset, true);  /* true = UseAPT */
```

This means LBYT/SBYT see the same 64K-word data address space as all other
data instructions.  The MMU is completely transparent to byte access.

### Key Conclusion

**The compiler does not need to know about the MMU.**  All memory access
(word or byte) goes through the same virtual address space.  The MMU maps
virtual to physical addresses transparently.  PT/APT selection is automatic
based on addressing mode.  Nothing about the byte pointer strategy affects or
is affected by the MMU page table configuration.

```mermaid
graph LR
    subgraph virt["Virtual Address Space (16-bit)"]
        VA["Virtual Address<br/>VPN | DIP"]
    end

    subgraph mmu["MMU (transparent)"]
        PTL["Page Table<br/>Lookup"]
    end

    subgraph phys["Physical Memory"]
        PA19["19-bit (MMS1)<br/>512K words"]
        PA24["24-bit (MMS2)<br/>16M words"]
    end

    VA --> PTL
    PTL --> PA19
    PTL --> PA24

    style virt fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    style mmu fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    style phys fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    style VA fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    style PTL fill:#E0F7FA,stroke:#00838F,color:#00838F
    style PA19 fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    style PA24 fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
```

```mermaid
graph TD
    INSTR["Instruction Fetch<br/>or Data Access"]
    MODE{"Addressing<br/>Mode?"}
    PT["Use PT<br/>(Program Table)"]
    APT["Use APT<br/>(Data Table)"]
    LBYT["LBYT / SBYT<br/>(always APT)"]
    MEM["MMU Translates<br/>Virtual -> Physical"]

    INSTR --> MODE
    MODE -->|"Mode 0<br/>(P)+disp"| PT
    MODE -->|"Modes 1-7<br/>B/X/indirect"| APT
    INSTR -->|"Byte instructions"| LBYT
    LBYT --> APT
    PT --> MEM
    APT --> MEM

    style INSTR fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    style MODE fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    style PT fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
    style APT fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    style LBYT fill:#E0F2F1,stroke:#00695C,stroke-width:2px,color:#00695C
    style MEM fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
```

---

## 3. How LBYT Actually Works

### The Formula

LBYT and SBYT use two registers to address a byte:

- **T register**: base word address (start of character string)
- **X register**: byte offset within the string

The effective word address and byte selection (from `cpu_instr.c:1625-1637`):

```
word_address = T + (X >> 1)      /* divide X by 2 to get word offset */
byte_select  = X & 1             /* low bit selects which byte */

If byte_select == 0: read/write HIGH byte (bits 15-8) -- "left byte"
If byte_select == 1: read/write LOW byte  (bits 7-0)  -- "right byte"
```

This is big-endian byte ordering within words, consistent with `TARGET_BE`
in `arch/nd100/macdefs.h:93`.

### T and X Are Preserved

After LBYT, only the A register is modified (loaded with the byte value,
zero-extended to 16 bits).  T and X are **unchanged**.  After SBYT, only
the target memory byte is modified.  A, T, and X are all preserved.

This is critical: you can increment X and call LBYT again without
reloading T.

### The T=0 Trick

If T is set to 0, then:

```
word_address = 0 + (X >> 1) = X >> 1
byte_select  = X & 1
```

X alone becomes a **linear byte address** starting from word 0:

| X value | Word address | Byte | Maps to |
|---------|-------------|------|---------|
| 0 | 0 | high (left) | Byte 0 of word 0 |
| 1 | 0 | low (right) | Byte 1 of word 0 |
| 2 | 1 | high | Byte 0 of word 1 |
| 3 | 1 | low | Byte 1 of word 1 |
| ... | ... | ... | ... |
| 2W | W | high | Byte 0 of word W |
| 2W+1 | W | low | Byte 1 of word W |

With T=0, **X is a byte address**.  LBYT/SBYT decode it automatically.
No software encoding is needed.  Incrementing X by 1 advances to the next
byte.

### Converting Between Word and Byte Addresses

To convert a word address to a byte address (for the first byte of that
word):

```asm
    sha zin 01          ; shift A left 1 = multiply by 2
```

To convert a byte address back to a word address:

```asm
    sha zin 041         ; shift A right 1 = divide by 2
```

For a string literal at word address W, the byte address of its first
character is `W * 2` (or `W << 1`).

### Address Space Coverage

With X as a 16-bit unsigned value (0-65535), the T=0 trick can address
bytes in words 0 through 32767 -- the **lower half** of the 64K-word
virtual address space.  This is 32K words = 64K bytes.

For most programs this is sufficient: the data segment typically starts at
low addresses and rarely exceeds 32K words.  If it does, T can be set to a
non-zero base to reach higher addresses (see Option D).

```mermaid
graph TD
    START["Byte Pointer<br/>X = byte address"]
    DIV["Word Addr = X >> 1<br/>(X divided by 2)"]
    SEL{"X & 1 ?"}
    HIGH["HIGH byte<br/>(bits 15-8)<br/>Left byte"]
    LOW["LOW byte<br/>(bits 7-0)<br/>Right byte"]
    RESULT["A = byte value<br/>(zero-extended)"]

    START --> DIV
    DIV --> SEL
    SEL -->|"0 (even)"| HIGH
    SEL -->|"1 (odd)"| LOW
    HIGH --> RESULT
    LOW --> RESULT

    style START fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    style DIV fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    style SEL fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    style HIGH fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
    style LOW fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
    style RESULT fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
```

---

## 4. The Options

### Option A: Status Quo (32-bit Char Pointers)

**Description:** Keep the current implementation.  `char *` is 32 bits
(T in MSW, X in LSW), stored in CLASSB register pairs.  LBYT/SBYT are
emitted inline.

**How it works:** The compiler treats `char *` as a 2-word value.  The MSW
holds the T register value (base address) and the LSW holds the X register
value (byte offset).  Byte access loads both words into the T/X register
pair and executes LBYT or SBYT.

**Assembly example (`*s` dereference):**

```asm
    ldt ,b 2          ; load T from stack (MSW of char*)
    ldx ,b 3          ; load X from stack (LSW of char*)
    lbyt              ; A = byte at T+(X>>1), byte_sel = X&1
```

**Assembly example (`s++` increment):**

```asm
    min ,b 3          ; increment X value on stack (1 instruction)
    ; But if we also need the pre-increment value, it takes ~7 instructions
    ; (save copy, increment, restore -- see putstr loop above)
```

**Pros:**
- Works today -- no changes needed
- Full 64K-word address space accessible (T can be any value)
- Correct C semantics for all pointer operations
- LBYT/SBYT inline -- no subroutine call overhead

**Cons:**
- 17 instructions per `*s++` loop iteration
- char* competes with long for CLASSB (only 2 register pairs)
- 2 words per char* parameter and local variable
- LBYT appears twice per loop iteration due to spilling
- Largest stack frames of all options

**Files that would change:** None.

---

### Option B: 16-bit Encoded Byte Pointers (Recommended End State)

**Description:** Change `SZPOINT` to return 16 for all types.  A `char *`
becomes a 16-bit byte address used with the T=0 trick.  The compiler emits
`rclr dt` before LBYT/SBYT to ensure T=0, and the pointer value goes in X.

**How it works:** The word address W of a string is converted to a byte
address `W << 1` when creating a char pointer.  All char pointer operations
use this 16-bit byte address.  To dereference, clear T, put the byte
address in X, and execute LBYT.

**Assembly example (`*s++` loop, hypothetical):**

```asm
_putstr:
    copy sl da
    jpl i [.word csav ]
    .word 01              ; only 1 word of locals

    ldx ,b 2              ; load 16-bit byte pointer from stack
    rclr dt               ; T = 0
loop:
    lbyt                  ; A = *s
    jaz done              ; exit if null
    stx ,b -1             ; save byte pointer across call
    sta ,b 2              ; store char as putch argument
    jpl i [.word _putch]
    ldx ,b -1             ; restore byte pointer
    rinc dx               ; s++
    rclr dt               ; restore T=0 after call
    jmp loop
done:
    jmp i [.word cret ]
```

That is **10 instructions** per loop iteration (lbyt through jmp loop),
down from 17.

**Assembly example (word ptr -> byte ptr conversion):**

```asm
    lda [.word _string]   ; load word address of string
    sha zin 01            ; convert to byte address (A <<= 1)
    sta ,b 2              ; store 16-bit byte pointer as argument
```

**Pros:**
- ~10 instructions per loop iteration (41% reduction)
- char* fits in CLASSA (4 registers: A, D, T, X) -- no CLASSB contention
- 1 word per char* parameter and local variable
- Simpler code generation templates
- Same approach as Nova (proven pattern in PCC)
- LBYT/SBYT still inline -- no call overhead

**Cons:**
- T=0 limits byte access to lower 32K words (sufficient for most programs)
- T must be cleared before each LBYT/SBYT (1 extra instruction, can be
  optimised away in loops if T is known to be 0)
- Word-to-byte pointer conversion costs 1 instruction (SHA)
- Significant compiler changes across 5+ files
- All existing tests need updating

**Files that would change:**

| File | Changes |
|------|---------|
| `arch/nd100/macdefs.h` | `SZPOINT` -> always 16; remove char* from `szty` 2-word case; `PCLASS` -> SAREG for char*; `RETREG` -> RegA or RegX for char*; simplify `GCLASS` |
| `arch/nd100/table.c` | Rewrite all `TPTRTO\|TCHAR\|TUCHAR` templates; LBYT/SBYT with T=0 setup; char* arithmetic as simple SAREG ops |
| `arch/nd100/local.c` | Update `offcon` for char* (byte offset calculation); update PCONV handling |
| `arch/nd100/local2.c` | Update `COLORMAP` (remove char* from CLASSB); update `gclass`; simplify `adrput` for char*; update `zzzcode` ZC/ZK/ZM/ZH cases |
| `arch/nd100/code.c` | Update `mycallspec` return register for char*; update `bfcode` argument handling |

---

### Option C: Word-Sized Characters (SZCHAR=16)

**Description:** Change `SZCHAR` from 8 to 16.  Every `char` occupies one
full word.  Pointers to char are normal 16-bit word pointers.  No byte
instructions are needed at all.

**How it works:** All character data is stored one char per word.  String
literals pack one character per word.  `sizeof(char)` becomes 2 (since
SZCHAR/SZCHAR would still be 1 in C, but the machine word is 16 bits -- this
depends on how the C standard is interpreted for word-addressed machines).

**Assembly example (`*s++`):**

```asm
    ldx ,b 2              ; load word pointer
    lda ,x 0              ; A = *s (one word per char)
    jaz done              ; test for null
    min ,b 2              ; s++ (just increment word pointer)
```

**4 instructions** per iteration -- the absolute minimum.

**Pros:**
- Simplest code generation -- no byte instructions at all
- Fastest possible char access (standard word operations)
- No special pointer handling
- No register pressure issues
- Smallest compiler change (just change SZCHAR)

**Cons:**
- Strings use 2x memory (one word per character)
- Non-standard: `sizeof(char)` is 1 by C standard, but a char is 16 bits
- String literals in object files are twice as large
- Incompatible with standard binary data formats
- Cannot process external byte-oriented data without conversion
- printf/scanf format strings use 2x memory

**Files that would change:**

| File | Changes |
|------|---------|
| `arch/nd100/macdefs.h` | `SZCHAR` -> 16; `SZPOINT` -> always 16; remove char* special cases from `szty`, `PCLASS`, `RETREG` |
| `arch/nd100/table.c` | Remove all byte-specific templates; char uses same templates as int |
| `arch/nd100/local.c` | Simplify `offcon`; remove PCONV byte handling |
| `arch/nd100/local2.c` | Simplify `gclass`, `COLORMAP` |
| Runtime library | All string functions operate on words |

---

### Option D: 16-bit Byte Pointers + T-base Caching (Option B Optimised)

**Description:** Same as Option B, but the compiler tracks the T register
value across basic blocks and avoids redundant `rclr dt` instructions.
When multiple byte accesses use the same string base, T is set once.

**How it works:** The register allocator (or a peephole pass) recognises
when T is already 0 and suppresses the `rclr dt`.  For array access with a
known base, T can be set to the array's word address and X used as a pure
byte offset from that base.

**Assembly example (strlen with T-base caching):**

```asm
    rclr dt               ; T = 0 (set once at function entry)
    ldx ,b 2              ; load byte pointer
loop:
    lbyt                  ; A = *s  (T known to be 0)
    jaz done              ; exit if null
    rinc dx               ; s++
    ; ... increment counter ...
    jmp loop
done:
```

**~4 instructions** per iteration in tight loops where T is invariant.

**Pros:**
- Best possible instruction count for byte-heavy code
- Full 64K-word address space (T can be any base)
- Minimal overhead in tight loops
- All benefits of Option B

**Cons:**
- Requires tracking T across basic blocks (complex analysis)
- Function calls may clobber T, requiring reload
- Harder to implement than Option B
- Debugging difficulty: T has implicit state
- Should be built on top of Option B, not attempted first

**Files that would change:** Same as Option B plus optimizer changes in
`arch/nd100/local2.c` (peephole) or a new T-tracking pass.

---

### Option E: Hybrid Word Chars + Pack/Unpack at I/O

**Description:** Use SZCHAR=16 internally (one char per word) but provide
runtime routines to pack/unpack byte data at I/O boundaries.

**How it works:** All C code operates on word-sized characters.  When
reading from external byte streams or writing to them, runtime routines
convert between packed (2 bytes per word) and unpacked (1 char per word)
formats.

**Assembly example (unpack bytes for processing):**

```asm
    ; read packed word from I/O
    iox 0305              ; read word
    ; unpack into two chars
    copy sa dt            ; save word in T
    sha zin 010           ; shift right 8 = high byte
    sta ,b -1             ; store first char (word-sized)
    copy st da            ; restore original word
    sat 0377              ; mask
    rand st da            ; A = low byte
    sta ,b -2             ; store second char (word-sized)
```

**Pros:**
- Fast internal processing (word operations)
- Correct for pure computation
- No byte instructions in normal code paths

**Cons:**
- Every I/O boundary needs conversion
- Strings from external sources must be unpacked
- Packing/unpacking is error-prone
- Non-standard memory layout
- Difficult to interface with existing ND100 software
- Library complexity (every string function needs two variants)

**Files that would change:** Same as Option C plus extensive runtime library.

---

### Option F: Runtime Subroutines `_lbyte`/`_sbyte` (Stepping Stone)

**Description:** Keep 16-bit byte pointers (like Option B) but replace
inline LBYT/SBYT sequences with calls to runtime subroutines.  This is
exactly what the Nova backend does (see `arch/nova/README`).

**How it works:** The byte pointer is a 16-bit byte address in a single
register.  To dereference, call `_lbyte` which handles the T=0 setup,
LBYT, and cleanup.  To store a byte, call `_sbyte`.

**Runtime subroutine `_lbyte` (hypothetical):**

```asm
; _lbyte: Load byte.  X = byte address, returns byte in A.
; Preserves X. Clobbers T.
_lbyte:
    rclr dt               ; T = 0
    lbyt                  ; A = byte at (T + X>>1), byte_sel = X&1
    jmp 0,l               ; return (through link register)
```

**Runtime subroutine `_sbyte` (hypothetical):**

```asm
; _sbyte: Store byte.  A = byte value, X = byte address.
; Preserves A, X. Clobbers T.
_sbyte:
    rclr dt               ; T = 0
    sbyt                  ; store A[7:0] at byte address X
    jmp 0,l               ; return
```

**Assembly example (`*s++` loop):**

```asm
    ldx ,b 2              ; load 16-bit byte pointer
loop:
    jpl i [.word _lbyte]  ; A = *s (subroutine call)
    jaz done              ; exit if null
    stx ,b -1             ; save pointer across call
    sta ,b 2              ; store char as putch argument
    jpl i [.word _putch]
    ldx ,b -1             ; restore pointer
    rinc dx               ; s++
    jmp loop
done:
```

**~8 instructions** per iteration.

**Pros:**
- Simplest to implement -- minimal compiler changes
- 16-bit pointers, fits in CLASSA
- Proven pattern (Nova uses this exact approach)
- Easy to test incrementally
- Subroutines can be optimised independently
- Good stepping stone to Option B

**Cons:**
- Subroutine call overhead per byte access (~3 instructions: jpl + body + return)
- Cannot optimise T=0 persistence across accesses
- Slightly slower than inline LBYT (Option B)

**Files that would change:**

| File | Changes |
|------|---------|
| `arch/nd100/macdefs.h` | Same changes as Option B |
| `arch/nd100/table.c` | UMUL templates for char: emit `jpl [_lbyte]` instead of inline lbyt; ASSIGN for char: emit `jpl [_sbyte]` |
| `arch/nd100/local.c` | Same changes as Option B |
| `arch/nd100/local2.c` | Same changes as Option B |
| `arch/nd100/code.c` | Same changes as Option B |
| New: runtime library | `_lbyte`, `_sbyte` assembly routines |

---

### Option G: Compiler Flag to Select Mode

**Description:** Add a flag like `-mbyte-pointer=32|16` to switch between
Option A (32-bit) and Option B or F (16-bit) at compile time.

**How it works:** The flag sets a global that SZPOINT checks at runtime (or
selects between two macdefs.h configurations).

**Pros:**
- Can test both approaches with the same compiler build
- Gradual migration path
- Backwards compatibility

**Cons:**
- Dual code paths in 5+ files -- double the maintenance
- Table.c would need conditional templates or two versions
- Testing matrix doubles
- Adds complexity without adding capability

**Files that would change:** All files from Options B/F, plus driver
changes in `cc/driver/` for flag handling.

---

## 5. Comparison Tables

### Instruction Counts

Instruction counts per operation for each option.  Counts are for the common
case where the pointer is on the stack (not already in a register).

| Operation | A (32-bit) | B (16-bit) | C (word char) | D (B+cache) | F (subroutine) |
|-----------|-----------|-----------|---------------|-------------|----------------|
| Load char ptr from stack | 2 (ldt+ldx) | 1 (ldx) | 1 (ldx) | 1 (ldx) | 1 (ldx) |
| `*s` (dereference) | 3 (ldt+ldx+lbyt) | 2-3 (rclr+lbyt or ldx+rclr+lbyt) | 1 (lda ,x 0) | 1-2 (lbyt or rclr+lbyt) | 2 (jpl _lbyte + rtn) |
| `s++` | 1-2 (min or rinc) | 1 (rinc dx) | 1 (min or aad) | 1 (rinc dx) | 1 (rinc dx) |
| `*s++` full loop iter | **17** | **~10** | **~4** | **~4-6** | **~8** |
| `s[i]` (indexed) | 5 | 4-5 | 2 | 3-4 | 3-4 |
| `*s = c` (store byte) | 4 | 3-4 | 1 (sta ,x 0) | 2-3 | 3 (jpl _sbyte + rtn) |
| strlen loop body | ~7 | ~4-5 | ~3 | ~3 | ~5-6 |

### Register Pressure

| Aspect | A (32-bit) | B (16-bit) | C (word) | F (subr) |
|--------|-----------|-----------|----------|----------|
| char* register class | CLASSB (2 pairs) | CLASSA (4 regs) | CLASSA (4 regs) | CLASSA (4 regs) |
| Conflicts with long? | **Yes** | No | No | No |
| Conflicts with float? | Indirect (via CLASSC overlap) | No | No | No |
| Registers needed per char* | 2 (pair) | 1 | 1 | 1 |
| Max simultaneous char* in regs | 1 (maybe 2) | 3-4 | 3-4 | 3-4 |

### Memory Usage

| Aspect | A (32-bit) | B (16-bit) | C (word) | F (subr) |
|--------|-----------|-----------|----------|----------|
| char* on stack | 2 words | 1 word | 1 word | 1 word |
| char* as argument | 2 words | 1 word | 1 word | 1 word |
| String "Hello" (6 bytes) | 3 words | 3 words | **6 words** | 3 words |
| Stack frame (putstr) | 3 locals + 2 arg | 1 local + 1 arg | 1 local + 1 arg | 1 local + 1 arg |

```mermaid
graph LR
    subgraph stack32["Stack: 32-bit char* (Option A)"]
        direction TB
        S32_BP["B+2: ptr MSW (T)"]
        S32_BPL["B+3: ptr LSW (X)"]
        S32_L1["B-1: temp 1"]
        S32_L2["B-2: temp 2"]
        S32_L3["B-3: temp 3"]
    end

    subgraph stack16["Stack: 16-bit byte ptr (Option B)"]
        direction TB
        S16_BP["B+2: byte ptr (X)"]
        S16_L1["B-1: temp 1"]
    end

    style stack32 fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    style stack16 fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    style S32_BP fill:#FFF3E0,stroke:#E65100,color:#E65100
    style S32_BPL fill:#FFF3E0,stroke:#E65100,color:#E65100
    style S32_L1 fill:#FFF3E0,stroke:#E65100,color:#E65100
    style S32_L2 fill:#FFF3E0,stroke:#E65100,color:#E65100
    style S32_L3 fill:#FFF3E0,stroke:#E65100,color:#E65100
    style S16_BP fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    style S16_L1 fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
```

### Address Space

| Aspect | A (32-bit) | B (16-bit, T=0) | C (word) | D (B+T-base) |
|--------|-----------|-----------------|----------|---------------|
| Byte-addressable words | Full 64K | Lower 32K | N/A (word access) | Full 64K |
| Byte-addressable bytes | 128K | 64K | N/A | 128K |
| Typical data segment | Fits | Fits | Fits | Fits |
| Large data (>32K words) | OK | Needs T!=0 | OK | OK |

### Compiler Change Complexity

| Aspect | A | B | C | D | E | F | G |
|--------|---|---|---|---|---|---|---|
| macdefs.h changes | 0 | 5-6 | 2-3 | 5-6 | 2-3 | 5-6 | 5-6 |
| table.c templates | 0 | ~15 | ~10 (remove) | ~15 | ~10 | ~8 | ~20 |
| local.c changes | 0 | 3-4 | 2-3 | 3-4 | 2-3 | 3-4 | 3-4 |
| local2.c changes | 0 | 5-6 | 3-4 | 6-8 | 3-4 | 5-6 | 6-8 |
| code.c changes | 0 | 2-3 | 1-2 | 2-3 | 1-2 | 2-3 | 2-3 |
| Runtime library | 0 | 0 | New | 0 | New (large) | New (small) | Both |
| Risk level | None | Medium | Medium | High | High | **Low** | High |

---

## 6. MMU Impact on Each Option

### How Each Option Interacts with the MMU

| Option | Memory Access Pattern | Page Table Used | MMU Impact |
|--------|----------------------|-----------------|------------|
| A (32-bit) | LBYT with T+X addressing | APT (always) | None |
| B (16-bit, T=0) | LBYT with T=0, X=byte_addr | APT (always) | None |
| C (word chars) | Normal word LDA/STA | APT (data modes) | None |
| D (T-base caching) | LBYT with variable T | APT (always) | None |
| E (hybrid) | Normal word + pack/unpack | APT (data modes) | None |
| F (subroutines) | LBYT inside _lbyte/_sbyte | APT (always) | None |
| G (flag) | Depends on selected mode | APT | None |

**The MMU is irrelevant to the choice of byte pointer strategy.**  All
options access data through the same virtual address space, and all use APT
for data access.  The MMU translates virtual to physical addresses
transparently regardless of whether the access is word-level or byte-level.

### Virtual vs Physical Address Space

The compiler operates entirely in the 16-bit virtual address space.  The
physical address space (19-bit for MMS1, 24-bit for MMS2) is managed by the
operating system through page table configuration and is invisible to
compiled code.

Key facts:

- LBYT/SBYT pass their computed word address through the normal MMU path
- The `true` (UseAPT) flag in the emulator's MemoryRead call confirms this
- Page protection (read/write/fetch bits) applies equally to word and byte
  access
- Ring protection works the same for all access types

### Why 32K Virtual Words is Sufficient for T=0

With T=0, the X register (16-bit unsigned) addresses bytes in words
0 through 32767.  This covers the lower 32K words of the 64K-word virtual
data space.

In practice, ND100 programs have:
- A data segment starting at low addresses
- A stack growing downward from high addresses
- Typical data segments well under 32K words

Even if data exceeds 32K words, only **byte data** (strings, char arrays)
needs byte-level access.  Integer arrays, structs, and other data use normal
word pointers.  It is extremely rare for a program to have more than 32K
words of byte-addressable data.

If this limit is ever hit, Option D (T-base caching) extends coverage to the
full 64K-word address space without changing the pointer representation.

---

## 7. Testing Paths

Each option can be tested **without committing to compiler code changes**.

### Testing Option A: Current State (Baseline)

**Goal:** Establish instruction-count baselines for string operations.

1. Build the compiler as-is:
   ```
   make clean && make
   ```

2. Compile test programs and capture assembly output:
   ```
   cc/ccom/nd100-nd-bsd-ccom -xuchar tests/nd100/hello.c > /tmp/hello.s
   ```

3. Count instructions for key patterns:
   - `*s` dereference: count ldt+ldx+lbyt sequences
   - `*s++`: count full loop bodies
   - String argument passing: count std (double-word store) sequences

4. Record baseline metrics:
   - Total instructions per function
   - Stack frame sizes (`.word N` directives)
   - Number of LBYT/SBYT instructions
   - Number of ldt/ldx pairs (pointer reloads)

5. Run existing tests to confirm baseline:
   ```
   tests/nd100/run_tests.sh
   ```

### Testing Option B: 16-bit Byte Pointers (By Hand)

**Goal:** Verify the T=0 approach works and measure improvement.

1. Write the **expected assembly** for hello.c by hand using the T=0
   pattern.  Use the putstr function as the primary example:
   ```asm
   _putstr:
       copy sl da
       jpl i [.word csav ]
       .word 01
       ldx ,b 2              ; load 16-bit byte pointer
       rclr dt               ; T = 0
   L_loop:
       lbyt                  ; A = *s
       jaz L_done
       stx ,b -1             ; save pointer
       sta ,b 2              ; putch arg
       jpl i [.word _putch]
       ldx ,b -1             ; restore pointer
       rinc dx               ; s++
       rclr dt               ; T = 0
       jmp L_loop
   L_done:
       jmp i [.word cret ]
   ```

2. Compare instruction counts against the baseline (Option A) output.

3. Write a **test assembly file** with byte access sequences:
   ```asm
   ; test_byte_access.s
   ; Test LBYT with T=0 approach
       rclr dt           ; T = 0
       ldx [.word test_string * 2]  ; byte address of string
       lbyt              ; should load 'H' (0110)
       ; verify A == 0110 (ASCII 'H')
   ```

4. Assemble and run on the nd100x emulator to verify:
   - Correct byte is loaded
   - T and X preserved after LBYT
   - Incrementing X advances to next byte
   - Byte ordering (even=high, odd=low) matches expectations

### Testing Option C: Word Characters (By Hand)

**Goal:** Measure memory impact and code simplification.

1. Write expected assembly for hello.c with word-sized characters:
   ```asm
   _putstr:
       copy sl da
       jpl i [.word csav ]
       .word 01
       ldx ,b 2          ; load word pointer
   L_loop:
       lda ,x 0          ; A = *s (one word per char)
       jaz L_done
       sta ,b 2          ; putch arg
       jpl i [.word _putch]
       ldx ,b 2          ; reload (clobbered by call)
       min ,b 2          ; s++
       jmp L_loop
   L_done:
       jmp i [.word cret ]
   ```

2. Calculate memory for string literals:
   - "Hello World\n\0" = 13 characters = 13 words (vs 7 words packed)
   - Measure total .data segment size difference

3. Identify all string operations that would need word-char variants.

### Testing Option F: Runtime Subroutines (By Hand)

**Goal:** Verify _lbyte/_sbyte work correctly on the emulator.

1. Write `_lbyte` and `_sbyte` in ND100 assembly:
   ```asm
   ; _lbyte: Load byte at byte address X. Returns byte in A.
   ; Preserves X. Clobbers T.
   _lbyte:
       rclr dt
       lbyt
       jmp 0,l

   ; _sbyte: Store byte A at byte address X.
   ; Preserves A, X. Clobbers T.
   _sbyte:
       rclr dt
       sbyt
       jmp 0,l
   ```

2. Write a test harness:
   ```asm
   ; Test: load each byte of "Hello" and verify
       rclr dt
       ldx [.word hello_str * 2]    ; byte address of "Hello"
       jpl i [.word _lbyte]         ; should return 'H' (0110)
       ; check A == 0110
       rinc dx
       jpl i [.word _lbyte]         ; should return 'e' (0145)
       ; check A == 0145
   ```

3. Assemble and run on the nd100x emulator.

4. Test edge cases:
   - Byte at word boundary (even X)
   - Byte within word (odd X)
   - Null byte (X pointing to 0x0000 word)
   - Store and reload same byte
   - Sequential access through a string

---

## 8. Recommended Path and Phased Approach

```mermaid
graph TD
    P0["Phase 0<br/>Establish Baseline"]
    P1["Phase 1<br/>Write csav/cret + crt0"]
    P2["Phase 2<br/>Implement Option F<br/>(subroutines)"]
    P3["Phase 3<br/>Implement Option B<br/>(inline 16-bit)"]
    P4["Phase 4<br/>Add MOVB/BFILL<br/>string ops"]

    P0 --> P1
    P1 --> P2
    P2 --> P3
    P3 --> P4

    style P0 fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    style P1 fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    style P2 fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    style P3 fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    style P4 fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
```

### Phase 0: Establish Baseline

**Prerequisites:** Working compiler build.

**Actions:**
- Compile hello.c and other test programs
- Count instructions for string operations
- Record stack frame sizes
- Document current register allocation patterns
- Run all existing tests, record pass/fail

**Deliverables:** Baseline metrics document with instruction counts per
pattern.

### Phase 1: Write csav/cret + crt0

**Prerequisites:** Phase 0 complete.

**Why first:** The compiler already emits `jpl i [.word csav]` and
`jmp i [.word cret]` but these runtime routines do not exist yet.
No testing of any option is possible on the emulator without them.

**Actions:**
- Write `csav` (function prologue): save registers, set up frame pointer,
  allocate stack space
- Write `cret` (function epilogue): restore registers, deallocate stack,
  return
- Write `crt0` (C runtime startup): initialise stack, call `_main`, handle
  exit
- Test on nd100x emulator with a minimal program

**Deliverables:** Working runtime that can execute compiled C functions on
the emulator.

### Phase 2: Implement Option F (Subroutines) -- Quick Win

**Prerequisites:** Phase 1 complete (csav/cret working).

**Why this first:** Option F is the lowest-risk path to 16-bit byte
pointers.  It requires the same `macdefs.h` changes as Option B but uses
simpler code generation templates (subroutine calls instead of inline
sequences).  If something goes wrong, the subroutine approach is easier to
debug than inline code.

**Actions:**
- Write `_lbyte` and `_sbyte` runtime subroutines
- Change `SZPOINT` to return 16 for all types
- Update `macdefs.h`: szty, PCLASS, RETREG, GCLASS
- Update `table.c`: char pointer templates to use jpl calls
- Update `local.c`, `local2.c`, `code.c` for 16-bit char pointers
- Update all tests in `tests/nd100/`
- Test on emulator

**Deliverables:** Working compiler with 16-bit byte pointers and subroutine
byte access.  All tests pass.

### Phase 3: Implement Option B (Inline 16-bit) -- End State

**Prerequisites:** Phase 2 complete and stable.

**Why next:** With Phase 2 proven, the pointer representation is already
16-bit.  This phase just optimises the byte access from a subroutine call
to inline LBYT/SBYT with T=0 setup.

**Actions:**
- Update `table.c`: replace jpl _lbyte/\_sbyte with inline rclr+lbyt/sbyt
- Add T=0 setup before each LBYT/SBYT
- Optimise: suppress rclr when T is known to be 0
- Update tests with new expected output
- Benchmark instruction counts against Phase 2

**Deliverables:** Working compiler with inline 16-bit byte pointers.
Instruction counts matching the Option B estimates in Section 5.

### Phase 4: Add MOVB/BFILL String Operations

**Prerequisites:** Phase 3 complete.

**Why last:** The MOVB (move bytes) and BFILL (byte fill) instructions
provide hardware-accelerated string operations.  These benefit all byte
pointer approaches and are an independent optimisation.

**Actions:**
- Implement MOVB support for `memcpy`/`memmove` of byte data
- Implement BFILL support for `memset` of byte data
- Add peephole patterns to recognise byte copy/fill loops

**Deliverables:** Hardware-accelerated string operations.

---

## 9. Decision Criteria

### When to Move from Phase 0 to Phase 1

- [ ] Compiler builds successfully
- [ ] hello.c compiles to assembly matching hello.expected
- [ ] Baseline instruction counts documented
- [ ] All existing tests in `tests/nd100/` pass

### When to Move from Phase 1 to Phase 2

- [ ] csav routine saves and restores registers correctly
- [ ] cret routine restores frame and returns correctly
- [ ] crt0 initialises stack and calls _main
- [ ] A minimal C program runs on the nd100x emulator
- [ ] Stack frame layout matches what the compiler generates
- [ ] Function calls and returns work (at least 2 call levels deep)

### When to Move from Phase 2 to Phase 3

- [ ] All tests pass with 16-bit byte pointers and subroutine calls
- [ ] _lbyte correctly loads bytes at even and odd addresses
- [ ] _sbyte correctly stores bytes at even and odd addresses
- [ ] Pointer arithmetic works (s++, s+n, s-t)
- [ ] Pointer comparisons work (s < t, s == t)
- [ ] Word-to-byte pointer conversion correct (PCONV)
- [ ] Byte-to-word pointer conversion correct (reverse PCONV)
- [ ] Function arguments and return values work for char*
- [ ] hello.c runs correctly on the emulator
- [ ] No regression in non-char-pointer code

### When to Move from Phase 3 to Phase 4

- [ ] All tests pass with inline LBYT/SBYT
- [ ] Instruction counts for *s++ match Option B estimates (~10)
- [ ] No T register corruption across operations
- [ ] Register allocation stable (no unexpected spills)
- [ ] Performance improvement confirmed against Phase 2 baseline
- [ ] Edge cases tested: null pointer, pointer to last byte, boundary
  conditions

### Choosing Option C (Word Chars) Instead

If the following are ALL true, Option C may be preferable:
- [ ] Target programs do not interoperate with external byte data
- [ ] Memory usage is not a concern (strings use 2x space)
- [ ] Standard C `sizeof(char) == 1` semantics are not required
- [ ] No need to process binary file formats

### Staying with Option A (Status Quo)

Option A remains appropriate if:
- [ ] The compiler is primarily for testing/education, not production use
- [ ] Code size and speed are not priorities
- [ ] The 32-bit pointer approach "just works" and there are bigger fish
  to fry
