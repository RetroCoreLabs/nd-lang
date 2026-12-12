# Template Table Reference (table.c)

---
[< Template Matching](03-matching.md) | [Index](index.md) | [Template Format >](05-template-format.md)
---

This section documents all 215 entries in `arch/nd100/table.c`.
Each template tells PCC how to generate ND-100 assembly for a specific
combination of operator, operand shapes, and types.

See [Template Format](05-template-format.md) for how to read assembly strings.
See [Zzzcode Reference](06-zzzcodes.md) for what each `ZX` code does.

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
- **Zzzcodes used**: [ZD](06-zzzcodes.md#zD), [Zd](06-zzzcodes.md#zd)

### SCONV -- long to int (take LSW from AD pair)

- **Line**: 142
- **C example**: `int x = (int)l;`
- **Cookie**: INAREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NSL(A), NLEFT(RegAD),
 		    NRES(RegD))`
  - Allocate 1 CLASSA register; No separate left for CLASSA (reuse existing); Left operand must be in RegAD; Result must go in RegD
- **Rewrite**: RESC1

### SCONV -- long to int (take LSW from TX pair)

- **Line**: 153
- **C example**: `int x = (int)l;  (when long is in TX, e.g. after RORA)`
- **Cookie**: INAREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NSL(A), NLEFT(RegTX),
 		    NRES(RegX))`
  - Allocate 1 CLASSA register; No separate left for CLASSA (reuse existing); Left operand must be in RegTX; Result must go in RegX
- **Rewrite**: RESC1

### SCONV -- signed int to long (sign-extend via rclr/bskp/rdcr)

- **Line**: 163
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

- **Line**: 181
- **C example**: `unsigned char c = (unsigned char)i;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SAREG TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A,1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	ldZA [.word 0377]
  	rand sZA dZD
  
  ```
- **Annotated**:
  ```
	ld[ZA: Emit a/t/x depending on assigned reg] [.word 0377]
	rand s[ZA: Emit a/t/x depending on assigned reg] d[ZD: Argument naming printout]
  ```
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA), [ZD](06-zzzcodes.md#zD)

### SCONV -- unsigned int to long (zero-extend, just clear MSW)

- **Line**: 191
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

- **Line**: 202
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

- **Line**: 212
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf), [ZA](06-zzzcodes.md#zA)

### SCONV -- long in memory to char (load LSW, mask to byte)

- **Line**: 221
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
  	ldZa [.word 0377]
  	rand sZa dZA
  
  ```
- **Annotated**:
  ```
[Zf: fix left OREG base: copy A/T to X]	ld[ZA: Emit a/t/x depending on assigned reg] [upper left]
	ld[Za: Emit a/t/x depending on assigned reg 2] [.word 0377]
	rand s[Za: Emit a/t/x depending on assigned reg 2] d[ZA: Emit a/t/x depending on assigned reg]
  ```
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf), [ZA](06-zzzcodes.md#zA), [Za](06-zzzcodes.md#za)

### SCONV -- int to double (NLZ fixed-to-float instruction)

- **Line**: 235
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

- **Line**: 245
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
- **Zzzcodes used**: [Zm](06-zzzcodes.md#zm)

### SCONV -- double to int (Zx: piecewise float-to-fixed, bug #130)

- **Line**: 254
- **C example**: `int i = (int)d;`
- **Cookie**: INAREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NLEFT(RegADT), NRES(RegA))`
  - Allocate 1 CLASSA register; Left operand must be in RegADT; Result must go in RegA
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zx
  ```
- **Annotated**:
  ```
[Zx: double in TAD -> 16-bit int in A]  ```
- **Zzzcodes used**: [Zx](06-zzzcodes.md#zx)

### SCONV -- double to long (ZX: full 32-bit float-to-fixed, bug #130)

- **Line**: 263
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
  ZX
  ```
- **Annotated**:
  ```
	ldf [left addr]
[ZX: double in TAD -> 32-bit long in AD]  ```
- **Zzzcodes used**: [ZX](06-zzzcodes.md#zX)

### SCONV -- convert double register to long (ZX, full 32-bit)

- **Line**: 273
- **C example**: `long l = (long)dbl;`
- **Cookie**: INBREG
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NLEFT(RegADT), NRES(RegAD))`
  - Allocate 1 CLASSB register; Left operand must be in RegADT; Result must go in RegAD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  ZX
  ```
- **Annotated**:
  ```
[ZX: double in TAD -> 32-bit long in AD]  ```
- **Zzzcodes used**: [ZX](06-zzzcodes.md#zX)

### SCONV -- double in memory to double register (LDF load)

- **Line**: 282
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

- **Line**: 298
- **C example**: `struct foo *p = (struct foo *)q;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RLEFT

### PCONV -- char pointer to char pointer (no-op, both CLASSB)

- **Line**: 307
- **C example**: `char *p = (char *)q;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### PCONV -- char pointer to word pointer (extract word address from TX)

- **Line**: 316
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
- **Zzzcodes used**: [ZI](06-zzzcodes.md#zI)

### PCONV -- word pointer to char pointer (T=word_addr, X=0)

- **Line**: 325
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

- **Line**: 339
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### NE -- FP != (subtract and test non-zero via Zw)

- **Line**: 348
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### LT -- FP < (subtract and test sign via Zw)

- **Line**: 357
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### LE -- FP <= (subtract and test sign/zero via Zw)

- **Line**: 366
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### GT -- FP > (subtract and test sign via Zw)

- **Line**: 375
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### GE -- FP >= (subtract and test sign/zero via Zw)

- **Line**: 384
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
- **Zzzcodes used**: [Zw](06-zzzcodes.md#zw)

### EQ -- char pointer equality (word-by-word comparison via Zv)

- **Line**: 396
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
- **Zzzcodes used**: [Zv](06-zzzcodes.md#zv)

### NE -- char pointer inequality (word-by-word comparison via Zv)

- **Line**: 405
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
- **Zzzcodes used**: [Zv](06-zzzcodes.md#zv)

### EQ -- char pointer == NULL (test word address only)

- **Line**: 414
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
- **Zzzcodes used**: [ZF](06-zzzcodes.md#zF)

### NE -- char pointer != NULL (test word address only)

- **Line**: 423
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### EQ -- int/pointer == 0 test

- **Line**: 432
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
- **Zzzcodes used**: [ZF](06-zzzcodes.md#zF)

### EQ -- int/pointer equality (register vs register)

- **Line**: 441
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### EQ -- long == 0 (OR both halves, test result)

- **Line**: 450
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
- **Zzzcodes used**: [ZD](06-zzzcodes.md#zD), [Zd](06-zzzcodes.md#zd), [Zq](06-zzzcodes.md#zq)

### NE -- int/pointer inequality (register vs register)

- **Line**: 462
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### NE -- int/pointer != 0 test

- **Line**: 471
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### NE -- long != 0 (test both halves separately)

- **Line**: 480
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### GE -- signed int >= (skip if a < b)

- **Line**: 491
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### GE -- long >= 0 (test sign bit of MSW)

- **Line**: 500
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### LT -- long signed < (MSW-first comparison via twolcomp)

- **Line**: 517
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### LE -- long signed <= (MSW-first comparison via twolcomp)

- **Line**: 526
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### GT -- long signed > (MSW-first comparison via twolcomp)

- **Line**: 535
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### GE -- long signed >= (MSW-first comparison via twolcomp)

- **Line**: 544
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### ULT -- unsigned long < (MSW-first comparison via twolcomp)

- **Line**: 553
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### ULE -- unsigned long <= (MSW-first comparison via twolcomp)

- **Line**: 562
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### UGT -- unsigned long > (MSW-first comparison via twolcomp)

- **Line**: 571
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### UGE -- unsigned long >= (MSW-first comparison via twolcomp)

- **Line**: 580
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### EQ -- long == long (MSW-first comparison via twolcomp)

- **Line**: 589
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### NE -- long != long (MSW-first comparison via twolcomp)

- **Line**: 598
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
- **Zzzcodes used**: [ZJ](06-zzzcodes.md#zJ)

### LE -- signed int <= (skip if b < a)

- **Line**: 607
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### LT -- signed int < (skip if a >= b)

- **Line**: 616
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### GT -- signed int > (skip if b >= a)

- **Line**: 625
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ULE -- unsigned int <= (skip if b < a, unsigned)

- **Line**: 634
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ULT -- unsigned int < (skip if a >= b, unsigned)

- **Line**: 643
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### UGT -- unsigned int > (skip if b >= a, unsigned)

- **Line**: 652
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### OPLOG -- char pointer comparison, right operand in memory (EQ/NE/LT/LE/GT/GE)

- **Line**: 668
- **C example**: `if (cp1 == global_cp)`
- **Cookie**: FOREFF
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SNAME|SOREG TPTRTO|TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NLEFT(RegTX), NREG(A, 1))`
  - Left operand must be in RegTX; Allocate 1 CLASSA register
- **Rewrite**: RNOP
- **Assembly**:
  ```
  Zu
  ```
- **Annotated**:
  ```
[Zu: char ptr comparison, right operand in memory]  ```
- **Zzzcodes used**: [Zu](06-zzzcodes.md#zu)

### OPLOG -- char pointer comparison, both operands in registers

- **Line**: 681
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
- **Zzzcodes used**: [Zv](06-zzzcodes.md#zv)

### UGE -- unsigned int comparison (>=)

- **Line**: 690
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ULT -- pointer < pointer (unsigned)

- **Line**: 705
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ULE -- pointer <= pointer (unsigned)

- **Line**: 714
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### UGT -- pointer > pointer (unsigned)

- **Line**: 723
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### UGE -- pointer >= pointer (unsigned)

- **Line**: 732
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ASSIGN -- global char* = global char* (2-word copy via A scratch)

- **Line**: 744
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ASSIGN -- store char pointer register to memory (via ZK zzzcode)

- **Line**: 754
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
- **Zzzcodes used**: [ZK](06-zzzcodes.md#zK)

### ASSIGN -- store NULL to char pointer memory (2-word zero)

- **Line**: 763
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

- **Line**: 773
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

- **Line**: 783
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
- **Zzzcodes used**: [Ze](06-zzzcodes.md#ze)

### ASSIGN -- char pointer reg-to-reg copy (AD<->TX move if needed)

- **Line**: 793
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
- **Zzzcodes used**: [ZY](06-zzzcodes.md#zY)

### ASSIGN -- store char register to stack variable (B-relative)

- **Line**: 802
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
- **Zzzcodes used**: [Ze](06-zzzcodes.md#ze)

### ASSIGN -- store zero to global char (byte-packed via Zc zzzcode)

- **Line**: 813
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
- **Zzzcodes used**: [Zc](06-zzzcodes.md#zc)

### ASSIGN -- store char register to global NAME (byte-packed via Zc)

- **Line**: 823
- **C example**: `char g = expr;`
- **Cookie**: FOREFF|INAREG
- **Left**: SNAME TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR|TWORD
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
- **Zzzcodes used**: [Zc](06-zzzcodes.md#zc)

### ASSIGN -- store char via byte pointer (SBYT instruction)

- **Line**: 834
- **C example**: `*cp = val;`
- **Cookie**: FOREFF|INAREG
- **Left**: SNAME|SOREG TCHAR|TUCHAR
- **Right**: SAREG TCHAR|TUCHAR|TWORD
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
- **Zzzcodes used**: [ZS](06-zzzcodes.md#zS)

### ASSIGN -- store int register to stack variable (OREG only)

- **Line**: 843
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
- **Zzzcodes used**: [Ze](06-zzzcodes.md#ze)

### ASSIGN -- int register-to-register copy

- **Line**: 852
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

- **Line**: 861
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

- **Line**: 871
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
- **Zzzcodes used**: [ZK](06-zzzcodes.md#zK)

### ASSIGN -- long register-to-register copy (both words)

- **Line**: 880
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

- **Line**: 889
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

- **Line**: 898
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### ASSIGN -- float register-to-register (no-op, only one CREG)

- **Line**: 906
- **Cookie**: INCREG|FOREFF
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RDEST

### OPLTYPE -- load char pointer constant into TX pair

- **Line**: 918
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
- **Zzzcodes used**: [ZM](06-zzzcodes.md#zM)

### OPLTYPE -- load small constant (0-255 or negative) into register

- **Line**: 927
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
- **Zzzcodes used**: [Zl](06-zzzcodes.md#zl)

### OPLTYPE -- load word constant into register (via indirect .word)

- **Line**: 936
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
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA)

### OPLTYPE -- load long constant into A register (32-bit, take LSW)

- **Line**: 945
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
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA)

### OPLTYPE -- copy A-class register to another A-class register

- **Line**: 956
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

- **Line**: 965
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

- **Line**: 979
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
- **Zzzcodes used**: [ZT](06-zzzcodes.md#zT)

### OPLTYPE -- load stack variable into register (B-relative OREG)

- **Line**: 988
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf), [ZA](06-zzzcodes.md#zA)

### OPLTYPE -- load global/static variable into register

- **Line**: 997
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
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA)

### OPLTYPE -- load char pointer from stack into TX pair

- **Line**: 1006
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
- **Zzzcodes used**: [ZH](06-zzzcodes.md#zH)

### OPLTYPE -- load long from stack into register pair (AD via ldd, TX via ldt+ldx)

- **Line**: 1015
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
- **Zzzcodes used**: [ZH](06-zzzcodes.md#zH)

### OPLTYPE -- char pointer register to char pointer register (no-op)

- **Line**: 1023
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### OPLTYPE -- long register pair to register pair copy

- **Line**: 1032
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

- **Line**: 1041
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
- **Zzzcodes used**: [Zy](06-zzzcodes.md#zy), [Zq](06-zzzcodes.md#zq)

### OPLTYPE -- load long global/static into register pair

- **Line**: 1050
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
- **Zzzcodes used**: [ZH](06-zzzcodes.md#zH)

### OPLTYPE -- load global char pointer into TX pair

- **Line**: 1059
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
- **Zzzcodes used**: [ZH](06-zzzcodes.md#zH)

### OPLTYPE -- load float/double from stack into ADT triple

- **Line**: 1070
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

- **Line**: 1079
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### OPLTYPE -- float/double register to register (no-op, only one CREG)

- **Line**: 1088
- **C example**: `d = d;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RLEFT

### OPLTYPE -- load float/double constant into ADT triple

- **Line**: 1097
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### PLUS -- char pointer + 1 (normalize via cptr_add helper)

- **Line**: 1111
- **C example**: `cp++;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX), NEVER(RegA), NEVER(RegD))`
  - Left operand must be in RegTX; Never allocate RegA for this instruction; Never allocate RegD for this instruction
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

- **Line**: 1122
- **C example**: `cp += n;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX), NRIGHT(RegA), NEVER(RegD))`
  - Left operand must be in RegTX; Right operand must be in RegA; Never allocate RegD for this instruction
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

- **Line**: 1131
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
- **Zzzcodes used**: [ZD](06-zzzcodes.md#zD)

### PLUS -- pointer + large constant (indirect add, address for OREG)

- **Line**: 1149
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### PLUS -- int + large constant (indirect add)

- **Line**: 1158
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### PLUS -- char pointer in memory + 1 (load, add, store back)

- **Line**: 1168
- **C example**: `stack_charptr++;`
- **Cookie**: FOREFF
- **Left**: SOREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TANY
- **NEEDS**: `NEEDS(NEVER(RegA), NEVER(RegD))`
  - Never allocate RegA for this instruction; Never allocate RegD for this instruction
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf)

### PLUS -- pointer in memory + 1 (increment via MIN instruction)

- **Line**: 1182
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf)

### MINUS -- char pointer difference (byte count via Zr zzzcode)

- **Line**: 1191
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
- **Zzzcodes used**: [Zr](06-zzzcodes.md#zr)

### MINUS -- pointer/int - small constant (inline subtract -128..127)

- **Line**: 1200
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
- **Zzzcodes used**: [ZD](06-zzzcodes.md#zD)

### MINUS -- pointer/int - large constant (indirect subtract)

- **Line**: 1209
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### MINUS -- char pointer - 1 (normalize via cptr_sub helper)

- **Line**: 1219
- **C example**: `cp--;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SONE TWORD
- **NEEDS**: `NEEDS(NLEFT(RegTX), NEVER(RegA), NEVER(RegD))`
  - Left operand must be in RegTX; Never allocate RegA for this instruction; Never allocate RegD for this instruction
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

- **Line**: 1230
- **C example**: `cp -= n;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NRIGHT(RegA), NLEFT(RegTX), NEVER(RegD))`
  - Right operand must be in RegA; Left operand must be in RegTX; Never allocate RegD for this instruction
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

- **Line**: 1239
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

- **Line**: 1248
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

- **Line**: 1258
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
- **Zzzcodes used**: [ZD](06-zzzcodes.md#zD), [ZA](06-zzzcodes.md#zA)

### UMINUS -- long negate (two's complement, carry propagation)

- **Line**: 1267
- **C example**: `l = -l;`
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT
- **Assembly**:
  ```
  	radd cm1 cld ad1 sUL dUL
  	radd cm1 cld adc sAL dAL
  
  ```
- **Annotated**:
  ```
	radd cm1 cld ad1 s[upper left] d[upper left]
	radd cm1 cld adc s[left addr] d[left addr]
  ```

### PLUS -- long addition (add LSW with carry to MSW)

- **Line**: 1277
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

- **Line**: 1287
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

- **Line**: 1297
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

- **Line**: 1307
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

- **Line**: 1317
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

- **Line**: 1332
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

- **Line**: 1341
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### MINUS -- FP subtract from stack (FSB instruction)

- **Line**: 1350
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

- **Line**: 1359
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### MUL -- FP multiply from stack (FMU instruction)

- **Line**: 1368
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

- **Line**: 1377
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### DIV -- FP divide from stack (FDV instruction)

- **Line**: 1386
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

- **Line**: 1395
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
- **Zzzcodes used**: [Zq](06-zzzcodes.md#zq)

### UMINUS -- FP negate (flip sign bit of T register)

- **Line**: 1404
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

- **Line**: 1413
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

- **Line**: 1425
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf)

### MUL -- int multiply reg * reg (RMPY, result low 16 bits in A)

- **Line**: 1439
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

- **Line**: 1448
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

- **Line**: 1461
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

- **Line**: 1472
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

- **Line**: 1486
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

- **Line**: 1503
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

- **Line**: 1512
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

- **Line**: 1524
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
- **Zzzcodes used**: [ZR](06-zzzcodes.md#zR)

### UMUL -- signed char dereference via LBYT + sign extension

- **Line**: 1534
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
  	ldZa [.word 0377]
  	bskp zro 070 A1
  	  radd cm1 sZa dZA
  
  ```
- **Annotated**:
  ```
[ZR: LBYT with byte pointer offset adjustment]
	ld[Za: Emit a/t/x depending on assigned reg 2] [.word 0377]
	bskp zro 070 [esc1 addr]
	  radd cm1 s[Za: Emit a/t/x depending on assigned reg 2] d[ZA: Emit a/t/x depending on assigned reg]
  ```
- **Zzzcodes used**: [ZR](06-zzzcodes.md#zR), [Za](06-zzzcodes.md#za), [ZA](06-zzzcodes.md#zA)

### UMUL -- word pointer dereference (load from OREG)

- **Line**: 1547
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
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA)

### UMUL -- char pointer dereference to TX pair (load 2-word charptr)

- **Line**: 1556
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

- **Line**: 1571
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

- **Line**: 1580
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
- **Zzzcodes used**: [Zh](06-zzzcodes.md#zh)

### MUL -- long multiply via __lmul helper (AD = AD * TX)

- **Line**: 1589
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

- **Line**: 1602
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

- **Line**: 1611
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

- **Line**: 1620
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

- **Line**: 1630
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

- **Line**: 1640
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

- **Line**: 1649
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

- **Line**: 1658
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

- **Line**: 1668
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

- **Line**: 1678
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

- **Line**: 1687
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

- **Line**: 1696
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

- **Line**: 1705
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

- **Line**: 1714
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

- **Line**: 1724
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

- **Line**: 1734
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

- **Line**: 1744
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

- **Line**: 1754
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

- **Line**: 1763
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

- **Line**: 1772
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

- **Line**: 1781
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

- **Line**: 1790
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

- **Line**: 1800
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

- **Line**: 1810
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

- **Line**: 1819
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

- **Line**: 1829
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

- **Line**: 1838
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

- **Line**: 1848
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

- **Line**: 1857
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
- **Zzzcodes used**: [ZO](06-zzzcodes.md#zO)

### FUNARG -- push char pointer argument (2 words via ZC)

- **Line**: 1866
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
- **Zzzcodes used**: [ZC](06-zzzcodes.md#zC)

### FUNARG -- push long argument (2 words via ZC)

- **Line**: 1875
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
- **Zzzcodes used**: [ZC](06-zzzcodes.md#zC)

### FUNARG -- push float/double argument (3 words via STF)

- **Line**: 1884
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
- **Zzzcodes used**: [Zp](06-zzzcodes.md#zp)

### FUNARG -- push int/pointer argument (1 word via ZB)

- **Line**: 1893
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
- **Zzzcodes used**: [ZB](06-zzzcodes.md#zB)

### FUNARG -- push char argument (1 word via ZB, separate from charptr)

- **Line**: 1902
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
- **Zzzcodes used**: [ZB](06-zzzcodes.md#zB)

### LS -- long left shift by constant (SAD double-word shift)

- **Line**: 1911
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
- **Zzzcodes used**: [ZG](06-zzzcodes.md#zG)

### LS -- long left shift by variable (via __llsh helper)

- **Line**: 1920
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

- **Line**: 1929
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
- **Zzzcodes used**: [Zj](06-zzzcodes.md#zj)

### RS -- long signed right shift by constant (arithmetic, sign-preserving)

- **Line**: 1938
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
- **Zzzcodes used**: [Zg](06-zzzcodes.md#zg)

### RS -- unsigned long right shift by constant (logical, zero fill)

- **Line**: 1947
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
- **Zzzcodes used**: [Zg](06-zzzcodes.md#zg)

### RS -- long signed right shift by variable (via __lrsh helper)

- **Line**: 1956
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

- **Line**: 1965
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
- **Zzzcodes used**: [Zj](06-zzzcodes.md#zj)

### RS -- unsigned long right shift by variable (via __lursh helper)

- **Line**: 1974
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

- **Line**: 1983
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
- **Zzzcodes used**: [Zj](06-zzzcodes.md#zj)

### LS -- int left shift by constant (SH instruction)

- **Line**: 1992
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
- **Zzzcodes used**: [ZG](06-zzzcodes.md#zG)

### LS -- int left shift by constant (SH instruction)

- **Line**: 2001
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
- **Zzzcodes used**: [ZG](06-zzzcodes.md#zG)

### LS -- int left shift by variable (via __lsh helper)

- **Line**: 2010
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

- **Line**: 2019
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
- **Zzzcodes used**: [Zg](06-zzzcodes.md#zg)

### RS -- unsigned int right shift by constant (logical, zero fill)

- **Line**: 2028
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
- **Zzzcodes used**: [Zg](06-zzzcodes.md#zg)

### RS -- signed int right shift by variable (via __rsh helper)

- **Line**: 2037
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

- **Line**: 2046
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

- **Line**: 2055
- **Type**: Default/fallback entry (DF( UMUL ))

### ASSIGN (default)

- **Line**: 2057
- **Type**: Default/fallback entry (DF(ASSIGN))

### STASG -- struct copy: global = global (word-by-word via Zn)

- **Line**: 2062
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
- **Zzzcodes used**: [Zn](06-zzzcodes.md#zn)

### STASG -- struct copy: global = local (NAME dest, addr in A via ZU)

- **Line**: 2071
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
- **Zzzcodes used**: [ZU](06-zzzcodes.md#zU)

### STASG -- struct copy: local = global (OREG dest, NAME src via Zk)

- **Line**: 2080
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
- **Zzzcodes used**: [Zk](06-zzzcodes.md#zk)

### STASG -- struct assign: stack dest, source addr in A (via ZP)

- **Line**: 2089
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
- **Zzzcodes used**: [ZP](06-zzzcodes.md#zP)

### STASG -- struct copy: stack-to-stack (local struct assign via ZV)

- **Line**: 2098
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
- **Zzzcodes used**: [ZV](06-zzzcodes.md#zV)

### STASG -- struct copy via pointer dereference (both sides B-relative via ZW)

- **Line**: 2107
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
- **Zzzcodes used**: [ZW](06-zzzcodes.md#zW)

### STASG (default)

- **Line**: 2113
- **Type**: Default/fallback entry (DF(STASG))

### FLD (default)

- **Line**: 2115
- **Type**: Default/fallback entry (DF(FLD))

### OPLEAF (default)

- **Line**: 2117
- **Type**: Default/fallback entry (DF(NAME))

### OPUNARY (default)

- **Line**: 2119
- **Type**: Default/fallback entry (DF(UMINUS))

### OPANY (default)

- **Line**: 2121
- **Type**: Default/fallback entry (DF(BITYPE))

### FREE (freed node) FREE -> FREE

- **Line**: 2123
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


---
[< Template Matching](03-matching.md) | [Index](index.md) | [Template Format >](05-template-format.md)
