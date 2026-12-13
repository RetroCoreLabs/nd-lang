/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)assdefs.h	3.2	 88/08/24
| Function	: define some assembler dependent expressions.
|		  to be used with rdic.c
| Notes		: 
| 		(c) ACE-Associated Computer Experts bv,
|			Amsterdam.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   < name 1>	: <description, assumptions and usage>
|
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  2.1	| 01-FEB 1985	| Steve Marsden	| Remove TBSS
|	|		|		| Define TSTRING to use .asciz
|	|		|		| Define TBYTES to use .ascii
|	|		|		| Define TVERSION
|  2.2	| 01-FEB-1985	| Steve Marsden	| Allow TBSS for the moment
|					  Remove TVERSION for the moment.
|  2.3	| 05-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.4	| 11-FEB 1985	| Steve Marsden	| Define TIMPORT, TEXPORT to use
|					  .comm and .globl .
|  2.5	| 21-MAR 1985	| Eric Padua	| Define the TLCOMM format.
|  2.6	| 25-MAR 1985	| Eric Padua	| Altered TBYTES format.
|  3.2	| 10-APR 1986	| Steve Marsden	| Enable TBSS, use %ld not %D
|	|		|		| Remove leading '_' from mcount.
`---------------------------------------------------------------------------*/
# ifndef ASSDEFS_H
# define ASSDEFS_H

# define TJMPLABN	"\tgo\tL%ld\n"		/* jump to numeric label */
# define TJMPLABS	"\tgo\t%s\n" 		/* jump to symbolic label */
# define TJMPFEND	"UNDEF"			/* jump to function end */
# define TALIGN		"\t.align\t%d\n"	/* alignment directive */
# define TTEXT		"\t.text\n"		/* textsegment directive */
# define TDATA		"\t.data\n"		/* datasegment directive */
# define TBSS		"\t.bss\n"		/* bss segment directive */
# define TINIT		TDATA			/* first segment directive */
# define TLABELN	"L%ld:\n"		/* define numeric label */
# define TLABELS	"%s:\n"			/* define symbolic label */
# define TSKIP		"\t.space %ld\n"	/* reserve nbytes */
# define TWORDD		"\t.half\t%ld\n"	/* short definition */
# define TXLONG		"\t.long\t%ld\n"	/* long definition */
# define TBYTE		"\t.byte\t%d\n"		/* byte definition */
# define TBYTES		"\t.ascii\t\"%s\"\n"	/* byte string definition */
# define TBYTFMT	"0x%x"			/* single byte format */
# define TFBEG		"\tents\t$LFU%d\n"	/* function prolog */
# define TJFEND		TJMPLABN		/* jump to function end */
# define TFEND		"\tret\n"		/* function epilog */
# define TPROF		"\t.text\n\tw move $L%d, b.20 + LFU%d\n\t.globl\tmcount\n\tcall mcount, $0\n"				/* call profile function */
# define TCOM		"# %s\n"		/* begin of comment */
# define TCOMM		"\t.comm\t%s,%ld\n"	/* define common name */
# define TLCOMM		"\t.lcomm\t%s,%ld\n"	/* define local common name */
# define TGLOBL		"\t.globl\t%s\n"	/* define globl name */
# define TSEQU		"\t.set %s, %s\n"	/* symbolic equate */
# define TNEQU		"\t.set %s, %ld\n"	/* numeric equate */
# define TVERSION	"# %s : %s\n"		/* version string*/
# define TADDRC		"\t.long\t%s\n"		/* address constant */
# define TSTRING	"\t.asciz\t\"%s\"\n"	/* string constant */
# define TNOP		"\tnoop\n"		/* the no-op instruction */
# define TJSR		"\tcall\t%s,$0\n"	/* the jsr instruction */
# define TRTS		"\tret\n"		/* the rst instruction */
# define TFLT		"\t.float\t%s\n"	/* float directive */
# define TDBL		"\t.double\t%s\n"	/* double directive */
# define TIMPORT	"\t.comm\t%s,0\n"	/* define name to be imported */
# define TEXPORT	"\t.globl\t%s\n"	/* define name to be exported */
# define TSTABS		"\t.stabs\t%s\n"	/* stabs directive */
# define TSTABD		"\t.stabd\t%s\n"	/* stabd directive */
# define TSTABN		"\t.stabn\t%s\n"	/* stabn directive */

# endif ASSDEFS_H
