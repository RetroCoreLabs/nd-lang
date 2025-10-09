/*============================== DESCRIPTION =================================
| SCCS ID: @(#)macdefs.h	3.1	88/08/24
| Function: Common Macro Definitions (Pass1 & Pass2)
| Notes:
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:   Author	:           Notes
|  1.1	|  14-JAN 1985	|		| Created.
|  1.2	|  14-JAN 1985	| Steve Marsden	| Documentation.
|  1.3	|  25-JAN 1985	| Steve Marsden	| Integrate ACE changes.
|  1.4	|  29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	|  05-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	|  28-MAR 1985	| Steve Marsden	| Change definition of logVersion.
|  2.3	|  07-OCT 1985	| Steve Marsden	| Change MAX,MINRVAR for ND500.
|  2.5	|  18-NOV 1985	| Steve Marsden	| Add ARGREG - ACE change.
|  2.6	|  31-JAN 1986	| Steve Marsden	| MINRVAR and MAXRVAR are both 2
|	|		|		| ( so only ever allowing 1
|	|		|		| register variable )
|  2.7	|  10-FEB 1986	| Steve Marsden	| Added MIN and MAX ARVAR and DRVAR for
|	|		|		| icc.
`-------'---------------'---------------'------------------------------------*/
# ifndef MACDEFS_H
# define MACDEFS_H

#ifndef ND500
# define ND500
#endif

# define makecc(val,i)  lastcon = (lastcon<<8)|(((val)<<24)>>24);  

# define  ARGINIT 160 /* BJN 831007 space for PREVB, RA, SP, AUX, N */
# define  AUTOINIT 0 
# define  SZCHAR 8
# define  SZINT 32
# define  SZFLOAT 32
# define  SZDOUBLE 64
# define  SZLONG 32
# define  SZSHORT 16
# define SZPOINT 32
# define ALCHAR 8
# define ALINT 8	/* BJN 831007 */
# define ALFLOAT 8	/* BJN 831007 */
# define ALDOUBLE 8	/* BJN 831007 */
# define ALLONG 8	/* BJN 831007 */
# define ALSHORT 8	/* BJN 831007 */
# define ALPOINT 8	/* BJN 831007 */
# define ALSTRUCT 8
# define  ALSTACK 8	/* BJN 831007 */

/*  logVersion added as not defined , (used to be defined in xopts.h) -EP */
# define logVersion(s1,s2,s3) fprintf(stderr,"%-10s%-20s%s\n",s1,s2,s3)

/*	size in which constants are converted */
/*	should be long if feasable */

# define CONSZ long
# define CONFMT "%ld"

/*	size in which offsets are kept
 *	should be large enough to cover address space in bits
 */

# define OFFSZ long

/* 	character set macro */

# define  CCTRANS(x) x

/* register cookie for stack pointer */

# define  STKREG 4	/* BJN 831007 */
# define  ARGREG 4	/* WFW 851113 */

/* offset of the NARG field */
# define NARGOFFS 16

/*	maximum and minimum register variables */

# define NOREGVARS	/* BJN 831108 */
# define MAXRVAR 2	/* Pascal/Fortran use R4 for special purpose - stevem */
# define MINRVAR 2	/* Lowest possible temporary register - stevem */

# define MINARVAR 0		/* Minimum address register id */
# define MAXARVAR 4		/* Maximum address register id */
# define MINDRVAR MINARVAR	/* Minimum data register id */
# define MAXDRVAR MAXARVAR	/* Maximum data register id */

/* various standard pieces of code are used */
# define STDPRTREE

/* output format for labels */
# define LABFMT "L%d\n"

/* show field hardware support on ND-500 */
# define FIELDOPS

# define ENUMSIZE(high,low) INT

/* FIXDEF no longer requires inpexp() , as it is incompatible with new
 * assembler and linker.
 * Removed by stevem.
 */
# ifdef DBX
# define FIXDEF(p) outstab(p)
# define FIXARG(p) fixarg(p)
# define FIXSTRUCT(p,q) outstruct(p,q)
# else DBX
# define FIXDEF(p) fixdef(p)
# define FIXARG(p)
# define FIXSTRUCT(p,q) strend(p)
# endif DBX

/* alignment of initialized quantities */
# ifndef AL_INIT
# define AL_INIT ALINT
# endif AL_INIT

# endif MACDEFS_H
