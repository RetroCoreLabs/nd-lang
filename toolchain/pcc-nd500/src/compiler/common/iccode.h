static char iccodeh_sccsid[] = "@(#)iccode.h	4.1	85/11/01	(c) ACE";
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
| SCCS ID	: @(#)iccode.h	3.1	88/08/24
| Function	: Intermediate code interface.
|		  The additional intermediate codes are defined in this file.
|		  They are included to allow front-ends based on the PCC 
|		  to share backends for different target machines.
| Notes		:
|		(c) ACE-Associated Computer Experts bv,
|			Amsterdam.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 25-JAN 1985	| Steve Marsden	| Integrate ACE changes.
|  1.3	| 29-JAN 1985	| Eric Padua	| Documentation.
|  1.4	| 29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	| 05-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 11-FEB 1985	| Steve Marsden	| Restore TIC definition here for f77.
|  2.8	| 20-NOV 1985	| Steve Marsden	| Integrate ACE changes.
|  2.9	| 16-JAN 1986	| Steve Marsden	| Add definitions for MODULA 2.
`---------------------------------------------------------------------------*/
# ifndef ICCODE_H
# define ICCODE_H

# ifndef TIC
# define TIC '&'	/* indicate IC code */
# endif  TIC

/* Here are the intermediate codes */
# define ICALIGN	1	/* alignment */
# define ICTEXT		2	/* text segment */
# define ICDATA		3	/* data segment */
# define ICBSS		4	/* bss segment */
# define ICLONG		5	/* long storage definition */
# define ICWORD		6	/* word storage definition */
# define ICBYTE		7	/* byte storage definition */
# define ICBYTES	8	/* byte string definition */
# define ICDLABN	9	/* numeric label definition */
# define ICDLABS	10	/* symbolic label definition */
# define ICJLABN	11	/* jump to numeric label */
# define ICJLABS	12	/* jump to symbolic label */
# define ICFBEG		13	/* function prologue code */
# define ICFEND		14	/* function exit code */
/* UNUSED		15 */
# define ICSKIP		16	/* reserve space */
# define ICCOMM		17	/* define common variable */
# define ICINIT		18	/* first segment definition */
# define ICSWTCH	19	/* define switch code */
# define ICSWDEF	20	/* define default switch label */
# define ICSWENT	21	/* define switch entry */
# define ICSWEND	22	/* define switch end */
# define ICCOM		23	/* comment string */
# define ICGLOBL	24	/* make an entry globl */
# define ICJFEND	25	/* function exit jump */
# define ICNEQU		26	/* numeric equates */
# define ICSEQU		27	/* symbolic equates */
# define ICVERS		28	/* version identification */
# define ICADDR		29	/* address constant */
# define ICSTRING	30	/* a string definition */
# define ICSTATREG	31	/* static_register code */
/* UNUSED		32 */
# define ICLANGUAGE	33	/* identifies front-end */
# define ICI_NOP	34	/* generate a no-op instruction */
# define ICI_JSR	35	/* generate a jump-to-subroutine instruction */
# define ICI_RTS	36	/* generate a return-from-subroutine instruction */

/* the coff IC codes : */
# define ICFILE		37
# define ICLN		38
# define ICDEF		39
# define ICENDEF	40
# define ICVALN		41
# define ICTYPE		42
# define ICSCL		43
# define ICTAG		44
# define ICLINE		45
# define ICSIZE		46
# define ICDIM		47
# define ICVALS		48

# define ICHEX		49
# define ICFLOAT	50
# define ICDOUBLE	51

# ifdef PDS
# define ICCOBOL	52		/* extra cobol symbol info */
# define ICINCOMM	53		/* initialised 'common' */
# endif PDS

# define ICIMPORT	54
# define ICEXPORT	55

/* the DBX IC codes */
# define ICSTABS	56
# define ICSTABD	57
# define ICSTABN	58

# ifdef ND500
# define ICLCOMM	59
# endif

# define ICRODATA	60		/* read-only data segment */

# ifdef PDS
# define ICIDENT	61		/* ident section */
# endif

/* front-end identifications, to be used with ICLANGUAGE */
# define L_C 1		/* C language */
# define L_F77 2	/* F77 language */
# define L_PASCAL 3	/* Pascal language */
# define L_SPL 4	/* SPL language */
# define L_COBOL 5	/* COBOL language */
# define L_MODULA2 6	/* MODULA 2 language */

/* some special operators, only used for the intermediate code files,
 * produced by f77pass1 and pc0.
 * These codes are disassembled by intconv.c
 */

# define FTEXT		200
# define FEXPR		201
# define FSWITCH	202
# define FLBRAC		203
# define FRBRAC		204
# define FEOF		205
# define FARIF		206
# define FLABEL		207
# define FIC		208

# define FOP(x)		(int)((x)&0377)
# define FVAL(x)	(int)(((x)>>8)&0377)
# define FREST(x)	((int)((x)>>16)&0177777)

# endif ICCODE_H
