/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)table.c	3.6	88/08/24
| Function	: to emit nd500 assembler language instructions for the UNIX
|		  compilers (C ,Pascal ,Fortran77)
| Note		: The following expand and 'zzz' code are used :-
|		
|     EXPAND CODES:
|           
|           A:              Address of
|           B:              Byte offset in words
|           C:              For constant value only
|           F:              This line is deleted if FOREFF is active
|	    G:		    Negative field shift
|           H:              Field shift
|           I:              In instruction
|           L:              Output special label field
|           M:              Field mask
|           N:              Complement of field mask
|           O:              Opcode string
|           S:              Field size
|           T:              Rewrite register type is suppressed
|           U:              For upper half of address only
|           Z:              Zzzcodes
|
|     ZZZCODES:
|
|           A:              Assignment and load register
|           D:              INCR and DECR
|           E:              INCR and DECR (FOREFF)
|           F:              Register type of right operand
|           G:              Register number for RESC1
|           H:              Register number for left operand
|           I:              Conditional branch
|           J:              Register number of right operand
|           L:              Type of left operand
|           N:              Logical ops, turned into 0-1 in register from RESC1
|	    O:		    Offset - No literal ($ sign) prefix.
|           R:              Type of right operand
|           S:              Structure assignement
|           U:              -n, for unsigned right shifts
|           V:              Structure assignement, for argument
|           X:              Offset to next argument region
|           
| The template definitions are shown as follows :
|
| <node>,	<cookie>,
|	<left shape>,	<left type>,
|	<right shape>,	<right type>,
|		<needs>,	<reclaim>,
|		<output format string>
|
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   struct optab  table[]	: Array of structures of type optab, holding
|				  template matching tables. 
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 22-JAN 1985	| Steve Marsden	| Bug fixes
|  1.3	| 25-JAN 1985	| Steve Marsden	| Integrate ACE changes
|  1.4	| 29-JAN 1985	|  E.M.Padua	| File-header added.
|  1.5	| 31-JAN 1985	| Steve Marsden	| Documentation
|  2.1	| 06-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 11-FEB 1985	| Steve Marsden	| Tidy up.
|  2.3	| 08-MAR 1985	| Eric Padua	| Split float & double conversions
|	|		|		  Added GOTO template '#g2'
|  2.4	| 20-MAR 1985	| Steve Marsden	| Remove unused templates ,
|	|		|		| Make sure that all shifts (RS and LS)
|	|		|		| are done by sha instead of shl.
|  2.5	| 26-MAR 1985	| Steve Marsden	| Revamp templates to incorporate
|	|		|		| redundant ones in existing ones.
|	|		|		| Add capability for short/char OPMUL
|	|		|		| and MOD operations.
|	|		|		| Tidy up layout.
|  2.6	| 28-MAR 1985	| Steve Marsden	| Add new template #k4 to deal with
|	|		|		| saving the B register.
|  2.7	| 28-MAR 1985	| Steve Marsden	| Change types in #a1 to avoid unwanted
|	|		|		| "w wconv" when converting pointers
|	|		|		| to int and vice-versa.
|  2.8	| 28-MAR 1985	| Steve Marsden	| Allow types other than TWORD to
|	|		|		| be shifted ( #i* ).
|  2.9	| 9-APRIL 1985	| Steve Marsden	| Review conversion templates & fix
|	|		|		| for unsigned types
|  2.10	| 9-APRIL 1985	| Steve Marsden	| Remove redundant assignment templates
|	|		|		| as types must be the same.
|  2.11	| 15-APRIL 1985	| Steve Marsden	| Add new template k5 to match
|	|		|		| assignment to the B register.
|  2.12	| 07-MAY 1985	| Steve Marsden	| Bit fields in structures may be any
|	|		|		| type, so use RHS type in assignment
|	|		|		| ( see e1 and e2 ).
|  2.13	| 30-JUL 1985	| Eric Padua	| Added template #i9 to handle left
|	|		|		| shifts by a variable shiftcount .
|	|		|		| for >> operands, as shl guarantees 
|	|		|		| 0 fill.
|  2.15 | 13-AUG 1985	| Eric Padua	| Altered ASSIGN templates #k3,  
|	|		|		| accept signed bitfields.
|  2.??	| 13-AUG 1985	| Eric Padua	| Remove #k3 as should be taken care of
|	|		|		| by #e2 or #e1
|  2.??	| 15-AUG 1985	| Eric Padua	| Allow negating an unsigned quantity.
|	|		|		| by changing #h1, should this be 
|	|		|		| be allowed ??? - I don't know !
|  2.??	| 07-OCT 1985	| Steve Marsden	| Change #s1 to allow record register,
|	|		|		| remove unwanted #m1 and #m2.
|  2.??	| 23-OCT 1985	| Steve Marsden	| Change reclaim in #i4 to use RLEFT,
|	|		|		| not RESC1.
|  2.??	| 24-OCT 1985	| Steve Marsden	| Remove templates for STARG, as this
|	|		|		| is always converted to STASG.
|  2.16	| 20-JAN 1986	| Steve Mayer	| Alterations for more efficient code,
|	|		|		| in conjunction with Sethi-Ullman.
|  3.3	| 7-FEB 1986	| Steve Marsden	| Conversion template a7.2 needs no
|	|		|		| code!
|  3.4  | 23-APR 1986	| Steve Mayer	| Re-instated 3 templates (#a11-#a13)
|	|		|		| for handling PCONV.
|	|		|		| Also new template #o3b for unsigned 
|	|		|		| mul/div.
`---------------------------------------------------------------------------*/
# include "mfile2.h"

# define AWD		SNAME | SOREG | SCON | STARNM | STARREG
/* ANYSIGNED - any signed integral type */
# define ANYSIGNED	TPOINT | TINT | TLONG | TSHORT | TCHAR
/* ANYUSIGNED - any unsigned integral type */
# define ANYUSIGNED	TUNSIGNED | TULONG | TUSHORT | TUCHAR
/* ANYFIXED - any integral type */
# define ANYFIXED	ANYSIGNED | ANYUSIGNED
/* TWORD - any 32 bit integral type */
# define TWORD		TINT | TUNSIGNED | TPOINT | TLONG | TULONG

static char *sccs_id = "@(#)table.c	3.6(NDIX 1.1)	86/08/07" ;

struct optab  table[] = {

	/********************************************************/
	/*							*/
	/*	A: CONVERSIONS					*/
	/*							*/
	/********************************************************/
/*
	The table below shows the expected template number that will match
	each type conversion, for cookie INTAREG|FORCC, shape SAREG|AWD.

			RHS (convert to)
	     ,------------------------------------------------------------.
	     |	c	uc	s	us	i	ui	f	d |
	,----+------------------------------------------------------------'
	|c   |	-	3	4	4	4	4	4	4 |
	|uc  |	3	-	7	7	7	7	6	6 |
	|s   |	4	4	-	2	4	4	4	4 |
LHS	|us  |	5	5	2	-	7	7	6	6 |
(from)	|i   |	4	4	4	4	-	1	4	4 |
	|ui  |	5	5	5	5	1	-	6	6 |
	|f   |	4	4	4	4	4	4	-	4 |
	|d   |	4	4	4	4	4	4	4	- |
	`----'------------------------------------------------------------'

*/

/*
 * Trap conversions between various word-length types , to avoid
 * issuing "w wconv" instructions.
 */
SCONV,	INTAREG|FORCC,
	AWD,		TWORD,
	SANY,		TWORD,
		NAREG,     RESC1|RESCC,
		"\twZG := AL\t#a1.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		TWORD,
	SANY,		TWORD,
		0,     	RLEFT|RESCC,
		"\t#a1.2\n",

/*
 * Trap conversions between various half-word types , to avoid
 * issuing "h hconv" instructions.
 */
SCONV,	INTAREG|FORCC,
	AWD,		TSHORT|TUSHORT,
	SANY,		TSHORT|TUSHORT,
		NAREG,     RESC1|RESCC,
		"\thZG := AL\t#a2.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		TSHORT|TUSHORT,
	SANY,		TSHORT|TUSHORT,
		0,	RLEFT|RESCC,
		"\t#a2.2\n",

/*
 * Trap conversions between various byte-length types , to avoid
 * issuing "by byconv" instructions.
 */
SCONV,	INTAREG|FORCC,
	AWD,		TCHAR|TUCHAR,
	SANY,		TCHAR|TUCHAR,
		NAREG,     RESC1|RESCC,
		"\tbyZG := AL\t#a3.1\n",


SCONV,	INTAREG|FORCC,
	SAREG,		TCHAR|TUCHAR,
	SANY,		TCHAR|TUCHAR,
		0,	RLEFT|RESCC,
		"\t#a3.2\n",

/*
 * General template for signed type conversions
 */
SCONV,	INTAREG|FORCC,
	AWD,		ANYSIGNED|TFLOAT|TDOUBLE,
	SANY,		ANYFIXED|TFLOAT|TDOUBLE,
		NAREG,     RESC1|RESCC,
		"\tZL ZRconv AL,A1\t#a4.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		ANYSIGNED|TFLOAT|TDOUBLE,
	SANY,		ANYFIXED|TFLOAT|TDOUBLE,
		0,      RLEFT|RESCC,
		"\tZL ZRconv AL,AL\t#a4.2\n",

/*
 * Template to convert from Unsigned types to any shorter types
 */
SCONV,	INTAREG|FORCC,
	AWD,		TUNSIGNED|TULONG|TUSHORT,
	SANY,		TCHAR|TUCHAR|TSHORT|TUSHORT,
		NAREG,     RESC1|RESCC,
		"\tZL ZRconv AL,A1\t#a5.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		TUNSIGNED|TULONG|TUSHORT,
	SANY,		TCHAR|TUCHAR|TSHORT|TUSHORT,
		0,     	RLEFT|RESCC,
		"\tZL ZRconv AL,AL\t#a5.2\n",

/*
 * Template to convert from Unsigned types to float/double types
 */
SCONV,	INTAREG|FORCC,
	AWD,		ANYUSIGNED,
	SANY,		TFLOAT|TDOUBLE,
		NAREG,     RESC1|RESCC,
		"\tZLZG := AL\t#a6.1\n\tw ZRconv A1,A1\t#a6.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		ANYUSIGNED,
	SANY,		TFLOAT|TDOUBLE,
		0,	RLEFT|RESCC,
		"\tZL ZRconv AL,AL\t#a6.2\n",

/*
 * General template for conversions involving unsigned types
 */
SCONV,	INTAREG|FORCC,
	AWD,		ANYUSIGNED,
	SANY,		ANYFIXED,
		NAREG,     RESC1|RESCC,
		"\tZLZG := AL\t#a7.1\n",

SCONV,	INTAREG|FORCC,
	SAREG,		ANYUSIGNED,
	SANY,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\t#a7.2\n",

SCONV,	INTAREG|FORCC,
	STAREG,		TANY,
	SANY,		ANYUSIGNED,
		0,	RLEFT|RESCC,
		"\tZRZH := AL\t#a8\n",

SCONV,	INTAREG|FORCC,
	STAREG,		TANY,
	SANY,		TANY,
		0,	RLEFT|RESCC,
		"\tZL ZRconv AL,AL\t#a9\n",

SCONV,	INTAREG|FORCC,
	AWD,		TANY,
	SANY,		TANY,
		NAREG,	RESC1|RESCC,
		"\tZLZG := AL\t#a10\n\tZL ZRconv A1,A1\t#a10\n",

/*
** Steve Mayer (PLE) - 23 Apr 86
** Re-installed the three templates (a11-a13) to cope with PCONV
** It was originally intended for the first pass to eliminate
** all PCONV but some (to do with char or short) slip through.
*/
PCONV, INAREG|INTAREG,
       SAREG|AWD,            TCHAR|TSHORT,
       SANY, TPOINT,
             NAREG,     RESC1,
             "\tZL wconv AL,A1\t#a11\n",

PCONV, INAREG|INTAREG,
       SAREG|AWD,            TUCHAR|TUSHORT,
       SANY, TPOINT,
             NAREG,     RESC1,
             "\tZLZG := AL\t#a12\n", 

       /* the following entry is to fix a problem with
          the manner that the first pass handles the
          type of a shift expression.
	  (Note: This may not apply anymore - PLE (23 Apr 86) )
       */

PCONV, INAREG|INTAREG,
       SAREG|AWD,            TINT|TUNSIGNED,
       SANY, TPOINT,
             NAREG,     RLEFT,
             "\t#a13",



	/********************************************************/
	/*							*/
	/*	B: INIT						*/
	/*							*/
	/********************************************************/

INIT,	FOREFF,
	SCON,		TANY,
	SANY,		TWORD,
		0,	RNOP,
		"\t.long\tCL\t#b1\n",

INIT,	FOREFF,
	SCON,		TANY,
	SANY,		TSHORT|TUSHORT,
		0,	RNOP,
		"\t.half\tCL\t#b2\n",

INIT,	FOREFF,
	SCON,		TANY,
	SANY,		TCHAR|TUCHAR,
		0,	RNOP,
		"\t.byte\tCL\t#b3\n",

	/********************************************************/
	/*							*/
	/*	C: ASSIGN FOR ARGUMENT				*/
	/*							*/
	/********************************************************/

ASSIGN,	FORARG,	/* with zero extend */
	SOREG,		TWORD|TSHORT|TUSHORT,	/* perhaps SANY ? */
	SAREG|AWD,	TUCHAR|TUSHORT,
		NAREG|NASR,	RNULL,
		"\tZRZG := AR\t#c1\n\tZLZG =: ALZX\t#c1\n",
		/* if right is SAREG first line is perhaps not needed */

ASSIGN,	FORARG,
	SOREG,		TANY,
	SAREG|SBREG|AWD,	TANY,
		0,	RNULL,
		"\tZAZX\t#c2\n",

	/********************************************************/
	/*							*/
	/*	D: STRUCTURE ASSIGN				*/
	/*							*/
	/********************************************************/

STASG,	FORARG,
	SOREG,			TANY,
	SOREG|SCON|SAREG,	TANY,
		0,	RNULL,
		"\tZV\t#d1\n",

STASG,	FOREFF,
	SNAME|SOREG,	TANY,
	SCON|SAREG,	TANY,
		0,	RNOP,
		"\tZS\t#d2\n",

STASG,	INAREG,
	SNAME|SOREG,	TANY,
	SCON,		TANY,
		NAREG,	RESC1,
		"\tZS\t#d3\n\tw move AR,A1\t#d3\n",

/* NOTE : bmove on ND500 is more general than this template */
STASG,	INAREG,
	SNAME|SOREG,	TANY,
	SAREG,		TANY,
		0,	RRIGHT,
		"\tZS\t#d4\n",

/* Restored to its former glory ! */
STARG,	INTEMP,
	SAREG,		TANY,
	SANY,		TANY,
		NTEMP,	RESC1,
		"\tZLZH =: A1\t#d5\n",

	/********************************************************/
	/*							*/
	/*	E: FIELDS					*/
	/*							*/
	/********************************************************/


FLD,	INAREG|INTAREG,
	SANY,		TANY,
	SFLD,		ANYUSIGNED,
		NAREG|NASR,	RESC1,
		"\tZRZG getbf AR,H,S\t#e1\n",

FLD,	INAREG|INTAREG,
	SAREG,		TANY,
	SFLD,		ANYUSIGNED,
		0,	RLEFT,
		"\tZRZH getbf AR,H,S\t#e2\n",

FLD,	INAREG|INTAREG,
	SANY,		TANY,
	SFLD,		ANYSIGNED,
		NAREG|NASR,	RESC1,
		"\tZRZG getbf AR,H,S\t#e3\n\tZR shl A1,H\t#e3\n\tZR sha A1,G\t#e3\n",	

	/********************************************************/
	/*							*/
	/*	F: OPLOG					*/
	/*							*/
	/********************************************************/

OPLOG,	FORCC,
	SAREG|AWD,	TSHORT|TUSHORT,
	SSCON,		TANY,
		0,	RESCC,
		"\th comp2 AL,AR\t#f1\nZP",

OPLOG,	FORCC,
	SAREG|AWD,	TCHAR|TUCHAR,
	SCCON,		TANY,
		0,	RESCC,
		"\tby comp2 AL,AR\t#f2\nZP",

OPLOG,	FORCC,
	SAREG|AWD,	TANY,
	SAREG|AWD,	TANY,
		0,	RESCC,
		"\tZL comp2 AL,AR\t#f3\nZP",

	/********************************************************/
	/*							*/
	/*	G: CONDITION CODES / GOTO			*/
	/*							*/
	/********************************************************/

CCODES,	INAREG|INTAREG,
	SANY,		TANY,
	SANY,		TANY,
		NAREG,	RESC1,
		 "\tZR move $1,A1\t#g1\nZN",

GOTO,	INAREG|INTAREG,
	SAREG|SBREG,	TANY,
	SANY,		TANY,
		NAREG|NASL,	RESC1,
		"\tjumpg AL\t#g2\n",

	/********************************************************/
	/*							*/
	/*	H: CALL						*/
	/*							*/
	/********************************************************/

UNARY CALL,	INTAREG,
	SCON,		TANY,
	SANY,		ANYFIXED|TFLOAT|TDOUBLE,
		NAREG|NASL,	RESC1,	/* return register is always R1 */
		"\tcall CL,$0\t#h1\n",

UNARY CALL,	INTAREG,
	SNAME|SAREG,	TANY,
	SANY,		TANY,
		NAREG|NASL,	RESC1,	/* return register is always R1 */
		"\tcallg AL,$0\t#h2\n",	

UNARY CALL,	INAREG|INTAREG,
	SSOREG,		TANY,
	SANY,		TANY,
		NAREG|NASL,	RESC1,	/* return register is always R1 */
		"\tcallg AL,$0\t#h3\n",

	/********************************************************/
	/*							*/
	/*	I: SHIFTS					*/
	/*							*/
	/********************************************************/

ASG RS,	INAREG|FOREFF|FORCC,
	SAREG,		ANYFIXED,
	SCON,		TINT,
		0,	RLEFT|RESCC,
		"\tZL shl AL,ZU\t#i1\n",

ASG RS,	INAREG|FOREFF|FORCC,
	SAREG,		ANYFIXED,
	SAREG,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZRZJ neg\t#i2\n\tZL shl AL,AR\t#i2\n",

ASG RS,	INAREG|FOREFF|FORCC,
	SAREG,		ANYFIXED,
	AWD,		TWORD,
		NAREG,	RLEFT|RESCC,
		"\tZRZG := AR\t#i3\n\tZRZG neg\t#i3\n\tZL shl AL,A1\t#i3\n",

RS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SCON,		TINT,
		NAREG|NASL,	RLEFT|RESCC,
		"\tZL shl AL,ZU\t#i4\n",

RS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		NAREG,	RLEFT|RESCC,
		"\tZRZG := AR\t#i5\n\tZRZG neg\t#i5\n\tZL shl AL,A1\t#i5\n",

ASG LS,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	ANYFIXED,
	SAREG|SCON,	ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL sha AL,AR\t#i6\n",

ASG LS,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	ANYFIXED,
	AWD,		ANYFIXED,
		NAREG,	RLEFT|RESCC,
		"\tZRZG := AR\t#i7\n\tZL sha AL,A1\t#i7\n",

LS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SCON,		TINT,
		0,	RLEFT|RESCC,
		"\tZL sha AL,AR\t#i8\n",

LS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		NAREG,	RLEFT|RESCC,
		"\tZRZG := AR\t#i9\n\tZL sha AL,A1\t#i9\n",

	/********************************************************/
	/*							*/
	/*	J: INCREMENT / DECREMENT			*/
	/*							*/
	/********************************************************/

INCR,	FOREFF,
	SAREG|AWD,	TANY,
	SCON,		TANY,
		0,	RLEFT,
		"\tZE\t#j1\n",

DECR,	FOREFF,
	SAREG|AWD,	TANY,
	SCON,		TANY,
		0,	RLEFT,
		"\tZE\t#j2\n",

INCR,	INAREG|INTAREG,
	SAREG|AWD,	TANY,
	SCON,		TANY,
		NAREG,	RESC1,
		"\tZD\t#j3\n",

DECR,	INAREG|INTAREG,
	SAREG|AWD,	TANY,
	SCON,		TANY,
		NAREG,	RESC1,
		"\tZD\t#j4\n",

	/********************************************************/
	/*							*/
	/*	K: ASSIGN					*/
	/*							*/
	/********************************************************/

ASSIGN,	INAREG|FOREFF|FORCC,
	SAREG|SBREG|AWD,	TANY,
	SAREG|SBREG|AWD,	TANY,
		0,		RLEFT|RRIGHT|RESCC,
		"\tZA\t#k1\n",	

ASSIGN,	INAREG|FOREFF,
	SFLD,		ANYFIXED,
	SAREG,		ANYFIXED,
		0,	RRIGHT,
		"\tZLZJ putbf AL,H,S\t#k2\n",

/* dummy UNARY MUL entry to get U* to possibly match OPLTYPE */
UNARY MUL,	FOREFF,
	SCC,		TANY,
	SCC,		TANY,
		0,	RNULL,
		"\thelp!help!help\t#k4\n",

	/********************************************************/
	/*							*/
	/*	L: REG INTEMP					*/
	/*							*/
	/********************************************************/

REG,	INTEMP,
	SANY,		TANY,
	SAREG,		TDOUBLE,
		2*NTEMP,	RESC1,
		"\tdZJ =: A1\t#l1\n",

REG,	INTEMP,
	SANY,		TANY,
	SAREG,		TANY,
		NTEMP,	RESC1,
		"\tZRZJ =: A1\t#l2\n", /* use ZR, not ZF - stevem 3/9/85 */

OPLEAF,	FOREFF,	/* Dummy for catching leaf types that do not need action */
	SANY,		TANY,
	SAREG|AWD,	TANY,
		0,	RLEFT,
		"\t# opleaf : l3\n",

	/********************************************************/
	/*							*/
	/*	M: LEAF TYPES					*/
	/*							*/
	/********************************************************/

OPLTYPE,	INAREG|INTAREG,
	SANY,		TANY,
	SANY,		TANY,
		NAREG|NASR,	RESC1,
		"\tZA\t#m1\n",

OPLTYPE,	FORCC,
	SANY,		TANY,
	SANY,		TANY,
		0,	RESCC,
		"\tZR test AR\t#m2\n",

	/********************************************************/
	/*							*/
	/*	N: UNARY MINUS / COMPL				*/
	/*							*/
	/********************************************************/

UNARY MINUS,	INTAREG|FORCC,
	STAREG,		ANYFIXED|TDOUBLE|TFLOAT,
	SANY,		TANY,
		0,	RLEFT|RESCC,
		"\tZLZH neg\t#n1\n",

COMPL,	INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SANY,		TANY,
		0,	RLEFT|RESCC,
		"\tZLZH inv\t#n2\n",

	/********************************************************/
	/*							*/
	/*	O: OPMUL					*/
	/*							*/
	/********************************************************/

ASG OPMUL,	INAREG|FOREFF|FORCC,
	SAREG,		ANYSIGNED,
	SAREG|AWD,	ANYSIGNED,
		0,	RLEFT|RESCC,
		"\tZRZH O1 AR\t#o1\n",

ASG OPMUL,	INAREG|FOREFF|FORCC,
	AWD,		ANYSIGNED,
	SAREG|AWD,	ANYSIGNED,
		0,	RLEFT|RESCC,
		"\tZR O22 AL,AR\t#o2\n",

ASG OPMUL,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	TWORD,
	SAREG|AWD,	TWORD,
		NAREG,	RLEFT|RESCC,
		"\twZG uO2 AL,AR,AL\t#o3\n",

/* temporary : stevem */
ASG OPMUL,	INAREG|FOREFF|FORCC,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
		NAREG,	RLEFT|RESCC,
		"\twZG uO2 AL,AR,AL\t#o3a\n",

/*
** Steve Mayer (PLE) - 23 Apr 86
** New template #o3b
** Slightly suspect !!
*/

ASG OPMUL,	INTAREG|FOREFF|FORCC,
	STAREG,		ANYUSIGNED,
	STAREG,		ANYUSIGNED,
		0,	RLEFT|RESCC,
		"\twZJ uO2 AL,AR,AL\t#o3b\n",


OPMUL,	INAREG|INTAREG|FORCC,
	STAREG,		ANYSIGNED,
	SAREG|AWD,	ANYSIGNED,
		0,	RLEFT|RESCC,
		"\tZRZH O1 AR\t#o4\n",

OPMUL,	INAREG|INTAREG|FORCC,
	SAREG|AWD,	ANYSIGNED,
	SAREG|AWD,	ANYSIGNED,
		NAREG|NASL,	RESC1|RESCC,
		"\tZLZG := AL\t#o5\n\tZLZG O1 AR\t#o5\n",

OPMUL,	INAREG|INTAREG|FORCC,
	SAREG|AWD,	TWORD,
	SAREG|AWD,	TWORD,
		2*NAREG,	RESC2|RESCC,
		"\twZG uO2 AL,AR,A2\t#o6\n",
		/* RESC1 is used as scratch reg */

/* temporary : stevem */
OPMUL,	INAREG|INTAREG|FORCC,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
		2*NAREG,	RESC2|RESCC,
		"\twZG uO2 AL,AR,A2\t#o6a\n",
		/* RESC1 is used as scratch reg */

ASG MOD,	INAREG|INTAREG|FOREFF|FORCC,
	SAREG,		TINT|TLONG,
	SAREG|AWD,	TINT|TLONG,	/* TUSIGNED & TULONG deleted */
		0,	RLEFT|RESCC,
		"\twZH div4 AL,AR,b.aux\t#o7\n",

MOD,	INAREG|INTAREG,
	SAREG|AWD,	TINT|TLONG,	
	SAREG|AWD,	TINT|TLONG,	/* TUSIGNED & TULONG deleted */
		NAREG,	RESC1,	/* perhaps possible to share */
		"\twZG div4 AL,AR,b.aux\t#o8\n",

ASG MOD,	INAREG|INTAREG|FOREFF|FORCC,
	SAREG,		TUNSIGNED|TULONG|TINT|TLONG,
	SAREG|AWD,	TUNSIGNED|TULONG|TINT|TLONG,
		0,	RLEFT|RESCC,
		"\twZH udiv AL,AR,b.aux\t#o9\n",

/* temporary : stevem */
ASG MOD,	INAREG|INTAREG|FOREFF|FORCC,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
		0,	RLEFT|RESCC,
		"\twZH udiv AL,AR,b.aux\t#o9a\n",

MOD,	INAREG|INTAREG,
	SAREG|AWD,	TUNSIGNED|TULONG|TINT|TLONG,
	SAREG|AWD,	TUNSIGNED|TULONG|TINT|TLONG,
		NAREG,	RESC1,	/* perhaps possible to share */
		"\twZG udiv AL,AR,b.aux\t#o10\n",

/* temporary : stevem */
MOD,	INAREG|INTAREG,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
	SAREG,		TSHORT|TUSHORT|TCHAR|TUCHAR,
		NAREG,	RESC1,
		"\twZG udiv AL,AR,b.aux\t#o10a\n",

	/********************************************************/
	/*							*/
	/*	P: OPSIMP ( RHS is SONE )			*/
	/*							*/
	/********************************************************/

ASG PLUS,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	ANYFIXED,
	SONE,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL incr AL\t#p1\n",

ASG MINUS,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	ANYFIXED,
	SONE,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL decr AL\t#p2\n",

PLUS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SONE,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL incr AL\t#p3\n",

MINUS,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SONE,		ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL decr AL\t#p4\n",

	/********************************************************/
	/*							*/
	/*	Q: OPSIMP					*/
	/*							*/
	/********************************************************/

ASG PLUS,	INAREG|FOREFF|FORCC,
	AWD,		ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL add2 AL,AR\t#q1\n",

ASG MINUS,	INAREG|FOREFF|FORCC,
	AWD,		ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZL sub2 AL,AR\t#q2\n",

ASG PLUS,	INAREG|FOREFF|FORCC,
	AWD,		TSHORT|TUSHORT,
	SSCON,		TWORD,
		0,	RLEFT|RESCC,
		"\th add2 AL,AR\t#q3\n",

ASG MINUS,	INAREG|FOREFF|FORCC,
	AWD,		TSHORT|TUSHORT,
	SSCON,		TWORD,
		0,	RLEFT|RESCC,
		"\th sub2 AL,AR\t#q4\n",

ASG PLUS,	INAREG|FOREFF|FORCC,
	AWD,		TCHAR|TUCHAR,
	SCCON,		TWORD,
		0,	RLEFT|RESCC,
		"\tby add2 AL,AR\t#q5\n",

ASG MINUS,	INAREG|FOREFF|FORCC,
	AWD,		TCHAR|TUCHAR,
	SCCON,		TWORD,
		0,	RLEFT|RESCC,
		"\tby sub2 AL,AR\t#q6\n",

ASG OPSIMP,	INAREG|FOREFF|FORCC,
	SAREG,		ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		0,	RLEFT|RESCC,
		"\tZRZH O1 AR\t#q7\n",

OPSIMP,	INAREG|INTAREG|FORCC,
	STAREG,		ANYFIXED,
	SAREG|AWD,	TWORD,
		0,	RLEFT|RESCC,
		"\twZH O1 AR\t#q8\n",

PLUS,	INAREG|INTAREG|FORCC,
	SAREG|AWD,	ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		NAREG|NASL,	RESC1|RESCC,
		"\tZLZG := AL\t#q9\n\tZLZG O1 AR\t#q9\n",

MINUS,	INAREG|INTAREG|FORCC,
	SAREG|AWD,	ANYFIXED,
	SAREG|AWD,	ANYFIXED,
		NAREG|NASL,	RESC1|RESCC,
		"\tZLZG := AL\t#q10\n\tZLZG O1 AR\t#q10\n",

	/********************************************************/
	/*							*/
	/*	R: OPFLOAT					*/
	/*							*/
	/********************************************************/

ASG OPFLOAT,	INAREG|FOREFF|FORCC,
	SAREG,		TDOUBLE|TFLOAT,
	SAREG|AWD,	TDOUBLE|TFLOAT,
		0,	RLEFT|RESCC,
		"\tZLZH O1 AR\t#r1\n",

ASG OPFLOAT,	INAREG|FOREFF|FORCC,
	SAREG|AWD,	TDOUBLE|TFLOAT,
	SAREG|AWD,	TDOUBLE|TFLOAT,
		0,	RLEFT|RESCC,
		"\tZL O22 AL,AR\t#r2\n",

OPFLOAT,	INAREG|INTAREG|FORCC,
	STAREG,		TDOUBLE|TFLOAT,
	SAREG|AWD,	TDOUBLE|TFLOAT,
		0,	RLEFT|RESCC,
		"\tZLZH O1 AR\t#r3\n",

OPFLOAT,	INAREG|INTAREG|FORCC,
	SAREG|AWD,	TDOUBLE|TFLOAT,
	SAREG|AWD,	TDOUBLE|TFLOAT,
		NAREG|NASL,	RESC1|RESCC,
		"\tZLZG := AL\t#r4\n\tZLZG O1 AR\t#r4\n",

	/********************************************************/
	/*							*/
	/*	S: OTHER					*/
	/*							*/
	/********************************************************/

PLUS,	INAREG|INTAREG,
	SBREG,		TWORD,
	SCON,		TANY,
		NAREG,	RESC1,
		"\twZG laddr AL.ZO\t#s1\n",

	/********************************************************/
	/*							*/
	/*	DEFAULT ACTIONS FOR HARD TREES ( REWRITING )	*/
	/*							*/
	/********************************************************/

# define DF(x) FORREW,SANY,TANY,SANY,TANY,REWRITE,x,""

UNARY MUL,	DF( UNARY MUL ),

INCR,	DF(INCR),

DECR,	DF(INCR),

ASSIGN,	DF(ASSIGN),

STASG,	DF(STASG),

FLD,	DF(FLD),

OPLEAF,	DF(NAME),

OPLOG,	FORCC,
	SANY,	TANY,
	SANY,	TANY,
		REWRITE,	BITYPE,
		"",

OPLOG,	DF(NOT),

COMOP,	DF(COMOP),

INIT,	DF(INIT),

OPUNARY,	DF(UNARY MINUS),

ASG OPANY,	DF(ASG PLUS),

OPANY,	DF(BITYPE),

FREE,	FREE,
	FREE,	FREE,
	FREE,		FREE,
		FREE,	FREE,
		"help; i'm in trouble\n"
};

/*----------------------------- END ----------------------------------------*/
