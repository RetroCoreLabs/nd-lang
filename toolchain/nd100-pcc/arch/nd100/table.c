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

/* word ptr to char ptr */
{ PCONV,	INBREG,
	SAREG,	TPOINT|TWORD,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B, 1)),	RESC1,
		"	rclr dU1\n	copy sAL dA1\n",	},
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

{ NE,	FOREFF,
	SBREG,	TLONG|TULONG,
	SZERO,	TANY,
		0,	RNOP,
		"	skp dAL ueq 0\n"
		"	skp dUL eql 0\n"
		"	  jmp i [.word LC ]\nZq", },

/* Fix #44: Catch-all EQ template for long comparisons with constants */
{ EQ,	FOREFF,
	SANY,	TLONG|TULONG,
	SANY,	TLONG|TULONG,
		NEEDS(NREG(B,2), NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"	copy sL_H dA\n"
		"	copy sL_L dd\n"
		"	copy sR_H dt\n"
		"	copy sR_L dx\n"
		"	rsub sD da\n"
		"	rsub sX dd\n"
		"	rora da\n"
		"	skp da ueq 0\n"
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

/* Fix #47: Long (32-bit) comparison templates
   32-bit comparisons must be split into pairs of 16-bit comparisons via twolcomp().
   Load memory-based longs (OREG) into register pairs (AD for left, TX for right),
   then call ZJ which invokes twolcomp() to compare low then high words.
*/

/* Fix #50: Long comparisons using register pair constraints
   Use SANY with specific register constraints to force loading into register pairs.
*/

/* LT: signed less than - local long variables (PTR|TLONG) */
{ LT, FOREFF,
	SOREG, TLONG|PTR,
	SOREG, TLONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* LE: signed less than or equal - local long variables */
{ LE, FOREFF,
	SOREG, TLONG|PTR,
	SOREG, TLONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GT: signed greater than - local long variables */
{ GT, FOREFF,
	SOREG, TLONG|PTR,
	SOREG, TLONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GE: signed greater than or equal - local long variables */
{ GE, FOREFF,
	SOREG, TLONG|PTR,
	SOREG, TLONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULT: unsigned less than - local long variables */
{ ULT, FOREFF,
	SOREG, TULONG|PTR,
	SOREG, TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULE: unsigned less than or equal - local long variables */
{ ULE, FOREFF,
	SOREG, TULONG|PTR,
	SOREG, TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGT: unsigned greater than - local long variables */
{ UGT, FOREFF,
	SOREG, TULONG|PTR,
	SOREG, TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGE: unsigned greater than or equal - local long variables */
{ UGE, FOREFF,
	SOREG, TULONG|PTR,
	SOREG, TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* Fallback templates for pure TLONG/TULONG (non-local) operands */

/* LT: signed less than */
{ LT, FOREFF,
	SOREG, TLONG,
	SOREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ LT, FOREFF,
	SBREG, TLONG,
	SBREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* LE: signed less than or equal */
{ LE, FOREFF,
	SOREG, TLONG,
	SOREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ LE, FOREFF,
	SBREG, TLONG,
	SBREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GT: signed greater than */
{ GT, FOREFF,
	SOREG, TLONG,
	SOREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ GT, FOREFF,
	SBREG, TLONG,
	SBREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* GE: signed greater than or equal - pure TLONG operands */
{ GE, FOREFF,
	SOREG, TLONG,
	SOREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ GE, FOREFF,
	SBREG, TLONG,
	SBREG, TLONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULT: unsigned less than */
{ ULT, FOREFF,
	SOREG, TULONG,
	SOREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ ULT, FOREFF,
	SBREG, TULONG,
	SBREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* ULE: unsigned less than or equal */
{ ULE, FOREFF,
	SOREG, TULONG,
	SOREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ ULE, FOREFF,
	SBREG, TULONG,
	SBREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGT: unsigned greater than */
{ UGT, FOREFF,
	SOREG, TULONG,
	SOREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ UGT, FOREFF,
	SBREG, TULONG,
	SBREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* UGE: unsigned greater than or equal */
{ UGE, FOREFF,
	SOREG, TULONG,
	SOREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ UGE, FOREFF,
	SBREG, TULONG,
	SBREG, TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* EQ: equal - local long variables */
{ EQ, FOREFF,
	SOREG, TLONG|TULONG|PTR,
	SOREG, TLONG|TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"	rsub sD da	# compute diff of low words\n"
		"	rsub sX dd	# 32-bit subtract\n"
		"	rora da		# combine into single value\n"
		"	skp da ueq 0\n	  jmp i [.word LC ]\nZq", },

/* EQ: equal - pure TLONG/TULONG */
{ EQ, FOREFF,
	SOREG, TLONG|TULONG,
	SOREG, TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"	rsub sD da	# compute diff of low words\n"
		"	rsub sX dd	# 32-bit subtract\n"
		"	rora da		# combine into single value\n"
		"	skp da ueq 0\n	  jmp i [.word LC ]\nZq", },

{ EQ, FOREFF,
	SBREG, TLONG|TULONG,
	SBREG, TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"	rsub sD da	# compute diff of low words\n"
		"	rsub sX dd	# 32-bit subtract\n"
		"	rora da		# combine into single value\n"
		"	skp da ueq 0\n	  jmp i [.word LC ]\nZq", },

/* NE: not equal - local long variables */
{ NE, FOREFF,
	SOREG, TLONG|TULONG|PTR,
	SOREG, TLONG|TULONG|PTR,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

/* NE: not equal - pure types */
{ NE, FOREFF,
	SOREG, TLONG|TULONG,
	SOREG, TLONG|TULONG,
		NEEDS(NLEFT(RegAD), NRIGHT(RegTX)),	RNOP,
		"ZJ", },

{ NE, FOREFF,
	SBREG, TLONG|TULONG,
	SBREG, TLONG|TULONG,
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

/* Fix #45: Pointer comparison operators (register vs register, non-char pointers)
   Use SAREG for both operands to match pointer-to-int, pointer-to-struct, etc.
   Exclude char pointer templates which use SBREG. */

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
/* reg->mem for char pointers */
{ ASSIGN,	FOREFF|INBREG,
	SNAME|SOREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,		TPTRTO|TCHAR|TUCHAR,
		0,	RDEST,
		"ZK", },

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

/* char ptr to char ptr */
{ ASSIGN,	FOREFF|INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
		0,	RDEST,
		"", },

/* reg->mem for char on word-addressed stack (B-relative only) */
{ ASSIGN,	FOREFF|INAREG,
	SSOREG,	TCHAR|TUCHAR,
	SAREG,	TCHAR|TUCHAR,
		NEEDS(NOLEFT(RegA), NOLEFT(RegD), NOLEFT(RegT), NOLEFT(RegX),
		    NOLEFT(RegAD), NOLEFT(RegADT), NOLEFT(RegTX),
		    NORIGHT(RegD)),	RDEST,
		"	Ze AL		# reg-mem char\n", },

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
/*
 * LEAF type movements.
 */
/* constant -> B */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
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

/* OREG -> Reg (A class) */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SAREG|SOREG,	TWORD|TPOINT|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"	ldZA AL		# opltype oreg\n", },

/* NAME -> Reg (A class) for globals/statics */
{ OPLTYPE,	INAREG,
	SANY,	TANY,
	SNAME,	TWORD|TPOINT|TCHAR|TUCHAR,
		NEEDS(NREG(A, 1), NEVER(RegD)),	RESC1,
		"	ldZA AL		# opltype name\n", },

/* OREG -> B */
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

/* long constant -> ADreg */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SCON,	TLONG|TULONG,
		NEEDS(NREG(B,1), NRES(RegAD)),	RESC1,
		"	lda UR\n"
		"	copy sa dd\n"
		"	lda AR\n", },

/* NAME -> Breg for long globals/statics (AD via ldd, TX via ldt+ldx) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TLONG|TULONG,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },

/* NAME -> Breg for global/static char pointers (TX via ldt+ldx) */
{ OPLTYPE,	INBREG,
	SANY,	TANY,
	SNAME,	TPTRTO|TCHAR|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ZH", },
/*
 * Arithmetics
 */

/* char pointer add one */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		0,	RLEFT,
		"rinc dx\n", },

/* char pointer add const in reg */
{ PLUS,		INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SAREG,	TWORD,
		0,	RLEFT,
		"	radd sAR dUL\n", },

/* any pointer add small constant (-128..127) */
{ PLUS,		INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NOTL,	RLEFT,
		"	aaZD CR\n", },

/* char pointer on stack plus 1 */
{ PLUS,	FOREFF,
	SOREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TANY,
		NEEDS(NLEFT(RegX)),	RLEFT,
		"	min UL 	# char *\n", },

/* any other pointer on stack plus 1 */
{ PLUS,	FOREFF,
	SOREG,	TPOINT,
	SONE,	TANY,
		NEEDS(NLEFT(RegX)),	RLEFT,
		"	min AL	# int *\n", },

/* any pointer in reg sub small constant */
{ MINUS,	INAREG,
	SAREG,	TPOINT|TWORD,
	S8BIT,	TWORD,
		NOTL,	RLEFT,
		"	aaZD -(CR)\n", },

/* char pointer sub const */
{ MINUS,	INBREG,
	SBREG,	TPTRTO|TCHAR|TUCHAR,
	SONE,	TWORD,
		0,	RLEFT,
		"	rdcr dAL\n	rinc dUL\n", },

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

/* negate const in reg */
{ UMINUS,	INAREG,
	SAREG,	TWORD,
	SAREG,	TWORD,
		XSL(A),	RESC1,
		"	radd cm1 cld ad1 sZD dZA\n", },

/* negate long const in reg */
{ UMINUS,	INBREG,
	SBREG,	TLONG,
	SBREG,	TLONG,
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
		"	mpy AL\n", },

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

/* long mod */
{ MOD,	INBREG,
	SBREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NREG(B,1)),	RLEFT,
		"ldt AR\n"
		"ldx UR\n"
		"	jpl i [.word ulrem]\n", },

{ MOD,	INBREG,
	SBREG,	TULONG,
	SOREG,	TULONG,
		NEEDS(NREG(B,1)),	RLEFT,
		"ldt AR\n"
		"ldx UR\n"
		"	jpl i [.word ulrem]\n", },

{ MOD,	INBREG,
	SOREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NREG(B,1)),	RRIGHT,
		"ldt AL\n"
		"ldx UL\n"
		"	jpl i [.word ulrem2]\n", },

/* long div */
{ DIV,	INBREG,
	SBREG,	TULONG,
	SOREG,	TULONG,
		NEEDS(NREG(B,1)),	RLEFT,
		"ldt AR\n"
		"ldx UR\n"
		"	jpl i [.word uldiv]\n", },

{ DIV,	INBREG,
	SOREG,	TULONG,
	SBREG,	TULONG,
		NEEDS(NREG(B,1)),	RRIGHT,
		"ldt AL\n"
		"ldx UL\n"
		"	jpl i [.word uldiv2]\n", },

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
	SOREG,	TPTRTO|TUCHAR,
		NEEDS(NREG(B,1)),	RESC1,
		"ldt AL\n	ldx UL # umul d\n", },

/* *(u)long - use ldd to load 2 words */
{ UMUL,	INBREG,
	SAREG,	TPOINT|TLONG|TULONG,
	SOREG,	TLONG|TULONG,
		NEEDS(NREG(B,1), NSL(B), NLEFT(RegX)),	RESC1,
		"	ldd AR		# umul long\n", },

/* Fix #49: Long signed multiply via __lmul helper
   Input: AD = left (A=MSW, D=LSW), TX = right (T=MSW, X=LSW)
   Output: AD = result (A=MSW, D=LSW) */
{ MUL,	INBREG,
	SBREG,	TLONG,
	SBREG,	TLONG,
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

/* left shift by 1 */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SONE,	TANY,
		NEEDS(NOLEFT(RegX)),	RLEFT,
		"	shAL zin ZG\n", },

/* left shift by constant */
{ LS,	INAREG,
	SAREG,	TWORD|TPOINT,
	SCON,	TANY,
		NEEDS(NOLEFT(RegX)),	RLEFT,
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
		NEEDS(NOLEFT(RegX)),	RLEFT,
		"	shAL Zg\n", },

/* right shift unsigned by constant (logical, zero fill) */
{ RS,	INAREG,
	SAREG,	TUWORD,
	SCON,	TANY,
		NEEDS(NOLEFT(RegX)),	RLEFT,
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
