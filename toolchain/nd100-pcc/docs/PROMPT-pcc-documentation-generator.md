# Prompt: Generate PCC ND-100 Backend Documentation

Use this prompt with an LLM that has access to the PCC source code. Feed it the files listed below and ask it to generate the documentation.

---

## The Prompt

You are a technical writer who specializes in making compiler internals understandable to systems programmers who are NOT compiler experts. Your audience knows C and ND-100 assembly but has never worked on a compiler before.

I need you to generate comprehensive documentation for the PCC (Portable C Compiler) backend targeting the ND-100 minicomputer. The documentation should be in Markdown with Mermaid diagrams.

### What to document

#### 1. The Big Picture: How C Becomes Assembly

Create a Mermaid flowchart showing the full pipeline:
- C source -> CPP (preprocessor) -> ccom pass1 (parsing, tree building, optimization) -> ccom pass2 (register allocation, code generation) -> cc2 (peephole optimizer) -> assembly output
- Show which files implement each stage
- Show what data flows between stages (IR format, tree nodes, assembly text)

#### 2. The Two-Pass Architecture

Explain pass1 and pass2 with diagrams:
- Pass1: How C expressions become tree nodes (buildtree), how clocal() transforms them, how ecomp() emits IR
- Pass2: How IR trees are matched against table.c templates, how registers are allocated, how assembly is emitted

#### 3. The Template Table (table.c)

This is the MOST IMPORTANT section. For EVERY entry in arch/nd100/table.c:
- What C pattern it matches (e.g., "integer addition", "char pointer dereference", "assign int to global")
- What ND-100 assembly it generates
- What the NEEDS() constraints mean in plain English
- What each zzzcode (like ZR, ZS, ZH, ZK, Zb, Zc, Zf, Ze, etc.) does

Format each entry as:

```
### Template: ASSIGN int to stack variable
- **Table line**: 566-570
- **Pattern**: `variable = register` where variable is on the stack (B-relative)
- **C example**: `int x; x = 42;`
- **Left operand**: SOREG (stack variable, B-relative offset)
- **Right operand**: SAREG (value in A register)
- **Constraints**: NORIGHT(RegD) - D register must not hold the right operand
- **Assembly**: `sta ,b OFFSET` (store A to B-relative address)
- **Zzzcode**: Ze - emits `sta` or `stt` depending on register
```

#### 4. The Zzzcode Reference (local2.c zzzcode())

For EVERY case in the zzzcode() switch statement:
- Letter code (e.g., 'R', 'S', 'H', 'K', 'b', 'c', etc.)
- Human-readable name (e.g., "Load byte via char pointer", "Store byte via char pointer")
- What it does step by step
- What ND-100 instructions it emits
- When it is used (which templates reference it)

#### 5. The Key Functions

For each of these functions, explain what it does, when it is called, and what decisions it makes:

**Pass 1 (arch/nd100/local.c, arch/nd100/code.c):**
- `clocal()` - Machine-dependent tree transformations. What patterns does it look for? What does it change?
- `offcon()` - Converts bit offsets to address offsets for struct member access
- `ninval()` - Emits initialized data for global variables
- `defzero()` - Emits BSS (uninitialized) data allocations
- `andable()` - Can this node's address be taken?
- `classb_reduce()` - Register pressure reduction for char pointers
- `mycallspec()` - Function calling convention setup (which registers for args/returns)

**Pass 2 (arch/nd100/order.c, arch/nd100/local2.c):**
- `notoff()` - Can this offset be used for OREG (register+offset) addressing?
- `offstar()` - Convert UMUL address into OREG form
- `shumul()` - Shape matching for UMUL nodes
- `myormake()` - Custom OREG creation
- `adrput()` - Emit an address operand in ND-100 assembly format
- `conput()` - Emit a constant/symbol in assembly format
- `prologue()` / `epilogue()` - Function entry/exit code
- `COLORMAP()` - Can the register interference graph be colored? (register allocation feasibility)

#### 6. Node Types and Shapes

Create a reference table:
- SAREG, SBREG, SCREG - what register classes these represent on ND-100
- SOREG, SNAME, SCON, SZERO, SONE, S8BIT - what operand shapes these match
- TWORD, TPOINT, TCHAR, TUCHAR, TLONG, TULONG, TPTRTO - what C types these represent
- INAREG, INBREG, INCREG, FOREFF - what result locations these specify

#### 7. ND-100 Register Model

Create a diagram showing:
- A, D, T, X registers (16-bit each)
- Register pairs: AD (32-bit long/charptr), TX (charptr byte pointer)
- Register triple: ADT (48-bit float)
- CLASSA (A or D), CLASSB (AD or TX), CLASSC (ADT)
- How char pointers work: T = word address, X = byte offset within word
- How lbyt/sbyt instructions access bytes

#### 8. The OREG Formation Pipeline

Create a Mermaid sequence diagram showing:
1. Pass1 creates UMUL(PLUS(REG, ICON)) tree
2. Pass2 canon() calls oreg2()
3. oreg2() calls oregok() which calls notoff()
4. If accepted, ormake() converts to OREG node
5. If rejected, offstar() materializes address into register
6. Template matching finds SOREG or SAREG match

#### 9. The Char Pointer (charptr) System

This deserves its own section because ND-100 char pointers are 2 words:
- How char* is 2 words (T=word addr, X=byte index)
- How lbyt reads a byte, sbyt writes a byte
- How cptr_add/cptr_sub runtime helpers work
- How the register allocator handles CLASSB pairs
- Why COLORMAP fails with too many char pointers
- How classb_reduce() splits expressions to reduce pressure

#### 10. The Spill Mechanism

Explain what happens when a function's frame exceeds 127 words:
- Static .bss overflow area
- How adrput() redirects far B-relative OREGs
- Why recursive functions can't use static spill
- The spill_active / spill_near_limit / spill_label variables

### Files to read

Feed the LLM these files (in this order):
1. `arch/nd100/macdefs.h` - Machine definitions (sizes, alignments, registers)
2. `arch/nd100/table.c` - Code generation templates (THE most important file)
3. `arch/nd100/local2.c` - Zzzcode implementations and address formatting
4. `arch/nd100/local.c` - Pass1 machine-dependent transformations
5. `arch/nd100/code.c` - Function prologue/epilogue, calling convention
6. `arch/nd100/order.c` - OREG formation, template ordering
7. `mip/pass2.h` - Pass2 data structures and macros (for context)
8. the old project notes - Project overview (for context)

### Output format

- Single Markdown file
- Mermaid diagrams for all flowcharts and sequence diagrams
- Use WCAG 2.1 AA accessible colors in Mermaid (blue #E3F2FD/#0D47A1, teal #E0F7FA/#00838F, green #E8F5E9/#2E7D32, purple #F3E5F5/#7B1FA2, orange #FFF3E0/#E65100)
- Every zzzcode explained with both the letter AND a human-readable name
- Every template explained with a C code example
- Cross-references between templates and zzzcodes
- A glossary of PCC-specific terms at the end

### What NOT to include

- Do not include Unicode in any code examples
- Do not include the full source code of any file (just relevant snippets)
- Do not speculate about bugs or missing features
- Do not describe other architectures (only ND-100)
