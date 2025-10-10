# Introduction to the PCC-ND500 Code

**Target Audience**: Developers new to the PCC codebase who want to understand how C source code is compiled into ND-500/ND-100 assembly language.

**Goal**: This compiler aims to compile BSD 2.11 source code to run on the ND-100 minicomputer.

## Table of Contents
1. [Compilation Pipeline Overview](#compilation-pipeline-overview)
2. [Pass 0: Preprocessor (cpp)](#pass-0-preprocessor-cpp)
3. [Pass 1: Front-End (cc1)](#pass-1-front-end-cc1)
4. [Pass 2: Back-End (cc2)](#pass-2-back-end-cc2)
5. [Intermediate Code Format](#intermediate-code-format)
6. [Template Matching System](#template-matching-system)
7. [Key Data Structures](#key-data-structures)
8. [Example: Compiling a Simple Function](#example-compiling-a-simple-function)
9. [Architecture-Specific Challenges](#architecture-specific-challenges)

---

## Compilation Pipeline Overview

The PCC compiler follows a multi-pass architecture, separating concerns between lexical analysis, parsing, optimization, and code generation.

```mermaid
graph LR
    A[C Source<br/>example.c] --> B[cpp<br/>Preprocessor]
    B --> C[Preprocessed<br/>Source]
    C --> D[cc1<br/>Front-End]
    D --> E[Intermediate<br/>Code .ic]
    E --> F[cc2<br/>Back-End]
    F --> G[Assembly<br/>example.s]
    G --> H[as<br/>Assembler]
    H --> I[Object<br/>example.o]
    I --> J[ld<br/>Linker]
    J --> K[Executable<br/>a.out]

    style B fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style D fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style F fill:#E91E63,stroke:#C2185B,stroke-width:2px,color:#fff
```

### Pipeline Stages

| Stage | Program | Input | Output | Primary Files |
|-------|---------|-------|--------|---------------|
| **Pass 0** | `cpp` | `.c` | Expanded `.c` | `cpp.c`, `cpy.y`, `yylex.c` |
| **Pass 1** | `cc1` | Expanded `.c` | `.ic` (intermediate code) | `cgram.y`, `scan.c`, `pftn.c`, `trees.c`, `code.c` |
| **Pass 2** | `cc2` | `.ic` | `.s` (assembly) | `reader.c`, `match.c`, `allo.c`, `local2.c`, `table.c` |
| **Assembly** | `as` | `.s` | `.o` (object) | External assembler |
| **Linking** | `ld` | `.o` | `a.out` | External linker (not yet implemented) |

---

## Pass 0: Preprocessor (cpp)

### Purpose
Handles C preprocessor directives before compilation begins.

### Key Files
- **`cpp.c`**: Main preprocessor logic
- **`cpy.y`**: Yacc grammar for preprocessor expressions
- **`yylex.c`**: Lexical analyzer for preprocessor

### Functionality
```mermaid
graph TD
    A[Source File] --> B[cpp]
    B --> C{Directive?}
    C -->|#include| D[File Inclusion]
    C -->|#define| E[Macro Expansion]
    C -->|#ifdef| F[Conditional Compilation]
    C -->|#pragma| G[Pragmas]
    D --> H[Expanded Source]
    E --> H
    F --> H
    G --> H
    H --> I[To cc1]

    style B fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style D fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style E fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style F fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style G fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style H fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
```

### Operations
- **`#include`**: File inclusion (recursively processes headers)
- **`#define`**: Macro definition and expansion
- **`#ifdef/#ifndef/#if`**: Conditional compilation
- **`#pragma`**: Compiler directives
- **`#line`**: Line number control for error messages

---

## Pass 1: Front-End (cc1)

### Purpose
Parses C source into an abstract syntax tree (AST), performs type checking, and generates intermediate code.

### Architecture

```mermaid
graph TD
    A[Preprocessed Source] --> B[scan.c<br/>Lexical Analysis]
    B --> C[Tokens]
    C --> D[cgram.y<br/>Parser]
    D --> E[Parse Tree]
    E --> F[pftn.c<br/>Type Checking]
    F --> G[trees.c<br/>Tree Building]
    G --> H[optim.c<br/>Optimization]
    H --> I[code.c<br/>IC Generation]
    I --> J[Intermediate Code<br/>.ic file]

    style D fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style G fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style H fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style I fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
```

### Key Files and Responsibilities

#### 1. **`scan.c`** - Lexical Scanner
**Purpose**: Converts source text into tokens.

**Key Functions**:
```c
int yylex()      // Returns next token
int lxmatch(c)   // Match character
int lxstr(ct)    // String literal handling
```

**Token Types**:
- Keywords: `if`, `while`, `return`, `int`, etc.
- Identifiers: Variable/function names
- Constants: Integer, character, string literals
- Operators: `+`, `-`, `*`, `/`, `=`, etc.
- Punctuation: `;`, `,`, `{`, `}`, etc.

#### 2. **`cgram.y`** - C Grammar Parser
**Purpose**: Yacc-based parser implementing C language grammar.

**Structure**:
```yacc
%token NAME STRING ICON FCON
%token IF ELSE WHILE FOR RETURN
%left '+' '-'
%left '*' '/'

%%
program: /* empty */
       | program external_definition
       ;

external_definition: function_definition
                   | declaration
                   ;

function_definition: type_specifier NAME '(' parameter_list ')' compound_statement
                   ;
```

**Output**: Parse tree with type information

#### 3. **`pftn.c`** - Type Checking and Symbol Management
**Purpose**: Manages function declarations, parameter lists, and type validation.

**Key Functions**:
```c
void defid(p, class)        // Define identifier
NODE *tymerge(p, q)         // Merge types
NODE *dclstruct(op)         // Structure declaration
void fixtype(p, class)      // Fix type inconsistencies
```

**Responsibilities**:
- Symbol table management
- Type compatibility checking
- Function prototype validation
- Structure/union layout calculation

#### 4. **`trees.c`** - AST Construction
**Purpose**: Builds and manipulates abstract syntax trees representing expressions and statements.

**Key Functions**:
```c
NODE *buildtree(op, l, r)   // Build tree node with operator and children
NODE *block(op, l, r, t, d)  // Create type node
NODE *doszof(p)             // Handle sizeof operator
NODE *cast(p, t)            // Type casting
NODE *clocal(p)             // Machine-dependent tree mods (calls local.c)
```

**NODE Structure** (from `manifest.h`):
```c
typedef struct node {
    int op;              // Operation code (PLUS, MINUS, ASSIGN, etc.)
    int type;            // Data type (INT, CHAR, POINTER, etc.)
    int rval;            // Right value (register, label, etc.)
    union {
        char *name;      // For NAME nodes
        int ival;        // For ICON (integer constant) nodes
    } lval;
    struct node *left;   // Left child
    struct node *right;  // Right child
} NODE;
```

**Tree Transformations**:
```mermaid
graph TD
    A["a = b + c * d"] --> B[ASSIGN]
    B --> C[NAME: a]
    B --> D[PLUS]
    D --> E[NAME: b]
    D --> F[STAR]
    F --> G[NAME: c]
    F --> H[NAME: d]

    style B fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style D fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style F fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style C fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style E fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style G fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style H fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
```

#### 5. **`optim.c`** - Tree Optimization
**Purpose**: Performs machine-independent optimizations on the AST.

**Optimizations**:
- **Constant folding**: `2 + 3` → `5`
- **Strength reduction**: `x * 2` → `x << 1`
- **Dead code elimination**: Unreachable code removal
- **Common subexpression**: Identify repeated expressions

**Key Functions**:
```c
NODE *optim(p)              // Main optimization entry
NODE *fortarg(p)            // Fortran-style optimizations
NODE *conval(l, o, r)       // Constant value computation
```

#### 6. **`code.c`** - Intermediate Code Generation
**Purpose**: Traverses the optimized AST and emits intermediate code (IC) instructions.

**Key Functions**:
```c
void ecode(p)               // Generate code for expression tree
void iccode(code)           // Output IC instruction without argument
void icnumcode(code, val)   // Output IC with numeric argument
void icstrcode(str)         // Output IC with string argument
void icfbeg(con1, con2, con3, name)  // Function begin
void icfend()               // Function end
void branch(n)              // Branch to label
void deflab(n)              // Define label
void gencall(p, cookie)     // Function call
```

**Code Generation Process**:
```mermaid
graph TD
    A[Optimized AST] --> B[ecode]
    B --> C{Node Type}
    C -->|Expression| D[Expression IC]
    C -->|Statement| E[Statement IC]
    C -->|Function| F[Function IC]
    D --> G[iccode<br/>icnumcode]
    E --> G
    F --> H[icfbeg<br/>icfend]
    G --> I[.ic File]
    H --> I

    style B fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style G fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style H fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
```

### Example: Pass 1 Processing

**Input C Code**:
```c
int add(int a, int b) {
    return a + b;
}
```

**Processing Steps**:
1. **`scan.c`**: Tokenize → `INT`, `NAME(add)`, `LPAREN`, `INT`, `NAME(a)`, ...
2. **`cgram.y`**: Parse → Function definition with parameter list
3. **`pftn.c`**: Type check → Verify parameter types, return type
4. **`trees.c`**: Build AST → RETURN node with PLUS(NAME(a), NAME(b))
5. **`optim.c`**: Optimize → (No optimizations for this simple case)
6. **`code.c`**: Generate IC → Function begin, load parameters, add, return

**Output Intermediate Code** (conceptual):
```
FTEXT add
FBEG 0 8 0 add
LDA a
ADD b
RET
FEND
```

---

## Pass 2: Back-End (cc2)

### Purpose
Reads intermediate code, performs register allocation, matches instruction templates, and generates target assembly code.

### Architecture

```mermaid
graph TD
    A[Intermediate Code<br/>.ic file] --> B[reader.c<br/>IC Reader]
    B --> C[Expression Trees]
    C --> D[match.c<br/>Template Matcher]
    D --> E[order.c<br/>Evaluation Order]
    E --> F[allo.c<br/>Register Allocator]
    F --> G[local2.c<br/>Code Cleanup]
    G --> H[Assembly Output<br/>.s file]

    I[table.c<br/>Instruction Templates] -.-> D

    style B fill:#E91E63,stroke:#C2185B,stroke-width:2px,color:#fff
    style D fill:#9C27B0,stroke:#7B1FA2,stroke-width:2px,color:#fff
    style F fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
```

### Key Files and Responsibilities

#### 1. **`reader.c`** - IC Reader and Main Controller
**Purpose**: Reads intermediate code, reconstructs expression trees, and drives code generation.

**Key Functions**:
```c
int mainp2(argc, argv)      // Main entry for pass 2
NODE *eread()               // Read expression tree from IC
void delay(p)               // Handle delayed evaluation (++/--)
void codgen(p, cookie)      // Generate code for tree
void myreader(p)            // Machine-specific reading (calls local2.c)
```

**Process Flow**:
```mermaid
sequenceDiagram
    participant IC as Intermediate Code
    participant R as reader.c
    participant M as match.c
    participant A as allo.c
    participant O as Output

    Note over IC: Input (Red)
    Note over R: Backend Reader (Magenta)
    Note over M: Template Matcher (Purple)
    Note over A: Register Allocator (Teal)
    Note over O: Assembly Output (Green)

    IC->>R: Read IC instruction
    R->>R: eread() - Build tree
    R->>M: codgen() - Generate code
    M->>M: Match templates
    M->>A: Request registers
    A->>A: Allocate registers
    A->>M: Return register
    M->>O: Emit assembly
```

**IC Instruction Types**:
- **`FTEXT`**: Function text section
- **`FBEG`**: Function begin (prologue)
- **`FEND`**: Function end (epilogue)
- **`LDA`**: Load address
- **`ADD`**, **`SUB`**, **`MUL`**, **`DIV`**: Arithmetic
- **`ASSIGN`**: Assignment
- **`BRANCH`**: Conditional/unconditional branch
- **`CALL`**: Function call
- **`RET`**: Return from function

#### 2. **`match.c`** - Template Matching Engine
**Purpose**: Matches expression tree patterns against instruction templates defined in `table.c`.

**Key Functions**:
```c
void codgen(p, cookie)      // Main code generation entry
int match(p, cookie)        // Find matching template
void expand(p, cookie, str) // Expand template into assembly
int tshape(p, shape)        // Test if tree matches shape
```

**Matching Process**:
```mermaid
graph TD
    A[Expression Tree] --> B[match]
    B --> C{Template Match?}
    C -->|Yes| D[Calculate Cost]
    C -->|No| E[Try Next Template]
    D --> F{Better Cost?}
    F -->|Yes| G[Select Template]
    F -->|No| E
    E --> C
    G --> H[expand]
    H --> I[Generate Assembly]

    style B fill:#9C27B0,stroke:#7B1FA2,stroke-width:2px,color:#fff
    style D fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style G fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style H fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
```

**Template Structure** (from `table.c`):
```c
// Example: Integer addition
PLUS,    INTAREG|FORCC,      // Operation: PLUS, Result type: Integer in A-reg
  AWD,   TWORD,               // Left operand: Any word in WORD type
  AWD,   TWORD,               // Right operand: Any word in WORD type
  NAREG, RESC1|RESCC,         // Needs 1 A-reg, result in first, sets condition codes
  "\tADD AL,AR\n",            // Assembly template
```

**Template Components**:
- **Operation**: Tree node type (PLUS, ASSIGN, etc.)
- **Cookie**: Desired result type (INTAREG, INBREG, etc.)
- **Left/Right shapes**: Required operand forms (AWD=any word, SNAME=simple name)
- **Left/Right types**: Type constraints (TWORD, TCHAR, TPOINT)
- **Resource needs**: Register requirements (NAREG, NBREG)
- **Result codes**: How result is returned (RESC1, RESC2)
- **Assembly string**: Output template with expansion codes

#### 3. **`table.c`** - Instruction Templates (ND-500 Specific)
**Purpose**: Defines all instruction templates for the ND-500 target architecture.

**Size**: ~60 pages of templates covering all C operations

**Categories**:
- **Arithmetic**: ADD, SUB, MUL, DIV, MOD
- **Logical**: AND, OR, XOR, NOT
- **Shifts**: SHL, SHR, SAL, SAR
- **Comparisons**: EQ, NE, LT, GT, LE, GE
- **Memory**: LOAD, STORE, OREG (optimized register-relative)
- **Control**: BRANCH, CALL, RETURN
- **Conversions**: SCONV (sign extend), ZCONV (zero extend)
- **Pointers**: PLUS (pointer arithmetic), STAR (dereference)

**Expansion Codes** (in assembly templates):
- **`AL`**: Left operand address
- **`AR`**: Right operand address
- **`A1`**: First allocated register
- **`A2`**: Second allocated register
- **`C`**: Constant value
- **`F`**: Function name
- **`L`**: Label number

**Example Templates**:
```c
// Load constant into register
ASSIGN, INTAREG,
  SAREG, TWORD,
  SCON, TWORD,
  0, RLEFT,
  "\tLD AL,AR\n",

// Array subscript (pointer + offset)
PLUS, INTAREG|FOREFF,
  SAREG|SNAME|SOREG, TPOINT,
  SCON, TANY,
  NAREG, RESC1,
  "\tLDX A1,AL\n\tADDX A1,AR\n",
```

#### 4. **`order.c`** - Evaluation Order Determination
**Purpose**: Determines optimal evaluation order for expression trees, minimizing register pressure.

**Key Functions**:
```c
void order(p, cookie)       // Determine evaluation order
int stoasg(p, o)            // Store with assignment
int setasg(p, cookie)       // Set assignment
int setstr(p, q)            // Structure assignment
```

**Sethi-Ullman Numbering**:
Estimates register requirements for each subtree.

```mermaid
graph TD
    A["a + b * c"] --> B[PLUS: 2 regs]
    B --> C[NAME a: 1 reg]
    B --> D[STAR: 2 regs]
    D --> E[NAME b: 1 reg]
    D --> F[NAME c: 1 reg]

    style B fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style D fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style C fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style E fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff
    style F fill:#3F51B5,stroke:#303F9F,stroke-width:2px,color:#fff

    G[Evaluation Order] --> H[1. Load b]
    H --> I[2. Multiply by c]
    I --> J[3. Load a]
    J --> K[4. Add result]

    style H fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style I fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style J fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style K fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
```

**Strategy**:
- Evaluate subtree requiring more registers first
- Minimizes register spills to memory
- Critical for architectures with few registers (ND-100 has only 4 usable general registers)

#### 5. **`allo.c`** - Register Allocator
**Purpose**: Manages register allocation and spilling during code generation.

**Key Functions**:
```c
int ralloc(p, off)          // Allocate register for node
void rfree(r, off)          // Free register
void rbusy(r, off)          // Mark register busy
void rallo(p, off)          // Register allocation driver
```

**ND-100 Register Set**:
The ND-100 has 8 named registers (not numbered R0-R7):
```
A   - Accumulator (primary arithmetic)
D   - Data register (secondary accumulator, multiply/divide)
B   - Base register (indexed addressing)
X   - Index register (array access, byte pointer offset)
T   - Temporary register (general temporary)
L   - Link register (subroutine return addresses)
P   - Program counter
STS - Status register (condition codes)
```

**IMPORTANT - Register Naming Conventions**:

The compiler uses a three-layer register naming system:

1. **Compiler Internal Numbers** (from `mac2defs.h`):
```c
#define R1 0    // First scratch register
#define R2 1    // Second scratch register
#define R3 2    // First register variable
#define R4 3    // Second register variable
#define FP 4    // Frame pointer (base register for stack)
#define RR 5    // Record register
```

2. **Assembly Output Names** (from `local2.c` rnames array):
```c
char *rnames[] = {
    "r1", "r2",  // indices 0-1 (R1, R2 compiler numbers)
    "r3", "r4",  // indices 2-3 (R3, R4 compiler numbers)
    "b",  "r",   // indices 4-5 (FP=b, RR=record reg)
};
```

3. **Actual ND-100 CPU Registers** (hardware):
   - These assembly names ("r1", "r2", "r3", "r4", "b") are mapped to actual ND-100 hardware registers (A, D, B, X, T, L, P, STS) by the **assembler**, not the compiler.
   - The compiler only knows about R1-R4 and FP internally, outputs "r1"-"r4" and "b" in assembly.
   - See `docs/architecture/ND100_REGISTERS.md` for the actual CPU register details.

From `macdefs.h`:
```c
#define STKREG 4        // Logical stack pointer convention
#define NOREGVARS       // No register variables allowed
#define SZINT 32        // 32-bit integers (2 words on 16-bit machine)
#define SZPOINT 32      // 32-bit pointers (2 words)
```

**Allocation Strategy**:
```mermaid
stateDiagram-v2
    [*] --> Request
    Request --> Available: Register free?
    Available --> Allocate
    Request --> Busy: All busy
    Busy --> Spill: Save to stack
    Spill --> Allocate
    Allocate --> InUse
    InUse --> Free: Release
    Free --> [*]

    style Allocate fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style Busy fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style Spill fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style InUse fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
```

**Challenge**: ND-100 has very limited registers:
- Only 3 freely usable registers (A, D, T) for general computation
- B and X needed for indexed addressing and byte pointers
- L reserved for return addresses, P is program counter
- No register variables allowed (NOREGVARS defined)
- Requires aggressive spilling and careful management

#### 6. **`local2.c`** - Machine-Dependent Code Cleanup (ND-500 Specific)
**Purpose**: Performs target-specific optimizations and fixes after code generation.

**Key Functions**:
```c
void myreader(p)            // Post-process IC reading
void zzzcode(p, c)          // Handle zzzcodes in templates
void adrput(p)              // Output address
void conput(p)              // Output constant
int notoff(t, r, o, s)      // Offset validation
```

**Responsibilities**:
- **Instruction selection refinement**: Choose between alternative ND-500 instructions
- **Address mode optimization**: Use indexed addressing where possible
- **Peephole optimization**: Eliminate redundant loads/stores
- **Stack frame management**: Adjust offsets, handle calling conventions
- **Byte pointer normalization**: Handle 17-bit byte pointers (word address + byte offset)

**Byte Pointer Challenge**:
ND-100 is word-addressed (16-bit words), but C expects byte addressing. Byte pointers require:
- 16 bits for word address
- 1 bit for byte offset (left or right byte)
- Total: 17 bits → requires 2 registers (T + X)

```mermaid
graph LR
    A[Byte Pointer] --> B[T Register<br/>16-bit word address]
    A --> C[X Register<br/>Bit 15: byte offset<br/>0=left, 1=right]

    style B fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
    style C fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
```

**Example Optimization**:
```assembly
; Before:
LDA addr      ; Load to A
COPY SA SD    ; Copy A to D
ADD value, SD ; Add to D

; After:
LDD addr      ; Load directly to D
ADD value, SD ; Add to D
```

---

## Intermediate Code Format

### Purpose
The intermediate code (IC) provides a machine-independent representation between Pass 1 and Pass 2.

### IC Structure

**Format**: Text-based, line-oriented
**Encoding**: TIC (Textual Intermediate Code) instructions

### Key IC Instructions

| Instruction | Format | Purpose | Example |
|-------------|--------|---------|---------|
| **FTEXT** | `FTEXT name` | Start function text section | `FTEXT main` |
| **FBEG** | `FBEG con1 con2 con3 name` | Function begin (prologue) | `FBEG 0 16 0 add` |
| **FEND** | `FEND` | Function end (epilogue) | `FEND` |
| **EXPR** | `EXPR tree` | Expression tree | `EXPR PLUS(a,b)` |
| **ASSIGN** | `ASSIGN lhs rhs` | Assignment | `ASSIGN a PLUS(b,c)` |
| **BRANCH** | `BRANCH label` | Unconditional branch | `BRANCH L2` |
| **CBRANCH** | `CBRANCH cond label` | Conditional branch | `CBRANCH EQ(a,b) L3` |
| **LABEL** | `LABEL n` | Define label | `LABEL L2` |
| **CALL** | `CALL func args` | Function call | `CALL printf(str,val)` |
| **RETURN** | `RETURN expr` | Return from function | `RETURN a` |
| **DEFNAM** | `DEFNAM name` | Define variable | `DEFNAM count` |
| **COMMON** | `COMMON name size` | Common block | `COMMON buf 128` |

### Tree Encoding in IC

Expression trees are encoded in prefix notation:

**Example**:
```c
a = b + c * d;
```

**AST**:
```
ASSIGN
├── NAME(a)
└── PLUS
    ├── NAME(b)
    └── STAR
        ├── NAME(c)
        └── NAME(d)
```

**IC Encoding**:
```
ASSIGN NAME(a) PLUS(NAME(b) STAR(NAME(c) NAME(d)))
```

### IC Generation Example

**C Code**:
```c
int factorial(int n) {
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);
}
```

**Generated IC** (simplified):
```
FTEXT factorial
FBEG 0 4 1 factorial
DEFLAB L1
  CBRANCH LE(OREG(FP,4), ICON(1)) L2
  BRANCH L3
LABEL L2
  RETURN ICON(1)
LABEL L3
  ASSIGN TEMP1 MINUS(OREG(FP,4), ICON(1))
  CALL factorial(TEMP1)
  ASSIGN TEMP2 STAR(OREG(FP,4), TEMP2)
  RETURN TEMP2
FEND
```

---

## Template Matching System

### Purpose
The template matching system is the heart of code generation, translating tree patterns into target instructions.

### Matching Algorithm

```mermaid
flowchart TD
    A[Expression Tree Node] --> B{For each template}
    B --> C{Op matches?}
    C -->|No| B
    C -->|Yes| D{Cookie matches?}
    D -->|No| B
    D -->|Yes| E{Left shape OK?}
    E -->|No| B
    E -->|Yes| F{Right shape OK?}
    F -->|No| B
    F -->|Yes| G{Types compatible?}
    G -->|No| B
    G -->|Yes| H[Calculate cost]
    H --> I{Best so far?}
    I -->|No| B
    I -->|Yes| J[Remember template]
    J --> B
    B -->|All checked| K{Match found?}
    K -->|Yes| L[Expand template]
    K -->|No| M[Error: Can't generate code]

    style H fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style J fill:#9C27B0,stroke:#7B1FA2,stroke-width:2px,color:#fff
    style L fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
    style M fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
```

### Template Components Explained

#### 1. Operation (Op)
The tree node operation being matched:
- **PLUS**, **MINUS**, **STAR** (multiply), **DIV**, **MOD**
- **AND**, **OR**, **XOR**, **NOT**
- **ASSIGN**, **CALL**, **RETURN**
- **EQ**, **NE**, **LT**, **GT**, **LE**, **GE**
- **OREG** (offset from register)

#### 2. Cookie
Desired result type/location:
- **INTAREG**: Integer in A-class register (A, D, T)
- **INBREG**: Integer in B-class register (B, X)
- **FOREFF**: For side effect only (result not needed)
- **FORCC**: For condition codes (used in branch)
- **INAREG**: In A-register (input form)
- **INBREG**: In B-register (input form)

#### 3. Shapes
Operand patterns that can be matched:
- **SANY**: Any form
- **SAREG**: Value in A-class register
- **SBREG**: Value in B-class register
- **SNAME**: Simple variable name
- **SCON**: Constant
- **SOREG**: Offset from register (e.g., `offset(FP)` for frame pointer relative)
- **AWD**: Any word (SAREG | SNAME | SCON | SOREG)

#### 4. Types
Type constraints:
- **TANY**: Any type
- **TWORD**: 32-bit word (int, long, pointer)
- **TSHORT**: 16-bit short
- **TCHAR**: 8-bit char
- **TPOINT**: Pointer type
- **TUNSIGNED**: Unsigned variants

#### 5. Resource Needs
Register requirements:
- **0**: No registers needed
- **NAREG**: Need A-class registers
- **NBREG**: Need B-class registers
- **NASL**: Need A-class, left shareable
- **NASR**: Need A-class, right shareable

#### 6. Result Codes
How result is returned:
- **RLEFT**: Result in left operand location
- **RRIGHT**: Result in right operand location
- **RESC1**: Result in first allocated register
- **RESC2**: Result in second allocated register
- **RESCC**: Result in condition codes

### Template Example Walkthrough

**Goal**: Generate code for `a = b + c` where all are local variables.

**Tree**:
```
ASSIGN
├── NAME(a) [offset -4 from FP]
└── PLUS
    ├── NAME(b) [offset -8 from FP]
    └── NAME(c) [offset -12 from FP]
```

**Matching Process**:

**Step 1**: Match PLUS subtree
```c
// Template:
PLUS,    INTAREG,          // Want result in A-register
  AWD,   TWORD,            // Left: any word
  AWD,   TWORD,            // Right: any word
  NAREG, RESC1,            // Need 1 A-reg, result in it
  "\tLD A1,AL\n\tADD A1,AR\n",
```

**Match**:
- Op: PLUS ✓
- Cookie: INTAREG ✓
- Left: NAME(b) is SOREG → matches AWD ✓
- Right: NAME(c) is SOREG → matches AWD ✓
- Types: Both TWORD ✓

**Allocated**: A register

**Expansion**:
```assembly
LDA -8(FP)    # Load b into A (AL=-8(FP), A1=SA)
ADD -12(FP), SA  # Add c to A (AR=-12(FP))
```

**Step 2**: Match ASSIGN
```c
// Template:
ASSIGN,  FOREFF,           // Assignment for effect only
  SNAME|SOREG, TWORD,      // Left: simple name or offset from register
  SAREG, TWORD,            // Right: value in A-register
  0, RLEFT,                // No registers needed, modify left
  "\tSTA AL\n",
```

**Match**:
- Op: ASSIGN ✓
- Cookie: FOREFF ✓
- Left: NAME(a) is SOREG → matches SOREG ✓
- Right: PLUS result in A → matches SAREG ✓
- Types: Both TWORD ✓

**Expansion**:
```assembly
STA -4(FP)    # Store A into a (AR=SA, AL=-4(FP))
```

**Final Generated Code**:
```assembly
LDA -8(FP)       # Load b into A
ADD -12(FP), SA  # Add c to A
STA -4(FP)       # Store A to a
```

---

## Key Data Structures

### NODE Structure (Expression Tree Node)

**Location**: `manifest.h`

```c
typedef struct node {
    int op;              // Operation: PLUS, ASSIGN, NAME, ICON, etc.
    int type;            // Type: INT, CHAR, POINTER, STRUCT, etc.
    int rval;            // Right value: register number, label, temp

    union {
        char *name;      // For NAME nodes: variable/function name
        int ival;        // For ICON nodes: integer constant value
        double fval;     // For FCON nodes: floating constant (if supported)
    } lval;              // Left value

    struct node *left;   // Left child (or NULL for leaves)
    struct node *right;  // Right child (or NULL for unary/leaves)
} NODE;
```

**Common Operations** (from `manifest.h`):
```c
// Arithmetic
#define PLUS    1
#define MINUS   2
#define STAR    3    // Multiply or dereference
#define DIV     4
#define MOD     5

// Assignment
#define ASSIGN  6

// Memory
#define OREG    7    // Offset from register: offset(reg)
#define REG     8    // Register

// Leaves
#define NAME    9    // Variable name
#define ICON    10   // Integer constant

// Unary
#define UNARY MINUS  11
#define NOT     12

// Comparison
#define EQ      13
#define NE      14
#define LT      15
#define GT      16
#define LE      17
#define GE      18
```

### Symbol Table Entry

**Location**: `manifest.h`

```c
typedef struct symtab {
    char *sname;         // Symbol name
    int stype;           // Type
    int sclass;          // Storage class: AUTO, STATIC, EXTERN, etc.
    int slevel;          // Scope level
    int offset;          // Offset from frame pointer (for locals)
    int suse;            // Usage count (for optimization)
    struct symtab *snext; // Hash chain next
} SYMTAB;
```

### Type Representation

**Type Encoding** (from `manifest.h`):
```c
// Basic types
#define UNDEF   0
#define INT     1
#define CHAR    2
#define SHORT   3
#define LONG    4
#define FLOAT   5
#define DOUBLE  6
#define STRUCT  7
#define UNION   8

// Derived types (applied as modifiers)
#define PTR     0x10   // Pointer to
#define FTN     0x20   // Function returning
#define ARY     0x30   // Array of

// Examples:
// int         → INT
// int*        → PTR | INT
// int**       → PTR | PTR | INT
// int[]       → ARY | INT
// int (*)()   → PTR | FTN | INT
```

### OREG Nodes (Optimized Register-Relative Access)

**Purpose**: Efficiently represent memory locations as offsets from registers (e.g., stack variables, structure members).

**Encoding**:
```c
NODE {
    op = OREG,
    rval = register_number,    // Base register (frame pointer)
    lval.ival = offset,        // Byte offset from register
    type = variable_type
}
```

**Example**:
```c
int foo() {
    int a, b, c;  // Stack locals (32-bit each = 2 words)
    a = b + c;
}
```

**Stack Layout** (16-bit word-addressed machine):
```
High address
├─────────────┤
│  Return addr│ FP + 0
├─────────────┤
│  Old FP     │ FP - 2
├─────────────┤
│  a (word 1) │ FP - 4   OREG(FP, -4)
│  a (word 2) │ FP - 6
├─────────────┤
│  b (word 1) │ FP - 8   OREG(FP, -8)
│  b (word 2) │ FP - 10
├─────────────┤
│  c (word 1) │ FP - 12  OREG(FP, -12)
│  c (word 2) │ FP - 14
└─────────────┘
Low address
```

---

## Example: Compiling a Simple Function

### Source Code

```c
int max(int a, int b) {
    if (a > b)
        return a;
    else
        return b;
}
```

### Pass 1: Front-End Processing

#### Step 1: Lexical Analysis (`scan.c`)
**Tokens**:
```
INT NAME(max) LPAREN INT NAME(a) COMMA INT NAME(b) RPAREN LBRACE
IF LPAREN NAME(a) GT NAME(b) RPAREN
RETURN NAME(a) SEMI
ELSE
RETURN NAME(b) SEMI
RBRACE
```

#### Step 2: Parsing (`cgram.y`)
**Parse Tree**:
```
function_definition
├── return_type: INT
├── name: max
├── parameters: [INT a, INT b]
└── body: compound_statement
    └── if_statement
        ├── condition: a > b
        ├── then: return a
        └── else: return b
```

#### Step 3: Type Checking (`pftn.c`)
- Function returns INT ✓
- Parameters a, b are INT ✓
- Comparison a > b is INT > INT ✓
- Return values match function return type ✓

#### Step 4: Tree Building (`trees.c`)
**AST**:
```
FUNCTION: max
├── PARAM: a (INT) at offset 4(FP)
├── PARAM: b (INT) at offset 8(FP)
└── IF
    ├── GT
    │   ├── OREG(FP, 4)  [a]
    │   └── OREG(FP, 8)  [b]
    ├── RETURN
    │   └── OREG(FP, 4)  [a]
    └── RETURN
        └── OREG(FP, 8)  [b]
```

#### Step 5: IC Generation (`code.c`)
**Intermediate Code**:
```
FTEXT max
FBEG 0 0 2 max
  CBRANCH GT(OREG(FP,4), OREG(FP,8)) L1
  BRANCH L2
LABEL L1
  RETURN OREG(FP,4)
LABEL L2
  RETURN OREG(FP,8)
FEND
```

### Pass 2: Back-End Processing

#### Step 1: IC Reading (`reader.c`)
Read IC instructions, reconstruct trees for each statement.

#### Step 2: Template Matching (`match.c`)

**Match CBRANCH (Conditional Branch)**:
```c
// Tree:
CBRANCH
└── GT
    ├── OREG(FP, 4)
    └── OREG(FP, 8)

// Template:
CBRANCH, FOREFF,
  GT, FORCC,
    AWD, TWORD,
    AWD, TWORD,
    NAREG, RESC1,
    "\tLDA AL\n\tSUB AR, SA\n\tJAP L\n",
```

**Generated**:
```assembly
LDA 4(FP)       # Load a into A
SUB 8(FP), SA   # Subtract b from A (sets condition codes)
JAP L1          # Jump if A Positive (a > b)
```

**Match RETURN**:
```c
// Tree:
RETURN
└── OREG(FP, 4)

// Template:
RETURN, FOREFF,
  AWD, TWORD,
  0, 0,
  "\tLDA AL\n\tEXIT\n",  # Return convention (loads L to P)
```

**Generated**:
```assembly
L1:
  LDA 4(FP)         # Load a into A (return value)
  EXIT              # Return (COPY SL DP - copies L to P)

L2:
  LDA 8(FP)         # Load b into A (return value)
  EXIT              # Return
```

#### Step 3: Function Prologue/Epilogue (`local2.c`)
```assembly
max:
  # Prologue (from FBEG)
  # (Frame setup depends on calling convention)

  # Body
  LDA 4(FP)         # Load parameter a
  SUB 8(FP), SA     # Subtract b from A
  JAP .L1           # If positive (a > b), goto L1

  LDA 8(FP)         # Load parameter b
  EXIT              # Return b

.L1:
  LDA 4(FP)         # Load parameter a
  EXIT              # Return a
```

### Final Assembly Output

```assembly
# Function: max
# Takes two integers, returns the larger

        .text
max:
        # Prologue (calling convention specific)

        LDA     4(FP)       # Load parameter a into A
        SUB     8(FP), SA   # Subtract b (A = a - b)
        JAP     .L1         # If A positive, a > b

        LDA     8(FP)       # else: Load parameter b
        EXIT                # Return with b in A

.L1:
        LDA     4(FP)       # Load parameter a
        EXIT                # Return with a in A
```

---

## Architecture-Specific Challenges

The ND-500/ND-100 port faces several unique architectural challenges documented in `FindingSolution.md` and `Challenges.md`.

### Challenge 1: Word-Addressed Architecture

**Problem**: ND-100 is word-addressed (16-bit words), but C expects byte addressing.

**Impact**:
- Pointers in C are byte addresses
- ND-100 pointers are word addresses
- Byte pointers need 17 bits: 16 for word + 1 for byte offset

**Current Solution** (being developed):
```c
// Byte pointer representation (2 registers)
struct byte_ptr {
    uint16_t word_addr;  // T register: word address
    uint16_t byte_bit;   // X register: bit 15 = byte offset (0=left, 1=right)
};
```

**Code Locations**:
- **`local2.c`**: Byte pointer normalization
- **`table.c`**: Special templates for byte operations
- **`macdefs.h`**: `SZCHAR=8`, `SZPOINT=32` (2 words)

**Mermaid Diagram**:
```mermaid
graph TD
    A[C Byte Pointer<br/>char *p] --> B{Pointer Type}
    B -->|Word-aligned| C[Single Register<br/>T = word address]
    B -->|Byte pointer| D[Two Registers<br/>T + X]
    D --> E[T: Word address<br/>16 bits]
    D --> F[X bit 15: Byte offset<br/>0=left, 1=right]

    style C fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
    style D fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style E fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
    style F fill:#009688,stroke:#00796B,stroke-width:2px,color:#fff
```

### Challenge 2: Limited Index Registers

**Problem**: Only B and X registers support indexed addressing, but they're needed for byte pointers.

**Impact**:
- Array indexing limited
- Complex pointer arithmetic requires register juggling
- Cannot use both array index and byte pointer simultaneously

**Code Locations**:
- **`allo.c`**: Register allocation prioritizes index registers
- **`order.c`**: Evaluation order minimizes index register conflicts
- **`table.c`**: Templates carefully manage B/X usage

**Example**:
```c
char *p = array;
p[i] = value;  // Requires: B or X for array index, T+X for byte pointer
```

### Challenge 3: Limited General-Purpose Registers

**Problem**: Only A, D, and T are freely usable for general computation. B and X needed for addressing, L for returns.

**Impact**:
- Only 3 registers (A, D, T) available for arithmetic
- Frequent register spills to stack
- Complex expressions require multiple passes
- Function calls expensive (must save/restore registers)
- NOREGVARS defined - no C register variables allowed

**Code Locations**:
- **`allo.c`**: Aggressive register allocation and spilling
- **`match.c`**: Cost function heavily weights register usage
- **`local2.c`**: Peephole optimization to reduce spills

### Challenge 4: Char Pointer Arithmetic

**Problem**: C pointer arithmetic must scale by element size, but word addressing complicates byte arithmetic.

**Example**:
```c
char *p = base;
p += 5;  // Should move 5 bytes, not 5 words
```

**Solution Strategy**:
- Track byte offset separately
- Normalize when offset exceeds word boundary
- Special templates for char increment/decrement

**Code Locations**:
- **`local2.c:zzzcode()`**: Handles normalization zzzcodes
- **`table.c`**: PLUS templates for TCHAR pointers with normalization
- **`order.c`**: Special handling for char pointer increments

**Normalization Example**:
```c
// p += 3 (where p is char*)
// If p = (T=100, X=0x8000)  [word 100, right byte]
// After += 3:
//   Byte offset = 1 + 3 = 4
//   Word offset = 4 / 2 = 2
//   New byte offset = 4 % 2 = 0
//   Result: (T=102, X=0x0000)  [word 102, left byte]
```

### Challenge 5: Stack Frame Layout

**Problem**: Calling convention must work with word addressing and limited registers.

**Current Convention**:
```
High address
├──────────────┤
│ Param N      │ FP + 4N
├──────────────┤
│ ...          │
├──────────────┤
│ Param 1      │ FP + 4
├──────────────┤
│ Return addr  │ FP + 0
├──────────────┤
│ Old FP       │ FP - 4
├──────────────┤
│ Local 1      │ FP - 8
├──────────────┤
│ Local 2      │ FP - 12
└──────────────┘
Low address
```

**Code Locations**:
- **`local2.c:prolog()`**: Generates function prologue
- **`local2.c:epilog()`**: Generates function epilogue
- **`pftn.c`**: Calculates stack frame sizes
- **`mac2defs.h`**: `FP=4` (frame pointer is register 4 - outputs as "b" in assembly)
- **`macdefs.h`**: `STKREG=4` (stack register convention)

---

## Debugging and Development

### Debug Flags

**Pass 1 (cc1)**:
- **`-d`**: Debug general
- **`-X`**: Print expression trees

**Pass 2 (cc2)**:
- **`-e`**: Print expression trees as read
- **`-m`**: Print matching decisions
- **`-r`**: Print register allocation
- **`-a`**: Print rallo() details
- **`-o`**: Print order() decisions
- **`-s`**: Print shape matches

**Usage**:
```bash
./cc1 -X test.c > test.ic      # See Pass 1 trees
./cc2 -e -m -r test.ic > test.s  # See Pass 2 decisions
```

### Development Workflow

```mermaid
graph LR
    A[Edit source] --> B[Make]
    B --> C[Test compile]
    C --> D{Success?}
    D -->|No| E[Debug with flags]
    E --> F[Identify issue]
    F --> A
    D -->|Yes| G[Test assembler]
    G --> H{Assembles?}
    H -->|No| I[Fix templates]
    I --> A
    H -->|Yes| J[Test emulator]
    J --> K{Runs correctly?}
    K -->|No| L[Debug output]
    L --> A
    K -->|Yes| M[Success!]

    style C fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style E fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style G fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style I fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style J fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style M fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
```

### Testing Strategy

1. **Unit tests**: Small C functions testing specific features
2. **Assembler validation**: Check generated assembly syntax
3. **Emulator testing**: Run compiled code in nd100x emulator
4. **BSD source**: Ultimate test - compile BSD 2.11 utilities

---

## Summary

The PCC compiler uses a clean multi-pass architecture:

1. **Preprocessor (cpp)**: Macro expansion, file inclusion
2. **Front-end (cc1)**: Parsing, type checking, IC generation
3. **Back-end (cc2)**: Template matching, register allocation, assembly generation

Key innovations:
- **Intermediate code**: Machine-independent representation
- **Template matching**: Flexible, extensible instruction selection
- **OREG optimization**: Efficient stack/structure access
- **Sethi-Ullman**: Optimal register usage

Architecture challenges:
- **Word addressing**: Byte pointers need 2 registers
- **Limited registers**: Aggressive allocation required
- **Index register conflicts**: Careful template design

**Next Steps for Development**:
1. Complete byte pointer implementation in `local2.c`
2. Expand `table.c` templates for all ND-100 instructions
3. Test with progressively complex C programs
4. Implement linker for multi-file programs
5. Target BSD 2.11 utilities

---

## References

- **the old project notes**: Build system and file organization
- **`Challenges.md`**: Email discussions on development challenges
- **`FindingSolution.md`**: Detailed analysis of architectural solutions
- **`docs/cpu_documentation.md`**: ND-100 instruction set reference
- **`../norsk_data/nd100-as/`**: Assembler implementation

---

*Document created for PCC-ND500 project*
*Target: Compile BSD 2.11 for ND-100 minicomputer*
*Last updated: 2025-10-09*
