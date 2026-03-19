# Template Table Reference (table.c)

---
[< Template Matching](03-matching.md) | [Index](index.md) | [Template Format >](05-template-format.md)
---

This section documents all 208 entries in `arch/nd100/table.c`.
Each template tells PCC how to generate ND-100 assembly for a specific
combination of operator, operand shapes, and types.

See [Template Format](05-template-format.md) for how to read assembly strings.
See [Zzzcode Reference](06-zzzcodes.md) for what each `ZX` code does.

### #1: SCONV -- char to int (no-op, char already in full register)

- **Line**: 53
- **C example**: `int x = (int)c;`
- **Cookie**: INAREG
- **Left**: SAREG TCHAR|TUCHAR
- **Right**: SAREG TINT|TUNSIGNED
- **Rewrite**: RLEFT

### #2: SCONV -- signed char to long (sign-extend via rclr/bskp/rdcr)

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

### #3: SCONV -- unsigned char to long (zero-extend, just clear MSW)

- **Line**: 74
- **C example**: `unsigned long x = (unsigned long)uc;`
- **Cookie**: INBREG
- **Left**: SAREG TUCHAR
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  
  ```
- **Annotated**:
  ```
	rclr da
  ```

### #4: SCONV -- int/pointer to int (no-op, same size)

- **Line**: 83
- **C example**: `int x = (int)ptr;`
- **Cookie**: INAREG
- **Left**: SAREG TINT|TUNSIGNED|TPOINT
- **Right**: SAREG TINT|TUNSIGNED
- **Rewrite**: RLEFT

### #5: SCONV -- long to long (no-op, same type)

- **Line**: 91
- **Cookie**: INBREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT

### #6: SCONV -- char pointer to long (reinterpret CLASSB pair)

- **Line**: 100
- **C example**: `long x = (long)cp;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TLONG|TULONG
- **Rewrite**: RLEFT

### #7: SCONV -- long to int (take LSW from register pair)

- **Line**: 109
- **C example**: `int x = (int)l;`
- **Cookie**: INAREG
- **Left**: SBREG TLONG|TULONG
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NREG(A,1), NSL(A), NRES(RegD))`
  - Allocate 1 CLASSA register; No separate left for CLASSA (reuse existing); Result must go in RegD
- **Rewrite**: RESC1

### #8: SCONV -- signed int to long (sign-extend via rclr/bskp/rdcr)

- **Line**: 118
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

### #9: SCONV -- int to unsigned char (mask low byte with AND 0377)

- **Line**: 130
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
- **Zzzcodes used**: [ZA](06-zzzcodes.md#zA), [ZD](06-zzzcodes.md#zD)

### #10: SCONV -- unsigned int to long (zero-extend, just clear MSW)

- **Line**: 140
- **C example**: `unsigned long x = (unsigned long)u;`
- **Cookie**: INBREG
- **Left**: SAREG TUWORD
- **Right**: SBREG TLONG|TULONG
- **NEEDS**: `NEEDS(NREG(B,1), NSL(B), NLEFT(RegD))`
  - Allocate 1 CLASSB register; No separate left for CLASSB (reuse existing); Left operand must be in RegD
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	rclr da
  
  ```
- **Annotated**:
  ```
	rclr da
  ```

### #11: SCONV -- long in memory to int (load LSW only)

- **Line**: 149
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

### #12: SCONV -- long in memory to char (load LSW, mask to byte)

- **Line**: 158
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf), [ZA](06-zzzcodes.md#zA), [Za](06-zzzcodes.md#za)

### #13: SCONV -- int to double (NLZ fixed-to-float instruction)

- **Line**: 172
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

### #14: SCONV -- long to double (32-bit conversion via Zm zzzcode)

- **Line**: 182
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

### #15: SCONV -- double to int (DNZ float-to-fixed instruction)

- **Line**: 191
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

### #16: SCONV -- double to long (DNZ then sign-extend to 32-bit AD)

- **Line**: 200
- **C example**: `long l = (long)d;`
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

### #17: SCONV -- double in memory to double register (LDF load)

- **Line**: 213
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

### #18: PCONV -- word pointer to word pointer (no-op cast)

- **Line**: 229
- **C example**: `struct foo *p = (struct foo *)q;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
- **Right**: SAREG TPOINT|TWORD
- **Rewrite**: RLEFT

### #19: PCONV -- char pointer to char pointer (no-op, both CLASSB)

- **Line**: 238
- **C example**: `char *p = (char *)q;`
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### #20: PCONV -- char pointer to word pointer (extract word address from TX)

- **Line**: 247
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

### #21: PCONV -- word pointer to char pointer (T=word_addr, X=0)

- **Line**: 256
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

### #22: EQ -- FP == (subtract and test zero via Zw)

- **Line**: 270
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

### #23: NE -- FP != (subtract and test non-zero via Zw)

- **Line**: 279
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

### #24: LT -- FP < (subtract and test sign via Zw)

- **Line**: 288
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

### #25: LE -- FP <= (subtract and test sign/zero via Zw)

- **Line**: 297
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

### #26: GT -- FP > (subtract and test sign via Zw)

- **Line**: 306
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

### #27: GE -- FP >= (subtract and test sign/zero via Zw)

- **Line**: 315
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

### #28: EQ -- char pointer equality (word-by-word comparison via Zv)

- **Line**: 327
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

### #29: NE -- char pointer inequality (word-by-word comparison via Zv)

- **Line**: 336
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

### #30: EQ -- char pointer == NULL (test word address only)

- **Line**: 345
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

### #31: NE -- char pointer != NULL (test word address only)

- **Line**: 354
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

### #32: EQ -- int/pointer == 0 test

- **Line**: 363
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

### #33: EQ -- int/pointer equality (register vs register)

- **Line**: 372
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

### #34: EQ -- long == 0 (OR both halves, test result)

- **Line**: 381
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

### #35: NE -- int/pointer inequality (register vs register)

- **Line**: 393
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

### #36: NE -- int/pointer != 0 test

- **Line**: 402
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

### #37: NE -- long != 0 (test both halves separately)

- **Line**: 411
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

### #38: GE -- signed int >= (skip if a < b)

- **Line**: 422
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

### #39: GE -- long >= 0 (test sign bit of MSW)

- **Line**: 431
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

### #40: LT -- long signed < (MSW-first comparison via twolcomp)

- **Line**: 448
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

### #41: LE -- long signed <= (MSW-first comparison via twolcomp)

- **Line**: 457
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

### #42: GT -- long signed > (MSW-first comparison via twolcomp)

- **Line**: 466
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

### #43: GE -- long signed >= (MSW-first comparison via twolcomp)

- **Line**: 475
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

### #44: ULT -- unsigned long < (MSW-first comparison via twolcomp)

- **Line**: 484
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

### #45: ULE -- unsigned long <= (MSW-first comparison via twolcomp)

- **Line**: 493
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

### #46: UGT -- unsigned long > (MSW-first comparison via twolcomp)

- **Line**: 502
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

### #47: UGE -- unsigned long >= (MSW-first comparison via twolcomp)

- **Line**: 511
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

### #48: EQ -- long == long (MSW-first comparison via twolcomp)

- **Line**: 520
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

### #49: NE -- long != long (MSW-first comparison via twolcomp)

- **Line**: 529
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

### #50: LE -- signed int <= (skip if b < a)

- **Line**: 538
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

### #51: LT -- signed int < (skip if a >= b)

- **Line**: 547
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

### #52: GT -- signed int > (skip if b >= a)

- **Line**: 556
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

### #53: ULE -- unsigned int <= (skip if b < a, unsigned)

- **Line**: 565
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

### #54: ULT -- unsigned int < (skip if a >= b, unsigned)

- **Line**: 574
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

### #55: UGT -- unsigned int > (skip if b >= a, unsigned)

- **Line**: 583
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

### #56: OPLOG TPTRTO|TCHAR|TUCHAR -> FOREFF

- **Line**: 590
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
- **Note**: /* char pointer */

### #57: UGE (greater or equal (unsigned)) TUWORD -> FOREFF

- **Line**: 597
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
- **Note**: /* UGE unsigned: skip if NOT(a >= b) = skip if a < b (unsigned) */

### #58: ULT (less than (unsigned)) TPOINT -> FOREFF

- **Line**: 609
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
- **Note**: /* * Pointer comparison operators (register vs register, non-char pointers). * Use SAREG for both operands to match pointer-to-int, pointer-to-struct, * etc.  Exclude char pointer templates which use SBREG. */

### #59: ULE (less or equal (unsigned)) TPOINT -> FOREFF

- **Line**: 615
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

### #60: UGT (greater than (unsigned)) TPOINT -> FOREFF

- **Line**: 621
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

### #61: UGE (greater or equal (unsigned)) TPOINT -> FOREFF

- **Line**: 627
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

### #62: ASSIGN -- global char* = global char* (2-word copy via A scratch)

- **Line**: 639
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

### #63: ASSIGN -- store char pointer register to memory (via ZK zzzcode)

- **Line**: 649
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

### #64: ASSIGN -- store NULL to char pointer memory (2-word zero)

- **Line**: 658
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

### #65: ASSIGN -- store zero to int/pointer memory

- **Line**: 668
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

### #66: ASSIGN -- store int register to memory

- **Line**: 678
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

### #67: ASSIGN -- char pointer reg-to-reg copy (AD<->TX move if needed)

- **Line**: 688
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

### #68: ASSIGN -- store char register to stack variable (B-relative)

- **Line**: 697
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

### #69: ASSIGN -- store zero to global char (byte-packed via Zc zzzcode)

- **Line**: 708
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

### #70: ASSIGN -- store char register to global NAME (byte-packed via Zc)

- **Line**: 718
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
- **Zzzcodes used**: [Zc](06-zzzcodes.md#zc)

### #71: ASSIGN -- store char via byte pointer (SBYT instruction)

- **Line**: 728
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
- **Zzzcodes used**: [ZS](06-zzzcodes.md#zS)

### #72: ASSIGN -- store int register to stack variable (OREG only)

- **Line**: 737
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

### #73: ASSIGN -- int register-to-register copy

- **Line**: 746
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

### #74: ASSIGN -- char register-to-register copy (same as int)

- **Line**: 755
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

### #75: ASSIGN -- store long register pair to memory (AD via std, TX via stt+stx)

- **Line**: 765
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

### #76: ASSIGN -- long register-to-register copy (both words)

- **Line**: 774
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

### #77: ASSIGN -- store float register to stack (STF 3-word store)

- **Line**: 783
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

### #78: ASSIGN -- store float register to global (STF indirect)

- **Line**: 792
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

### #79: ASSIGN -- float register-to-register (no-op, only one CREG)

- **Line**: 800
- **Cookie**: INCREG|FOREFF
- **Left**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RDEST

### #80: OPLTYPE -- load char pointer constant into TX pair

- **Line**: 812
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

### #81: OPLTYPE -- load small constant (0-255 or negative) into register

- **Line**: 821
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

### #82: OPLTYPE -- load word constant into register (via indirect .word)

- **Line**: 830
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

### #83: OPLTYPE -- load long constant into A register (32-bit, take LSW)

- **Line**: 839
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

### #84: OPLTYPE -- copy A-class register to another A-class register

- **Line**: 850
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

### #85: OPLTYPE -- promote A-class to B-class (zero-extend to pair)

- **Line**: 859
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

### #86: OPLTYPE -- load global char via byte-packed access (Zb zzzcode)

- **Line**: 868
- **C example**: `char c = global_char;`
- **Cookie**: INAREG
- **Left**: SANY TANY
- **Right**: SNAME TCHAR|TUCHAR
- **NEEDS**: `NEEDS(NREG(A, 1), NEVER(RegD))`
  - Allocate 1 CLASSA register; Never allocate RegD for this instruction
- **Rewrite**: RESC1
- **Assembly**:
  ```
  Zb
  ```
- **Annotated**:
  ```
[Zb: Load byte from packed char NAME (global/static)]  ```
- **Zzzcodes used**: [Zb](06-zzzcodes.md#zb)

### #87: OPLTYPE -- load stack variable into register (B-relative OREG)

- **Line**: 877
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

### #88: OPLTYPE -- load global/static variable into register

- **Line**: 886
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

### #89: OPLTYPE -- load char pointer from stack into TX pair

- **Line**: 895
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

### #90: OPLTYPE -- load long from stack into register pair (AD via ldd, TX via ldt+ldx)

- **Line**: 904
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

### #91: OPLTYPE -- char pointer register to char pointer register (no-op)

- **Line**: 912
- **Cookie**: INBREG
- **Left**: SBREG TPTRTO|TCHAR|TUCHAR
- **Right**: SBREG TPTRTO|TCHAR|TUCHAR
- **Rewrite**: RLEFT

### #92: OPLTYPE -- long register pair to register pair copy

- **Line**: 921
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

### #93: OPLTYPE -- load long constant into register pair (Zy zzzcode)

- **Line**: 930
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

### #94: OPLTYPE -- load long global/static into register pair

- **Line**: 939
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

### #95: OPLTYPE -- load global char pointer into TX pair

- **Line**: 948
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

### #96: OPLTYPE TANY -> INCREG

- **Line**: 957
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
- **Note**: /* OREG -> Creg (load FP from stack) */

### #97: OPLTYPE TANY -> INCREG

- **Line**: 964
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
- **Note**: /* NAME -> Creg (load FP from global/static) */

### #98: OPLTYPE TANY -> INCREG

- **Line**: 971
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SCREG TFLOAT|TDOUBLE|TLDOUBLE
- **Rewrite**: RLEFT
- **Note**: /* Creg -> Creg (register copy, no-op since only one CREG) */

### #99: OPLTYPE TANY -> INCREG

- **Line**: 978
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
- **Note**: /* FP constant -> Creg (load from static label) */

### #100: PLUS -- char pointer + 1 (normalize via cptr_add helper)

- **Line**: 991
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

### #101: PLUS -- char pointer + int (normalize via cptr_add helper)

- **Line**: 1001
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

### #102: PLUS -- pointer/int + small constant (inline add -128..127)

- **Line**: 1010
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

### #103: PLUS -- pointer/int + large constant (indirect add)

- **Line**: 1019
- **C example**: `p += 1000;`
- **Cookie**: INAREG
- **Left**: SAREG TPOINT|TWORD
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

### #104: PLUS -- char pointer in memory + 1 (load, add, store back)

- **Line**: 1028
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
- **Zzzcodes used**: [Zf](06-zzzcodes.md#zf)

### #105: PLUS -- pointer in memory + 1 (increment via MIN instruction)

- **Line**: 1042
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

### #106: MINUS -- char pointer difference (byte count via Zr zzzcode)

- **Line**: 1051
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

### #107: MINUS -- pointer/int - small constant (inline subtract -128..127)

- **Line**: 1060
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

### #108: MINUS -- pointer/int - large constant (indirect subtract)

- **Line**: 1069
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

### #109: MINUS -- char pointer - 1 (normalize via cptr_sub helper)

- **Line**: 1078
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

### #110: MINUS -- char pointer - int (normalize via cptr_sub helper)

- **Line**: 1088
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

### #111: COMPL -- bitwise NOT (one's complement)

- **Line**: 1097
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

### #112: COMPL -- long bitwise NOT (complement both halves)

- **Line**: 1106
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

### #113: UMINUS -- int negate (two's complement)

- **Line**: 1116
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

### #114: UMINUS -- long negate (two's complement, carry propagation)

- **Line**: 1125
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

### #115: PLUS -- long addition (add LSW with carry to MSW)

- **Line**: 1135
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

### #116: MINUS -- long subtraction (subtract LSW with borrow to MSW)

- **Line**: 1145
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

### #117: AND -- long bitwise AND (both halves)

- **Line**: 1155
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

### #118: OR -- long bitwise OR (both halves)

- **Line**: 1165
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

### #119: ER -- long bitwise XOR (both halves)

- **Line**: 1175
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

### #120: PLUS -- FP add from stack (FAD instruction)

- **Line**: 1190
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

### #121: PLUS -- FP add from global (FAD indirect)

- **Line**: 1199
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

### #122: MINUS -- FP subtract from stack (FSB instruction)

- **Line**: 1208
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

### #123: MINUS -- FP subtract from global (FSB indirect)

- **Line**: 1217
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

### #124: MUL -- FP multiply from stack (FMU instruction)

- **Line**: 1226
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

### #125: MUL -- FP multiply from global (FMU indirect)

- **Line**: 1235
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

### #126: DIV -- FP divide from stack (FDV instruction)

- **Line**: 1244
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

### #127: DIV -- FP divide from global (FDV indirect)

- **Line**: 1253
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

### #128: UMINUS -- FP negate (flip sign bit of T register)

- **Line**: 1262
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

### #129: OPSIMP -- generic simple binary op (OPSIMP catches AND/OR/XOR/PLUS/MINUS)

- **Line**: 1271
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

### #130: MUL -- int multiply from memory (MPY instruction)

- **Line**: 1283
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

### #131: MUL -- int multiply reg * reg (RMPY, result low 16 bits in D)

- **Line**: 1292
- **C example**: `x = a * b;`
- **Cookie**: INAREG
- **Left**: SAREG TWORD
- **Right**: SAREG TWORD
- **NEEDS**: `NEEDS(NLEFT(RegA), NEVER(RegD))`
  - Left operand must be in RegA; Never allocate RegD for this instruction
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

### #132: DIV -- signed int division (sign-extend to AD, RDIV)

- **Line**: 1301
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

### #133: DIV -- unsigned int division (zero-extend to AD, RDIV)

- **Line**: 1314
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

### #134: MOD -- signed int modulo (RDIV, remainder in D, copy to A)

- **Line**: 1325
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

### #135: MOD -- unsigned int modulo (RDIV, remainder in D, copy to A)

- **Line**: 1339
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

### #136: MOD -- long modulo via __lrem helper (AD = AD % TX)

- **Line**: 1356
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

### #137: DIV -- long division via __ldiv helper (AD = AD / TX)

- **Line**: 1365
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

### #138: UMUL -- unsigned char dereference via LBYT byte-pointer load

- **Line**: 1377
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

### #139: UMUL -- signed char dereference via LBYT + sign extension

- **Line**: 1387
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
- **Zzzcodes used**: [ZR](06-zzzcodes.md#zR), [Za](06-zzzcodes.md#za), [ZA](06-zzzcodes.md#zA)

### #140: UMUL -- word pointer dereference (load from OREG)

- **Line**: 1400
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

### #141: UMUL -- char pointer dereference to TX pair (load 2-word charptr)

- **Line**: 1409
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

### #142: UMUL -- double dereference (LDF loads 3 words into TAD)

- **Line**: 1418
- **C example**: `double d = *dp;`
- **Cookie**: INCREG
- **Left**: SANY TANY
- **Right**: SOREG TFLOAT|TDOUBLE|TLDOUBLE
- **NEEDS**: `NEEDS(NREG(C,1), NSL(C), NRES(RegADT))`
  - Allocate 1 CLASSC register; No separate left for CLASSC (reuse existing); Result must go in RegADT
- **Rewrite**: RESC1
- **Assembly**:
  ```
  	ldf AR		# umul float
  
  ```
- **Annotated**:
  ```
	ldf [right addr]		# umul float
  ```

### #143: UMUL -- long dereference (load 2 words into BREG pair)

- **Line**: 1427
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

### #144: MUL -- long multiply via __lmul helper (AD = AD * TX)

- **Line**: 1436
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

### #145: CALL -- direct function call (result discarded)

- **Line**: 1449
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

### #146: UCALL -- direct function call, no args (result discarded)

- **Line**: 1458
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

### #147: CALL -- indirect function call via pointer (result discarded)

- **Line**: 1467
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

### #148: UCALL -- indirect function call via pointer, no args (result discarded)

- **Line**: 1477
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

### #149: CALL (function call) TANY -> INAREG

- **Line**: 1484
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

### #150: UCALL (function call (no args)) TANY -> INAREG

- **Line**: 1490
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

### #151: CALL (function call) TANY -> INAREG

- **Line**: 1496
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

### #152: UCALL (function call (no args)) TANY -> INAREG

- **Line**: 1503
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

### #153: CALL (function call) TANY -> INAREG

- **Line**: 1510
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

### #154: UCALL (function call (no args)) TANY -> INAREG

- **Line**: 1516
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

### #155: CALL (function call) TANY -> INBREG

- **Line**: 1522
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

### #156: UCALL (function call (no args)) TANY -> INBREG

- **Line**: 1528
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

### #157: CALL (function call) TANY -> INBREG

- **Line**: 1534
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

### #158: UCALL (function call (no args)) TANY -> INBREG

- **Line**: 1541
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

### #159: CALL (function call) TANY -> INBREG

- **Line**: 1548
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

### #160: UCALL (function call (no args)) TANY -> INBREG

- **Line**: 1555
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

### #161: CALL (function call) TANY -> INBREG

- **Line**: 1562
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

### #162: UCALL (function call (no args)) TANY -> INBREG

- **Line**: 1568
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

### #163: CALL (function call) TANY -> INCREG

- **Line**: 1575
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
- **Note**: /* FP-returning call (direct) */

### #164: UCALL (function call (no args)) TANY -> INCREG

- **Line**: 1581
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

### #165: CALL (function call) TANY -> INCREG

- **Line**: 1588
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
- **Note**: /* FP-returning call (indirect via fn ptr) */

### #166: UCALL (function call (no args)) TANY -> INCREG

- **Line**: 1595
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

### #167: USTCALL (struct-returning call (no args)) TANY -> INAREG

- **Line**: 1603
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
- **Note**: /* struct-returning call (direct), result ptr in A */

### #168: USTCALL (struct-returning call (no args)) TANY -> INAREG

- **Line**: 1610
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
- **Note**: /* struct-returning call (indirect via fn ptr), result ptr in A */

### #169: USTCALL (struct-returning call (no args)) TANY -> FOREFF

- **Line**: 1618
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
- **Note**: /* struct-returning call (direct), result discarded */

### #170: USTCALL (struct-returning call (no args)) TANY -> FOREFF

- **Line**: 1625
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
- **Note**: /* struct-returning call (indirect), result discarded */

### #171: GOTO -- unconditional jump to label

- **Line**: 1635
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

### #172: FUNARG -- push struct argument to call stack (via ZO zzzcode)

- **Line**: 1644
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

### #173: FUNARG -- push char pointer argument (2 words via ZC)

- **Line**: 1653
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

### #174: FUNARG -- push long argument (2 words via ZC)

- **Line**: 1662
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

### #175: FUNARG -- push float/double argument (3 words via STF)

- **Line**: 1671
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

### #176: FUNARG -- push int/pointer argument (1 word via ZB)

- **Line**: 1680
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

### #177: FUNARG -- push char argument (1 word via ZB, separate from charptr)

- **Line**: 1689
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

### #178: LS -- long left shift by constant (SAD double-word shift)

- **Line**: 1698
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

### #179: LS -- long left shift by variable (via __llsh helper)

- **Line**: 1707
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

### #180: LS -- long left shift by stack variable (via __llsh helper)

- **Line**: 1716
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

### #181: RS -- long signed right shift by constant (arithmetic, sign-preserving)

- **Line**: 1725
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

### #182: RS -- unsigned long right shift by constant (logical, zero fill)

- **Line**: 1734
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

### #183: RS -- long signed right shift by variable (via __lrsh helper)

- **Line**: 1743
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

### #184: RS -- long signed right shift by stack variable

- **Line**: 1752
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

### #185: RS -- unsigned long right shift by variable (via __lursh helper)

- **Line**: 1761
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

### #186: RS -- unsigned long right shift by stack variable

- **Line**: 1770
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

### #187: LS -- int left shift by constant (SH instruction)

- **Line**: 1779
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

### #188: LS -- int left shift by constant (SH instruction)

- **Line**: 1788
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

### #189: LS -- int left shift by variable (via __lsh helper)

- **Line**: 1797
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

### #190: RS -- signed int right shift by constant (arithmetic, sign-preserving)

- **Line**: 1806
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

### #191: RS -- unsigned int right shift by constant (logical, zero fill)

- **Line**: 1815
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

### #192: RS -- signed int right shift by variable (via __rsh helper)

- **Line**: 1824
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

### #193: RS -- unsigned int right shift by variable (via __ursh helper)

- **Line**: 1833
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

### #194: UMUL (default)

- **Line**: 1842
- **Type**: Default/fallback entry (DF( UMUL ))

### #195: ASSIGN (default)

- **Line**: 1844
- **Type**: Default/fallback entry (DF(ASSIGN))

### #196: STASG -- struct copy: global = global (word-by-word via Zn)

- **Line**: 1849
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

### #197: STASG -- struct copy: global = local (NAME dest, addr in A via ZU)

- **Line**: 1858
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

### #198: STASG -- struct copy: local = global (OREG dest, NAME src via Zk)

- **Line**: 1867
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

### #199: STASG -- struct assign: stack dest, source addr in A (via ZP)

- **Line**: 1876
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
[ZP: struct assign: src addr in A, dest is B-relative OREG]  ```
- **Zzzcodes used**: [ZP](06-zzzcodes.md#zP)

### #200: STASG -- struct copy: stack-to-stack (local struct assign via ZV)

- **Line**: 1885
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
[ZV: B-to-B struct copy: both sides are B-relative OREGs]  ```
- **Zzzcodes used**: [ZV](06-zzzcodes.md#zV)

### #201: STASG -- struct copy via pointer dereference (both sides B-relative via ZW)

- **Line**: 1894
- **C example**: `*dst_ptr = *src_ptr;`
- **Cookie**: FOREFF
- **Left**: SOREG TWORD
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

### #202: STASG (default)

- **Line**: 1900
- **Type**: Default/fallback entry (DF(STASG))

### #203: FLD (default)

- **Line**: 1902
- **Type**: Default/fallback entry (DF(FLD))

### #204: OPLEAF (default)

- **Line**: 1904
- **Type**: Default/fallback entry (DF(NAME))

### #205: OPUNARY (default)

- **Line**: 1906
- **Type**: Default/fallback entry (DF(UMINUS))

### #206: OPANY (default)

- **Line**: 1908
- **Type**: Default/fallback entry (DF(BITYPE))

### #207: FREE (freed node) FREE -> FREE

- **Line**: 1910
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
