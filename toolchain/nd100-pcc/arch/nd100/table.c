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
/* (u)char to (u)int */
/* signed char is sign extended when loaded into reg */
{ SCONV,	INAREG,
	SAREG,	TCHAR|TUCHAR,
	SAREG,	TINT|TUNSIGNED,
		0,	RLEFT,
		"",	},

/* signed char -> (u)long: sign-extend 16->32 same as int->long */
{ SCONV,	INBREG,
	SAREG,	TCHAR,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n",	},

/* unsigned char -> (u)long: zero-extend 16->32 same as uint->ulong */
{ SCONV,	INBREG,
	SAREG,	TUCHAR,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD)),	RESC1,
		"	rclr da\n",	},

{ SCONV,	INAREG,
	SAREG,	TINT|TUNSIGNED|TPOINT,
	SAREG,	TINT|TUNSIGNED,
		0,	RLEFT,
		"",	},

/* (u)long -> (u)long */
{ SCONV,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"",	},

/* charptr -> (u)long: both are CLASSB pairs, reinterpret */
{ SCONV,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"",	},

/* (u)long -> int */
{ SCONV,	INAREG,
	SBREG,	TLONG|TULONG,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NSL(A), NRES(RegD)),	RESC1,
		"", },

/* int -> (u)long */
{ SCONV,	INBREG,
	SAREG,	TSWORD,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD),
		    NRES(RegAD)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n",	},

/* int -> uchar */
{ SCONV,	INAREG,
	SAREG,	TWORD,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
		"	saZA 0377\n"
		"	rand sZA dZD\n", },

/* unsigned int -> (u)long */
{ SCONV,	INBREG,
	SAREG,	TUWORD,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegD)),	RESC1,
		"	rclr da\n", },

/* (u)long in memory -> int: load LSW (NEVER(RegD): ldd is double!) */
{ SCONV,	INAREG,
	SOREG,	TLONG|TULONG,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"Zf\tldZA UL\t\t# (u)long mem -> int\n", },

/* (u)long in memory -> (u)char: load LSW, mask to byte */
/* ZA=RESC1 (value), Za=RESC2 (mask); no SAD instr, so NEVER(RegD) */
{ SCONV,	INAREG,
	SOREG,	TLONG|TULONG,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NREG(A,2), NEVER(RegD)),	RESC1,
		"Zf\tldZA UL\n"
		"	saZa 0377\n"
		"	rand sZa dZA\n", },

/*
 * Floating point conversions.
 */
/* int in memory -> double: load to A, NLZ */
{ SCONV,	INCREG,
	SOREG|SNAME,	TWORD,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	lda AL\n"
		"	nlz 020\n", },

/* long in memory -> double: Zm zzzcode handles 32-bit conversion */
{ SCONV,	INCREG,
	SOREG|SNAME,	TLONG|TULONG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"Zm", },

/* double -> int in A: DNZ */
{ SCONV,	INAREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SAREG,	TWORD,
		NEEDS(NREG(A,1), NLEFT(RegADT), NRES(RegA)),	RESC1,
		"	dnz -020\n", },

/* double -> long: DNZ to int, sign-extend to 32-bit AD */
{ SCONV,	INBREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NLEFT(RegADT), NRES(RegAD)),	RESC1,
		"	dnz -020\n"
		"	copy sa dd\n"
		"	rclr da\n"
		"	bskp zro 070 dd\n"
		"	  radd cm1 cld ad1 sa da\n", },

/* double in memory -> double in FP reg: load via LDF */
{ SCONV,	INCREG,
	SOREG|SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL\n", },

/* float -> float (same format, no-op) */
{ SCONV,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RLEFT,
		"", },

/* word ptr to word ptr (int/struct/union pointer casts - no-op) */
{ PCONV,	INAREG,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RLEFT,
		"",	},

/* char ptr to char ptr */
{ PCONV,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RLEFT,
		"",	},

/* char ptr to word ptr */
{ PCONV,	INAREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TPOINT|TWORD,
		NEEDS(NREG(A, 1)),	RESC1,
		"	copy sZI dA1 # cp2wp\n",	},

/* word ptr / int to char ptr: T=word_addr, X=0 */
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
{ EQ,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

{ NE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

{ LT,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

{ LE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

{ GT,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

{ GE,	FOREFF|FORCC,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME|SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNOP,
		"	fsb AR	# fp cmp\nZw", },

/*
 * logops
 */
/* char ptr EQ/NE: convert to scalar byte addrs, compare */
{ EQ,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

{ NE,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

/* char pointer null check: test word address (MSW) only */
{ EQ,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,	TANY,
		0,	RNOP,
		"ZF", },

{ NE,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL eql 0\n	  jmp i [.word LC ]\nZq", },

{ EQ,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SZERO,	TANY,
		0,	RNOP,
		"ZF",	},

{ EQ,	FOREFF,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RNOP,
		"	skp dAL ueq sAR\n	  jmp i [.word LC ]\nZq", },

{ EQ,	FOREFF,
	SBREG,	TLONG|TULONG,
	SZERO,	TANY,
		NEEDS(NREG(A,1)),	RNOP,
		"	copy sZD dA1\n"
		"	rora sZd dA1\n"
		"	skp dA1 ueq 0\n"
		"	  jmp i [.word LC ]\nZq", },

{ NE,	FOREFF,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RNOP,
		"	skp dAL eql sAR\n	  jmp i [.word LC ]\nZq", },

/* NE with zero: avoid loading constant into register for != 0 test */
{ NE,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL eql 0\n	  jmp i [.word LC ]\nZq", },

{ NE,	FOREFF,
	SBREG,	TLONG|TULONG,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL ueq 0\n"
		"	skp dUL eql 0\n"
		"	  jmp i [.word LC ]\nZq", },

/* GE signed: skip if NOT(a >= b) = skip if a < b */
{ GE,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAL lst sAR\n	  jmp i [.word LC ]\nZq", },

{ GE,	FOREFF,
	SBREG,	TLONG,
	SZERO,	TANY,
		0,	RNOP,
		"	bskp one 0170 da\n	  jmp i [.word LC ]\nZq", },

/*
 * Long (32-bit) ordered comparison templates.
 * Operands arrive as UMUL(OREG, LONG), backend sees as SOREG TLONG.
 * NEEDS constraints force loading into register pairs AD (left) and
 * TX (right).  ZJ calls twolcomp() which emits a 3-SKP sequence
 * comparing high then low words.
 */

/* LT: signed less than */
{ LT,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* LE: signed less than or equal */
{ LE,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GT: signed greater than */
{ GT,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GE: signed greater than or equal */
{ GE,	FOREFF,
	SBREG,	TLONG,
	SBREG,	TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULT: unsigned less than */
{ ULT,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULE: unsigned less than or equal */
{ ULE,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGT: unsigned greater than */
{ UGT,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGE: unsigned greater than or equal */
{ UGE,	FOREFF,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* Fix #48: EQ for long types via twolcomp() */
{ EQ,	FOREFF,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* Fix #48: NE for long types via twolcomp() */
{ NE,	FOREFF,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* LE signed: skip if NOT(a <= b) = skip if b < a */
{ LE,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAR lst sAL\n	  jmp i [.word LC ]\nZq", },

/* LT signed: skip if NOT(a < b) = skip if a >= b */
{ LT,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAL gre sAR\n	  jmp i [.word LC ]\nZq", },

/* GT signed: skip if NOT(a > b) = skip if b >= a */
{ GT,	FOREFF,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		0,	RNOP,
		"	skp dAR gre sAL\n	  jmp i [.word LC ]\nZq", },

/* ULE unsigned: skip if NOT(a <= b) = skip if b < a (unsigned) */
{ ULE,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAR mlst sAL\n	  jmp i [.word LC ]\nZq", },

/* ULT unsigned: skip if NOT(a < b) = skip if a >= b (unsigned) */
{ ULT,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAL mgre sAR\n	  jmp i [.word LC ]\nZq", },

/* UGT unsigned: skip if NOT(a > b) = skip if b >= a (unsigned) */
{ UGT,	FOREFF,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		0,	RNOP,
		"	skp dAR mgre sAL\n	  jmp i [.word LC ]\nZq", },

/* char pointer */
{ OPLOG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RNOP,
		"Zv", },

/* UGE unsigned: skip if NOT(a >= b) = skip if a < b (unsigned) */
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

{ ULT,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAL mgre sAR\n	  jmp i [.word LC ]\nZq", },

{ ULE,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAR mlst sAL\n	  jmp i [.word LC ]\nZq", },

{ UGT,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAR mgre sAL\n	  jmp i [.word LC ]\nZq", },

{ UGE,	FOREFF,
	SAREG,	TPOINT,
	SAREG,	TPOINT,
		0,	RNOP,
		"	skp dAL mlst sAR\n	  jmp i [.word LC ]\nZq", },

/*
 * All ASSIGN entries.
 */
/* SNAME charptr = SNAME charptr: word copy (no BREG needed) */
{ ASSIGN,	FOREFF,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1)),	RNOP,
		"	lda AR\n	sta AL\n"
		"	lda UR\n	sta UL\nZq", },

/* reg->mem for char pointers (NEVER(RegD): ZK uses D as scratch for TX conflict) */
{ ASSIGN,	FOREFF|INBREG,
	SNAME|SOREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,		TPTRTO|TCHAR|TUCHAR,
		NEEDS(NEVER(RegD)),	RDEST,
		"ZK", },

/* 0->mem for char pointer (2 words: word addr + byte offset) */
{ ASSIGN,	FOREFF,
	SNAME|SOREG,	TPTRTO|TCHAR|TUCHAR,
	SZERO,		TANY,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"	stz AL\n	stz UL	# 0->mem charptr\n", },

/* reg->mem for int */
{ ASSIGN,	FOREFF,
	SNAME|SOREG,	TWORD|TPOINT,
	SZERO,		TWORD|TPOINT,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"	stz AL		# 0->mem int\n", },

/* reg->mem for int */
{ ASSIGN,	INAREG|FOREFF,
	SNAME|SOREG,	TWORD|TPOINT,
	SAREG,		TWORD|TPOINT,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RDEST,
		"	Ze AL		# reg-mem int \n", },

/* char ptr to char ptr (may need AD<->TX move) */
{ ASSIGN,	FOREFF|INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RDEST,
		"ZY", },

/* reg->mem for char on word-addressed stack (B-relative only) */
{ ASSIGN,	FOREFF|INAREG,
	SSOREG,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NOLEFT(RegA), NOLEFT(RegD), NOLEFT(RegT), NOLEFT(RegX),
		    NOLEFT(RegAD), NOLEFT(RegADT), NOLEFT(RegTX),
		    NORIGHT(RegD)),	RDEST,
		"	Ze AL		# reg-mem char\n", },

/* store char to global NAME (byte-packed via Zc zzzcode) */
{ ASSIGN,	FOREFF,
	SNAME,	TCHAR|TUCHAR,
	SZERO,	TCHAR|TUCHAR,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RNOP,
		"Zc", },

{ ASSIGN,	FOREFF|INAREG,
	SNAME,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NORIGHT(RegD), NOLEFT(RegA),
		    NOLEFT(RegD), NOLEFT(RegT)),	RDEST,
		"Zc", },

/* reg->mem for char (byte pointer via TX) */
{ ASSIGN,	FOREFF|INAREG,
	SNAME|SOREG,	TCHAR|TUCHAR,
	SAREG,		TCHAR|TUCHAR,
		NEEDS(NLEFT(RegTX), NRIGHT(RegA)),	RDEST,
		"ZS\n", },

/* reg->mem for int */
{ ASSIGN,	FOREFF,
	SOREG,	TWORD|TPOINT,
	SAREG,	TWORD|TPOINT,
		NEEDS(NORIGHT(RegD)),	RDEST,
		"	Ze AL\n", },

/* reg->reg for int */
{ ASSIGN,	FOREFF|INAREG,
	SAREG,	TWORD|TPOINT,
	SAREG,	TWORD|TPOINT,
		0,	RDEST,
		"	copy sAR dAL\n", },


/* reg->mem for (u)long (AD via std, TX via stt+stx) */
{ ASSIGN,	INBREG|FOREFF,
	SNAME|SOREG,	TLONG|TULONG,
	SBREG,		TLONG|TULONG,
		0,	RDEST,
		"ZK		# reg-mem long\n", },

/* reg->reg for (u)long */
{ ASSIGN,	FOREFF|INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RDEST,
		"	copy sAR dAL\n	copy sUR dUL\n", },
/* FP reg->mem (store TAD to stack via STF) */
{ ASSIGN,	INCREG|FOREFF,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NRIGHT(RegADT)),	RDEST,
		"	stf AL		# fp store oreg\n", },

/* FP reg->global (store TAD to NAME via STF indirect) */
{ ASSIGN,	INCREG|FOREFF,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NRIGHT(RegADT)),	RDEST,
		"	stf AL		# fp store name\nZq", },

/* FP reg->reg (no-op, only one CREG) */
{ ASSIGN,	INCREG|FOREFF,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RDEST,
		"", },

/*
 * LEAF type movements.
 */
/* constant -> B */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1), NRES(RegTX)),	RESC1,
		"ZM", },

/* small constant -> Areg (uses saa for 0-255, lda for negative) */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCCON,	TWORD|TCHAR|TUCHAR|TPOINT,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"Zl		# opltype char con\n", },

/* constant -> Areg */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCON,	TWORD|TCHAR|TUCHAR|TPOINT,
		NEEDS(NREG(A,1), NEVER(RegD)),	RESC1,
		"	ldZA AR		# opltype\n", },

/* Fix #44: long constant -> Areg (32-bit int constants like -32768) */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SCON,	TLONG|TULONG,
		NEEDS(NREG(A,2), NRES(RegA), NEVER(RegD)),	RESC1,
		"	ldZA UR		# long con upper\n"
		"	copy sa dd\n"
		"	ldZA AR		# long con lower\n", },

/* Reg -> Reg (A class) */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SAREG,	TWORD|TPOINT,
		XSL(A),	RESC1,
		"	copy sAL dA1\n", },

/* A-Reg -> Reg (B class) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SAREG,	TWORD|TPOINT,
		NEEDS(NREG(B,1)),	RESC1,
		"	copy sAL dA1\n	rclr dU1\n", },

/* NAME char -> Reg: byte-packed access via Zb zzzcode */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SNAME,	TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"Zb", },

/* OREG -> Reg (A class) */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SAREG|SOREG,	TWORD|TPOINT|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"Zf	ldZA AL		# opltype oreg\n", },

/* NAME -> Reg (A class) for globals/statics */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SNAME,	TWORD|TPOINT,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"	ldZA AL		# opltype name\n", },

/* OREG -> B for charptr */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* OREG -> Breg (AD via ldd, TX via ldt+ldx) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SOREG,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* TXreg -> TXreg ??? */
{ OPLTYPE,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RLEFT,
		"", },

/* Breg -> Breg */
{ OPLTYPE,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B)),	RESC1,
		"	copy sAL dA1\n	copy sUL dU1\n", },

/* long constant -> Breg (AD or TX based on allocation) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZyZq", },

/* NAME -> Breg for long globals/statics (AD via ldd, TX via ldt+ldx) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* NAME -> TX for global/static char pointers */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1), NRES(RegTX)),	RESC1,
		"ZH", },
/*
 * Floating point load/store (CLASSC = RegADT triple)
 */
/* OREG -> Creg (load FP from stack) */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load oreg\n", },

/* NAME -> Creg (load FP from global/static) */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load name\nZq", },

/* Creg -> Creg (register copy, no-op since only one CREG) */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		0,	RLEFT,
		"", },

/* FP constant -> Creg (load from static label) */
{ OPLTYPE,	INCREG,
	SANY,	TANY,
	SCON,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NRES(RegADT)),	RESC1,
		"	ldf AL		# fp load const\nZq", },

/*
 * Arithmetics
 */

/* char pointer add one: normalize via cptr_add */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		NEEDS(NLEFT(RegTX)),	RLEFT,
		"	saa 01\n"
		"	jpl i [.word cptr_add ]\n", },

/* char pointer add const in reg: normalize via cptr_add */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NLEFT(RegTX), NRIGHT(RegA)),	RLEFT,
		"	jpl i [.word cptr_add ]\n", },

/* any pointer add small constant (-128..127) */
{ PLUS,		INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NEEDS(NEVER(RegD)),	RLEFT,
		"	aaZD CR\n", },

/* any pointer add large constant (outside -128..127) */
{ PLUS,		INAREG,
	SAREG,	TPOINT|TWORD,
	SCON,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	add AR\nZq", },

/* char pointer on stack plus 1: normalize via cptr_add */
{ PLUS,	FOREFF,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TANY,
		0,	RLEFT,
		"Zf	ldt AL\n"
		"	ldx UL\n"
		"	saa 01\n"
		"	jpl i [.word cptr_add ]\n"
		"	stt AL\n"
		"	stx UL\n", },

/* any other pointer on stack plus 1 */
{ PLUS,	FOREFF,
	SOREG,	TPOINT,
	SONE,	TANY,
		0,	RLEFT,
		"Zf	min AL	# int *\n", },

/* charptr diff: byte count from two LONG OREGs (via Zr) */
{ MINUS,	INAREG,
	SSOREG,	TLONG|TULONG,
	SSOREG,	TLONG|TULONG,
		NEEDS(NREG(A, 1), NRES(RegA)),	RESC1,
		"Zr", },

/* any pointer in reg sub small constant */
{ MINUS,	INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NEEDS(NEVER(RegD)),	RLEFT,
		"	aaZD -(CR)\n", },

/* any pointer sub large constant (outside -128..127) */
{ MINUS,	INAREG,
	SAREG,	TPOINT|TWORD,
	SCON,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	sub AR\nZq", },

/* char pointer sub 1: normalize via cptr_sub */
{ MINUS,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		NEEDS(NLEFT(RegTX)),	RLEFT,
		"	saa 01\n"
		"	jpl i [.word cptr_sub ]\n", },

/* char pointer sub const in reg */
{ MINUS,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		NEEDS(NRIGHT(RegA), NLEFT(RegTX)),	RLEFT,
		"	jpl i [.word cptr_sub ]\n", },

/* bitwise NOT (one's complement) */
{ COMPL,	INAREG,
	SAREG,	TWORD,
	SANY,	TANY,
		0,	RLEFT,
		"	copy cm1 sAL dAL\n", },

/* long bitwise NOT */
{ COMPL,	INBREG,
	SBREG,	TLONG|TULONG,
	SANY,	TANY,
		0,	RLEFT,
		"	copy cm1 sAL dAL\n"
		"	copy cm1 sUL dUL\n", },

/* negate const in reg */
{ UMINUS,	INAREG,
	SAREG,	TWORD,
	SAREG,	TWORD,
		XSL(A),	RESC1,
		"	radd cm1 cld ad1 sZD dZA\n", },

/* negate long const in reg */
{ UMINUS,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	radd cm1 cld ad1 sd dd\n"
		"	radd cm1 adc sa da\n", },

/* long addition */
{ PLUS,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	radd sUR dUL\n"
		"	radd adc sAR dAL\n", },

/* long subtraction */
{ MINUS,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rsub sUR dUL\n"
		"	radd cm1 adc sAR dAL\n", },

/* long bitwise AND */
{ AND,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rand sAR dAL\n"
		"	rand sUR dUL\n", },

/* long bitwise OR */
{ OR,		INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		0,	RLEFT,
		"	rora sAR dAL\n"
		"	rora sUR dUL\n", },

/* long bitwise XOR */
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
/* FP add: TAD += mem */
{ PLUS,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fad AR		# fp add\n", },

{ PLUS,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fad AR		# fp add name\nZq", },

/* FP subtract: TAD -= mem */
{ MINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fsb AR		# fp sub\n", },

{ MINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fsb AR		# fp sub name\nZq", },

/* FP multiply: TAD *= mem */
{ MUL,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fmu AR		# fp mul\n", },

{ MUL,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fmu AR		# fp mul name\nZq", },

/* FP divide: TAD /= mem */
{ DIV,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fdv AR		# fp div\n", },

{ DIV,		INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SNAME,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	fdv AR		# fp div name\nZq", },

/* FP negate: flip sign bit (bit 15) of T register */
{ UMINUS,	INCREG,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT), NRES(RegADT)),	RLEFT,
		"	bset bcm 0170 dt	# fp negate\n", },

/* Catch the rest */
{ OPSIMP,	INAREG,
	SAREG,	TPOINT|TWORD,
	SAREG,	TPOINT|TWORD,
		0,	RLEFT,
		"	O sAR dAL	# opsimp\n", },

/*
 * MUL/DIV/MOD
 */
/* Int mul */
{ MUL,	INAREG,
	SOREG,	TINT,
	SAREG,	TINT,
		NEEDS(NRIGHT(RegA)),	RRIGHT,
		"Zf	mpy AL\n", },

/* Int mul reg * reg via RMPY: AD = right * left, low 16 in D */
{ MUL,	INAREG,
	SAREG,	TWORD,
	SAREG,	TWORD,
		NEEDS(NLEFT(RegA), NEVER(RegD)),	RLEFT,
		"	rmpy sAR da\n	copy sd da\n", },

/* Signed int division: quotient = AD / divisor */
{ DIV,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
		    NRES(RegA)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n"
		"	rdiv st da\n", },

/* Unsigned int division */
{ DIV,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
		    NRES(RegA)),	RESC1,
		"	rclr da\n"
		"	rdiv st da\n", },

/* Signed int modulo: remainder = AD % divisor */
{ MOD,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TSWORD,
		NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
		    NRES(RegA)),	RESC1,
		"	rclr da\n"
		"	bskp zro 0170 dd\n"
		"	  rdcr da\n"
		"	rdiv st da\n"
		"	copy sd da\n", },

/* Unsigned int modulo */
{ MOD,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TUWORD,
		NEEDS(NREG(A,1), NLEFT(RegD), NRIGHT(RegT),
		    NRES(RegA)),	RESC1,
		"	rclr da\n"
		"	rdiv st da\n"
		"	copy sd da\n", },

/*
 * Long (32-bit) division and modulo via helper functions.
 * Input: AD = dividend (A=MSW, D=LSW), TX = divisor (T=MSW, X=LSW)
 * Output: AD = result (A=MSW, D=LSW)
 */
/* long mod: signed and unsigned */
{ MOD,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __lrem ]\n", },

/* long div: signed and unsigned */
{ DIV,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __ldiv ]\n", },

/*
 * Indirections
 */
{ UMUL,	INAREG,
	SBREG,	TPTRTO|TUCHAR,
	SOREG,	TUCHAR,
		NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
		    NEVER(RegA), NLEFT(RegTX)), RESC1,
		"ZR\n", },

{ UMUL,	INAREG,
	SBREG,	TPTRTO|TCHAR,
	SOREG,	TCHAR,
		NEEDS(NREG(A, 2), NRES(RegA),
		    NSL(A), NEVER(RegA), NEVER(RegD), NLEFT(RegTX)), RESC1,
		"ZR\n"
		"	saZa 0377\n"
		"	bskp zro 070 A1\n"
		"	  radd cm1 sZa dZA\n", },

{ UMUL,	INAREG,
	SANY,	TANY,
	SOREG,	TPOINT|TWORD,
		NEEDS(NREG(A, 1), NSL(A), NLEFT(RegX), NEVER(RegD)), RESC1,
		"	ldZA AR		# umul\n", },

{ UMUL,	INBREG,
	SAREG,	TPOINT|TWORD,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegX), NRES(RegTX)),	RESC1,
		"	ldt AL\n	ldx UL	# umul charptr\n", },

/* *double - load 3 words (FP) via LDF */
{ UMUL,	INCREG,
	SANY,	TANY,
	SOREG,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NREG(C,1), NSL(C), NRES(RegADT)),	RESC1,
		"	ldf AR		# umul float\n", },

/* *(u)long - load 2 words into result BREG pair */
{ UMUL,	INBREG,
	SAREG,	TPOINT|TLONG|TULONG,
	SOREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegX)),	RESC1,
		"Zh		# umul long\n", },

/*
 * Long signed multiply via __lmul helper.
 * Input: AD = left (A=MSW, D=LSW), TX = right (T=MSW, X=LSW)
 * Output: AD = result (A=MSW, D=LSW)
 */
{ MUL,	INBREG,
	SBREG,	TLONG|TULONG,
	SBREG,	TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RLEFT,
		"	jpl i [.word __lmul ]\n", },

/*
 * Subroutine calls.
 */

{ CALL,		FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

{ UCALL,	FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

{ CALL,		FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ UCALL,	FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ CALL,		INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

{ UCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

{ CALL,		INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ UCALL,	INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ CALL,		INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

{ UCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

{ CALL,		INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]\n", },

{ UCALL,	INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]\n", },

{ CALL,		INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ UCALL,	INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ CALL,		INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ UCALL,	INBREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ CALL,		INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]	# scon d\n", },

{ UCALL,	INBREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(B),	RESC1,
		"	jpl i [.word CL]	# u scon d\n", },

/* FP-returning call (direct) */
{ CALL,		INCREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	jpl i [.word CL]	# fp call\n", },

{ UCALL,	INCREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	jpl i [.word CL]	# fp ucall\n", },

/* FP-returning call (indirect via fn ptr) */
{ CALL,		INCREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0	# fp call indirect\n", },

{ UCALL,	INCREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(C),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0	# fp ucall indirect\n", },

/* struct-returning call (direct), result ptr in A */
{ USTCALL,	INAREG,
	SCON,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	jpl i [.word CL]\n", },

/* struct-returning call (indirect via fn ptr), result ptr in A */
{ USTCALL,	INAREG,
	SAREG,	TANY,
	SANY,	TANY,
		XSL(A),	RESC1,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

/* struct-returning call (direct), result discarded */
{ USTCALL,	FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	0,
		"	jpl i [.word CL]\n", },

/* struct-returning call (indirect), result discarded */
{ USTCALL,	FOREFF,
	SAREG,	TANY,
	SANY,	TANY,
		0,	0,
		"	copy sAL dx\n"
		"	jpl ,x 0\n", },

{ GOTO,		FOREFF,
	SCON,	TANY,
	SANY,	TANY,
		0,	RNOP,
		"	jmp i [.word LL ]\n", },

/* struct arg: copy struct to outgoing arg area */
{ FUNARG,	FOREFF,
	SAREG,	TANY,
	SANY,	TSTRUCT,
		NEEDS(NLEFT(RegA), NEVER(RegX)),	RNULL,
		"ZO", },

{ FUNARG,	FOREFF,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SANY,	TPTRTO|TCHAR|TUCHAR,
		0,	RNULL,
		"ZC", },

{ FUNARG,	FOREFF,
	SBREG,	TLONG|TULONG,
	SANY,	TLONG|TULONG,
		0,	RNULL,
		"ZC", },

{ FUNARG,	FOREFF,
	SCREG,	TFLOAT|TDOUBLE|TLDOUBLE,
	SANY,	TFLOAT|TDOUBLE|TLDOUBLE,
		NEEDS(NLEFT(RegADT)),	RNULL,
		"Zp", },

{ FUNARG,	FOREFF,
	SAREG,	TWORD|TPOINT,
	SANY,	TWORD|TPOINT,
		NOTL,	RNULL,
		"ZB", },

/* have char separate to avoid conflict with char pointers */
{ FUNARG,	FOREFF,
	SAREG,	TCHAR|TUCHAR,
	SANY,	TCHAR|TUCHAR,
		NOTL,	RNULL,
		"ZB", },

/* long left shift by constant */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad zin ZG\n", },

/* long left shift by variable (helper function) */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __llsh ]\n", },

/* long left shift by variable from stack (helper function) */
{ LS,	INBREG,
	SBREG,	TLONG|TULONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __llsh ]\n", },

/* long right shift signed by constant (arithmetic) */
{ RS,	INBREG,
	SBREG,	TLONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad Zg\n", },

/* long right shift unsigned by constant (logical, zero fill) */
{ RS,	INBREG,
	SBREG,	TULONG,
	SCON,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	sad zin Zg\n", },

/* long right shift signed by variable (helper function) */
{ RS,	INBREG,
	SBREG,	TLONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __lrsh ]\n", },

/* long right shift signed by variable from stack (helper function) */
{ RS,	INBREG,
	SBREG,	TLONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __lrsh ]\n", },

/* long right shift unsigned by variable (helper function) */
{ RS,	INBREG,
	SBREG,	TULONG,
	SAREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"	copy sAR dt\n	jpl i [.word __lursh ]\n", },

/* long right shift unsigned by variable from stack (helper function) */
{ RS,	INBREG,
	SBREG,	TULONG,
	SOREG,	TANY,
		NEEDS(NLEFT(RegAD)),	RLEFT,
		"Zj	ldt AR\n	jpl i [.word __lursh ]\n", },

/* left shift by 1 */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SONE,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin ZG\n", },

/* left shift by constant */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin ZG\n", },

/* left shift by variable (helper function) */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __lsh ]\n", },

/* right shift signed by constant (arithmetic) */
{ RS,	INAREG,
	SAREG,	TSWORD,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL Zg\n", },

/* right shift unsigned by constant (logical, zero fill) */
{ RS,	INAREG,
	SAREG,	TUWORD,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	RLEFT,
		"	shAL zin Zg\n", },

/* right shift signed by variable (helper function) */
{ RS,	INAREG,
	SAREG,	TSWORD,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __rsh ]\n", },

/* right shift unsigned by variable (helper function) */
{ RS,	INAREG,
	SAREG,	TUWORD,
	SAREG,	TANY,
		NEEDS(NLEFT(RegA), NRIGHT(RegT)),	RLEFT,
		"	jpl i [.word __ursh ]\n", },


# define DF(x) FORREW,SANY,TANY,SANY,TANY,NEEDS(NREWRITE),x,""

{ UMUL, DF( UMUL ), },

{ ASSIGN, DF(ASSIGN), },

/* struct copy: one or both sides are globals (NAME/ICON) */
{ STASG,	FOREFF,
	SNAME,	TANY,
	SCON,	TANY,
		NEEDS(NEVER(RegX)),	0,
		"Zn", },

/* struct copy: global = local/reg (NAME dest, addr in A) */
{ STASG,	FOREFF,
	SNAME,	TANY,
	SAREG,	TANY,
		NEEDS(NRIGHT(RegA), NEVER(RegX)),	0,
		"ZU", },

/* struct copy: local = global (OREG dest, NAME src) */
{ STASG,	FOREFF,
	SOREG,	TANY,
	SNAME,	TANY,
		NEEDS(NEVER(RegX)),	0,
		"Zk", },

/* struct assign: dest B-relative, source addr in A reg (caller side) */
{ STASG,	FOREFF,
	SOREG,	TANY,
	SAREG,	TANY,
		NEEDS(NRIGHT(RegA), NEVER(RegX)),	RDEST,
		"ZP", },

/* struct copy: B-to-B (return statement, local struct assign) */
{ STASG,	FOREFF,
	SOREG,	TSTRUCT,
	SOREG,	TANY,
		NEEDS(NEVER(RegA)),	0,
		"ZV", },

/* efcode struct copy: both sides are B-relative OREGs holding pointers */
{ STASG,	FOREFF,
	SOREG,	TWORD,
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
