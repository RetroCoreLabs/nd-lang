/*	$Id: macdefs.h,v 1.20 2023/08/20 15:30:30 ragge Exp $	*/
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

/*
 * Machine-dependent defines for Norsk Data ND100.
 */

/*
 * Convert (multi-)character constant to integer.
 */
#define makecc(val,i)	lastcon = (lastcon<<8)|(val);

/*
 * Storage space requirements
 */
#define SZCHAR		8
#define SZBOOL		8
#define SZINT		16
#define SZFLOAT		48
#define SZDOUBLE	48
#define SZLDOUBLE	48
#define SZLONG		32
#define SZSHORT		16
#define SZLONGLONG	64
#define SZPOINT(t)	((t) == (PTR|CHAR) || (t) == (PTR|UCHAR) ? 32 : 16)

/*
 * .space directive unit size in bits.
 * nd100-as interprets .space N as N words, not bytes.
 */
#define SPACE_UNIT	SZINT

/*
 * Alignment constraints
 */
#define ALCHAR		8
#define ALBOOL		16
#define ALINT		16
#define ALFLOAT		16
#define ALDOUBLE	16
#define ALLDOUBLE	16
#define ALLONG		16
#define ALLONGLONG	16
#define ALSHORT		16
#define ALPOINT		16
#define ALSTRUCT	16
#define ALSTACK		16 

/*
 * Min/max values.
 */
#define	MIN_CHAR	-128
#define	MAX_CHAR	127
#define	MAX_UCHAR	255
#define	MIN_SHORT	-32768
#define	MAX_SHORT	32767
#define	MAX_USHORT	65535
#define	MIN_INT		MIN_SHORT
#define	MAX_INT		MAX_SHORT
#define	MAX_UNSIGNED	MAX_USHORT
#define	MIN_LONG	0x80000000L
#define	MAX_LONG	0x7fffffffL
#define	MAX_ULONG	0xffffffffUL
#define	MIN_LONGLONG	0x8000000000000000LL
#define	MAX_LONGLONG	0x7fffffffffffffffLL
#define	MAX_ULONGLONG	0xffffffffffffffffULL

/* Default char is unsigned */
#define	CHAR_UNSIGNED
#define WORD_ADDRESSED
#define	EXPAND_MNEM_DEFER	/* expand() holds line text; see adrput() */
#define	MYSTOREMOD	/* spill slots are OREGs, see storemod() in local2.c */
#define STACK_DOWN	/* nd100 stack grows downward */
#define	STACK_TYPE	INT	/* type for accessing stack */
#define	BOOL_TYPE	UCHAR
#define	MYALIGN		/* provide private alignment function */
#undef	FIELDOPS	/* no bit-field instructions */
#define TARGET_ENDIAN	TARGET_BE
#define	AUTOINIT	96	/* 6 words: B-1 NNN, B-2 pad, B-3..B-5 far scratch, B-6 _ovno; vars at B-7 */
#define	ARGINIT		32	/* start args two word above B */
#define FINDMOPS		/* cannot in/decrement memory directly. */

/*
 * Use large-enough types.
 */
typedef	long CONSZ;
typedef	unsigned long U_CONSZ;
typedef long OFFSZ;

#define CONFMT	"0%lo"		/* format for printing constants */
#define LABFMT	"L%d"		/* format for printing labels */
#define	STABLBL	"LL%d"		/* format for stab (debugging) labels */

/* Definitions mostly used in pass2 */

#define BYTEOFF(x)	((x)&01)
#define wdal(k)		(BYTEOFF(k)==0)

#define	szty(t)	((t) == FLOAT || (t) == DOUBLE || (t) == LDOUBLE ? 3 : \
	((t) == LONGLONG || (t) == ULONGLONG) ? 4 : \
	((t) == (PTR|CHAR) || (t) == (PTR|UCHAR)) ? 2 : \
	((t) == LONG || (t) == ULONG) ? 2 : 1)

/*
 * The ND100 has three register classes.
 * Register 5 is FP, SP is in memory.
 *
 * A is all regs.
 * B is long (AD/TX)
 * C is float (ADT)
 * D is char * (TX)
 */
#define	RegA	0
#define	RegD	1
#define	RegT	2
#define	RegX	3
#define	RegL	4
#define	RegB	5
#define	RegP	6
#define	RegAD	7
#define	RegADT	8
#define	RegTX	9

#define	MAXREGS	10

#define	RSTATUS	\
	SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG,	\
	0, 0, 0, SBREG|TEMPREG, SCREG|TEMPREG, SBREG|TEMPREG,
	

#define	ROVERLAP \
	{ RegAD, RegADT, -1 }, { RegAD, RegADT, -1 }, \
	{ RegTX, RegADT, -1 }, { RegTX, -1 }, { -1 }, { -1 }, { -1 }, \
	{ RegA, RegD, RegADT, -1 }, \
	{ RegA, RegD, RegT, RegAD, RegTX, -1 }, { RegT, RegX, RegADT, -1 }

/* Return a register class based on the type of the node */
/* XXX - char * */
#define PCLASS(p) \
	(p->n_type == LONG || p->n_type == ULONG) ? SBREG :  \
	(p->n_type == FLOAT || p->n_type == DOUBLE || \
	 p->n_type == LDOUBLE) ? SCREG : \
	(p->n_type == (PTR|CHAR) || p->n_type == (PTR|UCHAR)) ? SBREG : SAREG

#define	NUMCLASS 	3	/* highest number of reg classes used */

int COLORMAP(int c, int *r);
#define	GCLASS(x) (x < RegAD ? CLASSA : x == RegAD ? CLASSB : \
	x == RegTX ? CLASSB : CLASSC)
#define DECRA(x,y)	(((x) >> (y*6)) & 63)	/* decode encoded regs */
#define	ENCRD(x)	(x)		/* Encode dest reg in n_reg */
#define ENCRA1(x)	((x) << 6)	/* A1 */
#define ENCRA2(x)	((x) << 12)	/* A2 */
#define ENCRA(x,y)	((x) << (6+y*6))	/* encode regs in int */
#define	RETREG(t)	(t==LONG || t==ULONG ? RegAD : \
			 t==FLOAT || t==DOUBLE || t==LDOUBLE ? RegADT : \
			 (t==(PTR|CHAR) || t==(PTR|UCHAR)) ? RegTX : RegA)

#define FPREG	RegB	/* frame pointer, kept in AC3 */
#define STKREG	SP	/* stack pointer */

#define	S8BIT	(MAXSPECIAL+1)	/* argument instructions */
#define	SBOREG	(MAXSPECIAL+2)	/* B-relative OREG (no index reg needed) */

#define NEWPARAMS
#define STAB_LINE_ABSOLUTE

/* ND-100 48-bit floating point format */
#define	NDFLOAT
#define	DEFAULT_FPI_DEFS { &fpi_ndfloat, &fpi_ndfloat, &fpi_ndfloat }

/* bug #131: shared .data labels for the double->fixed scaling constants */
extern int dtofix_lab;
extern int dtofix_lab2;
