---
title: "PCC ND-100 Backend Reference"
subtitle: "Portable C Compiler -- Norsk Data ND-100 Cross-Compiler"
author: "Auto-generated from source by pcc-docgen"
documentclass: report
geometry:
  - margin=1in
  - a4paper
fontsize: 11pt
toc: true
toc-depth: 3
numbersections: true
colorlinks: true
linkcolor: "blue"
urlcolor: "blue"
---

# PCC ND-100 Backend Documentation


Auto-generated documentation for the PCC cross-compiler targeting the ND-100 minicomputer.

**Generated**: 2026-05-18 03:01

**Statistics**: 213 templates, 45 zzzcodes, 128 functions, 55 operators

## Table of Contents

1. [Pipeline](#how-c-becomes-assembly)
2. [Two-Pass Architecture](#pass-1-pass-2-architecture)
3. [Template Matching](#how-pcc-picks-templates)
4. [Template Reference](#template-table-reference-tablec)
5. [Template Format](#how-to-read-template-assembly-strings)
6. [Zzzcode Reference](#zzzcode-reference-local2c)
7. [Key Functions](#key-functions-inventory)
8. [Operators & Types](#operators-node-types-and-shapes)
9. [Register Model](#nd-100-register-model)
10. [OREG Formation](#oreg-formation-pipeline)
11. [Char Pointer System](#char-pointer-system)
12. [Spill Mechanism](#spill-mechanism)
13. [Peephole Optimizer](#cc2-peephole-optimizer)
14. [Register Strategy](#register-emulation-strategy)
15. [Glossary](#pcc-glossary)

## Related Documentation

- [ND100 Codegen Strategy](../nd100-codegen-strategy.md)
- [ND100 Implementation Notes](../nd100-implementation.md)
- [ND100 Assembler Fixes](../nd100-assembler-fixes.md)
- [Test Creation Guide](../test-creation-guide.md)


\newpage

# How C Becomes Assembly


The PCC compilation pipeline transforms C source into ND-100 assembly through
several stages. Each stage is a separate program communicating via pipes or
temporary files.


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_1.png}
\caption{Compilation Pipeline: C Source to Assembly}
\end{figure}


## Stage Details

| Stage | Binary | Source | Input | Output |
|-------|--------|--------|-------|--------|
| Preprocessor | nd100-nd-bsd-cpp | cc/cpp/ | C source | Preprocessed C |
| Compiler | nd100-nd-bsd-ccom | cc/ccom/ + arch/nd100/ + mip/ | Preprocessed C | Raw assembly |
| Peephole | nd100-nd-bsd-cc2 | cc2/cc2.nd100.c | Raw assembly | Optimized assembly |
| Assembler | nd100-as | (external) | Assembly | Object file (.o) |
| Linker | nd100-ld | (external) | Object files | Executable (.out) |


\newpage

# Pass 1 / Pass 2 Architecture


PCC uses a two-pass compilation model within ccom. Pass 1 is the frontend
(parsing, type checking, tree building). Pass 2 is the backend (template matching,
register allocation, code emission).

## Pass 1: Frontend


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_2.png}
\caption{Pass 1: Frontend Processing}
\end{figure}


**Key files**: `cgram.y` (parser), `trees.c` (buildtree), `arch/nd100/local.c` (clocal)

### clocal() Transformations

The `clocal()` function in `arch/nd100/local.c` performs ND-100-specific tree
rewrites before IR emission:

- **CLASSB pressure reduction**: `classb_reduce()` extracts complex sub-expressions
  into TEMPs when char pointer operations would exhaust register pairs
- **PCONV folding**: Folds `PCONV(ICON 0)` to `ICON 0` for char pointer null comparisons
- **FP operand extraction**: Extracts `SCONV(int->double)` in FP arithmetic to TEMP
- **Long conversion splitting**: Splits `long->char` into `long->int->char`

## Pass 2: Backend


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_3.png}
\caption{Pass 2: Backend Code Generation}
\end{figure}


**Key files**: `mip/reader.c` (pass2_compile, geninsn, gencode, expand), `mip/regs.c` (ngenregs),
`arch/nd100/local2.c` (zzzcode, adrput, prologue)


\newpage

# How PCC Picks Templates (Matching Algorithm)


When pass 2 needs to generate code for a tree node, it searches `table.c`
for the best matching template. This section explains that algorithm.

## The qtable Fast Path

At build time, `mip/mkext.c` generates `qtable[]` -- an index that maps each
operator code to the subset of templates that handle it. This avoids scanning
all ~213 templates for every node.

## Matching Entry Points

Five functions in `mip/match.c` handle different node categories:

| Function | Node Type | Example |
|----------|-----------|--------|
| `findops()` | Binary operators | PLUS, MINUS, MUL, AND |
| `findasg()` | Assignments | ASSIGN |
| `findumul()` | Dereferences | UMUL |
| `findleaf()` | Leaf nodes | NAME, ICON, REG, OREG |
| `finduni()` | Unary operators | SCONV, UMINUS, COMPL |

## Matching Algorithm


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_4.png}
\caption{Template Matching Algorithm}
\end{figure}


## Shape Scoring

Templates are scored by how much work is needed to make operands fit:

| Score | Constant | Meaning |
|-------|----------|---------|
| 1 | SRDIR | Direct match (operand already in right shape) |
| 2 | SROREG | Can convert to OREG (call offstar) |
| 3 | SRREG | Must load into register (call geninsn recursively) |

## Shape Conversion

When a template needs an operand in a shape it's not currently in:

- **SRREG**: `geninsn()` is called recursively to compute the operand into a register
- **SROREG**: `offstar()` (in `arch/nd100/order.c`) converts UMUL addresses to OREG form
- **NEEDS constraints** are checked during register allocation, not during matching


\newpage

# Template Table Reference (table.c)


This section documents all 213 entries in `arch/nd100/table.c`.
Each template tells PCC how to generate ND-100 assembly for a specific
combination of operator, operand shapes, and types.

See [Template Format](#how-to-read-template-assembly-strings) for how to read assembly strings.
See [Zzzcode Reference](#zzzcode-reference-local2c) for what each `ZX` code does.

### SCONV -- char to int (no-op, char already in full register)

- **Line**: 53
- **C example**: `int x = (int)c;`
- **Cookie**: INAREG
- **Left**: SAREG TCHAR|TUCHAR
- **Right**: SAREG TINT|TUNSIGNED
- **Rewrite**: RLEFT

### SCONV -- signed char to long (sign-extend via rclr/bskp/rdcr)

- **Line**: 62
- **C example**: `long x = (long)c;`
- **Cookie**: INBREG
- **Left**: SAREG TCHAR
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
 		    NRES(RegAD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	bskp zro 0170 dd
  	  rdcr da
  
  ```
- **Annotated**:
  ```
	rclr da
	bskp zro 0170 dd
	  rdcr da
  ```

### SCONV -- unsigned char to long (zero-extend, just clear MSW)

- **Line**: 74
- **C example**: `unsigned long x = (unsigned long)uc;`
- **Cookie**: INBREG
- **Left**: SAREG TUCHAR
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
 		    NRES(RegAD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  
  ```
- **Annotated**:
  ```
	rclr da
  ```

### SCONV -- int/pointer to int (no-op, same size)

- **Line**: 87
- **C example**: `int x = (int)ptr;`
- **Cookie**: INAREG
- **Left**: SAREG TINT|TUNSIGNED|TPOINT
- **Right**: SAREG TINT|TUNSIGNED
- **Rewrite**: RLEFT

### SCONV -- long to long (no-op, same type)

- **Line**: 95
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT

### SCONV -- char pointer to long (reinterpret CLASSB pair)

- **Line**: 104
- **C example**: `long x = (long)cp;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT

### SCONV -- char pointer to int -- compute byte address (T*2 + X)

- **Line**: 119
- **C example**: `int n = (int)cp;`
- **Cookie**: INAREG
- **Left**: SOREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD), NRES(RegA))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	lda AL
  	sha zin 01
  	add UL
  
  ```
- **Annotated**:
  ```
	lda [left addr]
	sha zin 01
	add [upper left]
  ```

### SCONV -- char pointer in register to int -- compute byte address

- **Line**: 130
- **C example**: `int n = (int)cp; (when cp is in TX after cptr_add)`
- **Cookie**: INAREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD), NRES(RegA))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sZD dA1
  	sha zin 01
  	radd sZd dA1
  
  ```
- **Annotated**:
  ```
	copy s[ZD: Argument naming printout] d[esc1 addr]
	sha zin 01
	radd s[Zd: Upper naming printout] d[esc1 addr]
  ```
- **Zzzcodes used**: [ZD](#zD), [Zd](#zd)

### SCONV -- long to int (take LSW from register pair)

- **Line**: 141
- **C example**: `int x = (int)l;`
- **Cookie**: INAREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NSL(A), NRES(RegD))`
  - Allocate 1 CLASSA register; No separate left for CLASSA (reuse existing); Result must go in RegD
- **Rewrite**: RESC1

### SCONV -- signed int to long (sign-extend via rclr/bskp/rdcr)

- **Line**: 150
- **C example**: `long x = (long)i;`
- **Cookie**: INBREG
- **Left**: SAREG TSWORD
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
 		    NRES(RegAD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	bskp zro 0170 dd
  	  rdcr da
  
  ```
- **Annotated**:
  ```
	rclr da
	bskp zro 0170 dd
	  rdcr da
  ```

### SCONV -- int to unsigned char (mask low byte with AND 0377)

- **Line**: 162
- **C example**: `unsigned char c = (unsigned char)i;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	saZA 0377
  	rand sZA dZD
  
  ```
- **Annotated**:
  ```
	sa[ZA: Emit a/t/x depending on assigned reg] 0377
	rand s[ZA: Emit a/t/x depending on assigned reg] d[ZD: Argument naming printout]
  ```
- **Zzzcodes used**: [ZA](#zA), [ZD](#zD)

### SCONV -- unsigned int to long (zero-extend, just clear MSW)

- **Line**: 172
- **C example**: `unsigned long x = (unsigned long)u;`
- **Cookie**: INBREG
- **Left**: SAREG TUWORD
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
 		    NRES(RegAD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  
  ```
- **Annotated**:
  ```
	rclr da
  ```

### SCONV -- word pointer to long (zero-extend; non-char ptrs are word

- **Line**: 183
- **C example**: `long off = (long)structptr;`
- **Cookie**: INBREG
- **Left**: SAREG TPOINT
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
 		    NRES(RegAD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  
  ```
- **Annotated**:
  ```
	rclr da
  ```

### SCONV -- long in memory to int (load LSW only)

- **Line**: 193
- **C example**: `int x = (int)stack_long;`
- **Cookie**: INAREG
- **Left**: SOREG TLONG|TULONG
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zf	ldZA UL		# (u)long mem -> int
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	ld[ZA: Emit a/t/x depending on assigned reg] [upper left]		# (u)long mem -> int
  ```
- **Zzzcodes used**: [Zf](#zf), [ZA](#zA)

### SCONV -- long in memory to char (load LSW, mask to byte)

- **Line**: 202
- **C example**: `char c = (char)stack_long;`
- **Cookie**: INAREG
- **Left**: SOREG TLONG|TULONG
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A,2), NEVER(RegD))`
  - Allocate 2 CLASSA registers; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zf	ldZA UL
  	saZa 0377
  	rand sZa dZA
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	ld[ZA: Emit a/t/x depending on assigned reg] [upper left]
	sa[Za: Emit a/t/x depending on assigned reg 2] 0377
	rand s[Za: Emit a/t/x depending on assigned reg 2] d[ZA: Emit a/t/x depending on assigned reg]
  ```
- **Zzzcodes used**: [Zf](#zf), [ZA](#zA), [Za](#za)

### SCONV -- int to double (NLZ fixed-to-float instruction)

- **Line**: 216
- **C example**: `double d = (double)i;`
- **Cookie**: INCREG
- **Left**: SOREG|SNAME TWORD
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	lda AL
  	nlz 020
  
  ```
- **Annotated**:
  ```
	lda [left addr]
	nlz 020
  ```

### SCONV -- long to double (32-bit conversion via Zm zzzcode)

- **Line**: 226
- **C example**: `double d = (double)l;`
- **Cookie**: INCREG
- **Left**: SOREG|SNAME TLONG|TULONG
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zm
  ```
- **Annotated**:
  ```
[Zm: long in memory -> double via NLZ]  ```
- **Zzzcodes used**: [Zm](#zm)

### SCONV -- double to int (DNZ float-to-fixed instruction)

- **Line**: 235
- **C example**: `int i = (int)d;`
- **Cookie**: INAREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegADT), NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegADT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	dnz -020
  
  ```
- **Annotated**:
  ```
	dnz -020
  ```

### SCONV -- double to long (DNZ then sign-extend to 32-bit AD)

- **Line**: 244
- **C example**: `long l = (long)d;`
- **Cookie**: INBREG
- **Left**: SOREG|SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NEVER(RegT), NRES(RegAD))`
  - Allocate 1 CLASSB register; Never allocate RegT for this instruction; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AL
  	dnz -020
  	copy sa dd
  	rclr da
  	bskp zro 070 dd
  	  radd cm1 cld ad1 sa da
  
  ```
- **Annotated**:
  ```
	ldf [left addr]
	dnz -020
	copy sa dd
	rclr da
	bskp zro 070 dd
	  radd cm1 cld ad1 sa da
  ```

### SCONV -- convert double register to long

- **Line**: 258
- **C example**: `long l = (long)dbl;`
- **Cookie**: INBREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NLEFT(RegADT), NRES(RegAD))`
  - Allocate 1 CLASSB register; Left operand must be in RegADT; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	dnz -020
  	copy sa dd
  	rclr da
  	bskp zro 070 dd
  	  radd cm1 cld ad1 sa da
  
  ```
- **Annotated**:
  ```
	dnz -020
	copy sa dd
	rclr da
	bskp zro 070 dd
	  radd cm1 cld ad1 sa da
  ```

### SCONV -- double in memory to double register (LDF load)

- **Line**: 271
- **C example**: `double d = stack_double;`
- **Cookie**: INCREG
- **Left**: SOREG|SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AL
  
  ```
- **Annotated**:
  ```
	ldf [left addr]
  ```

### PCONV -- word pointer to word pointer (no-op cast)

- **Line**: 287
- **C example**: `struct foo *p = (struct foo *)q;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RLEFT

### PCONV -- char pointer to char pointer (no-op, both CLASSB)

- **Line**: 296
- **C example**: `char *p = (char *)q;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### PCONV -- char pointer to word pointer (extract word address from TX)

- **Line**: 305
- **C example**: `int *p = (int *)cp;`
- **Cookie**: INAREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TPOINT|TWORD
- **NEEDS**: `NEEDS(NREG(A, 1))`
  - Allocate 1 CLASSA register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sZI dA1 # cp2wp
  
  ```
- **Annotated**:
  ```
	copy s[ZI: AL from a B class] d[esc1 addr] # cp2wp
  ```
- **Zzzcodes used**: [ZI](#zI)

### PCONV -- word pointer to char pointer (T=word_addr, X=0)

- **Line**: 314
- **C example**: `char *cp = (char *)p;`
- **Cookie**: INBREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(B, 1), NRES(RegTX))`
  - Allocate 1 CLASSB register; Result must go in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr dx
  	copy sAL dt
  
  ```
- **Annotated**:
  ```
	rclr dx
	copy s[left addr] dt
  ```

### EQ -- FP == (subtract and test zero via Zw)

- **Line**: 328
- **C example**: `if (d1 == d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### NE -- FP != (subtract and test non-zero via Zw)

- **Line**: 337
- **C example**: `if (d1 != d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### LT -- FP < (subtract and test sign via Zw)

- **Line**: 346
- **C example**: `if (d1 < d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### LE -- FP <= (subtract and test sign/zero via Zw)

- **Line**: 355
- **C example**: `if (d1 <= d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### GT -- FP > (subtract and test sign via Zw)

- **Line**: 364
- **C example**: `if (d1 > d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### GE -- FP >= (subtract and test sign/zero via Zw)

- **Line**: 373
- **C example**: `if (d1 >= d2)`
- **Cookie**: FOREFF|FORCC
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME|SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	fsb AR	# fp cmp
  Zw
  ```
- **Annotated**:
  ```
	fsb [right addr]	# fp cmp
[Zw: FP comparison: after FSB, test T register]  ```
- **Zzzcodes used**: [Zw](#zw)

### EQ -- char pointer equality (word-by-word comparison via Zv)

- **Line**: 385
- **C example**: `if (cp1 == cp2)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RNOP
- **Assembly**:
  ```
  Zv
  ```
- **Annotated**:
  ```
[Zv: char ptr comparison via word-by-word]  ```
- **Zzzcodes used**: [Zv](#zv)

### NE -- char pointer inequality (word-by-word comparison via Zv)

- **Line**: 394
- **C example**: `if (cp1 != cp2)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RNOP
- **Assembly**:
  ```
  Zv
  ```
- **Annotated**:
  ```
[Zv: char ptr comparison via word-by-word]  ```
- **Zzzcodes used**: [Zv](#zv)

### EQ -- char pointer == NULL (test word address only)

- **Line**: 403
- **C example**: `if (cp == NULL)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZF
  ```
- **Annotated**:
  ```
[ZF: == 0]  ```
- **Zzzcodes used**: [ZF](#zF)

### NE -- char pointer != NULL (test word address only)

- **Line**: 412
- **C example**: `if (cp != NULL)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL eql 0
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] eql 0
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### EQ -- int/pointer == 0 test

- **Line**: 421
- **C example**: `if (x == 0)`
- **Cookie**: FOREFF
- **Left**: SAREG TWORD|TPOINT
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZF
  ```
- **Annotated**:
  ```
[ZF: == 0]  ```
- **Zzzcodes used**: [ZF](#zF)

### EQ -- int/pointer equality (register vs register)

- **Line**: 430
- **C example**: `if (a == b)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL ueq sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] ueq s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### EQ -- long == 0 (OR both halves, test result)

- **Line**: 439
- **C example**: `if (l == 0L)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG|TULONG
- **Right**: SZERO TANY
- **NEEDS**: `NEEDS(NREG(A,1))`
  - Allocate 1 CLASSA register
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	copy sZD dA1
  	rora sZd dA1
  	skp dA1 ueq 0
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	copy s[ZD: Argument naming printout] d[esc1 addr]
	rora s[Zd: Upper naming printout] d[esc1 addr]
	skp d[esc1 addr] ueq 0
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [ZD](#zD), [Zd](#zd), [Zq](#zq)

### NE -- int/pointer inequality (register vs register)

- **Line**: 451
- **C example**: `if (a != b)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL eql sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] eql s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### NE -- int/pointer != 0 test

- **Line**: 460
- **C example**: `if (x != 0)`
- **Cookie**: FOREFF
- **Left**: SAREG TWORD|TPOINT
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL eql 0
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] eql 0
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### NE -- long != 0 (test both halves separately)

- **Line**: 469
- **C example**: `if (l != 0L)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG|TULONG
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL ueq 0
  	skp dUL eql 0
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] ueq 0
	skp d[upper left] eql 0
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### GE -- signed int >= (skip if a < b)

- **Line**: 480
- **C example**: `if (a >= b)`
- **Cookie**: FOREFF
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL lst sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] lst s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### GE -- long >= 0 (test sign bit of MSW)

- **Line**: 489
- **C example**: `if (l >= 0L)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG
- **Right**: SZERO TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	bskp one 0170 da
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	bskp one 0170 da
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### LT -- long signed < (MSW-first comparison via twolcomp)

- **Line**: 506
- **C example**: `if (l1 < l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG
- **Right**: SBREG TLONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### LE -- long signed <= (MSW-first comparison via twolcomp)

- **Line**: 515
- **C example**: `if (l1 <= l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG
- **Right**: SBREG TLONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### GT -- long signed > (MSW-first comparison via twolcomp)

- **Line**: 524
- **C example**: `if (l1 > l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG
- **Right**: SBREG TLONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### GE -- long signed >= (MSW-first comparison via twolcomp)

- **Line**: 533
- **C example**: `if (l1 >= l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG
- **Right**: SBREG TLONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### ULT -- unsigned long < (MSW-first comparison via twolcomp)

- **Line**: 542
- **C example**: `if (ul1 < ul2)`
- **Cookie**: FOREFF
- **Left**: SBREG TULONG
- **Right**: SBREG TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### ULE -- unsigned long <= (MSW-first comparison via twolcomp)

- **Line**: 551
- **C example**: `if (ul1 <= ul2)`
- **Cookie**: FOREFF
- **Left**: SBREG TULONG
- **Right**: SBREG TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### UGT -- unsigned long > (MSW-first comparison via twolcomp)

- **Line**: 560
- **C example**: `if (ul1 > ul2)`
- **Cookie**: FOREFF
- **Left**: SBREG TULONG
- **Right**: SBREG TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### UGE -- unsigned long >= (MSW-first comparison via twolcomp)

- **Line**: 569
- **C example**: `if (ul1 >= ul2)`
- **Cookie**: FOREFF
- **Left**: SBREG TULONG
- **Right**: SBREG TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### EQ -- long == long (MSW-first comparison via twolcomp)

- **Line**: 578
- **C example**: `if (l1 == l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### NE -- long != long (MSW-first comparison via twolcomp)

- **Line**: 587
- **C example**: `if (l1 != l2)`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RNOP
- **Assembly**:
  ```
  ZJ
  ```
- **Annotated**:
  ```
[ZJ: long comparison]  ```
- **Zzzcodes used**: [ZJ](#zJ)

### LE -- signed int <= (skip if b < a)

- **Line**: 596
- **C example**: `if (a <= b)`
- **Cookie**: FOREFF
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR lst sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] lst s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### LT -- signed int < (skip if a >= b)

- **Line**: 605
- **C example**: `if (a < b)`
- **Cookie**: FOREFF
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL gre sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] gre s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### GT -- signed int > (skip if b >= a)

- **Line**: 614
- **C example**: `if (a > b)`
- **Cookie**: FOREFF
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR gre sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] gre s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ULE -- unsigned int <= (skip if b < a, unsigned)

- **Line**: 623
- **C example**: `if (ua <= ub)`
- **Cookie**: FOREFF
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR mlst sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] mlst s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ULT -- unsigned int < (skip if a >= b, unsigned)

- **Line**: 632
- **C example**: `if (ua < ub)`
- **Cookie**: FOREFF
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL mgre sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] mgre s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### UGT -- unsigned int > (skip if b >= a, unsigned)

- **Line**: 641
- **C example**: `if (ua > ub)`
- **Cookie**: FOREFF
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR mgre sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] mgre s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### OPLOG -- char pointer comparison (EQ/NE/LT/LE/GT/GE) via word-by-word

- **Line**: 650
- **C example**: `if (cp1 == cp2)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RNOP
- **Assembly**:
  ```
  Zv
  ```
- **Annotated**:
  ```
[Zv: char ptr comparison via word-by-word]  ```
- **Zzzcodes used**: [Zv](#zv)

### UGE -- unsigned int comparison (>=)

- **Line**: 659
- **C example**: `if (u1 >= u2)`
- **Cookie**: FOREFF
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL mlst sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] mlst s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ULT -- pointer < pointer (unsigned)

- **Line**: 674
- **C example**: `if (p < q)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT
- **Right**: SAREG TPOINT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL mgre sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] mgre s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ULE -- pointer <= pointer (unsigned)

- **Line**: 683
- **C example**: `if (p <= q)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT
- **Right**: SAREG TPOINT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR mlst sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] mlst s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### UGT -- pointer > pointer (unsigned)

- **Line**: 692
- **C example**: `if (p > q)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT
- **Right**: SAREG TPOINT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAR mgre sAL
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[right addr] mgre s[left addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### UGE -- pointer >= pointer (unsigned)

- **Line**: 701
- **C example**: `if (p >= q)`
- **Cookie**: FOREFF
- **Left**: SAREG TPOINT
- **Right**: SAREG TPOINT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	skp dAL mlst sAR
  	  jmp i [.word LC ]
  Zq
  ```
- **Annotated**:
  ```
	skp d[left addr] mlst s[right addr]
	  jmp i [.word [label] ]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ASSIGN -- global char* = global char* (2-word copy via A scratch)

- **Line**: 713
- **C example**: `char *g1 = g2;`
- **Cookie**: FOREFF
- **Left**: SNAME TPTRTO|TCHAR|TUCHAR
- **Right**: SNAME TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A, 1))`
  - Allocate 1 CLASSA register
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	lda AR
  	sta AL
  	lda UR
  	sta UL
  Zq
  ```
- **Annotated**:
  ```
	lda [right addr]
	sta [left addr]
	lda [upper right]
	sta [upper left]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ASSIGN -- store char pointer register to memory (via ZK zzzcode)

- **Line**: 723
- **C example**: `*p = cp;`
- **Cookie**: FOREFF|INBREG
- **Left**: SNAME|SOREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NEVER(RegD))`
  - Never allocate RegD for this instruction
- **Rewrite**: RDEST
- **Assembly**:
  ```
  ZK
  ```
- **Annotated**:
  ```
[ZK: Store B reg]  ```
- **Zzzcodes used**: [ZK](#zK)

### ASSIGN -- store NULL to char pointer memory (2-word zero)

- **Line**: 732
- **C example**: `char *cp = NULL;`
- **Cookie**: FOREFF
- **Left**: SNAME|SOREG TPTRTO|TCHAR|TUCHAR
- **Right**: SZERO TANY
- **NEEDS**: `NEEDS(NORIGHT(RegD), NOLEFT(RegA),
 		    NOLEFT(RegD), NOLEFT(RegT))`
  - Right operand must NOT be in RegD; Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	stz AL
  	stz UL	# 0->mem charptr
  
  ```
- **Annotated**:
  ```
	stz [left addr]
	stz [upper left]	# 0->mem charptr
  ```

### ASSIGN -- store zero to int/pointer memory

- **Line**: 742
- **C example**: `int x = 0;`
- **Cookie**: FOREFF
- **Left**: SNAME|SOREG TWORD|TPOINT
- **Right**: SZERO TWORD|TPOINT
- **NEEDS**: `NEEDS(NORIGHT(RegD), NOLEFT(RegA),
 		    NOLEFT(RegD), NOLEFT(RegT))`
  - Right operand must NOT be in RegD; Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	stz AL		# 0->mem int
  
  ```
- **Annotated**:
  ```
	stz [left addr]		# 0->mem int
  ```

### ASSIGN -- store int register to memory

- **Line**: 752
- **C example**: `x = expr;`
- **Cookie**: INAREG|FOREFF
- **Left**: SNAME|SOREG TWORD|TPOINT
- **Right**: SAREG TWORD|TPOINT
- **NEEDS**: `NEEDS(NORIGHT(RegD), NOLEFT(RegA),
 		    NOLEFT(RegD), NOLEFT(RegT))`
  - Right operand must NOT be in RegD; Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	Ze AL		# reg-mem int 
  
  ```
- **Annotated**:
  ```
	[Ze: Emit store instruction for right reg] [left addr]		# reg-mem int 
  ```
- **Zzzcodes used**: [Ze](#ze)

### ASSIGN -- char pointer reg-to-reg copy (AD<->TX move if needed)

- **Line**: 762
- **C example**: `char *p = q;`
- **Cookie**: FOREFF|INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RDEST
- **Assembly**:
  ```
  ZY
  ```
- **Annotated**:
  ```
[ZY: BREG to BREG charptr copy (emit move if different)]  ```
- **Zzzcodes used**: [ZY](#zY)

### ASSIGN -- store char register to stack variable (B-relative)

- **Line**: 771
- **C example**: `char c = expr;`
- **Cookie**: FOREFF|INAREG
- **Left**: SSOREG TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NOLEFT(RegA), NOLEFT(RegD), NOLEFT(RegT), NOLEFT(RegX),
 		    NOLEFT(RegAD), NOLEFT(RegADT), NOLEFT(RegTX),
 		    NORIGHT(RegD))`
  - Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT; Left operand must NOT be in RegX; Left operand must NOT be in RegAD; Left operand must NOT be in RegADT; Left operand must NOT be in RegTX; Right operand must NOT be in RegD
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	Ze AL		# reg-mem char
  
  ```
- **Annotated**:
  ```
	[Ze: Emit store instruction for right reg] [left addr]		# reg-mem char
  ```
- **Zzzcodes used**: [Ze](#ze)

### ASSIGN -- store zero to global char (byte-packed via Zc zzzcode)

- **Line**: 782
- **C example**: `char g = 0;`
- **Cookie**: FOREFF
- **Left**: SNAME TCHAR|TUCHAR
- **Right**: SZERO TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NORIGHT(RegD), NOLEFT(RegA),
 		    NOLEFT(RegD), NOLEFT(RegT))`
  - Right operand must NOT be in RegD; Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT
- **Rewrite**: RNOP
- **Assembly**:
  ```
  Zc
  ```
- **Annotated**:
  ```
[Zc: Store byte to packed char NAME (global/static)]  ```
- **Zzzcodes used**: [Zc](#zc)

### ASSIGN -- store char register to global NAME (byte-packed via Zc)

- **Line**: 792
- **C example**: `char g = expr;`
- **Cookie**: FOREFF|INAREG
- **Left**: SNAME TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NORIGHT(RegD), NOLEFT(RegA),
 		    NOLEFT(RegD), NOLEFT(RegT))`
  - Right operand must NOT be in RegD; Left operand must NOT be in RegA; Left operand must NOT be in RegD; Left operand must NOT be in RegT
- **Rewrite**: RDEST
- **Assembly**:
  ```
  Zc
  ```
- **Annotated**:
  ```
[Zc: Store byte to packed char NAME (global/static)]  ```
- **Zzzcodes used**: [Zc](#zc)

### ASSIGN -- store char via byte pointer (SBYT instruction)

- **Line**: 802
- **C example**: `*cp = val;`
- **Cookie**: FOREFF|INAREG
- **Left**: SNAME|SOREG TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NLEFT(RegTX), NRIGHT(RegA))`
  - Left operand must be in RegTX; Right operand must be in RegA
- **Rewrite**: RDEST
- **Assembly**:
  ```
  ZS
  
  ```
- **Annotated**:
  ```
[ZS: SBYT with byte pointer offset adjustment]
  ```
- **Zzzcodes used**: [ZS](#zS)

### ASSIGN -- store int register to stack variable (OREG only)

- **Line**: 811
- **C example**: `stack_var = a;`
- **Cookie**: FOREFF
- **Left**: SOREG TWORD|TPOINT
- **Right**: SAREG TWORD|TPOINT
- **NEEDS**: `NEEDS(NORIGHT(RegD))`
  - Right operand must NOT be in RegD
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	Ze AL
  
  ```
- **Annotated**:
  ```
	[Ze: Emit store instruction for right reg] [left addr]
  ```
- **Zzzcodes used**: [Ze](#ze)

### ASSIGN -- int register-to-register copy

- **Line**: 820
- **C example**: `a = b;`
- **Cookie**: FOREFF|INAREG
- **Left**: SAREG TWORD|TPOINT
- **Right**: SAREG TWORD|TPOINT
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	copy sAR dAL
  
  ```
- **Annotated**:
  ```
	copy s[right addr] d[left addr]
  ```

### ASSIGN -- char register-to-register copy (same as int)

- **Line**: 829
- **C example**: `char c = d;`
- **Cookie**: FOREFF|INAREG
- **Left**: SAREG TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	copy sAR dAL
  
  ```
- **Annotated**:
  ```
	copy s[right addr] d[left addr]
  ```

### ASSIGN -- store long register pair to memory (AD via std, TX via stt+stx)

- **Line**: 839
- **C example**: `long l = expr;`
- **Cookie**: INBREG|FOREFF
- **Left**: SNAME|SOREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RDEST
- **Assembly**:
  ```
  ZK		# reg-mem long
  
  ```
- **Annotated**:
  ```
[ZK: Store B reg]		# reg-mem long
  ```
- **Zzzcodes used**: [ZK](#zK)

### ASSIGN -- long register-to-register copy (both words)

- **Line**: 848
- **C example**: `long a = b;`
- **Cookie**: FOREFF|INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	copy sAR dAL
  	copy sUR dUL
  
  ```
- **Annotated**:
  ```
	copy s[right addr] d[left addr]
	copy s[upper right] d[upper left]
  ```

### ASSIGN -- store float register to stack (STF 3-word store)

- **Line**: 857
- **C example**: `double d = expr;`
- **Cookie**: INCREG|FOREFF
- **Left**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NRIGHT(RegADT))`
  - Right operand must be in RegADT
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	stf AL		# fp store oreg
  
  ```
- **Annotated**:
  ```
	stf [left addr]		# fp store oreg
  ```

### ASSIGN -- store float register to global (STF indirect)

- **Line**: 866
- **C example**: `double g = expr;`
- **Cookie**: INCREG|FOREFF
- **Left**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NRIGHT(RegADT))`
  - Right operand must be in RegADT
- **Rewrite**: RDEST
- **Assembly**:
  ```
  	stf AL		# fp store name
  Zq
  ```
- **Annotated**:
  ```
	stf [left addr]		# fp store name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### ASSIGN -- float register-to-register (no-op, only one CREG)

- **Line**: 874
- **Cookie**: INCREG|FOREFF
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RDEST

### OPLTYPE -- load char pointer constant into TX pair

- **Line**: 886
- **C example**: `char *cp = "hello";`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SCON TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(B,1), NRES(RegTX))`
  - Allocate 1 CLASSB register; Result must go in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZM
  ```
- **Annotated**:
  ```
[ZM: constant into char *]  ```
- **Zzzcodes used**: [ZM](#zM)

### OPLTYPE -- load small constant (0-255 or negative) into register

- **Line**: 895
- **C example**: `int x = 42;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SCCON TWORD|TCHAR|TUCHAR|TPOINT
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zl		# opltype char con
  
  ```
- **Annotated**:
  ```
[Zl: small constant load: saa for -128..127, lda otherwise]		# opltype char con
  ```
- **Zzzcodes used**: [Zl](#zl)

### OPLTYPE -- load word constant into register (via indirect .word)

- **Line**: 904
- **C example**: `int x = 1000;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SCON TWORD|TCHAR|TUCHAR|TPOINT
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldZA AR		# opltype
  
  ```
- **Annotated**:
  ```
	ld[ZA: Emit a/t/x depending on assigned reg] [right addr]		# opltype
  ```
- **Zzzcodes used**: [ZA](#zA)

### OPLTYPE -- load long constant into A register (32-bit, take LSW)

- **Line**: 913
- **C example**: `int x = (int)(-32768L);`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SCON TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(A,2), NRES(RegA), NEVER(RegD))`
  - Allocate 2 CLASSA registers; Result must go in RegA; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldZA UR		# long con upper
  	copy sa dd
  	ldZA AR		# long con lower
  
  ```
- **Annotated**:
  ```
	ld[ZA: Emit a/t/x depending on assigned reg] [upper right]		# long con upper
	copy sa dd
	ld[ZA: Emit a/t/x depending on assigned reg] [right addr]		# long con lower
  ```
- **Zzzcodes used**: [ZA](#zA)

### OPLTYPE -- copy A-class register to another A-class register

- **Line**: 924
- **C example**: `(internal register move)`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SAREG TWORD|TPOINT
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dA1
  
  ```
- **Annotated**:
  ```
	copy s[left addr] d[esc1 addr]
  ```

### OPLTYPE -- promote A-class to B-class (zero-extend to pair)

- **Line**: 933
- **C example**: `(internal: int -> long register promotion)`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SAREG TWORD|TPOINT
- **NEEDS**: `NEEDS(NREG(B,1))`
  - Allocate 1 CLASSB register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dA1
  	rclr dU1
  
  ```
- **Annotated**:
  ```
	copy s[left addr] d[esc1 addr]
	rclr dU1
  ```

### OPLTYPE -- load global char via word read + shift (Bug #036)

- **Line**: 947
- **C example**: `char c = global_char;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SNAME TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A, 1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZT
  ```
- **Annotated**:
  ```
[ZT: load global char: word read or LBYT]  ```
- **Zzzcodes used**: [ZT](#zT)

### OPLTYPE -- load stack variable into register (B-relative OREG)

- **Line**: 956
- **C example**: `int x = local_var;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SAREG|SOREG TWORD|TPOINT|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A, 1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zf	ldZA AL		# opltype oreg
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	ld[ZA: Emit a/t/x depending on assigned reg] [left addr]		# opltype oreg
  ```
- **Zzzcodes used**: [Zf](#zf), [ZA](#zA)

### OPLTYPE -- load global/static variable into register

- **Line**: 965
- **C example**: `int x = global_var;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SNAME TWORD|TPOINT
- **NEEDS**: `NEEDS(NREG(A, 1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldZA AL		# opltype name
  
  ```
- **Annotated**:
  ```
	ld[ZA: Emit a/t/x depending on assigned reg] [left addr]		# opltype name
  ```
- **Zzzcodes used**: [ZA](#zA)

### OPLTYPE -- load char pointer from stack into TX pair

- **Line**: 974
- **C example**: `char *cp = local_charptr;`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SOREG TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(B,1))`
  - Allocate 1 CLASSB register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZH
  ```
- **Annotated**:
  ```
[ZH: load into B class]  ```
- **Zzzcodes used**: [ZH](#zH)

### OPLTYPE -- load long from stack into register pair (AD via ldd, TX via ldt+ldx)

- **Line**: 983
- **C example**: `long l = local_long;`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SOREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1))`
  - Allocate 1 CLASSB register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZH
  ```
- **Annotated**:
  ```
[ZH: load into B class]  ```
- **Zzzcodes used**: [ZH](#zH)

### OPLTYPE -- char pointer register to char pointer register (no-op)

- **Line**: 991
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### OPLTYPE -- long register pair to register pair copy

- **Line**: 1000
- **C example**: `(internal register move)`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dA1
  	copy sUL dU1
  
  ```
- **Annotated**:
  ```
	copy s[left addr] d[esc1 addr]
	copy s[upper left] dU1
  ```

### OPLTYPE -- load long constant into register pair (Zy zzzcode)

- **Line**: 1009
- **C example**: `long l = 100000L;`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SCON TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1))`
  - Allocate 1 CLASSB register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZyZq
  ```
- **Annotated**:
  ```
[Zy: load long constant into result BREG pair][Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zy](#zy), [Zq](#zq)

### OPLTYPE -- load long global/static into register pair

- **Line**: 1018
- **C example**: `long l = global_long;`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SNAME TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1))`
  - Allocate 1 CLASSB register
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZH
  ```
- **Annotated**:
  ```
[ZH: load into B class]  ```
- **Zzzcodes used**: [ZH](#zH)

### OPLTYPE -- load global char pointer into TX pair

- **Line**: 1027
- **C example**: `char *cp = global_charptr;`
- **Cookie**: INBREG
- **Left**: SANY TANY
- **Right**: SNAME TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(B,1), NRES(RegTX))`
  - Allocate 1 CLASSB register; Result must go in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZH
  ```
- **Annotated**:
  ```
[ZH: load into B class]  ```
- **Zzzcodes used**: [ZH](#zH)

### OPLTYPE -- load float/double from stack into ADT triple

- **Line**: 1038
- **C example**: `double d = local_double;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AL		# fp load oreg
  
  ```
- **Annotated**:
  ```
	ldf [left addr]		# fp load oreg
  ```

### OPLTYPE -- load float/double from global/static into ADT triple

- **Line**: 1047
- **C example**: `double d = global_double;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AL		# fp load name
  Zq
  ```
- **Annotated**:
  ```
	ldf [left addr]		# fp load name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### OPLTYPE -- float/double register to register (no-op, only one CREG)

- **Line**: 1056
- **C example**: `d = d;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RLEFT

### OPLTYPE -- load float/double constant into ADT triple

- **Line**: 1065
- **C example**: `double d = 3.14;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SCON TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NRES(RegADT))`
  - Allocate 1 CLASSC register; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AL		# fp load const
  Zq
  ```
- **Annotated**:
  ```
	ldf [left addr]		# fp load const
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### PLUS -- char pointer + 1 (normalize via cptr_add helper)

- **Line**: 1078
- **C example**: `cp++;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX))`
  - Left operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	saa 01
  	jpl i [.word cptr_add ]
  
  ```
- **Annotated**:
  ```
	saa 01
	jpl i [.word cptr_add ]
  ```

### PLUS -- char pointer + int (normalize via cptr_add helper)

- **Line**: 1088
- **C example**: `cp += n;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX), NRIGHT(RegA))`
  - Left operand must be in RegTX; Right operand must be in RegA
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word cptr_add ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word cptr_add ]
  ```

### PLUS -- pointer/int + small constant (inline add -128..127)

- **Line**: 1097
- **C example**: `p += 5;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: S8BIT TWORD
- **NEEDS**: `NEEDS(NEVER(RegD))`
  - Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	aaZD CR
  
  ```
- **Annotated**:
  ```
	aa[ZD: Argument naming printout] [const right]
  ```
- **Zzzcodes used**: [ZD](#zD)

### PLUS -- pointer + large constant (indirect add, address for OREG)

- **Line**: 1115
- **C example**: `ptr += 1000;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT
- **Right**: SCON TWORD
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegD))`
  - Left operand must be in RegA; Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	add AR
  	copy sa dx
  Zq
  ```
- **Annotated**:
  ```
	add [right addr]
	copy sa dx
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### PLUS -- int + large constant (indirect add)

- **Line**: 1124
- **C example**: `x += 1000;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SCON TWORD
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegD))`
  - Left operand must be in RegA; Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	add AR
  Zq
  ```
- **Annotated**:
  ```
	add [right addr]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### PLUS -- char pointer in memory + 1 (load, add, store back)

- **Line**: 1133
- **C example**: `stack_charptr++;`
- **Cookie**: FOREFF
- **Left**: SOREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TANY
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  Zf	ldt AL
  	ldx UL
  	saa 01
  	jpl i [.word cptr_add ]
  	stt AL
  	stx UL
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	ldt [left addr]
	ldx [upper left]
	saa 01
	jpl i [.word cptr_add ]
	stt [left addr]
	stx [upper left]
  ```
- **Zzzcodes used**: [Zf](#zf)

### PLUS -- pointer in memory + 1 (increment via MIN instruction)

- **Line**: 1147
- **C example**: `(*p)++;`
- **Cookie**: FOREFF
- **Left**: SOREG TPOINT
- **Right**: SONE TANY
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  Zf	min AL	# int *
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	min [left addr]	# int *
  ```
- **Zzzcodes used**: [Zf](#zf)

### MINUS -- char pointer difference (byte count via Zr zzzcode)

- **Line**: 1156
- **C example**: `ptrdiff_t d = cp1 - cp2;`
- **Cookie**: INAREG
- **Left**: SSOREG TLONG|TULONG
- **Right**: SSOREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(A, 1), NRES(RegA))`
  - Allocate 1 CLASSA register; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zr
  ```
- **Annotated**:
  ```
[Zr: charptr diff: byte count from two SOREG charptrs]  ```
- **Zzzcodes used**: [Zr](#zr)

### MINUS -- pointer/int - small constant (inline subtract -128..127)

- **Line**: 1165
- **C example**: `p -= 3;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: S8BIT TWORD
- **NEEDS**: `NEEDS(NEVER(RegD))`
  - Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	aaZD -(CR)
  
  ```
- **Annotated**:
  ```
	aa[ZD: Argument naming printout] -([const right])
  ```
- **Zzzcodes used**: [ZD](#zD)

### MINUS -- pointer/int - large constant (indirect subtract)

- **Line**: 1174
- **C example**: `p -= 1000;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SCON TWORD
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegD))`
  - Left operand must be in RegA; Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	sub AR
  Zq
  ```
- **Annotated**:
  ```
	sub [right addr]
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### MINUS -- char pointer - 1 (normalize via cptr_sub helper)

- **Line**: 1183
- **C example**: `cp--;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX))`
  - Left operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	saa 01
  	jpl i [.word cptr_sub ]
  
  ```
- **Annotated**:
  ```
	saa 01
	jpl i [.word cptr_sub ]
  ```

### MINUS -- char pointer - int (normalize via cptr_sub helper)

- **Line**: 1193
- **C example**: `cp -= n;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NRIGHT(RegA), NLEFT(RegTX))`
  - Right operand must be in RegA; Left operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word cptr_sub ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word cptr_sub ]
  ```

### COMPL -- bitwise NOT (one's complement)

- **Line**: 1202
- **C example**: `x = ~x;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SANY TANY
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	copy cm1 sAL dAL
  
  ```
- **Annotated**:
  ```
	copy cm1 s[left addr] d[left addr]
  ```

### COMPL -- long bitwise NOT (complement both halves)

- **Line**: 1211
- **C example**: `l = ~l;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SANY TANY
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	copy cm1 sAL dAL
  	copy cm1 sUL dUL
  
  ```
- **Annotated**:
  ```
	copy cm1 s[left addr] d[left addr]
	copy cm1 s[upper left] d[upper left]
  ```

### UMINUS -- int negate (two's complement)

- **Line**: 1221
- **C example**: `x = -x;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SAREG TWORD
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	radd cm1 cld ad1 sZD dZA
  
  ```
- **Annotated**:
  ```
	radd cm1 cld ad1 s[ZD: Argument naming printout] d[ZA: Emit a/t/x depending on assigned reg]
  ```
- **Zzzcodes used**: [ZD](#zD), [ZA](#zA)

### UMINUS -- long negate (two's complement, carry propagation)

- **Line**: 1230
- **C example**: `l = -l;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	radd cm1 cld ad1 sd dd
  	radd cm1 adc sa da
  
  ```
- **Annotated**:
  ```
	radd cm1 cld ad1 sd dd
	radd cm1 adc sa da
  ```

### PLUS -- long addition (add LSW with carry to MSW)

- **Line**: 1240
- **C example**: `l1 + l2`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	radd sUR dUL
  	radd adc sAR dAL
  
  ```
- **Annotated**:
  ```
	radd s[upper right] d[upper left]
	radd adc s[right addr] d[left addr]
  ```

### MINUS -- long subtraction (subtract LSW with borrow to MSW)

- **Line**: 1250
- **C example**: `l1 - l2`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	rsub sUR dUL
  	radd cm1 adc sAR dAL
  
  ```
- **Annotated**:
  ```
	rsub s[upper right] d[upper left]
	radd cm1 adc s[right addr] d[left addr]
  ```

### AND -- long bitwise AND (both halves)

- **Line**: 1260
- **C example**: `l1 & l2`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	rand sAR dAL
  	rand sUR dUL
  
  ```
- **Annotated**:
  ```
	rand s[right addr] d[left addr]
	rand s[upper right] d[upper left]
  ```

### OR -- long bitwise OR (both halves)

- **Line**: 1270
- **C example**: `l1 | l2`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	rora sAR dAL
  	rora sUR dUL
  
  ```
- **Annotated**:
  ```
	rora s[right addr] d[left addr]
	rora s[upper right] d[upper left]
  ```

### ER -- long bitwise XOR (both halves)

- **Line**: 1280
- **C example**: `l1 ^ l2`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	rexo sAR dAL
  	rexo sUR dUL
  
  ```
- **Annotated**:
  ```
	rexo s[right addr] d[left addr]
	rexo s[upper right] d[upper left]
  ```

### PLUS -- FP add from stack (FAD instruction)

- **Line**: 1295
- **C example**: `d += stack_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fad AR		# fp add
  
  ```
- **Annotated**:
  ```
	fad [right addr]		# fp add
  ```

### PLUS -- FP add from global (FAD indirect)

- **Line**: 1304
- **C example**: `d += global_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fad AR		# fp add name
  Zq
  ```
- **Annotated**:
  ```
	fad [right addr]		# fp add name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### MINUS -- FP subtract from stack (FSB instruction)

- **Line**: 1313
- **C example**: `d -= stack_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fsb AR		# fp sub
  
  ```
- **Annotated**:
  ```
	fsb [right addr]		# fp sub
  ```

### MINUS -- FP subtract from global (FSB indirect)

- **Line**: 1322
- **C example**: `d -= global_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fsb AR		# fp sub name
  Zq
  ```
- **Annotated**:
  ```
	fsb [right addr]		# fp sub name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### MUL -- FP multiply from stack (FMU instruction)

- **Line**: 1331
- **C example**: `d *= stack_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fmu AR		# fp mul
  
  ```
- **Annotated**:
  ```
	fmu [right addr]		# fp mul
  ```

### MUL -- FP multiply from global (FMU indirect)

- **Line**: 1340
- **C example**: `d *= global_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fmu AR		# fp mul name
  Zq
  ```
- **Annotated**:
  ```
	fmu [right addr]		# fp mul name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### DIV -- FP divide from stack (FDV instruction)

- **Line**: 1349
- **C example**: `d /= stack_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fdv AR		# fp div
  
  ```
- **Annotated**:
  ```
	fdv [right addr]		# fp div
  ```

### DIV -- FP divide from global (FDV indirect)

- **Line**: 1358
- **C example**: `d /= global_double;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SNAME TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	fdv AR		# fp div name
  Zq
  ```
- **Annotated**:
  ```
	fdv [right addr]		# fp div name
[Zq: literal fence: flush assembler delay pool]  ```
- **Zzzcodes used**: [Zq](#zq)

### UMINUS -- FP negate (flip sign bit of T register)

- **Line**: 1367
- **C example**: `d = -d;`
- **Cookie**: INCREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT), NRES(RegADT))`
  - Left operand must be in RegADT; Result must go in RegADT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	bset bcm 0170 dt	# fp negate
  
  ```
- **Annotated**:
  ```
	bset bcm 0170 dt	# fp negate
  ```

### OPSIMP -- generic simple binary op (OPSIMP catches AND/OR/XOR/PLUS/MINUS)

- **Line**: 1376
- **C example**: `x = a + b;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	O sAR dAL	# opsimp
  
  ```
- **Annotated**:
  ```
	O s[right addr] d[left addr]	# opsimp
  ```

### MUL -- int multiply from memory (MPY instruction)

- **Line**: 1388
- **C example**: `x = stack_val * y;`
- **Cookie**: INAREG
- **Left**: SOREG TINT
- **Right**: SAREG TINT
- **NEEDS**: `NEEDS(NRIGHT(RegA))`
  - Right operand must be in RegA
- **Rewrite**: RRIGHT
- **Assembly**:
  ```
  Zf	mpy AL
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	mpy [left addr]
  ```
- **Zzzcodes used**: [Zf](#zf)

### MUL -- int multiply reg * reg (RMPY, result low 16 bits in A)

- **Line**: 1402
- **C example**: `x = a * b;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegD), NRES(RegA))`
  - Left operand must be in RegA; Never allocate RegD for this instruction; Result must go in RegA
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	rmpy sAR da
  	copy sd da
  
  ```
- **Annotated**:
  ```
	rmpy s[right addr] da
	copy sd da
  ```

### DIV -- signed int division (sign-extend to AD, RDIV)

- **Line**: 1411
- **C example**: `x = a / b;`
- **Cookie**: INAREG
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
 		    NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegD; Right operand must be in RegT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	bskp zro 0170 dd
  	  rdcr da
  	rdiv st da
  
  ```
- **Annotated**:
  ```
	rclr da
	bskp zro 0170 dd
	  rdcr da
	rdiv st da
  ```

### DIV -- unsigned int division (zero-extend to AD, RDIV)

- **Line**: 1424
- **C example**: `x = ua / ub;`
- **Cookie**: INAREG
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
 		    NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegD; Right operand must be in RegT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	rdiv st da
  
  ```
- **Annotated**:
  ```
	rclr da
	rdiv st da
  ```

### MOD -- signed int modulo (RDIV, remainder in D, copy to A)

- **Line**: 1435
- **C example**: `x = a % b;`
- **Cookie**: INAREG
- **Left**: SAREG TSWORD
- **Right**: SAREG TSWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
 		    NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegD; Right operand must be in RegT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	bskp zro 0170 dd
  	  rdcr da
  	rdiv st da
  	copy sd da
  
  ```
- **Annotated**:
  ```
	rclr da
	bskp zro 0170 dd
	  rdcr da
	rdiv st da
	copy sd da
  ```

### MOD -- unsigned int modulo (RDIV, remainder in D, copy to A)

- **Line**: 1449
- **C example**: `x = ua % ub;`
- **Cookie**: INAREG
- **Left**: SAREG TUWORD
- **Right**: SAREG TUWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
 		    NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegD; Right operand must be in RegT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  	rdiv st da
  	copy sd da
  
  ```
- **Annotated**:
  ```
	rclr da
	rdiv st da
	copy sd da
  ```

### MOD -- long modulo via __lrem helper (AD = AD % TX)

- **Line**: 1466
- **C example**: `long r = l1 % l2;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __lrem ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __lrem ]
  ```

### DIV -- long division via __ldiv helper (AD = AD / TX)

- **Line**: 1475
- **C example**: `long q = l1 / l2;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __ldiv ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __ldiv ]
  ```

### UMUL -- unsigned char dereference via LBYT byte-pointer load

- **Line**: 1487
- **C example**: `unsigned char c = *ucp;`
- **Cookie**: INAREG
- **Left**: SBREG TPTRTO|TUCHAR
- **Right**: SOREG TUCHAR
- **NEEDS**: `NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
 		    NEVER(RegA), NLEFT(RegTX))`
  - Allocate 1 CLASSA register; Result must go in RegA; No separate left for CLASSA (reuse existing); Never allocate RegA for this instruction; Left operand must be in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZR
  
  ```
- **Annotated**:
  ```
[ZR: LBYT with byte pointer offset adjustment]
  ```
- **Zzzcodes used**: [ZR](#zR)

### UMUL -- signed char dereference via LBYT + sign extension

- **Line**: 1497
- **C example**: `char c = *cp;`
- **Cookie**: INAREG
- **Left**: SBREG TPTRTO|TCHAR
- **Right**: SOREG TCHAR
- **NEEDS**: `NEEDS(NREG(A, 2), NRES(RegA),
 		    NSL(A), NEVER(RegA), NEVER(RegD), NLEFT(RegTX))`
  - Allocate 2 CLASSA registers; Result must go in RegA; No separate left for CLASSA (reuse existing); Never allocate RegA for this instruction; Never allocate RegD for this instruction; Left operand must be in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZR
  	saZa 0377
  	bskp zro 070 A1
  	  radd cm1 sZa dZA
  
  ```
- **Annotated**:
  ```
[ZR: LBYT with byte pointer offset adjustment]
	sa[Za: Emit a/t/x depending on assigned reg 2] 0377
	bskp zro 070 [esc1 addr]
	  radd cm1 s[Za: Emit a/t/x depending on assigned reg 2] d[ZA: Emit a/t/x depending on assigned reg]
  ```
- **Zzzcodes used**: [ZR](#zR), [Za](#za), [ZA](#zA)

### UMUL -- word pointer dereference (load from OREG)

- **Line**: 1510
- **C example**: `int x = *p;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SOREG TPOINT|TWORD
- **NEEDS**: `NEEDS(NREG(A, 1), NSL(A), NLEFT(RegX), NEVER(RegD))`
  - Allocate 1 CLASSA register; No separate left for CLASSA (reuse existing); Left operand must be in RegX; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldZA AR		# umul
  
  ```
- **Annotated**:
  ```
	ld[ZA: Emit a/t/x depending on assigned reg] [right addr]		# umul
  ```
- **Zzzcodes used**: [ZA](#zA)

### UMUL -- char pointer dereference to TX pair (load 2-word charptr)

- **Line**: 1519
- **C example**: `char *cp = *cpp;`
- **Cookie**: INBREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SOREG TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegX), NRES(RegTX))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegX; Result must go in RegTX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldt AL
  	ldx UL	# umul charptr
  
  ```
- **Annotated**:
  ```
	ldt [left addr]
	ldx [upper left]	# umul charptr
  ```

### UMUL -- double dereference (LDF loads 3 words into TAD)

- **Line**: 1534
- **C example**: `double d = *dp;`
- **Cookie**: INCREG
- **Left**: SAREG TPOINT
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NSL(C), NLEFT(RegX), NRES(RegADT))`
  - Allocate 1 CLASSC register; No separate left for CLASSC (reuse existing); Left operand must be in RegX; Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AR		# umul float
  
  ```
- **Annotated**:
  ```
	ldf [right addr]		# umul float
  ```

### UMUL -- long dereference (load 2 words into BREG pair)

- **Line**: 1543
- **C example**: `long l = *lp;`
- **Cookie**: INBREG
- **Left**: SAREG TPOINT|TLONG|TULONG
- **Right**: SOREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegX))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegX
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zh		# umul long
  
  ```
- **Annotated**:
  ```
[Zh: load long from right SOREG into result BREG]		# umul long
  ```
- **Zzzcodes used**: [Zh](#zh)

### MUL -- long multiply via __lmul helper (AD = AD * TX)

- **Line**: 1552
- **C example**: `long r = l1 * l2;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NLEFT(RegAD), NRIGHT(RegTX))`
  - Left operand must be in RegAD; Right operand must be in RegTX
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __lmul ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __lmul ]
  ```

### CALL -- direct function call (result discarded)

- **Line**: 1565
- **C example**: `foo();`
- **Cookie**: FOREFF
- **Left**: SCON TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### UCALL -- direct function call, no args (result discarded)

- **Line**: 1574
- **C example**: `foo();`
- **Cookie**: FOREFF
- **Left**: SCON TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### CALL -- indirect function call via pointer (result discarded)

- **Line**: 1583
- **C example**: `(*fp)();`
- **Cookie**: FOREFF
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### UCALL -- indirect function call via pointer, no args (result discarded)

- **Line**: 1593
- **C example**: `(*fp)();`
- **Cookie**: FOREFF
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### CALL -- direct call returning int (result in A)

- **Line**: 1603
- **C example**: `x = func();`
- **Cookie**: INAREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### UCALL -- direct call returning int, no args

- **Line**: 1612
- **C example**: `x = func();`
- **Cookie**: INAREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### CALL -- indirect call returning int via function pointer

- **Line**: 1621
- **C example**: `x = (*fp)(args);`
- **Cookie**: INAREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### UCALL -- indirect call returning int via function pointer, no args

- **Line**: 1631
- **C example**: `x = (*fp)();`
- **Cookie**: INAREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### CALL -- direct call returning int (duplicate for type variants)

- **Line**: 1641
- **C example**: `x = func();`
- **Cookie**: INAREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### UCALL -- direct call returning int, no args (duplicate)

- **Line**: 1650
- **C example**: `x = func();`
- **Cookie**: INAREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### CALL -- direct call returning long/charptr (result in AD or TX)

- **Line**: 1659
- **C example**: `long l = lfunc();`
- **Cookie**: INBREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### UCALL -- direct call returning long/charptr, no args

- **Line**: 1668
- **C example**: `long l = lfunc();`
- **Cookie**: INBREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### CALL -- indirect call returning long/charptr via function pointer

- **Line**: 1677
- **C example**: `long l = (*fp)(args);`
- **Cookie**: INBREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### UCALL -- indirect call returning long/charptr, no args

- **Line**: 1687
- **C example**: `long l = (*fp)();`
- **Cookie**: INBREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### CALL -- indirect call returning long/charptr (duplicate)

- **Line**: 1697
- **C example**: `long l = (*fp)(args);`
- **Cookie**: INBREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### UCALL -- indirect call returning long/charptr, no args (duplicate)

- **Line**: 1707
- **C example**: `long l = (*fp)();`
- **Cookie**: INBREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### CALL -- direct call returning long/charptr (SCON variant)

- **Line**: 1717
- **C example**: `char *s = strfunc();`
- **Cookie**: INBREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]	# scon d
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]	# scon d
  ```

### UCALL -- direct call returning long/charptr, no args (SCON variant)

- **Line**: 1726
- **C example**: `char *s = strfunc();`
- **Cookie**: INBREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(B)`
  - XSL(B)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]	# u scon d
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]	# u scon d
  ```

### CALL -- direct call returning float/double (result in ADT)

- **Line**: 1735
- **C example**: `double d = fpfunc();`
- **Cookie**: INCREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(C)`
  - XSL(C)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]	# fp call
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]	# fp call
  ```

### UCALL -- direct call returning float/double, no args

- **Line**: 1744
- **C example**: `double d = fpfunc();`
- **Cookie**: INCREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(C)`
  - XSL(C)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]	# fp ucall
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]	# fp ucall
  ```

### CALL -- indirect call returning float/double via function pointer

- **Line**: 1753
- **C example**: `double d = (*fp)(args);`
- **Cookie**: INCREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(C)`
  - XSL(C)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0	# fp call indirect
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0	# fp call indirect
  ```

### UCALL -- indirect call returning float/double, no args

- **Line**: 1763
- **C example**: `double d = (*fp)();`
- **Cookie**: INCREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(C)`
  - XSL(C)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0	# fp ucall indirect
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0	# fp ucall indirect
  ```

### USTCALL -- struct-returning direct call, result ptr in A

- **Line**: 1773
- **C example**: `s = structfunc();`
- **Cookie**: INAREG
- **Left**: SCON TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### USTCALL -- struct-returning indirect call via fn ptr, result ptr in A

- **Line**: 1782
- **C example**: `s = (*fp)();`
- **Cookie**: INAREG
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **NEEDS**: `XSL(A)`
  - XSL(A)
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### USTCALL -- struct-returning direct call, result discarded

- **Line**: 1792
- **C example**: `structfunc();`
- **Cookie**: FOREFF
- **Left**: SCON TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	jpl i [.word CL]
  
  ```
- **Annotated**:
  ```
	jpl i [.word [const left]]
  ```

### USTCALL -- struct-returning indirect call, result discarded

- **Line**: 1801
- **C example**: `(*fp)();`
- **Cookie**: FOREFF
- **Left**: SAREG TANY
- **Right**: SANY TANY
- **Rewrite**: 0
- **Assembly**:
  ```
  	copy sAL dx
  	jpl ,x 0
  
  ```
- **Annotated**:
  ```
	copy s[left addr] dx
	jpl ,x 0
  ```

### GOTO -- unconditional jump to label

- **Line**: 1811
- **C example**: `goto label;`
- **Cookie**: FOREFF
- **Left**: SCON TANY
- **Right**: SANY TANY
- **Rewrite**: RNOP
- **Assembly**:
  ```
  	jmp i [.word LL ]
  
  ```
- **Annotated**:
  ```
	jmp i [.word [goto label] ]
  ```

### FUNARG -- push struct argument to call stack (via ZO zzzcode)

- **Line**: 1820
- **C example**: `foo(my_struct);`
- **Cookie**: FOREFF
- **Left**: SAREG TANY
- **Right**: SANY TSTRUCT
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegX))`
  - Left operand must be in RegA; Never allocate RegX for this instruction
- **Rewrite**: RNULL
- **Assembly**:
  ```
  ZO
  ```
- **Annotated**:
  ```
[ZO: struct FUNARG: copy to outgoing arg area]  ```
- **Zzzcodes used**: [ZO](#zO)

### FUNARG -- push char pointer argument (2 words via ZC)

- **Line**: 1829
- **C example**: `foo(cp);`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SANY TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RNULL
- **Assembly**:
  ```
  ZC
  ```
- **Annotated**:
  ```
[ZC: emit store in a FUNARG (char *)]  ```
- **Zzzcodes used**: [ZC](#zC)

### FUNARG -- push long argument (2 words via ZC)

- **Line**: 1838
- **C example**: `foo(l);`
- **Cookie**: FOREFF
- **Left**: SBREG TLONG|TULONG
- **Right**: SANY TLONG|TULONG
- **Rewrite**: RNULL
- **Assembly**:
  ```
  ZC
  ```
- **Annotated**:
  ```
[ZC: emit store in a FUNARG (char *)]  ```
- **Zzzcodes used**: [ZC](#zC)

### FUNARG -- push float/double argument (3 words via STF)

- **Line**: 1847
- **C example**: `foo(d);`
- **Cookie**: FOREFF
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SANY TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NLEFT(RegADT))`
  - Left operand must be in RegADT
- **Rewrite**: RNULL
- **Assembly**:
  ```
  Zp
  ```
- **Annotated**:
  ```
[Zp: emit STF in a FUNARG (double/float)]  ```
- **Zzzcodes used**: [Zp](#zp)

### FUNARG -- push int/pointer argument (1 word via ZB)

- **Line**: 1856
- **C example**: `foo(x);`
- **Cookie**: FOREFF
- **Left**: SAREG TWORD|TPOINT
- **Right**: SANY TWORD|TPOINT
- **NEEDS**: `NOTL`
  - NOTL
- **Rewrite**: RNULL
- **Assembly**:
  ```
  ZB
  ```
- **Annotated**:
  ```
[ZB: emit store in a FUNARG (word)]  ```
- **Zzzcodes used**: [ZB](#zB)

### FUNARG -- push char argument (1 word via ZB, separate from charptr)

- **Line**: 1865
- **C example**: `foo(c);`
- **Cookie**: FOREFF
- **Left**: SAREG TCHAR|TUCHAR
- **Right**: SANY TCHAR|TUCHAR
- **NEEDS**: `NOTL`
  - NOTL
- **Rewrite**: RNULL
- **Assembly**:
  ```
  ZB
  ```
- **Annotated**:
  ```
[ZB: emit store in a FUNARG (word)]  ```
- **Zzzcodes used**: [ZB](#zB)

### LS -- long left shift by constant (SAD double-word shift)

- **Line**: 1874
- **C example**: `l <<= 3;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	sad zin ZG
  
  ```
- **Annotated**:
  ```
	sad zin [ZG: shift constant]
  ```
- **Zzzcodes used**: [ZG](#zG)

### LS -- long left shift by variable (via __llsh helper)

- **Line**: 1883
- **C example**: `l <<= n;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	copy sAR dt
  	jpl i [.word __llsh ]
  
  ```
- **Annotated**:
  ```
	copy s[right addr] dt
	jpl i [.word __llsh ]
  ```

### LS -- long left shift by stack variable (via __llsh helper)

- **Line**: 1892
- **C example**: `l <<= stack_var;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SOREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  Zj	ldt AR
  	jpl i [.word __llsh ]
  
  ```
- **Annotated**:
  ```
[Zj: fix right OREG base: copy A/T to X]	ldt [right addr]
	jpl i [.word __llsh ]
  ```
- **Zzzcodes used**: [Zj](#zj)

### RS -- long signed right shift by constant (arithmetic, sign-preserving)

- **Line**: 1901
- **C example**: `l >>= 3;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	sad Zg
  
  ```
- **Annotated**:
  ```
	sad [Zg: negated shift constant (for right shift)]
  ```
- **Zzzcodes used**: [Zg](#zg)

### RS -- unsigned long right shift by constant (logical, zero fill)

- **Line**: 1910
- **C example**: `ul >>= 3;`
- **Cookie**: INBREG
- **Left**: SBREG TULONG
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	sad zin Zg
  
  ```
- **Annotated**:
  ```
	sad zin [Zg: negated shift constant (for right shift)]
  ```
- **Zzzcodes used**: [Zg](#zg)

### RS -- long signed right shift by variable (via __lrsh helper)

- **Line**: 1919
- **C example**: `l >>= n;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	copy sAR dt
  	jpl i [.word __lrsh ]
  
  ```
- **Annotated**:
  ```
	copy s[right addr] dt
	jpl i [.word __lrsh ]
  ```

### RS -- long signed right shift by stack variable

- **Line**: 1928
- **C example**: `l >>= stack_var;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG
- **Right**: SOREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  Zj	ldt AR
  	jpl i [.word __lrsh ]
  
  ```
- **Annotated**:
  ```
[Zj: fix right OREG base: copy A/T to X]	ldt [right addr]
	jpl i [.word __lrsh ]
  ```
- **Zzzcodes used**: [Zj](#zj)

### RS -- unsigned long right shift by variable (via __lursh helper)

- **Line**: 1937
- **C example**: `ul >>= n;`
- **Cookie**: INBREG
- **Left**: SBREG TULONG
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	copy sAR dt
  	jpl i [.word __lursh ]
  
  ```
- **Annotated**:
  ```
	copy s[right addr] dt
	jpl i [.word __lursh ]
  ```

### RS -- unsigned long right shift by stack variable

- **Line**: 1946
- **C example**: `ul >>= stack_var;`
- **Cookie**: INBREG
- **Left**: SBREG TULONG
- **Right**: SOREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegAD))`
  - Left operand must be in RegAD
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  Zj	ldt AR
  	jpl i [.word __lursh ]
  
  ```
- **Annotated**:
  ```
[Zj: fix right OREG base: copy A/T to X]	ldt [right addr]
	jpl i [.word __lursh ]
  ```
- **Zzzcodes used**: [Zj](#zj)

### LS -- int left shift by constant (SH instruction)

- **Line**: 1955
- **C example**: `x <<= 3;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD|TPOINT
- **Right**: SONE TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	shAL zin ZG
  
  ```
- **Annotated**:
  ```
	sh[left addr] zin [ZG: shift constant]
  ```
- **Zzzcodes used**: [ZG](#zG)

### LS -- int left shift by constant (SH instruction)

- **Line**: 1964
- **C example**: `x <<= n;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD|TPOINT
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	shAL zin ZG
  
  ```
- **Annotated**:
  ```
	sh[left addr] zin [ZG: shift constant]
  ```
- **Zzzcodes used**: [ZG](#zG)

### LS -- int left shift by variable (via __lsh helper)

- **Line**: 1973
- **C example**: `x <<= y;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD|TPOINT
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegA), NRIGHT(RegT))`
  - Left operand must be in RegA; Right operand must be in RegT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __lsh ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __lsh ]
  ```

### RS -- signed int right shift by constant (arithmetic, sign-preserving)

- **Line**: 1982
- **C example**: `x >>= 3;`
- **Cookie**: INAREG
- **Left**: SAREG TSWORD
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	shAL Zg
  
  ```
- **Annotated**:
  ```
	sh[left addr] [Zg: negated shift constant (for right shift)]
  ```
- **Zzzcodes used**: [Zg](#zg)

### RS -- unsigned int right shift by constant (logical, zero fill)

- **Line**: 1991
- **C example**: `ux >>= 3;`
- **Cookie**: INAREG
- **Left**: SAREG TUWORD
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	shAL zin Zg
  
  ```
- **Annotated**:
  ```
	sh[left addr] zin [Zg: negated shift constant (for right shift)]
  ```
- **Zzzcodes used**: [Zg](#zg)

### RS -- signed int right shift by variable (via __rsh helper)

- **Line**: 2000
- **C example**: `x >>= y;`
- **Cookie**: INAREG
- **Left**: SAREG TSWORD
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegA), NRIGHT(RegT))`
  - Left operand must be in RegA; Right operand must be in RegT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __rsh ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __rsh ]
  ```

### RS -- unsigned int right shift by variable (via __ursh helper)

- **Line**: 2009
- **C example**: `ux >>= y;`
- **Cookie**: INAREG
- **Left**: SAREG TUWORD
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NLEFT(RegA), NRIGHT(RegT))`
  - Left operand must be in RegA; Right operand must be in RegT
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	jpl i [.word __ursh ]
  
  ```
- **Annotated**:
  ```
	jpl i [.word __ursh ]
  ```

### UMUL (default)

- **Line**: 2018
- **Type**: Default/fallback entry (DF( UMUL ))

### ASSIGN (default)

- **Line**: 2020
- **Type**: Default/fallback entry (DF(ASSIGN))

### STASG -- struct copy: global = global (word-by-word via Zn)

- **Line**: 2025
- **C example**: `struct s g1 = g2;`
- **Cookie**: FOREFF
- **Left**: SNAME TANY
- **Right**: SCON TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: 0
- **Assembly**:
  ```
  Zn
  ```
- **Annotated**:
  ```
[Zn: struct copy with NAME/ICON (global) support]  ```
- **Zzzcodes used**: [Zn](#zn)

### STASG -- struct copy: global = local (NAME dest, addr in A via ZU)

- **Line**: 2034
- **C example**: `global_struct = local_struct;`
- **Cookie**: FOREFF
- **Left**: SNAME TANY
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NRIGHT(RegA), NEVER(RegX))`
  - Right operand must be in RegA; Never allocate RegX for this instruction
- **Rewrite**: 0
- **Assembly**:
  ```
  ZU
  ```
- **Annotated**:
  ```
[ZU: struct copy: NAME dest, src addr in A]  ```
- **Zzzcodes used**: [ZU](#zU)

### STASG -- struct copy: local = global (OREG dest, NAME src via Zk)

- **Line**: 2043
- **C example**: `local_struct = global_struct;`
- **Cookie**: FOREFF
- **Left**: SOREG TANY
- **Right**: SNAME TANY
- **NEEDS**: `NEEDS(NEVER(RegX))`
  - Never allocate RegX for this instruction
- **Rewrite**: 0
- **Assembly**:
  ```
  Zk
  ```
- **Annotated**:
  ```
[Zk: struct copy: OREG dest, NAME src]  ```
- **Zzzcodes used**: [Zk](#zk)

### STASG -- struct assign: stack dest, source addr in A (via ZP)

- **Line**: 2052
- **C example**: `local_struct = *ptr;`
- **Cookie**: FOREFF
- **Left**: SOREG TANY
- **Right**: SAREG TANY
- **NEEDS**: `NEEDS(NRIGHT(RegA), NEVER(RegX))`
  - Right operand must be in RegA; Never allocate RegX for this instruction
- **Rewrite**: RDEST
- **Assembly**:
  ```
  ZP
  ```
- **Annotated**:
  ```
[ZP: struct assign: src addr in A, dest is OREG]  ```
- **Zzzcodes used**: [ZP](#zP)

### STASG -- struct copy: stack-to-stack (local struct assign via ZV)

- **Line**: 2061
- **C example**: `local1 = local2;`
- **Cookie**: FOREFF
- **Left**: SOREG TSTRUCT
- **Right**: SOREG TANY
- **NEEDS**: `NEEDS(NEVER(RegA))`
  - Never allocate RegA for this instruction
- **Rewrite**: 0
- **Assembly**:
  ```
  ZV
  ```
- **Annotated**:
  ```
[ZV: struct copy: both sides are OREGs]  ```
- **Zzzcodes used**: [ZV](#zV)

### STASG -- struct copy via pointer dereference (both sides B-relative via ZW)

- **Line**: 2070
- **C example**: `*dst_ptr = *src_ptr;`
- **Cookie**: FOREFF
- **Left**: SOREG TWORD|TPOINT
- **Right**: SOREG TANY
- **NEEDS**: `NEEDS(NEVER(RegA), NEVER(RegX))`
  - Never allocate RegA for this instruction; Never allocate RegX for this instruction
- **Rewrite**: 0
- **Assembly**:
  ```
  ZW
  ```
- **Annotated**:
  ```
[ZW: efcode struct copy: both sides hold pointers to struct]  ```
- **Zzzcodes used**: [ZW](#zW)

### STASG (default)

- **Line**: 2076
- **Type**: Default/fallback entry (DF(STASG))

### FLD (default)

- **Line**: 2078
- **Type**: Default/fallback entry (DF(FLD))

### OPLEAF (default)

- **Line**: 2080
- **Type**: Default/fallback entry (DF(NAME))

### OPUNARY (default)

- **Line**: 2082
- **Type**: Default/fallback entry (DF(UMINUS))

### OPANY (default)

- **Line**: 2084
- **Type**: Default/fallback entry (DF(BITYPE))

### FREE (freed node) FREE -> FREE

- **Line**: 2086
- **Cookie**: FREE
- **Left**: FREE FREE
- **Right**: FREE FREE
- **Rewrite**: FREE
- **Assembly**:
  ```
  help; I'm in trouble
  
  ```
- **Annotated**:
  ```
help; I'm in trouble
  ```



\newpage

# How to Read Template Assembly Strings


Template strings in `table.c` contain a mix of literal assembly text and
special codes that PCC's `expand()` function (in `mip/match.c`) interprets at
code generation time.

## Key Insight

ND-100 assembly mnemonics are **always lowercase** (`lda`, `sta`, `copy`, `skp`).
Special codes are **uppercase** single letters. This means there is zero
ambiguity in template strings.

## Special Code Reference

| Code | Function | Description |
|------|----------|-------------|
| `AL` | `adrput(left)` | Emit address of left operand (e.g., `,b -2` or `i [.word _foo]`) |
| `AR` | `adrput(right)` | Emit address of right operand |
| `A1` | `adrput(resc[0])` | Emit address of escape register 1 |
| `A2` | `adrput(resc[1])` | Emit address of escape register 2 |
| `A3` | `adrput(resc[2])` | Emit address of escape register 3 |
| `CL` | `conput(left)` | Emit constant value of left operand |
| `CR` | `conput(right)` | Emit constant value of right operand |
| `UL` | `upput(left)` | Emit upper word address of left operand |
| `UR` | `upput(right)` | Emit upper word address of right operand |
| `ZX` | `zzzcode(p,'X')` | Call zzzcode with letter X (see [Zzzcode Reference](#zzzcode-reference-local2c)) |
| `F` | (FOREFF) | Delete this line if computing for effects only |
| `\n` | newline | End of assembly line |
| `\t` | tab | Field separator in assembly |

## The getlr() Selectors

The letter after `A`, `C`, or `U` selects which operand:

| Selector | Meaning |
|----------|---------|
| `L` | Left child of current node |
| `R` | Right child of current node |
| `1` | Escape register 1 (RESC1) |
| `2` | Escape register 2 (RESC2) |
| `3` | Escape register 3 (RESC3) |
| `D` | Current node itself |

## Worked Example

Template string: `"Zf\tldZA UL\t\t# (u)long mem -> int\n"`

| Part | Type | Output |
|------|------|--------|
| `Zf` | zzzcode | Fix OREG base: copy A/T to X |
| `\t` | literal | Tab character |
| `ld` | literal | "ld" |
| `ZA` | zzzcode | Register name suffix (a/t/x) |
| ` ` | literal | Space |
| `UL` | upput | Upper word address of left operand |
| `\t\t` | literal | Two tabs |
| `# ...` | literal | Assembly comment |
| `\n` | literal | Newline |

If left operand is at B-2 (a long), this might produce:
```
	lda ,b -2		# (u)long mem -> int
```


\newpage

# Zzzcode Reference (local2.c)


Zzzcodes are single-letter codes in template assembly strings that invoke
custom code generation in `arch/nd100/local2.c:zzzcode()`. When `expand()`
encounters `ZX` in a template, it calls `zzzcode(p, 'X')`.

## Summary

| Letter | Line | Description | Templates |
|--------|------|-------------|----------|
| [ZA](#zA) | 719 | Emit a/t/x depending on assigned reg | 10 templates |
| [Za](#za) | 730 | Emit a/t/x depending on assigned reg 2 | 2 templates |
| [ZB](#zB) | 734 | emit store in a FUNARG (word) | 2 templates |
| [ZC](#zC) | 744 | emit store in a FUNARG (char *) | 2 templates |
| [ZD](#zD) | 753 | Argument naming printout | 6 templates |
| [Zd](#zd) | 757 | Upper naming printout | 2 templates |
| [ZE](#zE) | 761 | Emit a/d/t/x depending on assigned reg | 0 templates |
| [Ze](#ze) | 765 | Emit store instruction for right reg | 3 templates |
| [Zf](#zf) | 806 | fix left OREG base: copy A/T to X | 6 templates |
| [Zj](#zj) | 819 | fix right OREG base: copy A/T to X | 3 templates |
| [ZT](#zT) | 831 | load global char: word read or LBYT | 1 templates |
| [ZF](#zF) | 896 | == 0 | 2 templates |
| [Zq](#zq) | 901 | literal fence: flush assembler delay pool | 31 templates |
| [Zw](#zw) | 909 | FP comparison: after FSB, test T register | 6 templates |
| [Zm](#zm) | 1000 | long in memory -> double via NLZ | 1 templates |
| [Zp](#zp) | 1049 | emit STF in a FUNARG (double/float) | 1 templates |
| [ZG](#zG) | 1053 | shift constant | 3 templates |
| [Zg](#zg) | 1058 | negated shift constant (for right shift) | 4 templates |
| [ZH](#zH) | 1063 | load into B class | 4 templates |
| [Zh](#zh) | 1085 | load long from right SOREG into result BREG | 1 templates |
| [Zy](#zy) | 1103 | load long constant into result BREG pair | 1 templates |
| [ZI](#zI) | 1112 | AL from a B class | 1 templates |
| [Zi](#zi) | 1116 | A1 from a B class | 0 templates |
| [ZJ](#zJ) | 1120 | long comparison | 10 templates |
| [ZK](#zK) | 1124 | Store B reg | 2 templates |
| [Zl](#zl) | 1167 | small constant load: saa for -128..127, lda otherwise | 1 templates |
| [ZL](#zL) | 1187 | small numeric constant | 0 templates |
| [ZM](#zM) | 1191 | constant into char * | 1 templates |
| [ZN](#zN) | 1231 | compare two long | 0 templates |
| [Zn](#zn) | 1235 | struct copy with NAME/ICON (global) support | 1 templates |
| [ZU](#zU) | 1274 | struct copy: NAME dest, src addr in A | 1 templates |
| [Zk](#zk) | 1310 | struct copy: OREG dest, NAME src | 1 templates |
| [ZV](#zV) | 1368 | struct copy: both sides are OREGs | 1 templates |
| [ZW](#zW) | 1590 | efcode struct copy: both sides hold pointers to struct | 1 templates |
| [ZP](#zP) | 1660 | struct assign: src addr in A, dest is OREG | 1 templates |
| [ZO](#zO) | 1729 | struct FUNARG: copy to outgoing arg area | 1 templates |
| [ZQ](#zQ) | 1761 | struct assign | 0 templates |
| [Zr](#zr) | 1777 | charptr diff: byte count from two SOREG charptrs | 1 templates |
| [ZY](#zY) | 1793 | BREG to BREG charptr copy (emit move if different) | 1 templates |
| [Zb](#zb) | 1806 | Load byte from packed char NAME (global/static) | 0 templates |
| [Zc](#zc) | 1839 | Store byte to packed char NAME (global/static) | 2 templates |
| [ZR](#zR) | 1883 | LBYT with byte pointer offset adjustment | 2 templates |
| [ZS](#zS) | 1903 | SBYT with byte pointer offset adjustment | 1 templates |
| [Zv](#zv) | 1924 | char ptr comparison via word-by-word | 3 templates |
| [ZZ](#zZ) | 1939 | compare long against 0 | 0 templates |

## Detailed Reference

### ZA

- **Letter**: `A`
- **Line**: `arch/nd100/local2.c:719`
- **Description**: Emit a/t/x depending on assigned reg
- **Used by templates**: [#11 SCONV](#11-SCONV), [#14 SCONV](#14-SCONV), [#15 SCONV](#15-SCONV), [#86 OPLTYPE](#86-OPLTYPE), [#87 OPLTYPE](#87-OPLTYPE), [#91 OPLTYPE](#91-OPLTYPE), [#92 OPLTYPE](#92-OPLTYPE), [#118 UMINUS](#118-UMINUS), [#144 UMUL](#144-UMUL), [#145 UMUL](#145-UMUL)

### Za

- **Letter**: `a`
- **Line**: `arch/nd100/local2.c:730`
- **Description**: Emit a/t/x depending on assigned reg 2
- **Used by templates**: [#15 SCONV](#15-SCONV), [#144 UMUL](#144-UMUL)

### ZB

- **Letter**: `B`
- **Line**: `arch/nd100/local2.c:734`
- **Description**: emit store in a FUNARG (word)
- **Used by templates**: [#181 FUNARG](#181-FUNARG), [#182 FUNARG](#182-FUNARG)

### ZC

- **Letter**: `C`
- **Line**: `arch/nd100/local2.c:744`
- **Description**: emit store in a FUNARG (char *)
- **Used by templates**: [#178 FUNARG](#178-FUNARG), [#179 FUNARG](#179-FUNARG)

### ZD

- **Letter**: `D`
- **Line**: `arch/nd100/local2.c:753`
- **Description**: Argument naming printout
- **Used by templates**: [#8 SCONV](#8-SCONV), [#11 SCONV](#11-SCONV), [#38 EQ](#38-EQ), [#106 PLUS](#106-PLUS), [#112 MINUS](#112-MINUS), [#118 UMINUS](#118-UMINUS)

### Zd

- **Letter**: `d`
- **Line**: `arch/nd100/local2.c:757`
- **Description**: Upper naming printout
- **Used by templates**: [#8 SCONV](#8-SCONV), [#38 EQ](#38-EQ)

### ZE

- **Letter**: `E`
- **Line**: `arch/nd100/local2.c:761`
- **Description**: Emit a/d/t/x depending on assigned reg

### Ze

- **Letter**: `e`
- **Line**: `arch/nd100/local2.c:765`
- **Description**: Emit store instruction for right reg
- **Used by templates**: [#70 ASSIGN](#70-ASSIGN), [#72 ASSIGN](#72-ASSIGN), [#76 ASSIGN](#76-ASSIGN)

### Zf

- **Letter**: `f`
- **Line**: `arch/nd100/local2.c:806`
- **Description**: fix left OREG base: copy A/T to X
- **Used by templates**: [#14 SCONV](#14-SCONV), [#15 SCONV](#15-SCONV), [#91 OPLTYPE](#91-OPLTYPE), [#109 PLUS](#109-PLUS), [#110 PLUS](#110-PLUS), [#135 MUL](#135-MUL)

### Zj

- **Letter**: `j`
- **Line**: `arch/nd100/local2.c:819`
- **Description**: fix right OREG base: copy A/T to X
- **Used by templates**: [#185 LS](#185-LS), [#189 RS](#189-RS), [#191 RS](#191-RS)

### ZT

- **Letter**: `T`
- **Line**: `arch/nd100/local2.c:831`
- **Description**: load global char: word read or LBYT
- **Used by templates**: [#90 OPLTYPE](#90-OPLTYPE)

### ZF

- **Letter**: `F`
- **Line**: `arch/nd100/local2.c:896`
- **Description**: == 0
- **Used by templates**: [#34 EQ](#34-EQ), [#36 EQ](#36-EQ)

### Zq

- **Letter**: `q`
- **Line**: `arch/nd100/local2.c:901`
- **Description**: literal fence: flush assembler delay pool
- **Used by templates**: [#35 NE](#35-NE), [#37 EQ](#37-EQ), [#38 EQ](#38-EQ), [#39 NE](#39-NE), [#40 NE](#40-NE), [#41 NE](#41-NE), [#42 GE](#42-GE), [#43 GE](#43-GE), [#54 LE](#54-LE), [#55 LT](#55-LT), [#56 GT](#56-GT), [#57 ULE](#57-ULE), [#58 ULT](#58-ULT), [#59 UGT](#59-UGT), [#61 UGE](#61-UGE), [#62 ULT](#62-ULT), [#63 ULE](#63-ULE), [#64 UGT](#64-UGT), [#65 UGE](#65-UGE), [#66 ASSIGN](#66-ASSIGN), [#82 ASSIGN](#82-ASSIGN), [#97 OPLTYPE](#97-OPLTYPE), [#101 OPLTYPE](#101-OPLTYPE), [#103 OPLTYPE](#103-OPLTYPE), [#107 PLUS](#107-PLUS), [#108 PLUS](#108-PLUS), [#113 MINUS](#113-MINUS), [#126 PLUS](#126-PLUS), [#128 MINUS](#128-MINUS), [#130 MUL](#130-MUL), [#132 DIV](#132-DIV)

### Zw

- **Letter**: `w`
- **Line**: `arch/nd100/local2.c:909`
- **Description**: FP comparison: after FSB, test T register
- **Used by templates**: [#26 EQ](#26-EQ), [#27 NE](#27-NE), [#28 LT](#28-LT), [#29 LE](#29-LE), [#30 GT](#30-GT), [#31 GE](#31-GE)

### Zm

- **Letter**: `m`
- **Line**: `arch/nd100/local2.c:1000`
- **Description**: long in memory -> double via NLZ
- **Used by templates**: [#17 SCONV](#17-SCONV)

### Zp

- **Letter**: `p`
- **Line**: `arch/nd100/local2.c:1049`
- **Description**: emit STF in a FUNARG (double/float)
- **Used by templates**: [#180 FUNARG](#180-FUNARG)

### ZG

- **Letter**: `G`
- **Line**: `arch/nd100/local2.c:1053`
- **Description**: shift constant
- **Used by templates**: [#183 LS](#183-LS), [#192 LS](#192-LS), [#193 LS](#193-LS)

### Zg

- **Letter**: `g`
- **Line**: `arch/nd100/local2.c:1058`
- **Description**: negated shift constant (for right shift)
- **Used by templates**: [#186 RS](#186-RS), [#187 RS](#187-RS), [#195 RS](#195-RS), [#196 RS](#196-RS)

### ZH

- **Letter**: `H`
- **Line**: `arch/nd100/local2.c:1063`
- **Description**: load into B class
- **Used by templates**: [#93 OPLTYPE](#93-OPLTYPE), [#94 OPLTYPE](#94-OPLTYPE), [#98 OPLTYPE](#98-OPLTYPE), [#99 OPLTYPE](#99-OPLTYPE)

### Zh

- **Letter**: `h`
- **Line**: `arch/nd100/local2.c:1085`
- **Description**: load long from right SOREG into result BREG
- **Used by templates**: [#148 UMUL](#148-UMUL)

### Zy

- **Letter**: `y`
- **Line**: `arch/nd100/local2.c:1103`
- **Description**: load long constant into result BREG pair
- **Used by templates**: [#97 OPLTYPE](#97-OPLTYPE)

### ZI

- **Letter**: `I`
- **Line**: `arch/nd100/local2.c:1112`
- **Description**: AL from a B class
- **Used by templates**: [#24 PCONV](#24-PCONV)

### Zi

- **Letter**: `i`
- **Line**: `arch/nd100/local2.c:1116`
- **Description**: A1 from a B class

### ZJ

- **Letter**: `J`
- **Line**: `arch/nd100/local2.c:1120`
- **Description**: long comparison
- **Used by templates**: [#44 LT](#44-LT), [#45 LE](#45-LE), [#46 GT](#46-GT), [#47 GE](#47-GE), [#48 ULT](#48-ULT), [#49 ULE](#49-ULE), [#50 UGT](#50-UGT), [#51 UGE](#51-UGE), [#52 EQ](#52-EQ), [#53 NE](#53-NE)

### ZK

- **Letter**: `K`
- **Line**: `arch/nd100/local2.c:1124`
- **Description**: Store B reg
- **Used by templates**: [#67 ASSIGN](#67-ASSIGN), [#79 ASSIGN](#79-ASSIGN)

### Zl

- **Letter**: `l`
- **Line**: `arch/nd100/local2.c:1167`
- **Description**: small constant load: saa for -128..127, lda otherwise
- **Used by templates**: [#85 OPLTYPE](#85-OPLTYPE)

### ZL

- **Letter**: `L`
- **Line**: `arch/nd100/local2.c:1187`
- **Description**: small numeric constant

### ZM

- **Letter**: `M`
- **Line**: `arch/nd100/local2.c:1191`
- **Description**: constant into char *
- **Used by templates**: [#84 OPLTYPE](#84-OPLTYPE)

### ZN

- **Letter**: `N`
- **Line**: `arch/nd100/local2.c:1231`
- **Description**: compare two long

### Zn

- **Letter**: `n`
- **Line**: `arch/nd100/local2.c:1235`
- **Description**: struct copy with NAME/ICON (global) support
- **Used by templates**: [#201 STASG](#201-STASG)

### ZU

- **Letter**: `U`
- **Line**: `arch/nd100/local2.c:1274`
- **Description**: struct copy: NAME dest, src addr in A
- **Used by templates**: [#202 STASG](#202-STASG)

### Zk

- **Letter**: `k`
- **Line**: `arch/nd100/local2.c:1310`
- **Description**: struct copy: OREG dest, NAME src
- **Used by templates**: [#203 STASG](#203-STASG)

### ZV

- **Letter**: `V`
- **Line**: `arch/nd100/local2.c:1368`
- **Description**: struct copy: both sides are OREGs
- **Used by templates**: [#205 STASG](#205-STASG)

### ZW

- **Letter**: `W`
- **Line**: `arch/nd100/local2.c:1590`
- **Description**: efcode struct copy: both sides hold pointers to struct
- **Used by templates**: [#206 STASG](#206-STASG)

### ZP

- **Letter**: `P`
- **Line**: `arch/nd100/local2.c:1660`
- **Description**: struct assign: src addr in A, dest is OREG
- **Used by templates**: [#204 STASG](#204-STASG)

### ZO

- **Letter**: `O`
- **Line**: `arch/nd100/local2.c:1729`
- **Description**: struct FUNARG: copy to outgoing arg area
- **Used by templates**: [#177 FUNARG](#177-FUNARG)

### ZQ

- **Letter**: `Q`
- **Line**: `arch/nd100/local2.c:1761`
- **Description**: struct assign

### Zr

- **Letter**: `r`
- **Line**: `arch/nd100/local2.c:1777`
- **Description**: charptr diff: byte count from two SOREG charptrs
- **Used by templates**: [#111 MINUS](#111-MINUS)

### ZY

- **Letter**: `Y`
- **Line**: `arch/nd100/local2.c:1793`
- **Description**: BREG to BREG charptr copy (emit move if different)
- **Used by templates**: [#71 ASSIGN](#71-ASSIGN)

### Zb

- **Letter**: `b`
- **Line**: `arch/nd100/local2.c:1806`
- **Description**: Load byte from packed char NAME (global/static)

### Zc

- **Letter**: `c`
- **Line**: `arch/nd100/local2.c:1839`
- **Description**: Store byte to packed char NAME (global/static)
- **Used by templates**: [#73 ASSIGN](#73-ASSIGN), [#74 ASSIGN](#74-ASSIGN)

### ZR

- **Letter**: `R`
- **Line**: `arch/nd100/local2.c:1883`
- **Description**: LBYT with byte pointer offset adjustment
- **Used by templates**: [#143 UMUL](#143-UMUL), [#144 UMUL](#144-UMUL)

### ZS

- **Letter**: `S`
- **Line**: `arch/nd100/local2.c:1903`
- **Description**: SBYT with byte pointer offset adjustment
- **Used by templates**: [#75 ASSIGN](#75-ASSIGN)

### Zv

- **Letter**: `v`
- **Line**: `arch/nd100/local2.c:1924`
- **Description**: char ptr comparison via word-by-word
- **Used by templates**: [#32 EQ](#32-EQ), [#33 NE](#33-NE), [#60 OPLOG](#60-OPLOG)

### ZZ

- **Letter**: `Z`
- **Line**: `arch/nd100/local2.c:1939`
- **Description**: compare long against 0



\newpage

# Key Functions Inventory


This section documents the most important functions in the ND-100 backend.

### clocal()

- **File**: `arch/nd100/local.c:63`
- **Returns**: `P1ND *`
- **Description**: Machine-dependent tree transformations (Pass 1). Rewrites expression trees before IR emission.

### offcon()

- **File**: `arch/nd100/local.c:1877`
- **Returns**: `P1ND *`
- **Description**: Convert bit offset to address offset for struct member access.

### ninval()

- **File**: `arch/nd100/local.c:2039`
- **Returns**: `int`
- **Description**: Emit initialized data for global/static variables.

### defzero()

- **Description**: Emit BSS (uninitialized data) allocations via .comm/.local directives.
- *(not found in parsed files)*

### classb_reduce()

- **File**: `arch/nd100/local.c:1488`
- **Returns**: `static P1ND *`
- **Scope**: static
- **Description**: Register pressure reduction for char pointer expressions. Extracts sub-expressions to TEMPs.

### mycallspec()

- **Description**: Set up function calling convention: which registers for arguments and return values.
- *(not found in parsed files)*

### notoff()

- **Description**: Check if an offset is legal for OREG (register+offset) addressing. ND-100 B-relative range: [-128, 127].
- *(not found in parsed files)*

### offstar()

- **Description**: Convert UMUL address into OREG form, or materialize address into register.
- *(not found in parsed files)*

### shumul()

- **Description**: Shape matching for UMUL nodes: returns SROREG or SRNOPE.
- *(not found in parsed files)*

### adrput()

- **File**: `arch/nd100/local2.c:2162`
- **Returns**: `void`
- **Description**: Emit an address operand in ND-100 assembly format (B-relative, indirect, NAME).

### conput()

- **File**: `arch/nd100/local2.c:2029`
- **Returns**: `void`
- **Description**: Emit a constant or symbol reference in assembly format.

### prologue()

- **File**: `arch/nd100/local2.c:222`
- **Returns**: `void`
- **Description**: Generate function entry code: ldt NNN (P-relative, I-space safe for split I/D), copy sl da, jpl csav. Computes actual_NNN (true value, not clamped), spill detection for far-zone indirect B-relative, literal fence.

### eoftn()

- **File**: `arch/nd100/local2.c:288`
- **Returns**: `void`
- **Description**: Generate function exit code: struct return handling.

### zzzcode()

- **File**: `arch/nd100/local2.c:712`
- **Returns**: `void`
- **Description**: Dispatch table for template assembly special codes (40+ cases).

### COLORMAP()

- **File**: `arch/nd100/local2.c:2776`
- **Returns**: `int`
- **Description**: Register allocation feasibility check: can the interference graph be colored?

### myreader()

- **File**: `arch/nd100/local2.c:2611`
- **Returns**: `void`
- **Description**: ND-100 pre-processing of IR before register allocation. Computes spill state.

### rmove()

- **File**: `arch/nd100/local2.c:2744`
- **Returns**: `void`
- **Description**: Generate register-to-register move instructions.

### hopcode()

- **File**: `arch/nd100/local2.c:327`
- **Returns**: `void`
- **Description**: Emit branch instruction for comparison operator.

### twolcomp()

- **File**: `arch/nd100/local2.c:421`
- **Returns**: `static void`
- **Scope**: static
- **Description**: Generate code for 32-bit long comparisons AND char pointer comparisons (MSW-first word-by-word). Used by Zv zzzcode for charptr EQ/NE/LT/GT/LE/GE.

### classb_demote_excess()

- **File**: `arch/nd100/local2.c:2527`
- **Returns**: `static void`
- **Scope**: static
- **Description**: Whole-function pass to demote excess CLASSB TEMPs to CLASSA when possible.

### fun_leave()

- **Description**: Generate function return sequence with register restore.
- *(not found in parsed files)*



\newpage

# Operators, Node Types, and Shapes


## Operator Codes (node.h)

Every node in PCC's expression tree has an operator code (`n_op`).

| Code | Name | Description |
|------|------|-------------|
| 1 | FREE | freed node |
| 2 | NAME | symbol name |
| 4 | ICON | integer constant |
| 5 | FCON | float constant |
| 6 | REG | register |
| 7 | OREG | offset+register |
| 8 | TEMP | temporary |
| 9 | XARG | extended argument |
| 10 | PLUS | addition |
| 11 | MINUS | subtraction |
| 12 | DIV | division |
| 13 | MOD | modulo |
| 14 | MUL | multiplication |
| 15 | AND | bitwise AND |
| 16 | OR | bitwise OR |
| 17 | ER | bitwise XOR |
| 18 | LS | left shift |
| 19 | RS | right shift |
| 20 | COMPL | bitwise complement |
| 23 | UMUL | indirect load (dereference) |
| 24 | UMINUS | unary minus |
| 25 | EQ | equal |
| 26 | NE | not equal |
| 27 | LE | less or equal (signed) |
| 28 | LT | less than (signed) |
| 29 | GE | greater or equal (signed) |
| 30 | GT | greater than (signed) |
| 31 | ULE | less or equal (unsigned) |
| 32 | ULT | less than (unsigned) |
| 33 | UGE | greater or equal (unsigned) |
| 34 | UGT | greater than (unsigned) |
| 35 | CBRANCH | conditional branch |
| 36 | FLD | bit field |
| 37 | SCONV | type conversion |
| 38 | PCONV | pointer conversion |
| 39 | PMCONV | pointer multiply conv |
| 40 | PVCONV | pointer divide conv |
| 41 | CALL | function call |
| 42 | UCALL | function call (no args) |
| 43 | FORTCALL | Fortran call |
| 44 | UFORTCALL | Fortran call (no args) |
| 45 | STCALL | struct-returning call |
| 46 | USTCALL | struct-returning call (no args) |
| 47 | CCODES | condition codes |
| 48 | CM | comma (arg separator) |
| 49 | ASSIGN | assignment |
| 50 | STASG | struct assignment |
| 51 | STARG | struct argument |
| 52 | FORCE | force to register |
| 53 | XASM | inline assembly |
| 54 | GOTO | goto |
| 55 | RETURN | return |
| 56 | STCLR | struct clear |
| 57 | FUNARG | function argument push |
| 58 | ADDROF | address-of |

## Shapes (pass2.h)

Shapes describe where an operand currently lives or must be placed.

| Name | Value | Description |
|------|-------|-------------|
| SANY | 01 | Any shape |
| SAREG | 02 | CLASSA register (A, D, T, X) |
| SBREG | 04 | CLASSB pair (AD or TX) |
| SCREG | 010 | CLASSC triple (ADT) |
| SDREG | 020 | CLASSD register (unused on ND100) |
| SNAME | 0100 | Memory NAME node (global/static) |
| SCON | 0200 | Constant (ICON) |
| SFLD | 0400 | Bit field |
| SOREG | 01000 | Offset+register (B-relative) |
| SZERO | SPECIAL | Zero constant |
| SONE | SPECIAL|1 | Constant 1 |
| SMONE | SPECIAL|2 | Constant -1 |
| SCCON | SPECIAL|3 | Small constant (-256..255) |
| SSCON | SPECIAL|4 | Short constant (-32768..32767) |
| SSOREG | SPECIAL|5 | Non-indexed OREG |

## Types (pass2.h)

Type masks specify what C types a template operand can match.
Multiple types are OR'd together (e.g., `TINT|TUNSIGNED`).

| Name | Value | C Type |
|------|-------|--------|
| TCHAR | 01 | char |
| TSHORT | 02 | short |
| TINT | 04 | int |
| TLONG | 010 | long |
| TFLOAT | 020 | float |
| TDOUBLE | 040 | double |
| TPOINT | 0100 | pointer (word-sized) |
| TUCHAR | 0200 | unsigned char |
| TUSHORT | 0400 | unsigned short |
| TUNSIGNED | 01000 | unsigned int |
| TULONG | 02000 | unsigned long |
| TPTRTO | 04000 | pointer to (combined with base type) |
| TANY | 010000 | any type |
| TSTRUCT | 020000 | struct or union |
| TLDOUBLE | 0200000 | long double |

### Common Type Combinations (table.c)

| Macro | Expansion | Meaning |
|-------|-----------|--------|
| TWORD | TINT\|TUNSIGNED | Any word-sized integer |
| ANYSIGNED | TINT\|TLONG\|TSHORT\|TCHAR | Any signed type |
| ANYUSIGNED | TUNSIGNED\|TULONG\|TUSHORT\|TUCHAR | Any unsigned type |
| ANYFIXED | ANYSIGNED\|ANYUSIGNED | Any integer type |

## Result Cookies (pass2.h)

Cookies tell PCC where the result of an operation should end up.

| Name | Value | Description |
|------|-------|-------------|
| FOREFF | 01 | Compute for side effects only |
| INAREG | 02 | Result in CLASSA register |
| INBREG | 04 | Result in CLASSB pair |
| INCREG | 010 | Result in CLASSC triple |
| FORCC | 040 | Compute for condition codes |
| INTEMP | 010000 | Result in temporary (stack) |

## Rewrite Codes (pass2.h)

Rewrite codes tell PCC which operand holds the result after code emission.

| Name | Value | Description |
|------|-------|-------------|
| RNULL | 0 | Clobber result (no preservation) |
| RLEFT | 01 | Result in left operand register |
| RRIGHT | 02 | Result in right operand register |
| RESC1 | 04 | Result in escape register 1 |
| RESC2 | 010 | Result in escape register 2 |
| RESC3 | 020 | Result in escape register 3 |
| RDEST | 040 | Result at destination |
| RESCC | 04000 | Result sets condition codes |
| RNOP | 010000 | No-op (reuse input, may loop) |

## NODE Structure

The fundamental data structure in PCC (defined in `mip/node.h`):

| Field | Type | Description |
|-------|------|-------------|
| `n_op` | int | Operator code (see table above) |
| `n_type` | TWORD | Data type of this node |
| `n_qual` | TWORD | Type qualifiers |
| `n_reg` | int | Assigned register (pass 2) |
| `n_left` | NODE* | Left child |
| `n_right` | NODE* | Right child |
| `n_val` | CONSZ | Constant value (for ICON) |
| `n_rval` | int | Register number (for REG) |
| `n_name` | char* | Symbol name (for NAME/ICON) |


\newpage

# ND-100 Register Model


The ND-100 has 7 programmer-visible registers. PCC can allocate 4 of them
(A, D, T, X) for expression evaluation. B and L are reserved for the
stack frame. P is the program counter. The 4 allocatable registers form
overlapping pairs and triples that are critical for register allocation.


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_5.png}
\caption{ND-100 Register Model}
\end{figure}


**Color key:** Blue = CLASSA (allocatable singles), Purple = CLASSB (allocatable pairs), Orange = CLASSC (allocatable triple), Teal = non-allocatable (frame/PC).

## Register Details

| Register | Number | Class | Size | Usage |
|----------|--------|-------|------|-------|
| A | 0 | CLASSA | 16-bit | Accumulator, MSW of AD pair |
| D | 1 | CLASSA | 16-bit | LSW of AD pair |
| T | 2 | CLASSA | 16-bit | MSW of TX pair, part of ADT triple |
| X | 3 | CLASSA | 16-bit | Index, LSW of TX pair |
| L | 4 | - | 16-bit | Return address / link (not allocatable) |
| B | 5 | - | 16-bit | Frame pointer (not allocatable) |
| P | 6 | - | 16-bit | Program counter (not allocatable) |
| AD | 7 | CLASSB | 32-bit | Long words (A=MSW, D=LSW) |
| ADT | 8 | CLASSC | 48-bit | Float/double (T,A,D) |
| TX | 9 | CLASSB | 32-bit | Char pointer (T=word addr, X=byte offset) |

## B as Frame Pointer AND Stack Pointer (PDP-11 R5/R6 Mapping)

The PDP-11, which BSD was originally written for, has two separate registers
for stack management:

- **R5** = frame pointer (BP) -- points to the current stack frame
- **R6** = stack pointer (SP) -- points to the top of the stack

The ND-100 has **no separate hardware stack pointer register**. The B register
serves as the **frame pointer**, and there is no equivalent of the PDP-11's R6.
The entire "stack" is managed through B and the csav/cret frame chain:

- **csav** computes `new_B = old_B - (frame_size + 2)`, which effectively
  "grows the stack" downward and sets B to point at the new frame.
- **cret** restores the saved old_B from the frame, which "pops" the frame.
- All local variables and arguments are accessed via B-relative addressing
  (e.g., `,b -1` for locals, `,b 2` for arguments).

Because B serves **both** the frame pointer and stack pointer roles, the BSD
kernel's PDP-11 register constants must map as follows:

| PDP-11 | Role | ND-100 Mapping |
|--------|------|----------------|
| R5 | Frame pointer | B (REG_B) |
| R6 | Stack pointer | B (REG_B) |

**Both R5 and R6 map to B.** This is correct because there is no separate SP
on the ND-100 -- B is the only register that tracks stack position.

This mapping matters in BSD kernel code such as `exec()`, which sets
`u.u_ar0[R6] = ap` to point the user stack pointer at the argc/argv layout it
built. On the ND-100, this sets B to that address, which is exactly what crt0
expects -- it reads argc and argv from B-relative offsets.

The ND-100 does have a hardware stack mechanism (the L register used by
`bsav`/`bret` instructions, and the ENTR/LEAVE frame model), but PCC and the
BSD port do not use them. The csav/cret software frame chain is used instead
because it has only 2 words of overhead per frame versus 128 words for the
hardware ENTR model. See [Stack Frames](../nd100-stack-frames.md) for full
details on the csav/cret frame layout.

## Register Overlap

Allocating a pair/triple **consumes** its component registers:

- Allocating **AD** locks out A, D, and ADT
- Allocating **TX** locks out T, X, and ADT
- Allocating **ADT** locks out A, D, T, AD, and TX
- **2 CLASSB pairs = all 4 CLASSA registers consumed** -> zero free

This is why char pointer expressions can cause COLORMAP failures.

## Return Registers

| C Type | Return Register |
|--------|----------------|
| int, unsigned, pointer | A (RegA) |
| long, unsigned long | AD (RegAD) |
| float, double | ADT (RegADT) |
| char* | TX (RegTX) |


\newpage

# OREG Formation Pipeline


OREG (Offset + REGister) nodes represent memory accesses like `variable ,b -5`
(B-relative addressing). This section explains how PCC creates them.


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_6.png}
\caption{OREG Formation Pipeline}
\end{figure}


## Offset Limits

ND-100 B-relative addressing uses an 8-bit signed displacement: **[-128, 127]**.

- **Near zone**: offsets within the limit -> direct B-relative OREG
- **Far zone**: offsets outside the limit -> spill mechanism redirects to static area

See [Spill Mechanism](#spill-mechanism) for how far-zone accesses are handled.


\newpage

# Char Pointer System


The ND-100 is a **word-addressed** machine. Bytes don't have native addresses.
Char pointers require special 2-word representation and runtime helpers.

## char* Representation


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_7.png}
\caption{Char Pointer Data Flow}
\end{figure}


## Byte Access Instructions

| Instruction | Operation | Description |
|-------------|-----------|-------------|
| `lbyt` | `A = mem[T][X]` | Load byte selected by T (word addr) and X (byte index) |
| `sbyt` | `mem[T][X] = A` | Store byte from A to location selected by T,X |

## Runtime Helpers

| Function | Operation | Description |
|----------|-----------|-------------|
| `cptr_add` | `TX += n` | Add integer to char pointer |
| `cptr_sub` | `TX -= n` | Subtract integer from char pointer |

## Register Pressure Problem

Each char pointer needs a CLASSB pair (TX or AD). With only 2 CLASSB pairs
available, expressions with multiple char pointers can exhaust registers.

**COLORMAP** checks if the register interference graph can be colored. When it
cannot (too many live CLASSB values), compilation fails.

## classb_reduce() Levels

The `classb_reduce()` function in `arch/nd100/local.c` extracts sub-expressions
to TEMPs to reduce register pressure:

- **Level 1** (line 1051): (see source)
- **Level 2** (line 1057): (see source)
- **Level 1** (line 1468): (see source)
- **Level 2** (line 1475): (see source)
- **Level 3** (line 1503): (see source)
- **Level 1** (line 1518): (see source)
- **Level 2** (line 1581): (see source)
- **Level 3** (line 1637): (see source)


\newpage

# Large Frame Support (Far-Zone Indirect Access)


When a function's stack frame exceeds the ND-100 8-bit displacement limit
(127 words), variables in the **far zone** are accessed via indirect B-relative
addressing (`op i ,b -3`). The frame stays entirely on the stack (re-entrant).

## csav Calling Convention

Every C function uses the csav/cret prologue/epilogue pair.
The caller prepares arguments, then the callee executes a 4-instruction
prologue that calls csav to set up the frame.


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_8.png}
\caption{cc2 Peephole Optimizer Pipeline}
\end{figure}



\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_9.png}
\caption{Register Emulation Strategy}
\end{figure}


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


\newpage

# cc2 Peephole Optimizer


The peephole optimizer (`cc2/cc2.nd100.c`) is a stdin/stdout filter that
runs between ccom and the assembler. It reads raw assembly, applies
pattern-based optimizations per-function, and outputs improved assembly.


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_10.png}
\caption{Diagram 10}
\end{figure}


## Optimization Passes

### readftn() (line 165)

Read assembly lines between #BEGFTN/#ENDFTN into linked list

### optfence() (line 617)

Remove redundant literal fence jumps where no .word literals pending

### optinsfence() (line 674)

Insert literal fence jumps every ~20 literal references to prevent out-of-range

### optload() (line 815)

Store-load forwarding: remove redundant load after store to same B-relative offset

### optdead() (line 910)

Dead store elimination: remove store if followed by another store to same location with no read

### movecon() (line 328)

Move literal constants from inline .word to end-of-function literal pool

## Important Exclusions

- `std`/`ldd` (double-word instructions) are excluded from store-load forwarding
  because they touch TWO consecutive offsets
- `stf`/`ldf` (triple-word float instructions) are similarly excluded
- Flow control instructions (`jmp`, `jpl`, `skp`, `bskp`) break optimization
  windows


\newpage

# Register Emulation Strategy


The ND-100 has a non-orthogonal register file: arithmetic is tied to the A
accumulator, byte operations require the TX pair, and long operations need the
AD pair.  PCC's code generator expects general-purpose registers where any
operation can use any register.  This chapter documents the three-layer strategy
that bridges this gap.

## The Three-Layer Strategy


\begin{figure}[H]
\centering
\includegraphics[max width=\textwidth,max height=0.85\textheight,keepaspectratio]{toolchain/nd100-pcc/docs/pcc-nd100-backend/_diagrams/diagram_11.png}
\caption{Diagram 11}
\end{figure}


**Layer 1 -- Pretend registers are general-purpose.**  The backend declares
all four single-word registers (A, D, T, X) as equivalent CLASSA temporaries.
PCC's allocator assigns registers freely without knowing that, for example,
only A can be used for arithmetic.

**Layer 2 -- Emit COPY instructions.**  When a value ends up in the wrong
register, the backend emits ND-100 `copy` instructions to swap it into place.
This happens both in templates (34 of 213 contain `copy`) and in `rmove()`
(local2.c:2744), which PCC calls whenever the allocator needs a register-to-register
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
to another, it calls `rmove()` (local2.c:2744).  This function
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

Of the 213 code generation templates, **34** contain explicit `copy`
instructions in their assembly strings.  These fall into several categories:

| Category | Count | Why COPY Is Needed |
|----------|-------|-------------------------------|
| ASSIGN (reg-to-reg) | 3 | Value in wrong register for store |
| SCONV (type convert) | 3 | Size change requires different register class |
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

**19 templates** use these accumulator instructions.  When the result
is needed in a register other than A (or the remainder from D), a `copy`
instruction transfers it.

## COLORMAP -- Register Allocation Feasibility

`COLORMAP()` (local2.c:2776) tells PCC's graph-coloring register allocator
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

The cc2 peephole optimizer ([13-peephole.md](#cc2-peephole-optimizer)) removes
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
| Total templates | 213 |
| Templates with COPY | 34 (15%) |
| Templates with accumulator ops | 19 |
| cc2 optimization passes | 6 |
| CLASSA registers | 4 (A, D, T, X) |
| CLASSB pairs | 2 (AD, TX) |
| CLASSC triples | 1 (ADT) |


\newpage

# PCC Glossary


| Term | Definition |
|------|------------|
| **CLASSB** | Register class for 32-bit pairs (AD, TX). Used for long and char*. |
| **CLASSA** | Register class for 16-bit singles (A, D, T, X). |
| **CLASSC** | Register class for 48-bit triples (ADT). Used for float/double. |
| **COLORMAP** | Function that checks if register allocation is feasible for a given set of live values. |
| **Cookie** | Bitmask specifying where a result should be computed (FOREFF, INAREG, etc.). |
| **clocal()** | Pass 1 machine-dependent tree transformation hook. |
| **expand()** | Function that interprets template assembly strings and emits actual assembly. |
| **FOREFF** | Cookie meaning compute for side effects only (discard result). |
| **geninsn()** | Recursive function that matches IR trees to templates and generates instructions. |
| **IR** | Intermediate Representation - the tree nodes passed from pass 1 to pass 2. |
| **Literal fence** | A jump instruction that forces the assembler to dump pending .word literal pool entries. |
| **NEEDS** | Template constraint specifying register requirements for an instruction. |
| **OREG** | Offset+Register addressing mode. On ND-100, typically B-relative (`,b offset`). |
| **Rewrite** | Code telling PCC which operand register holds the result after template expansion. |
| **Shape** | Classification of where an operand currently lives (SAREG, SOREG, SNAME, etc.). |
| **SNAME** | Shape for global/static variables accessed by name. |
| **SOREG** | Shape for variables accessed via register+offset (stack variables). |
| **Spill** | Mechanism for handling stack frames larger than 127 words via static overflow area. |
| **Template** | An entry in table.c that maps an IR pattern to ND-100 assembly. |
| **rmove()** | Function that emits COPY instructions when the allocator moves a value between registers. |
| **Register emulation** | Strategy of treating non-orthogonal registers as general-purpose, then cleaning up with a peephole optimizer. |
| **Zzzcode** | Custom code generation routine called from template assembly strings via `ZX` notation. |


\newpage

