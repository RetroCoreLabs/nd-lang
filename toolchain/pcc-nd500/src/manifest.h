static char manifh_sccsid[] = "@(#)manifest.h	4.2	85/11/03	(c) ACE";
/*
 *
 * This source file is part of the ACE Compiler Family.
 * Copyright reserved. This source file, or parts of it, may not
 * be reproduced or transmitted in any form, including reprinting,
 * photocopying of microfilming, or by any means, electronic,
 * mechanical or otherwise, or stored in a retrieval system,
 * or used for any purpose, without the prior written permission
 * of ACE Associated Computer Experts bv.
 * This source file is derived from UNIX System 5.0 (Copyright AT&T)
 *
 * (c) 1985 ACE Associated Computer Experts bv, Amsterdam
 *
 */
/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)manifest.h	3.1	88/08/24
| Function	: manifest constant file for the lex/yacc interface 
| Notes		: 
|		(c) ACE-Associated Computer Experts bv,
|		    Amsterdam.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   typedef union ndu NODE	: Tree nodes structure.
|   typedef unsigned int TWORD	: Word type.
|   typedef unsigned short TSU	: UNUSED.
|   typedef unsigned short TRALL: UNUSED.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	| 05-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 11-FEB 1985	| Steve Marsden	| Move TIC back to iccode.h
|  2.6	| 20-NOV 1985	| Steve Marsden	| Integrate ACE changes.
`---------------------------------------------------------------------------*/
# ifndef MANIFEST_H
# define MANIFEST_H

# include <stdio.h>
/*	manifest constant file for the lex/yacc interface */

#ifndef YACCFILE
# define ERROR 1
# define NAME 2
# define STRING 3
# define ICON 4
# define FCON 5
# define PLUS 6
# define MINUS 8
# define MUL 11
# define AND 14
# define OR 17
# define ER 19
# define QUEST 21
# define COLON 22
# define ANDAND 23
# define OROR 24

/*	special interfaces for yacc alone */
/*	These serve as abbreviations of 2 or more ops:
	ASOP	=, = ops
	RELOP	LE,LT,GE,GT
	EQUOP	EQ,NE
	DIVOP	DIV,MOD
	SHIFTOP	LS,RS
	ICOP	ICR,DECR
	UNOP	NOT,COMPL
	STROP	DOT,STREF

	*/
# define ASOP 25
# define RELOP 26
# define EQUOP 27
# define DIVOP 28
# define SHIFTOP 29
# define INCOP 30
# define UNOP 31
# define STROP 32

/*	reserved words, etc */
# define TYPE 33
# define CLASS 34
# define STRUCT 35
# define RETURN 36
# define GOTO 37
# define IF 38
# define ELSE 39
# define SWITCH 40
# define BREAK 41
# define CONTINUE 42
# define WHILE 43
# define DO 44
# define FOR 45
# define DEFAULT 46
# define CASE 47
# define SIZEOF 48
# define ENUM 49


/*	little symbols, etc. */
/*	namely,

	LP	(
	RP	)

	LC	{
	RC	}

	LB	[
	RB	]

	CM	,
	SM	;

	*/

# define LP 50
# define RP 51
# define LC 52
# define RC 53
# define LB 54
# define RB 55
# define CM 56
# define SM 57
# define ASSIGN 58
# define ASM 59			/* System 5 feature */

#endif

/*	END OF YACC */

/*	left over tree building operators */
# define COMOP 59
# define DIV 60
# define MOD 62
# define LS 64
# define RS 66
# define DOT 68
# define STREF 69
# define CALL 70
# define FORTCALL 73
# define NOT 76
# define COMPL 77
# define INCR 78
# define DECR 79
# define EQ 80
# define NE 81
# define LE 82
# define LT 83
# define GE 84
# define GT 85
# define ULE 86
# define ULT 87
# define UGE 88
# define UGT 89
# define SETBIT 90
# define TESTBIT 91
# define RESETBIT 92
# define ARS 93
# define REG 94
# define OREG 95
# define CCODES 96
# define FREE 97
# define STASG 98
# define STARG 99
# define STCALL 100

/*	some conversion operators */
# define FLD 103
# define SCONV 104
# define PCONV 105
# define PMCONV 106
# define PVCONV 107

/*	special node operators, used for special contexts */
# define FORCE 108
# define CBRANCH 109
# define INIT 110
# define CAST 111
# define EADDR 112	/* effective address */
# define LCALL 113	/* call to C library support routines */
			/* only used in the code generator */
# ifdef CERN
# define CERNCALL 116
# define LAST_OP UNARY CERNCALL	/* last operand */
# else CERN
# define LAST_OP UNARY LCALL	/* last operand */
# endif CERN

/*	node types */
# define LTYPE 02
# define UTYPE 04
# define BITYPE 010

	/* DSIZE is the size of the dope array */
# define DSIZE LAST_OP+1

/*	type names, used in symbol table building */
# define TNULL PTR    /* pointer to UNDEF */
# define TVOID FTN	/* function returning UNDEF (for void) */
# define UNDEF 0
# define FARG 1
# define CHAR 2
# define SHORT 3
# define INT 4
# define LONG 5
# define FLOAT 6
# define DOUBLE 7
# define STRTY 8
# define UNIONTY 9
# define ENUMTY 10
# define MOETY 11
# define UCHAR 12
# define USHORT 13
# define UNSIGNED 14
# define ULONG 15

# define ASG 1+
# define UNARY 2+
# define NOASG (-1)+
# define NOUNARY (-2)+

/*	various flags */
# define NOLAB (-1)

/* type modifiers */

# define PTR  020
# define FTN  040
# define ARY  060

/* type packing constants */

# define TMASK 060
# define TMASK1 0300
# define TMASK2  0360
# define BTMASK 017
# define BTSHIFT 4
# define TSHIFT 2

/*	macros	*/

/* set basic type of x to y */
# define MODTYPE(x,y)	(x) = ( (x)&(~BTMASK) )|(y)
/* basic type of x */
# define BTYPE(x)	( (x)&BTMASK )
/* is x unsigned */
# define ISUNSIGNED(x)	( (x)<=ULONG && (x)>=UCHAR )
/* can x be made unsigned */
# define UNSIGNABLE(x)	( (x)<=LONG && (x)>=CHAR )
/* equivalent unsigned type to x */
# define ENUNSIGN(x)	( (x)+(UNSIGNED-INT) )
/* equivalent signed type to x */
# define DEUNSIGN(x)	( (x)+(INT-UNSIGNED) )
/* is x a pointer type */
# define ISPTR(x)	( ((x)&TMASK) == PTR )
/* is x a function type */
# define ISFTN(x)	( ((x)&TMASK) == FTN )
/* is x an array type */
# define ISARY(x)	( ((x)&TMASK) == ARY )
/* make x into PTR to x type */
# define INCREF(x)	( (((x)&~BTMASK) << TSHIFT) | PTR | ((x)&BTMASK) )
/* make PTR to x into x type */
# define DECREF(x)	( (((x) >> TSHIFT)&~BTMASK) | ((x)&BTMASK) )
/* advance x to a multiple of y */
# define SETOFF(x,y)	if( (x)%(y) != 0 )	(x) = ( ((x)/(y) + 1) * (y) )
/* can y bits be added to x without overflowing z */
# define NOFIT(x,y,z)	( ((x)%(z) + (y)) > (z) )
/* pack field descriptors (size and offset) */
# define PKFIELD(s,o)	( ((o)<<6)|(s) )
/* unpack field size */
# define UPKFSZ(v)	((v)&077)
/* unpack field offset */
# define UPKFOFF(v)	((v)>>6)

/*	operator information */

# define TYFLG 016
# define ASGFLG 01
# define LOGFLG 020

# define SIMPFLG 040
# define COMMFLG 0100
# define DIVFLG 0200
# define FLOFLG 0400
# define LTYFLG 01000
# define CALLFLG 02000
# define MULFLG 04000
# define SHFFLG 010000
# define ASGOPFLG 020000

# define SPFLG 040000

# define optype(o) (dope[o]&TYFLG)
# define asgop(o) (dope[o]&ASGFLG)
# define logop(o) (dope[o]&LOGFLG)
# define callop(o) (dope[o]&CALLFLG)

/*	table sizes	*/

# define TREE_INCR 50	/* number of nodes per allocation */
# define SWITSZ 250 /* size of switch table */

/*	common defined variables */

extern int nerrors;  /* number of errors seen so far */

typedef union ndu NODE;
typedef unsigned int TWORD;
typedef unsigned short TSU;
typedef	unsigned short TRALL;
# define NIL (NODE *)0

struct dopest {
	int dopeop;
	char *opstring;
	int dopeval;
};

extern int dope[];  /* a vector containing operator information */
extern char *opst[];  /* a vector containing names for ops */

# ifdef MINARVAR		/* not defined for F77 etc */
# if MINARVAR != MAXARVAR	/* do we have address registers ? */
# define ADREGS			/* yes */
# endif
# endif MINARVAR
/* switch entry structure */
struct sw {
	CONSZ sval;
# ifdef T_LAB
	T_LAB slab;
# else T_LAB
	int slab;
# endif T_LAB
	};

/*
 * Define the characters used at start of lines in intermediate
 * file to indicate information other than expression trees.
 */
# ifndef EXPR
# define EXPR '.'	/* indicate position in source file */
# endif  EXPR

# ifndef BBEG
# define BBEG '['	/* start of new block */
# endif  BBEG

# ifndef BEND
# define BEND ']'	/* end of block */
# endif  BEND

# ifndef RPAR
# define RPAR ')'	/* pass rest of line unchanged */
# endif  RPAR

/* include the definitions of the IC codes */
# include "iccode.h"

# endif MANIFEST_H
