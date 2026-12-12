/*	$Id: table.c,v 1.10 2022/01/11 08:22:37 ragge Exp $	*/
/*
 * Copyright (c) 2026 Anders Magnusson
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */


# include "pass2.h"

# define ANYSIGNED TINT|TLONG|TSHORT|TCHAR
# define ANYUSIGNED TUNSIGNED|TULONG|TUSHORT|TUCHAR
# define ANYFIXED ANYSIGNED|ANYUSIGNED
# define ANYREG (INAREG|INBREG|INCREG)
# define TUWORD TUNSIGNED
# define TSWORD TINT
# define TWORD TUWORD|TSWORD

#define XSL(c)	NEEDS(NREG(c, 1), NSL(c))
#define	XNEEDA	NEEDS(NREG(A, 1))
#define	XNEEDB	NEEDS(NREG(B, 1))
#define	NOTL	NEEDS(NOLEFT(RegL),NOLEFT(RegD))

struct optab table[] = {
/* First entry must be an empty entry */
{ -1, FOREFF, SANY, TANY, SANY, TANY, 0, 0, "", },

/*
 * Conversions.
 */
/* @doc char to int (no-op, char already in full register)
 * @example int x = (int)c;
 */
{ SCONV,	INAREG,
	SAREG,	TCHAR|TUCHAR,
	SAREG,	TINT|TUNSIGNED,
		0,	RLEFT,
		"",	},

/* @doc signed char to long (sign-extend via rclr/bskp/rdcr)
 * @example long x = (long)c;
 */
{ SCONV,	INBREG,
	SAREG,	TCHAR,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n",	},

/* @doc unsigned char to long (zero-extend, just clear MSW)
 * @example unsigned long x = (unsigned long)uc;
 */
{ SCONV,	INBREG,
	SAREG,	TUCHAR,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n",	},

/* @doc int/pointer to int (no-op, same size)
 * @example int x = (int)ptr;
 * Note: (int)wordptr returns word address, (int)charptr returns
 * byte address (T*2+X, see below).  These are different address
 * spaces -- do not subtract mixed pointer casts.
 */
{ SCONV,	INAREG,
	SAREG,	TINT|TUNSIGNED|TPOINT,
	SAREG,	TINT|TUNSIGNED,
		0,	RLEFT,
		"",	},

/* @doc long to long (no-op, same type)
 */
{ SCONV,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"",	},

/* @doc char pointer to long (reinterpret CLASSB pair)
 * @example long x = (long)cp;
 */
{ SCONV,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"",	},

/* @doc char pointer to int -- compute byte address (T*2 + X)
 * @example int n = (int)cp;
 *
 * On ND-100 char* is (T=word_addr, X=byte_offset).  Cast to
 * int returns the byte address: T*2 + X.  This matches PDP-11 /
 * VAX semantics where char* and int are interchangeable as byte
 * addresses, and lets upstream code do (int)cp & ~CROUND etc.
 * (Bug #098).
 */
{ SCONV,	INAREG,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NEVER(RegD), NRES(RegA)),	RESC1,
		"	lda AL\n"
		"	sha zin 01\n"
		"	add UL\n", },

/* @doc char pointer in register to int -- compute byte address
 * @example int n = (int)cp; (when cp is in TX after cptr_add)
 */
{ SCONV,	INAREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NEVER(RegD), NRES(RegA)),	RESC1,
		"	copy sZD dA1\n"
		"	sha zin 01\n"
		"	radd sZd dA1\n", },

/* @doc long to int (take LSW from AD pair)
 * @example int x = (int)l;
 * AD pair: LSW is D, result is D (no code needed)
 */
{ SCONV,	INAREG,
	SBREG,	TLONG|TULONG,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NSL(A), NLEFT(RegAD),
		    NRES(RegD)),	RESC1,
		"", },

/* @doc long to int (take LSW from TX pair)
 * @example int x = (int)l;  (when long is in TX, e.g. after RORA)
 * TX pair: LSW is X, result is X (no code needed)
 */
{ SCONV,	INAREG,
	SBREG,	TLONG|TULONG,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NSL(A), NLEFT(RegTX),
		    NRES(RegX)),	RESC1,
		"", },

/* @doc signed int to long (sign-extend via rclr/bskp/rdcr)
 * @example long x = (long)i;
 */
{ SCONV,	INBREG,
	SAREG,	TSWORD,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n",	},

/* @doc int to unsigned char (mask low byte with AND 0377)
 * @example unsigned char c = (unsigned char)i;
 *
 * Bug #121: the mask must be loaded from the literal pool.  The
 * set-immediate instruction (saa/sat) sign-extends its 8-bit field,
 * so "saa 0377" loads 0xFFFF (bit 7 set -> all high bits set), not
 * 0x00FF -- the AND then preserves bits 8..15 and no truncation
 * happens.  "ld [.word 0377]" loads the full 16-bit 0x00FF mask.
 */
{ SCONV,	INAREG,
	SAREG,	TWORD,
	SAREG,	TCHAR,
		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
		"	ldZA [.word 0377]\n"
		"	rand sZA dZD\n"
		"	bskp zro 070 dZD\n"	/* signed char: bit 7 set -> -256 */
		"	  radd cm1 sZA dZD\n", },

{ SCONV,	INAREG,
	SAREG,	TWORD,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
		"	ldZA [.word 0377]\n"
		"	rand sZA dZD\n", },

/* @doc unsigned char to signed char (extend bit 7)
 * @example signed char s = (signed char)uc;
 * The unsigned char is 0..0377 in its register; bit 7 set -> -256.
 */
{ SCONV,	INAREG,
	SAREG,	TUCHAR,
	SAREG,	TCHAR,
		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
		"	ldZA [.word 0377]\n"
		"	bskp zro 070 dZD\n"
		"	  radd cm1 sZA dZD\n", },

/* @doc signed char to unsigned char (mask low byte)
 * @example unsigned char u = (unsigned char)sc;
 */
{ SCONV,	INAREG,
	SAREG,	TCHAR,
	SAREG,	TUCHAR,
		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
		"	ldZA [.word 0377]\n"
		"	rand sZA dZD\n", },

/* @doc unsigned int to long (zero-extend, just clear MSW)
 * @example unsigned long x = (unsigned long)u;
 */
{ SCONV,	INBREG,
	SAREG,	TUWORD,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n", },

/* @doc word pointer to long (zero-extend; non-char ptrs are word
 *      addresses and always non-negative)
 * @example long off = (long)structptr;
 */
{ SCONV,	INBREG,
	SAREG,	TPOINT,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n", },

/* @doc long in memory to int (load LSW only)
 * @example int x = (int)stack_long;
 */
{ SCONV,	INAREG,
	SOREG,	TLONG|TULONG,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"Zf\tldZA UL\t\t# (u)long mem -> int\n", },

/* @doc long in memory to char (load LSW, mask to byte)
 * @example char c = (char)stack_long;
 */
{ SCONV,	INAREG,
	SOREG,	TLONG|TULONG,
	SAREG,	TCHAR,
		NEEDS(NREG(A,2), NEVER(RegD)),	RESC1,
		"Zf\tldZA UL\n"
		"	ldZa [.word 0377]\n"	/* Bug #121: literal mask, not sign-extended saa */
		"	rand sZa dZA\n"
		"	bskp zro 070 dZA\n"	/* signed char: bit 7 set -> -256 */
		"	  radd cm1 sZa dZA\n", },

{ SCONV,	INAREG,
	SOREG,	TLONG|TULONG,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NREG(A,2), NEVER(RegD)),	RESC1,
		"Zf\tldZA UL\n"
		"	ldZa [.word 0377]\n"	/* Bug #121: literal mask, not sign-extended saa */
		"	rand sZa dZA\n", },

/*
 * Floating point conversions.
 */
/* @doc int to double (NLZ fixed-to-float instruction)
 * @example double d = (double)i;
 */
{ SCONV,	INCREG,
	SOREG|SNAME,	TWORD,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	lda AL\n"
		"	nlz 020\n", },

/* @doc long to double (32-bit conversion via Zm zzzcode)
 * @example double d = (double)l;
 */
{ SCONV,	INCREG,
	SOREG|SNAME,	TLONG|TULONG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"Zm", },

/* @doc double to int (Zx: piecewise float-to-fixed, bug #130)
 * @example int i = (int)d;
 */
{ SCONV,	INAREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NLEFT(RegADT), NRES(RegA)),	RESC1,
		"Zx", },

/* @doc double to long (ZX: full 32-bit float-to-fixed, bug #130)
 * @example long l = (long)d;
 */
{ SCONV,	INBREG,
	SOREG|SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NEVER(RegT), NRES(RegAD)),	RESC1,
		"	ldf AL\n"
		"ZX", },

/* @doc convert double register to long (ZX, full 32-bit)
 * @example long l = (long)dbl;
 */
{ SCONV,	INBREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NLEFT(RegADT), NRES(RegAD)),	RESC1,
		"ZX", },

/* @doc double in memory to double register (LDF load)
 * @example double d = stack_double;
 */
{ SCONV,	INCREG,
	SOREG|SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL\n", },

/* @doc float to float (no-op, same format) */
{ SCONV,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RLEFT,
		"", },

/* @doc word pointer to word pointer (no-op cast)
 * @example struct foo *p = (struct foo *)q;
 */
{ PCONV,	INAREG,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RLEFT,
		"",	},

/* @doc char pointer to char pointer (no-op, both CLASSB)
 * @example char *p = (char *)q;
 */
{ PCONV,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RLEFT,
		"",	},

/* @doc char pointer to word pointer (extract word address from TX)
 * @example int *p = (int *)cp;
 */
{ PCONV,	INAREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TPOINT|TWORD,
		NEEDS(NREG(A, 1)),	RESC1,
		"	copy sZI dA1 # cp2wp\n",	},

/* @doc word pointer to char pointer (T=word_addr, X=0)
 * @example char *cp = (char *)p;
 */
{ PCONV,	INBREG,
	SAREG,	TPOINT|TWORD,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B, 1), NRES(RegTX)),	RESC1,
		"	rclr dx\n	copy sAL dt\n",	},
/*
 * Floating point comparisons.
 * FSB to subtract, then test sign bit of T and zero.
 * Zw zzzcode emits the branch logic.
 * Right operand from memory (only 1 CREG available).
 */
/* @doc FP == (subtract and test zero via Zw)
 * @example if (d1 == d2)
 */
{ EQ,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/* @doc FP != (subtract and test non-zero via Zw)
 * @example if (d1 != d2)
 */
{ NE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/* @doc FP < (subtract and test sign via Zw)
 * @example if (d1 < d2)
 */
{ LT,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/* @doc FP <= (subtract and test sign/zero via Zw)
 * @example if (d1 <= d2)
 */
{ LE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/* @doc FP > (subtract and test sign via Zw)
 * @example if (d1 > d2)
 */
{ GT,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/* @doc FP >= (subtract and test sign/zero via Zw)
 * @example if (d1 >= d2)
 */
{ GE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/*
 * logops
 */
/* @doc char pointer equality (word-by-word comparison via Zv)
 * @example if (cp1 == cp2)
 */
{ EQ,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

/* @doc char pointer inequality (word-by-word comparison via Zv)
 * @example if (cp1 != cp2)
 */
{ NE,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

/* @doc char pointer == NULL (test word address only)
 * @example if (cp == NULL)
 */
{ EQ,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,	TANY,
		0,	RNOP,
		"ZF", },

/* @doc char pointer != NULL (test word address only)
 * @example if (cp != NULL)
 */
{ NE,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL eql 0\n	  jmp i [.word LC ]\nZq", },

/* @doc int/pointer == 0 test
 * @example if (x == 0)
 */
{ EQ,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SZERO,	TANY,
		0,	RNOP,
		"ZF",	},

/* @doc int/pointer equality (register vs register)
 * @example if (a == b)
 */
{ EQ,	FOREFF,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RNOP,
		"	skp dAL ueq sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc long == 0 (OR both halves, test result)
 * @example if (l == 0L)
 */
{ EQ,	FOREFF,
	SBREG,	TLONG|TULONG,
	SZERO,	TANY,
		NEEDS(NREG(A,1)),	RNOP,
		"	copy sZD dA1\n"
		"	rora sZd dA1\n"
		"	skp dA1 ueq 0\n"
		"	  jmp i [.word LC ]\nZq", },

/* @doc int/pointer inequality (register vs register)
 * @example if (a != b)
 */
{ NE,	FOREFF,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RNOP,
		"	skp dAL eql sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc int/pointer != 0 test
 * @example if (x != 0)
 */
{ NE,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL eql 0\n	  jmp i [.word LC ]\nZq", },

/* @doc long != 0 (test both halves separately)
 * @example if (l != 0L)
 */
{ NE,	FOREFF,
	SBREG,	TLONG|TULONG,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL ueq 0\n"
		"	skp dUL eql 0\n"
		"	  jmp i [.word LC ]\nZq", },

/* @doc signed int >= (skip if a < b)
 * @example if (a >= b)
 */
{ GE,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAL lst sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc long >= 0 (test sign bit of MSW)
 * @example if (l >= 0L)
 * The MSW is AL: the long may be in TX (it was hardcoded "da").
 */
{ GE,	FOREFF,
	SBREG,	TLONG,
	SZERO,	TANY,
		0,	RNOP,
		"	bskp one 0170 dAL\n	  jmp i [.word LC ]\nZq", },

/*
 * Long (32-bit) ordered comparison templates.
 * Operands arrive as UMUL(OREG, LONG), backend sees as SOREG TLONG.
 * NEEDS constraints force loading into register pairs AD (left) and
 * TX (right).  ZJ calls twolcomp() which emits a 3-SKP sequence
 * comparing high then low words.
 */

/* @doc long signed < (MSW-first comparison via twolcomp)
 * @example if (l1 < l2)
 */
{ LT,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc long signed <= (MSW-first comparison via twolcomp)
 * @example if (l1 <= l2)
 */
{ LE,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc long signed > (MSW-first comparison via twolcomp)
 * @example if (l1 > l2)
 */
{ GT,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc long signed >= (MSW-first comparison via twolcomp)
 * @example if (l1 >= l2)
 */
{ GE,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc unsigned long < (MSW-first comparison via twolcomp)
 * @example if (ul1 < ul2)
 */
{ ULT,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc unsigned long <= (MSW-first comparison via twolcomp)
 * @example if (ul1 <= ul2)
 */
{ ULE,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc unsigned long > (MSW-first comparison via twolcomp)
 * @example if (ul1 > ul2)
 */
{ UGT,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc unsigned long >= (MSW-first comparison via twolcomp)
 * @example if (ul1 >= ul2)
 */
{ UGE,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc long == long (MSW-first comparison via twolcomp)
 * @example if (l1 == l2)
 */
{ EQ,	FOREFF,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc long != long (MSW-first comparison via twolcomp)
 * @example if (l1 != l2)
 */
{ NE,	FOREFF,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* @doc signed int <= (skip if b < a)
 * @example if (a <= b)
 */
{ LE,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAR lst sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc signed int < (skip if a >= b)
 * @example if (a < b)
 */
{ LT,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAL gre sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc signed int > (skip if b >= a)
 * @example if (a > b)
 */
{ GT,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAR gre sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc unsigned int <= (skip if b < a, unsigned)
 * @example if (ua <= ub)
 */
{ ULE,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAR mlst sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc unsigned int < (skip if a >= b, unsigned)
 * @example if (ua < ub)
 */
{ ULT,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAL mgre sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc unsigned int > (skip if b >= a, unsigned)
 * @example if (ua > ub)
 */
{ UGT,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAR mgre sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc char pointer comparison, right operand in memory (EQ/NE/LT/LE/GT/GE)
 * @example if (cp1 == global_cp)
 *
 * Only the left operand is loaded into a register (TX); the right stays
 * in memory and is read one word at a time into scratch A by Zw.  This
 * avoids needing a second CLASSB pair, which is impossible when both
 * operands are global/constant char pointers: their loads carry
 * NRES(RegTX) and cannot both be produced in TX -- forcing one into AD
 * yields a bogus rmove that clobbers the other operand.
 */
{ OPLOG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NLEFT(RegTX), NREG(A, 1)),	RNOP,
		"Zu", },

/*
 * Same, right operand B-relative.  An OREG based on any other register
 * would need X as its index (taken by the left) or A (the scratch), so
 * it is left to the register/register entry below.
 */
{ OPLOG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBOREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NLEFT(RegTX), NREG(A, 1)),	RNOP,
		"Zu", },

/* @doc char pointer comparison, both operands in registers
 * @example if (cp1 == cp2)
 *
 * At most one operand is a global/constant (NRES(RegTX)) load here; the
 * allocator gives it TX and the other pair the remaining AD, so no bogus
 * relocation occurs.  twolcomp adapts to whichever pair holds each side.
 */
{ OPLOG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

/* @doc unsigned int comparison (>=)
 * @example if (u1 >= u2)
 */
{ UGE,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAL mlst sAR\n	  jmp i [.word LC ]\nZq", },

/*
 * Pointer comparison operators (register vs register, non-char pointers).
 * Use SAREG for both operands to match pointer-to-int, pointer-to-struct,
 * etc.  Exclude char pointer templates which use SBREG.
 */

/* @doc pointer < pointer (unsigned)
 * @example if (p < q)
 */
{ ULT,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAL mgre sAR\n	  jmp i [.word LC ]\nZq", },

/* @doc pointer <= pointer (unsigned)
 * @example if (p <= q)
 */
{ ULE,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAR mlst sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc pointer > pointer (unsigned)
 * @example if (p > q)
 */
{ UGT,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAR mgre sAL\n	  jmp i [.word LC ]\nZq", },

/* @doc pointer >= pointer (unsigned)
 * @example if (p >= q)
 */
{ UGE,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAL mlst sAR\n	  jmp i [.word LC ]\nZq", },

/*
 * All ASSIGN entries.
 */
/* @doc global char* = global char* (2-word copy via A scratch)
 * @example char *g1 = g2;
 */
{ ASSIGN,	FOREFF,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1)),	RNOP,
		"	lda AR\n	sta AL\n"
		"	lda UR\n	sta UL\nZq", },

/* @doc store char pointer register to memory (via ZK zzzcode)
 * @example *p = cp;
 */
{ ASSIGN,	FOREFF|INBREG,
	SNAME|SOREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,		TPTRTO|TCHAR|TUCHAR,
		NEEDS(NEVER(RegD)),	RDEST,
		"ZK", },

/* @doc store NULL to char pointer memory (2-word zero)
 * @example char *cp = NULL;
 */
{ ASSIGN,	FOREFF,
	SNAME|SOREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,		TANY,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"	stz AL\n	stz UL	# 0->mem charptr\n", },

/* @doc store zero to int/pointer memory
 * @example int x = 0;
 */
{ ASSIGN,	FOREFF,
	SNAME|SOREG,	TWORD|TPOINT,
	SZERO,		TWORD|TPOINT,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"	stz AL		# 0->mem int\n", },

/* @doc store int register to memory
 * @example x = expr;
 */
{ ASSIGN,	INAREG|FOREFF,
	SNAME|SOREG,	TWORD|TPOINT,
	SAREG,		TWORD|TPOINT,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RDEST,
		"	Ze AL		# reg-mem int \n", },

/* @doc char pointer reg-to-reg copy (AD<->TX move if needed)
 * @example char *p = q;
 */
{ ASSIGN,	FOREFF|INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RDEST,
		"ZY", },

/* @doc store char register to stack variable (B-relative)
 * @example char c = expr;
 * RHS accepts TWORD for promoted char TEMPs (extract_to_temp); a
 * frame char owns a full word.  Without it the store fell through
 * to the ZS byte-pointer template, which assumes TX holds the
 * address and stored through stale T:X.
 */
{ ASSIGN,	FOREFF|INAREG,
	SSOREG,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR|TWORD,
		NEEDS(NOLEFT(RegA), NOLEFT(RegD), NOLEFT(RegT), NOLEFT(RegX),
		    NOLEFT(RegAD), NOLEFT(RegADT), NOLEFT(RegTX),
		    NORIGHT(RegD)),	RDEST,
		"	Ze AL		# reg-mem char\n", },

/* @doc store zero to global char (byte-packed via Zc zzzcode)
 * @example char g = 0;
 */
{ ASSIGN,	FOREFF,
	SNAME,	TCHAR|TUCHAR,
	SZERO,	TCHAR|TUCHAR,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"Zc", },

/* @doc store char register to global NAME (byte-packed via Zc)
 * @example char g = expr;
 */
{ ASSIGN,	FOREFF|INAREG,
	SNAME,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR|TWORD,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RDEST,
		"Zc", },

/* @doc store char via byte pointer (SBYT instruction)
 * @example *cp = val;
 * RHS accepts TWORD for promoted char TEMPs (extract_to_temp).
 */
{ ASSIGN,	FOREFF|INAREG,
	SNAME|SOREG,	TCHAR|TUCHAR,
	SAREG,		TCHAR|TUCHAR|TWORD,
		NEEDS(NLEFT(RegTX), NRIGHT(RegA)),	RDEST,
		"ZS\n", },

/* @doc store int register to stack variable (OREG only)
 * @example stack_var = a;
 */
{ ASSIGN,	FOREFF,
	SOREG,	TWORD|TPOINT,
	SAREG,	TWORD|TPOINT,
		NEEDS(NORIGHT(RegD)),	RDEST,
		"	Ze AL\n", },

/* @doc int register-to-register copy
 * @example a = b;
 */
{ ASSIGN,	FOREFF|INAREG,
	SAREG,	TWORD|TPOINT,
	SAREG,	TWORD|TPOINT,
		0,	RDEST,
		"	copy sAR dAL\n", },

/* @doc char register-to-register copy (same as int)
 * @example char c = d;
 */
{ ASSIGN,	FOREFF|INAREG,
	SAREG,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR,
		0,	RDEST,
		"	copy sAR dAL\n", },


/* @doc store long register pair to memory (AD via std, TX via stt+stx)
 * @example long l = expr;
 */
{ ASSIGN,	INBREG|FOREFF,
	SNAME|SOREG,	TLONG|TULONG,
	SBREG,		TLONG|TULONG,
		0,	RDEST,
		"ZK		# reg-mem long\n", },

/* @doc long register-to-register copy (both words)
 * @example long a = b;
 */
{ ASSIGN,	FOREFF|INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RDEST,
		"	copy sAR dAL\n	copy sUR dUL\n", },

/* @doc store float register to stack (STF 3-word store)
 * @example double d = expr;
 */
{ ASSIGN,	INCREG|FOREFF,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NRIGHT(RegADT)),	RDEST,
		"	stf AL		# fp store oreg\n", },

/* @doc store float register to global (STF indirect)
 * @example double g = expr;
 */
{ ASSIGN,	INCREG|FOREFF,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NRIGHT(RegADT)),	RDEST,
		"	stf AL		# fp store name\nZq", },

/* @doc float register-to-register (no-op, only one CREG)
 */
{ ASSIGN,	INCREG|FOREFF,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RDEST,
		"", },

/*
 * LEAF type movements.
 */
/* @doc load char pointer constant into TX pair
 * @example char *cp = "hello";
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ZM", },

/* @doc load small constant (0-255 or negative) into register
 * @example int x = 42;
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCCON,	TWORD|TCHAR|TUCHAR|TPOINT,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"Zl		# opltype char con\n", },

/* @doc load word constant into register (via indirect .word)
 * @example int x = 1000;
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCON,	TWORD|TCHAR|TUCHAR|TPOINT,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"	ldZA AR		# opltype\n", },

/* @doc load long constant into A register (32-bit, take LSW)
 * @example int x = (int)(-32768L);
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCON,	TLONG|TULONG,
		NEEDS(NREG(A,2), NRES(RegA), NEVER(RegD)),	RESC1,
		"	ldZA UR		# long con upper\n"
		"	copy sa dd\n"
		"	ldZA AR		# long con lower\n", },

/* @doc copy A-class register to another A-class register
 * @example (internal register move)
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SAREG,	TWORD|TPOINT,
		XSL(A),	RESC1,
		"	copy sAL dA1\n", },

/* @doc promote A-class to B-class (zero-extend to pair)
 * @example (internal: int -> long register promotion)
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SAREG,	TWORD|TPOINT,
		NEEDS(NREG(B,1)),	RESC1,
		"	copy sAL dA1\n	rclr dU1\n", },

/* @doc load global char via word read + shift (Bug #036)
 * @example char c = global_char;
 *
 * Zg: word read into A + sha zin -010 (shift right 8) to extract
 * HIGH byte, then copy to assigned register.  Always uses A for
 * the shift (sha only operates on A), then moves result out.
 * Does NOT clobber T or X, unlike the old Zb LBYT approach.
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SNAME,	TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"ZT", },

/* @doc load stack variable into register (B-relative OREG)
 * @example int x = local_var;
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SAREG|SOREG,	TWORD|TPOINT|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"Zf	ldZA AL		# opltype oreg\n", },

/* @doc load global/static variable into register
 * @example int x = global_var;
 */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SNAME,	TWORD|TPOINT,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"	ldZA AL		# opltype name\n", },

/* @doc load char pointer from stack into TX pair
 * @example char *cp = local_charptr;
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* @doc load long from stack into register pair (AD via ldd, TX via ldt+ldx)
 * @example long l = local_long;
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SOREG,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* @doc char pointer register to char pointer register (no-op)
 */
{ OPLTYPE,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RLEFT,
		"", },

/* @doc long register pair to register pair copy
 * @example (internal register move)
 */
{ OPLTYPE,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B)),	RESC1,
		"	copy sAL dA1\n	copy sUL dU1\n", },

/* @doc load long constant into register pair (Zy zzzcode)
 * @example long l = 100000L;
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZyZq", },

/* @doc load long global/static into register pair
 * @example long l = global_long;
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* @doc load global char pointer into TX pair
 * @example char *cp = global_charptr;
 */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },
/*
 * Floating point load/store (CLASSC = RegADT triple)
 */
/* @doc load float/double from stack into ADT triple
 * @example double d = local_double;
 */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load oreg\n", },

/* @doc load float/double from global/static into ADT triple
 * @example double d = global_double;
 */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load name\nZq", },

/* @doc float/double register to register (no-op, only one CREG)
 * @example d = d;
 */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RLEFT,
		"", },

/* @doc load float/double constant into ADT triple
 * @example double d = 3.14;
 */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SCON,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load const\nZq", },

/*
 * Arithmetics
 */

/* @doc char pointer + 1 (normalize via cptr_add helper)
 * @example cp++;
 * cptr_add clobbers A and D.
 */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		NEEDS(NLEFT(RegTX), NEVER(RegA), NEVER(RegD)),	RLEFT,
		"	saa 01\n"
		"	jpl i [.word cptr_add ]\n", },

/* @doc char pointer + int (normalize via cptr_add helper)
 * @example cp += n;
 * cptr_add clobbers A and D.
 */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NLEFT(RegTX), NRIGHT(RegA), NEVER(RegD)),	RLEFT,
		"	jpl i [.word cptr_add ]\n", },

/* @doc pointer/int + small constant (inline add -128..127)
 * @example p += 5;
 */
{ PLUS,		INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NEEDS(NEVER(RegD)),	RLEFT,
		"	aaZD CR\n", },

/* @doc pointer + large constant (indirect add, address for OREG)
 * @example ptr += 1000;
 *
 * For pointer arithmetic, also mirror the result into X.
 * When this PLUS computes an address that will be used as an
 * OREG base (p->field stores with offset > 127), adrput emits
 * the store with X as base.  The framework doesn't update the
 * OREG's n_rval after NLEFT(RegA) rmove for OREG left operands,
 * so X has the stale loaded base, not the computed address.
 * The copy sa dx mirrors the address to X so the store works
 * correctly (Bug #096).
 */
{ PLUS,		INAREG,
	SAREG,	TPOINT,
	SCON,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	add AR\n	copy sa dx\nZq", },

/* @doc int + large constant (indirect add)
 * @example x += 1000;
 */
{ PLUS,		INAREG,
	SAREG,	TWORD,
	SCON,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	add AR\nZq", },

/* @doc char pointer in memory + 1 (load, add, store back)
 * @example stack_charptr++;
 * cptr_add clobbers A and D.
 */
{ PLUS,	FOREFF,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TANY,
		NEEDS(NEVER(RegA), NEVER(RegD)),	RLEFT,
		"Zf	ldt AL\n"
		"	ldx UL\n"
		"	saa 01\n"
		"	jpl i [.word cptr_add ]\n"
		"	stt AL\n"
		"	stx UL\n", },

/* @doc pointer in memory + 1 (increment via MIN instruction)
 * @example (*p)++;
 */
{ PLUS,	FOREFF,
	SOREG,	TPOINT,
	SONE,	TANY,
		0,	RLEFT,
		"Zf	min AL	# int *\n", },

/* @doc char pointer difference (byte count via Zr zzzcode)
 * @example ptrdiff_t d = cp1 - cp2;
 */
{ MINUS,	INAREG,
	SSOREG,	TLONG|TULONG,
	SSOREG,	TLONG|TULONG,
		NEEDS(NREG(A, 1), NRES(RegA)),	RESC1,
		"Zr", },

/* @doc pointer/int - small constant (inline subtract -128..127)
 * @example p -= 3;
 */
{ MINUS,	INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NEEDS(NEVER(RegD)),	RLEFT,
		"	aaZD -(CR)\n", },

/* @doc pointer/int - large constant (indirect subtract)
 * @example p -= 1000;
 */
{ MINUS,	INAREG,
	SAREG,	TPOINT|TWORD,
	SCON,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	sub AR\nZq", },

/* @doc char pointer - 1 (normalize via cptr_sub helper)
 * @example cp--;
 * cptr_sub clobbers A and D.
 */
{ MINUS,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		NEEDS(NLEFT(RegTX), NEVER(RegA), NEVER(RegD)),	RLEFT,
		"	saa 01\n"
		"	jpl i [.word cptr_sub ]\n", },

/* @doc char pointer - int (normalize via cptr_sub helper)
 * @example cp -= n;
 * cptr_sub clobbers A and D.
 */
{ MINUS,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NRIGHT(RegA), NLEFT(RegTX), NEVER(RegD)),	RLEFT,
		"	jpl i [.word cptr_sub ]\n", },

/* @doc bitwise NOT (one's complement)
 * @example x = ~x;
 */
{ COMPL,	INAREG,
	SAREG,	TWORD,
	SANY,	TANY,
		0,	RLEFT,
		"	copy cm1 sAL dAL\n", },

/* @doc long bitwise NOT (complement both halves)
 * @example l = ~l;
 */
{ COMPL,	INBREG,
	SBREG,	TLONG|TULONG,
	SANY,	TANY,
		0,	RLEFT,
		"	copy cm1 sAL dAL\n"
		"	copy cm1 sUL dUL\n", },

/* @doc int negate (two's complement)
 * @example x = -x;
 */
{ UMINUS,	INAREG,
	SAREG,	TWORD,
	SAREG,	TWORD,
		XSL(A),	RESC1,
		"	radd cm1 cld ad1 sZD dZA\n", },

/* @doc long negate (two's complement, carry propagation)
 * @example l = -l;
 */
{ UMINUS,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	radd cm1 cld ad1 sUL dUL\n"
		"	radd cm1 cld adc sAL dAL\n", },

/* @doc long addition (add LSW with carry to MSW)
 * @example l1 + l2
 */
{ PLUS,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	radd sUR dUL\n"
		"	radd adc sAR dAL\n", },

/* @doc long subtraction (subtract LSW with borrow to MSW)
 * @example l1 - l2
 */
{ MINUS,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rsub sUR dUL\n"
		"	radd cm1 adc sAR dAL\n", },

/* @doc long bitwise AND (both halves)
 * @example l1 & l2
 */
{ AND,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rand sAR dAL\n"
		"	rand sUR dUL\n", },

/* @doc long bitwise OR (both halves)
 * @example l1 | l2
 */
{ OR,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rora sAR dAL\n"
		"	rora sUR dUL\n", },

/* @doc long bitwise XOR (both halves)
 * @example l1 ^ l2
 */
{ ER,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rexo sAR dAL\n"
		"	rexo sUR dUL\n", },

/*
 * Floating point arithmetic.
 * All FP instructions are accumulator-based: TAD op= mem[ea].
 * FAD/FSB/FMU/FDV read 3 words from memory (T,A,D at ea,ea+1,ea+2).
 */
/* @doc FP add from stack (FAD instruction)
 * @example d += stack_double;
 */
{ PLUS,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fad AR		# fp add\n", },

/* @doc FP add from global (FAD indirect)
 * @example d += global_double;
 */
{ PLUS,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fad AR		# fp add name\nZq", },

/* @doc FP subtract from stack (FSB instruction)
 * @example d -= stack_double;
 */
{ MINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fsb AR		# fp sub\n", },

/* @doc FP subtract from global (FSB indirect)
 * @example d -= global_double;
 */
{ MINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fsb AR		# fp sub name\nZq", },

/* @doc FP multiply from stack (FMU instruction)
 * @example d *= stack_double;
 */
{ MUL,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fmu AR		# fp mul\n", },

/* @doc FP multiply from global (FMU indirect)
 * @example d *= global_double;
 */
{ MUL,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fmu AR		# fp mul name\nZq", },

/* @doc FP divide from stack (FDV instruction)
 * @example d /= stack_double;
 */
{ DIV,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fdv AR		# fp div\n", },

/* @doc FP divide from global (FDV indirect)
 * @example d /= global_double;
 */
{ DIV,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fdv AR		# fp div name\nZq", },

/* @doc FP negate (flip sign bit of T register)
 * @example d = -d;
 */
{ UMINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	bset bcm 0170 dt	# fp negate\n", },

/* @doc generic simple binary op (OPSIMP catches AND/OR/XOR/PLUS/MINUS)
 * @example x = a + b;
 */
{ OPSIMP,	INAREG,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RLEFT,
		"	O sAR dAL	# opsimp\n", },

/*
 * MUL/DIV/MOD
 */
/* @doc int multiply from memory (MPY instruction)
 * @example x = stack_val * y;
 */
{ MUL,	INAREG,
	SOREG,	TINT,
	SAREG,	TINT,
		NEEDS(NRIGHT(RegA)),	RRIGHT,
		"Zf	mpy AL\n", },

/* @doc int multiply reg * reg (RMPY, result low 16 bits in A)
 * @example x = a * b;
 *
 * RMPY puts MSW in A, LSW in D.  The copy sd da then moves the
 * LSW to A.  Result is in A.  NRES(RegA) tells PCC to emit a
 * post-template rmove if the allocator assigned a different
 * register to this node (Bug #097).
 */
{ MUL,	INAREG,
	SAREG,	TWORD,
	SAREG,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD), NRES(RegA)),	RLEFT,
		"	rmpy sAR da\n	copy sd da\n", },

/* @doc signed int division (sign-extend to AD, RDIV)
 * @example x = a / b;
 *
 * RDIV works on A:D, so A and D are overwritten.  The dividend is
 * taken in A (NLEFT(RegA) makes every live value leave A, like MUL)
 * and copied to D; D is declared with NEVER.  The old form took the
 * dividend in D and only asked for A as result, so a value live in A
 * was destroyed: (a % 7) - (b % 7) lost the first remainder.
 */
{ DIV,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		NEEDS(NLEFT(RegA), NRIGHT(RegT), NEVER(RegD),
		    NRES(RegA)),	RLEFT,
		"	copy sa dd\n"
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n"
		"	rdiv st da\n", },

/* @doc unsigned int division (zero-extend to AD, RDIV)
 * @example x = ua / ub;
 */
{ DIV,	INAREG,
	SAREG,	TUWORD,
	SCON,	TUWORD,
		NEEDS(NREG(A,1), NLEFT(RegA), NEVER(RegA), NEVER(RegD)),
		RESC1,
		"	copy sa dd\n"
		"Zs", },

{ DIV,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		NEEDS(NLEFT(RegA), NRIGHT(RegT), NEVER(RegD),
		    NRES(RegA)),	RLEFT,
		"	copy sa dd\n"
		"Zo", },

/* @doc signed int modulo (RDIV, remainder in D, copy to A)
 * @example x = a % b;
 */
{ MOD,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		NEEDS(NLEFT(RegA), NRIGHT(RegT), NEVER(RegD),
		    NRES(RegA)),	RLEFT,
		"	copy sa dd\n"
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n"
		"	rdiv st da\n"
		"	copy sd da\n", },

/* @doc unsigned int modulo (RDIV, remainder in D, copy to A)
 * @example x = ua % ub;
 */
{ MOD,	INAREG,
	SAREG,	TUWORD,
	SCON,	TUWORD,
		NEEDS(NREG(A,1), NLEFT(RegA), NEVER(RegA), NEVER(RegD)),
		RESC1,
		"	copy sa dd\n"
		"Zs", },

{ MOD,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		NEEDS(NLEFT(RegA), NRIGHT(RegT), NEVER(RegD),
		    NRES(RegA)),	RLEFT,
		"	copy sa dd\n"
		"Zo"
		"	copy sd da\n", },

/*
 * Long (32-bit) division and modulo via helper functions.
 * Input: AD = dividend (A=MSW, D=LSW), TX = divisor (T=MSW, X=LSW)
 * Output: AD = result (A=MSW, D=LSW)
 */
/* @doc unsigned long modulo via __ulrem helper (AD = AD % TX)
 * @example unsigned long r = u1 % u2;
 */
{ MOD,	INBREG,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __ulrem ]\n", },

/* @doc unsigned long division via __uldiv helper (AD = AD / TX)
 * @example unsigned long q = u1 / u2;
 */
{ DIV,	INBREG,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __uldiv ]\n", },

/* @doc long modulo via __lrem helper (AD = AD % TX)
 * @example long r = l1 % l2;
 */
{ MOD,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __lrem ]\n", },

/* @doc long division via __ldiv helper (AD = AD / TX)
 * @example long q = l1 / l2;
 */
{ DIV,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __ldiv ]\n", },

/*
 * Indirections
 */
/* @doc unsigned char dereference via LBYT byte-pointer load
 * @example unsigned char c = *ucp;
 */
{ UMUL,	INAREG,
	SBREG,	TPTRTO|TUCHAR,
	SOREG,	TUCHAR,
		NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
		    NEVER(RegA), NLEFT(RegTX)), RESC1,
		"ZR\n", },

/* @doc signed char dereference via LBYT + sign extension
 * @example char c = *cp;
 * LBYT leaves the byte in A (NRES(RegA)); extend A there: bit 7 set
 * -> A += ~0377 (A - 256).  The mask goes to the second scratch reg.
 */
{ UMUL,	INAREG,
	SBREG,	TPTRTO|TCHAR,
	SOREG,	TCHAR,
		NEEDS(NREG(A, 2), NRES(RegA),
		    NSL(A), NEVER(RegA), NEVER(RegD), NLEFT(RegTX)), RESC1,
		"ZR\n"
		"	ldZa [.word 0377]\n"	/* Bug #121: literal mask, not sign-extended saa */
		"	bskp zro 070 da\n"
		"	  radd cm1 sZa da\n", },

/* @doc word pointer dereference (load from OREG)
 * @example int x = *p;
 */
{ UMUL,	INAREG,
	SANY,	TANY,
	SOREG,	TPOINT|TWORD,
		NEEDS(NREG(A, 1), NSL(A), NLEFT(RegX), NEVER(RegD)), RESC1,
		"	ldZA AR		# umul\n", },

/* @doc char pointer dereference to TX pair (load 2-word charptr)
 * @example char *cp = *cpp;
 */
{ UMUL,	INBREG,
	SAREG,	TPOINT|TWORD,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegX), NRES(RegTX)),	RESC1,
		"	ldt AL\n	ldx UL	# umul charptr\n", },

/* @doc double dereference (LDF loads 3 words into TAD)
 * @example double d = *dp;
 *
 * NLEFT(RegX) forces the address into X so adrput emits the
 * `,x N' addressing form (Bug #102: without it, the allocator
 * could put the pointer in A but adrput still emits ,x because
 * NSL/NREG don't constrain the OREG base, leaving X stale and
 * the LDF reading from random memory).
 */
{ UMUL,	INCREG,
	SAREG,	TPOINT,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NSL(C), NLEFT(RegX), NRES(RegADT)),	RESC1,
		"	ldf AR		# umul float\n", },

/* @doc long dereference (load 2 words into BREG pair)
 * @example long l = *lp;
 */
{ UMUL,	INBREG,
	SAREG,	TPOINT|TLONG|TULONG,
	SOREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegX)),	RESC1,
		"Zh		# umul long\n", },

/* @doc long multiply via __lmul helper (AD = AD * TX)
 * @example long r = l1 * l2;
 */
{ MUL,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __lmul ]\n", },

/*
 * Subroutine calls.
 */

/* @doc direct function call (result discarded)
 * @example foo();
 */
{ CALL,		FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

/* @doc direct function call, no args (result discarded)
 * @example foo();
 */
{ UCALL,	FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

/* @doc indirect function call via pointer (result discarded)
 * @example (*fp)();
 */
{ CALL,		FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc indirect function call via pointer, no args (result discarded)
 * @example (*fp)();
 */
{ UCALL,	FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc direct call returning int (result in A)
 * @example x = func();
 */
{ CALL,		INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc direct call returning int, no args
 * @example x = func();
 */
{ UCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc indirect call returning int via function pointer
 * @example x = (*fp)(args);
 */
{ CALL,		INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc indirect call returning int via function pointer, no args
 * @example x = (*fp)();
 */
{ UCALL,	INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc direct call returning int (duplicate for type variants)
 * @example x = func();
 */
{ CALL,		INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc direct call returning int, no args (duplicate)
 * @example x = func();
 */
{ UCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc direct call returning long/charptr (result in AD or TX)
 * @example long l = lfunc();
 */
{ CALL,		INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc direct call returning long/charptr, no args
 * @example long l = lfunc();
 */
{ UCALL,	INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc indirect call returning long/charptr via function pointer
 * @example long l = (*fp)(args);
 */
{ CALL,		INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc indirect call returning long/charptr, no args
 * @example long l = (*fp)();
 */
{ UCALL,	INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc indirect call returning long/charptr (duplicate)
 * @example long l = (*fp)(args);
 */
{ CALL,		INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc indirect call returning long/charptr, no args (duplicate)
 * @example long l = (*fp)();
 */
{ UCALL,	INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc direct call returning long/charptr (SCON variant)
 * @example char *s = strfunc();
 */
{ CALL,		INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]	# scon d\n", },

/* @doc direct call returning long/charptr, no args (SCON variant)
 * @example char *s = strfunc();
 */
{ UCALL,	INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]	# u scon d\n", },

/* @doc direct call returning float/double (result in ADT)
 * @example double d = fpfunc();
 */
{ CALL,		INCREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	jpl i [.word CL]	# fp call\n", },

/* @doc direct call returning float/double, no args
 * @example double d = fpfunc();
 */
{ UCALL,	INCREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	jpl i [.word CL]	# fp ucall\n", },

/* @doc indirect call returning float/double via function pointer
 * @example double d = (*fp)(args);
 */
{ CALL,		INCREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0	# fp call indirect\n", },

/* @doc indirect call returning float/double, no args
 * @example double d = (*fp)();
 */
{ UCALL,	INCREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0	# fp ucall indirect\n", },

/* @doc struct-returning direct call, result ptr in A
 * @example s = structfunc();
 */
{ USTCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* @doc struct-returning indirect call via fn ptr, result ptr in A
 * @example s = (*fp)();
 */
{ USTCALL,	INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc struct-returning direct call, result discarded
 * @example structfunc();
 */
{ USTCALL,	FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

/* @doc struct-returning indirect call, result discarded
 * @example (*fp)();
 */
{ USTCALL,	FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* @doc unconditional jump to label
 * @example goto label;
 */
{ GOTO,		FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	RNOP,
		"	jmp i [.word LL ]\n", },

/* @doc push struct argument to call stack (via ZO zzzcode)
 * @example foo(my_struct);
 */
{ FUNARG,	FOREFF,
	SAREG,	TANY,
	SANY,	TSTRUCT,
		NEEDS(NLEFT(RegA), NEVER(RegX)),	RNULL,
		"ZO", },

/* @doc push char pointer argument (2 words via ZC)
 * @example foo(cp);
 */
{ FUNARG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SANY,	TPTRTO|TCHAR|TUCHAR,
		0,	RNULL,
		"ZC", },

/* @doc push long argument (2 words via ZC)
 * @example foo(l);
 */
{ FUNARG,	FOREFF,
	SBREG,	TLONG|TULONG,
	SANY,	TLONG|TULONG,
		0,	RNULL,
		"ZC", },

/* @doc push float/double argument (3 words via STF)
 * @example foo(d);
 */
{ FUNARG,	FOREFF,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SANY,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNULL,
		"Zp", },

/* @doc push int/pointer argument (1 word via ZB)
 * @example foo(x);
 */
{ FUNARG,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SANY,	TWORD|TPOINT,
		NOTL,	RNULL,
		"ZB", },

/* @doc push char argument (1 word via ZB, separate from charptr)
 * @example foo(c);
 */
{ FUNARG,	FOREFF,
	SAREG,	TCHAR|TUCHAR,
	SANY,	TCHAR|TUCHAR,
		NOTL,	RNULL,
		"ZB", },

/* @doc long left shift by constant (SAD double-word shift)
 * @example l <<= 3;
 */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad zin ZG\n", },

/* @doc long left shift by variable (via __llsh helper)
 * @example l <<= n;
 */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __llsh ]\n", },

/* @doc long left shift by stack variable (via __llsh helper)
 * @example l <<= stack_var;
 */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __llsh ]\n", },

/* @doc long signed right shift by constant (arithmetic, sign-preserving)
 * @example l >>= 3;
 */
{ RS,	INBREG,
	SBREG,	TLONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad Zg\n", },

/* @doc unsigned long right shift by constant (logical, zero fill)
 * @example ul >>= 3;
 */
{ RS,	INBREG,
	SBREG,	TULONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad zin Zg\n", },

/* @doc long signed right shift by variable (via __lrsh helper)
 * @example l >>= n;
 */
{ RS,	INBREG,
	SBREG,	TLONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __lrsh ]\n", },

/* @doc long signed right shift by stack variable
 * @example l >>= stack_var;
 */
{ RS,	INBREG,
	SBREG,	TLONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __lrsh ]\n", },

/* @doc unsigned long right shift by variable (via __lursh helper)
 * @example ul >>= n;
 */
{ RS,	INBREG,
	SBREG,	TULONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __lursh ]\n", },

/* @doc unsigned long right shift by stack variable
 * @example ul >>= stack_var;
 */
{ RS,	INBREG,
	SBREG,	TULONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __lursh ]\n", },

/* @doc int left shift by constant (SH instruction)
 * @example x <<= 3;
 */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SONE,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin ZG\n", },

/* @doc int left shift by constant (SH instruction)
 * @example x <<= n;
 */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin ZG\n", },

/* @doc int left shift by variable (via __lsh helper)
 * @example x <<= y;
 */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __lsh ]\n", },

/* @doc signed int right shift by constant (arithmetic, sign-preserving)
 * @example x >>= 3;
 */
{ RS,	INAREG,
	SAREG,	TSWORD,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL Zg\n", },

/* @doc unsigned int right shift by constant (logical, zero fill)
 * @example ux >>= 3;
 */
{ RS,	INAREG,
	SAREG,	TUWORD,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin Zg\n", },

/* @doc signed int right shift by variable (via __rsh helper)
 * @example x >>= y;
 */
{ RS,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __rsh ]\n", },

/* @doc unsigned int right shift by variable (via __ursh helper)
 * @example ux >>= y;
 */
{ RS,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __ursh ]\n", },


# define DF(x) FORREW,SANY,TANY,SANY,TANY,NEEDS(NREWRITE),x,""

{ UMUL, DF( UMUL ), },

{ ASSIGN, DF(ASSIGN), },

/* @doc struct copy: global = global (word-by-word via Zn)
 * @example struct s g1 = g2;
 */
{ STASG,	FOREFF,
	SNAME,	TANY,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	0,
		"Zn", },

/* @doc struct copy: global = local (NAME dest, addr in A via ZU)
 * @example global_struct = local_struct;
 */
{ STASG,	FOREFF,
	SNAME,	TANY,
	SAREG,	TANY,
		NEEDS(NRIGHT(RegA), NEVER(RegX)),	0,
		"ZU", },

/* @doc struct copy: local = global (OREG dest, NAME src via Zk)
 * @example local_struct = global_struct;
 */
{ STASG,	FOREFF,
	SOREG,	TANY,
	SNAME,	TANY,
		NEEDS(NEVER(RegX)),	0,
		"Zk", },

/* @doc struct assign: stack dest, source addr in A (via ZP)
 * @example local_struct = *ptr;
 */
{ STASG,	FOREFF,
	SOREG,	TANY,
	SAREG,	TANY,
		NEEDS(NRIGHT(RegA), NEVER(RegX)),	RDEST,
		"ZP", },

/* @doc struct copy: stack-to-stack (local struct assign via ZV)
 * @example local1 = local2;
 */
{ STASG,	FOREFF,
	SOREG,	TSTRUCT,
	SOREG,	TANY,
		NEEDS(NEVER(RegA)),	0,
		"ZV", },

/* @doc struct copy via pointer dereference (both sides B-relative via ZW)
 * @example *dst_ptr = *src_ptr;
 */
{ STASG,	FOREFF,
	SOREG,	TWORD|TPOINT,
	SOREG,	TANY,
		NEEDS(NEVER(RegA), NEVER(RegX)),	0,
		"ZW", },

{ STASG, DF(STASG), },

{ FLD, DF(FLD), },

{ OPLEAF, DF(NAME), },

{ OPUNARY, DF(UMINUS), },

{ OPANY, DF(BITYPE), },

{ FREE,	FREE,	FREE,	FREE,	FREE,	FREE,	0,	FREE,	"help; I'm in trouble\n" },
};

int tablesize = sizeof(table)/sizeof(table[0]);
