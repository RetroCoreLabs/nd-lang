/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)local2.c	3.4	88/08/24
| Function	: Service routines particular to pass 2.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   struct hoptab ioptab[]	: Array of structures of type hoptab, 
|				  holding operator names ,symbols and strings.
|   char *rnames[]		: Array of pointers to register number tokens.
|   int rstatus[]		: Array holding register type information.
|   int rnumber[]		: Array holding register numbers.
|   struct respref respref[]	: Array of structures types respref, holding
|				  resource preference information.
|   char *ccbranches[]		: Array of pointers to assembler code strings
|			  	  representing condition codes.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 22-JAN-1985	| Steve Marsden	| Bug fixes.
|  1.3	| 24-JAN 1985	| E.M.Padua	| Internal documentation.
|  1.4	| 29-JAN-1985	| Steve Marsden	| Integrate ACE changes.
|  1.5	| 31-JAN-1985	| Steve Marsden	| Documentation
|  2.1	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-FEB-1985	| Steve Marsden	| Bug fix in zzzcode 'A'.
|  2.3	| 12-FEB-1985	| Steve Marsden	| Bug fix in zzzcode 'U'.
|  2.4	| 18-FEB-1985	| Steve Marsden	| Integrate ACE changes.
|  2.5  | 07-MAR-1985	| Eric Padua	| Fix zzzcode 'A' float not made double
|  2.6	| 27-MAR-1985	| Steve Marsden	| Remove type fiddling in zzzcode 'A'
|  2.7	| 09-APR-1985	| Steve Marsden	| No mixed types in zzzcode 'A'.
|  2.8	| 07-OCT-1985	| Eric Padua	| Allowed record register 'r' to be used
|	|		|		| in register tables - L001
|  2.9  | 31-JAN-1986	| Steve Mayer   | Bug fix in setregs.
|  3.2  | 10-APR-1986	| Steve Marsden	| Use T<macro>s where appropriate
`---------------------------------------------------------------------------*/
# include "mfile2.h"
# include "assdefs.h"
# include <ctype.h>
# include <stdlib.h>

/* a lot of the machine dependent parts of the second pass */

# define BITMASK(n) ((1L<<n)-1)

static char *sccs_id = "@(#)local2.c	3.4(NDIX 1.1)	86/08/07" ;

/*============================== DESCRIPTION =================================
| Name		: where
| Function	: Outputs to standard error the filename and line no. where
|		  the error took place.
| Method	: Self evident
| Note		: where() is different in pass1 and pass2.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   c		: c is a char, representing the type of error found.
|		  This is used in where(), in pass1 (code.c).
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   filename	: File name
|   lineno	: Line number.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
where(c){
	fprintf( stderr, "%s, line %d: ", filename, lineno );
	}

/*============================== DESCRIPTION =================================
| Name		: lineid
| Function	: Output line l and function fn.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   l		: Line number l.
|   fn		: Pointer to function name string.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
lineid( l, fn ) char *fn; {
	output( "%c	line %d, file %s\n", '#', l, fn );
	}


/*============================== DESCRIPTION =================================
| Name		: eobl2
| Function	: Output end of block (pass2) information, defining the size
|		  of local data storage and predefined data ($LFU symbol).
| Method	: Output assembler code setting $LFU in bytes.
|		  Reset max. no. args.
| Notes		: $LFU is the size of the local data storage for the block 
|		  plus the predefined storage requirements in bytes.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   maxoff	: Current max offset from stack pointer in bits.
|   ftnno	: Function number.
| Modified:
|   maxargs	: Reset max. no. arguments .
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 12-FEB-85	| WFW (ACE)	| added code for 'ret' instruction
`---------------------------------------------------------------------------*/
void
eobl2(){
	OFFSZ spoff;	/* offset from stack pointer */
	spoff = maxoff;
	spoff /= SZCHAR;
	SETOFF(spoff,4);

	output(TFEND);

#ifndef VAX_UNIX
	output ("LFU%d:	equ %ld\n", ftnno, spoff);
#else
	output("\t.set LFU%d, %ld\n", ftnno, spoff);
#endif VAX_UNIX

	maxargs = -1;
	}

/*============================== DESCRIPTION =================================
| Name		: hopcode
| Function	: Output appropriate operator string from ioptab[] table.
| Method	: Output operator string corresponding to 'o' , from column
|		  specified by 'f'.
|		  f = 1 Take string for 'o' from column string 1.
|		  f = 2 Take string for 'o' from column string 2.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   f		: hoptab structure indicator. 
|		  If f is 1 take the operator string from the first
|		  string column of hoptab.
|		  If f is 2 take the operator string from the second
|		  string column of hoptab.
|   o		: Bit mask used to specify the operator string required.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   ioptab[]	: Array of structures of type hoptab, holding operator string
|		  information.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
/*
 * Define ioptab - table holding assembler instructions for simple
 * operations.
 * Table holds operator and two forms of the instruction - the expand code
 * 'O' controls which form to use.
 */
struct hoptab { int opmask; char * opstr_1; char * opstr_2; } ioptab[] = {

	ASG PLUS, 	"+",	"add",
	ASG MINUS, 	"-",	"sub",
	ASG MUL, 	"*",	"mul",
	ASG DIV, 	"/",	"div",
	ASG OR, 	"or",	"",
	ASG ER,		"xor",	"",
	ASG AND, 	"and",	"",
	PLUS,		"+",	"add",
	MINUS,		"-",	"sub",
	MUL,		"*",	"mul",
	DIV,		"/",	"div",
	OR,		"or",	"",
	ER,		"xor",	"",
	AND,		"and",	"",
	-1, 		"",	""	};

void
hopcode( f, o ){

	register struct hoptab *q;

	for( q = ioptab;  q->opmask>=0; ++q ){
		if( q->opmask == o ){
			output( "%s", ( f == '1' ? q->opstr_1 : q->opstr_2 ));
			return;
			}
		}
	cerror( "no hoptab for %s", opst[o] );
	}

/********** Register Information ************/
char *
rnames[] = {  /* keyed to register number tokens */

	"r1", "r2",
	"r3", "r4",
	"b",  "r",		/* EMP added r register (record reg) L001 */
	};

int rstatus[] = {
	SAREG|STAREG, SAREG|STAREG,
	SAREG|STAREG, SAREG,	/* r4 is needed by pc - stevem 11 Sept 1985 */
	SBREG,	      SBREG,	/* r is the record register EMP L001 */		
	};

int rnumber [] = {	/* register number table */
	1, 2,
	3, 4,
	-1,-1,		/* Added register no. -1 for record reg EMP L001 */
	};

/*============================== DESCRIPTION =================================
| Name		: tlen
| Function	: Give the number of bytes necessary to store operator
|		  at node p.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to node whose operator you require storage info.
| Output:
| Return:
|   1		: 1 byte of storage for chars or unsigned chars.
|   2		: 2 bytes of storage for short ints, or unsigned short ints.
|   4		: 4 bytes of storage is the default, ie integers, floats, longs.
|   8		: 8 bytes of storage for double precision.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
tlen(p) NODE *p;
{
	switch(p->in.type) {
		case CHAR:
		case UCHAR:
			return(1);

		case SHORT:
		case USHORT:
			return(2);

		case DOUBLE:
			return(8);

		default:
			return(4);
		}
}

/*============================== DESCRIPTION =================================
| Name		: mixtypes
| Function	: Detect mixed floating and integral type nodes.
| Method	: If one of the two nodes is DOUBLE or FLOAT and the other
|		  is not , return 1 : else return 0.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to node whose type you are checking.
|   q		: Pointer to node whose type you are checking.
| Output:
| Return:
|   1 		  If one op is of type FLOAT or DOUBLE and the other is not
|   0		  Otherwise.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
mixtypes(p, q) NODE *p, *q;
{
	register tp, tq;

	tp = p->in.type;
	tq = q->in.type;

	return( (tp==FLOAT || tp==DOUBLE) !=
		(tq==FLOAT || tq==DOUBLE) );
}

/*============================== DESCRIPTION =================================
| Name		: prtype
| Function	: Print the appropriate assembler code symbol for the given
|		  node .
| Method	: Look at the type at node n.
|		  Output the appropriate code accordingly.
|		  Output error if node of illegal type is entered.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   n		: Print out the symbol of the node pointed to by n.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
prtype(n) NODE *n;
{
			/* calls to output changed to putc */
	switch (n->in.type)
		{
		case DOUBLE:
			putc('d', fout);
			return;

		case FLOAT:
			putc('f', fout);
			return;

		case LONG:
		case ULONG:
		case INT:
		case UNSIGNED:
			putc('w', fout);
			return;

		case SHORT:
		case USHORT:
			putc('h', fout);
			return;

		case CHAR:
		case UCHAR:
			fputs( "by", fout);
			return;

		default:
			if ( !ISPTR( n->in.type ) )
				cerror("prtype- bad type %d",n->in.type);
			else {
				putc('w', fout);
				return;
				}
		}
}

/*============================== DESCRIPTION =================================
| Name		: regnam
| Function	: Print register type and number for node p.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   Pointer to node that wish reg info about.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnumber[]	: Array containing register numbers.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 11-SEP-85	| Steve Marsden	| Added B reg name output.
`---------------------------------------------------------------------------*/
regnam(p) register NODE *p;
{
       if (p->in.op != REG) cerror("not REG-node in regnam");
       /*
	* Added capability to output the name of the B reg aswell
	* - stevem 11 Sept 1985
	*/
	if ( rnumber[p->tn.rval] < 0 )
		output( rnames[p->tn.rval] );
	else {
	       prtype(p);
	       output("%d",rnumber[p->tn.rval]);
	}
}

/*============================== DESCRIPTION =================================
| Name		: zzzcode
| Function	: Matching codes starting with 'Z' are expanded to the 
|		  appropriate assembler code , according to the symbol following
|		  immediately after 'Z'.
| Method	: Expand the following codes:
|
| A:              Assignment and load register
| D:              INCR and DECR
| E:              INCR and DECR (FOREFF)
| F:              Register type of right operand
| G:              Register number for RESC1
| H:              Register number for left operand
| I:              Conditional branch
| J:              Register number of right operand
| L:              Type of left operand
| N:              Logical ops, turned into 0-1 in register from RESC1
| O:		  Offset - No literal ($ sign) prefix.
| R:              Type of right operand
| S:              Structure assignement
| U:              -n, for unsigned right shifts
| V:              Structure assignement, for argument
| X:              Offset to next argument region
|           
| Notes		: zzzcodes are apparently machine dependent (expand codes
|		  are machine independent).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree currently being procesed.
|   c		: zzz code character to be expanded.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnumber[]	: Array holding reg numbers.
|   resc[]	: Array of node types, holding resource info of tree 
|		  being processed.
|   xdebug	: Debugging flag.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 07-MAR-85	| Eric Padua	| 'A'-Suppress floats changing to double
|  1.3	| 27-MAR-85	| Steve Marsden	| 'A'-Suppress all type changes.
|  1.4	| 09-APR-1985	| Steve Marsden	| 'A'-no mixed types!
|  1.5	| 11-SEP-1985	| Steve Marsden	| 'A'-allow assign to reg.
|  1.6	| 26-SEP-1985	| Eric Padua	| 'N'-allow CHAR type logical ops.(pc)
`---------------------------------------------------------------------------*/
void
zzzcode( p, c ) register NODE *p; {
	register m;
	CONSZ val;

	switch( c ){

	case 'N':  /* logical ops, turned into 0-1 */
		/* use register given by register 1 */
		/* Test for byte size operands - EMP */
		{
			register NODE *n;

			n = getlr( p, 'R' );

			cbgen( 0, m=getlab(), 'I' );
			deflab( p->bn.label );    /* BJN 830802 */
			
			/* Allow byte size operands - EMP */
			/* output("\tw%d clr\n",rnumber[ getlr( p, '1' )->tn.rval ]);*/
			output("\t");
			prtype(n);
			output("%d clr\n",rnumber[ getlr( p, '1' )->tn.rval ]);

			deflab( m );
		}
		return;

	case 'I':	/* Conditional Branch	*/
	case 'P':
		cbgen( p->in.op, p->bn.label, c );
		return;

	case 'O':	/* Added by J.Winter 24/10/84 */
		/* Print out the value of the right operand as an offset */
		{
		register NODE *r;

			if ( optype(p->in.op) != LTYPE ){
				r = getlr(p, 'R');
				output("%d", r->tn.lval);
			}
		}
		return;

	case 'A':	/* Assignment , and load register	*/
		{
		register NODE *l, *r;
		int ll;

			ll = val;
			if (xdebug) eprint(p, 0, &ll, &ll);
			r = getlr(p, 'R');
			if (optype(p->in.op) == LTYPE || p->in.op == UNARY MUL)
				{
				l = resc;
				/* changed to allow any types - stevem */
				l->in.type = r->in.type ;
				}
			else    l = getlr(p, 'L');

			/* Right son of assignment is a constant	*/
			if (r->in.op == ICON  && r->in.name == NULL) {
				if (r->tn.lval == 0) {
					prtype(l);
					output(" stz ");
					adrput(l);
					return;
				}
				if (r->tn.lval == 1) {
					prtype(l);
					output(" set1 ");
					adrput(l);
					return;
				}
			}
			if (l->in.op == REG) {
				regnam(l);
				output(" := ");
				adrput(r);
				return ;
			}
			/*
			 * Added test for assignment TO a register
			 * - stevem 11 Sept 1985
			 */
			if (r->in.op == REG) {
				regnam(r);
				output(" =: ");
				adrput(l);
				return ;
			}
			prtype(l);
			output(" move ");
			adrput(r);
			output(",");
			adrput(l);
		}
		return;

		case 'D': /* INCR and DECR */
			/* Call zzzcode() recursively on 
			 * left subtree, giving 'A' zzz code
			 * then fall through to 'E'.
			 */
			zzzcode(p->in.left, 'A');
			output("\n\t");
		case 'E': /* INCR and DECR, FOREFF */   /* AL 830805 */
			if (p->in.right->tn.lval == 1) {
				prtype(p->in.left);
				output(" %s ", (p->in.op == INCR ? "incr" : "decr") );
				adrput(p->in.left);
				return;
			}
			prtype(p->in.left);
			output(" %s ", (p->in.op == INCR ? "add2" : "sub2") );
			adrput(p->in.left);
			output(",");
			adrput(p->in.right);
			return;

			case 'F':  /* register type of right operand */
			{
			register NODE *n;
			register int ty;

				n = getlr( p, 'R' );
				ty = n->in.type;

				if (xdebug) output("->%d<-", ty);

				if ( ty==DOUBLE)
					output("d");
				else	if ( ty==FLOAT )
						output("f");
					else	output("w");
			}
			return;

		case 'G': /* register number of resc[1] AL 830801 */
		case 'H': /* register number of left operand AL 830802 */
		case 'J': /* register number of right operand BJN 830809 */
			{
			register NODE *n;
			int regno;

				n = getlr( p, (c == 'G' ? '1' : 
					(c == 'H' ? 'L' : 'R') ) );
				if (n->in.op != REG)
					fprintf(stderr,"error in Z%c. %p not REG node\n",c,n);
				output("%d",rnumber[n->tn.rval]);
			}
			return ;

		case 'L': /* type of left operand */
		case 'R': /* type of right operand */
			{
			register NODE *n;

				n = getlr ( p, c);
				if (xdebug) output("->%d<-", n->in.type);

				prtype(n);
			}
			return;

		case 'X': /* output LFUftnno+ for arguments 
			   * Offset to next argument region
			   */
			output("+LFU%d",ftnno);
			return;

		case 'U': /* - n, for unsigned right shifts */
			  /* AL 830809 */
			  /* add $ - stevem */
			output("$%d", - p->in.right->tn.lval );
			return;

		case 'V': /* structure assignment for argument AL 830801 */
		case 'S': /* structure assignment */
			{
			int sizeprint;
			register NODE *l, *r;
			register size;

				if( p->in.op == STASG ) {
					l = p->in.left;
					r = p->in.right;
				}
				else	if( p->in.op == STARG ) {
						/* store an arg into a temporary */
						fprintf(stderr,"STARG found in ZS \n");
						l = getlr( p, '3' );
						r = p->in.left;
					}         
					else	cerror( "STASG bad" );

				if( r->in.op == ICON ) r->in.op = NAME;
				else if( r->in.op == REG ) r->in.op = OREG;
				else if( r->in.op != OREG ) cerror( "STASG not ICON,REG or OREG" );

				size = p->stn.stsize;

				if( size <= 0 || size > 65535 )
					cerror("structure size (%d) <=0 or >65535",size);

				sizeprint = 0;
				switch(size) {
				case 1:	/* byte move	*/
					output("by move "); 
					break;
				case 2:	/* Half word move	*/
					output("h move ");
					break;
				case 4:	/* Word move	*/
					output("w move ");
					break;
				case 8:	/* Double word move	*/
					output("d move ");
					break;
				default:
					output("by bmove ");
					sizeprint = 1;
					break;
				}
				adrput(r);
				output(",");
				adrput(l);

				if (c == 'V') {
					/* FOR ARGUMENT add +LFUftnno to adr of l */
					output("+LFU%d",ftnno);
				}

				if (sizeprint)
					output(",$%d\n",size);
				else	output("\n");

				if( r->in.op == NAME ) r->in.op = ICON;
				else if( r->in.op == OREG ) r->in.op = REG;

			}
			return;

		default:
			cerror( "illegal zzzcode '%c'",c );
		}
	}

/*============================== DESCRIPTION =================================
| Name		: rmove 
| Function	: Make a register move from rs to rt, type held is t.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   rt		: Destination register number.
|   rs		: Source register number.
|   t		: Type of contents of register being moved.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnumbers[]	: Array of register numbers.
|   rnames[]	: Array of register names.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
rmove( rt, rs, t )
TWORD t;
{

       output("\t%s%d =: %s\n",
             (t == FLOAT ? "f" : (t == DOUBLE ? "d" : "w")),
             rnumber[rs], rnames[rt]);
       }

struct respref
respref[] = {
       INTAREG|INTBREG,	INTAREG|INTBREG,
       INAREG|INBREG,	INAREG|INBREG|SOREG|STARREG|STARNM|SNAME|SCON,
       INTEMP,		INTEMP,
       FORARG,		SOREG,
       INTEMP,		INTAREG|INAREG|INTBREG|INBREG|SOREG|STARREG|STARNM,
       0,		0
       };

/*============================== DESCRIPTION =================================
| Name		: setregs
| Function	: Set up the number of temporary (scratch) registers available,
|		  and setup the initial status of reg vars.
| Method	: Set no. of free registers to 4 if NOREGVARS is defined,
|		  Else set the no. free regs. to be max. number of temporary
|			regs + 1, or the min. number of reg variables,
|			which ever is the larger.
|		  Set the status of reg variables.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   maxtreg	: Maximum no. of temporary registers allowed.
| Modified:
|   fregs	: No. of free regs. available.
|   rstatus[]	: Array containing type info about register variables.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 07-OCT-85	| Steve Marsden	| Test fregs against 5, allowing for
|	|		|		| the record register. This should be
|	|		|		| a manifest constant, but who cares?
|  1.3	| 31-JAN-86	| Steve Mayer	| Replaced above test with test to
|	|		|		| limit fregs to MAXRVAR + 1
`---------------------------------------------------------------------------*/
void
setregs(){

       register int i;

       /* use any unused variable registers as scratch register */
       fregs = maxtreg >= MINRVAR ? maxtreg + 1 : MINRVAR;

       if (fregs > MAXRVAR +1) /* Limit on free registers - Steve Mayer */
		fregs = MAXRVAR + 1 ;

       for (i = MINRVAR; i <= MAXRVAR; ++i)
             rstatus[i] = i < fregs ? SAREG|STAREG : SAREG;
       
       }

/*============================== DESCRIPTION =================================
| Name		: szty
| Function	: Size in registers needed to hold thing of type t.
| Method	: Self-evident.
| Notes		: Always returns 1 register !!
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   t		: Type
| Output:
| Return:
|   1		: No. of registers ever required.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
int
szty(TWORD t){
       return( 1 );
       }

/*============================== DESCRIPTION =================================
| Name		: callreg
| Function	: Allocate a call reg.
| Method	: Self-evident.
| Notes		: Always returns register R1. !!
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree currently being processed.
| Output:
| Return:
|   R1		: Register 1 is always used for call regs.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
callreg(p) NODE *p; {
       return( R1 );
       }

/*============================== DESCRIPTION =================================
| Name		: canaddr
| Function	: Check that the node can be used as an address without further
|		  work.
| Method	: Check for leaf types , or indirection from stack pointer.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top of the tree being processed.
| Output:
| Return:
|   1		: Can be used as address
|   0		: Cannot be used as address
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
canaddr( p ) NODE *p; {
	register int o = p->in.op;

	if( o==NAME || o==REG || o==ICON || o==FCON || o==OREG || (o==UNARY MUL && shumul(p->in.left)) ) return(1);
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: shltype
| Function	: Identify whether operator 'o' in tree 'p' is a leaf type.
| Method	: Return 1 if the node fits any of the descriptions of a leaf
|		  node, return 0 otherwise.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   o		: Operator that is being tested for leaf type.
|   p		: Pointer to the tree currently being processed.
| Output:
| Return:
|   1		: If the operator o is leaf type.
|   0		: Otherwise.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
shltype( o, p ) register NODE *p; {
	return( o== REG || o == NAME || o == ICON || o == FCON || o == OREG || ( o==UNARY MUL && shumul(p->in.left)) );
	}

/*============================== DESCRIPTION =================================
| Name		: flshape
| Function	: Check that node can be used as the descendent of a bit field
|		  node (Node is field shape), ie Is addressable by a bit
|		  field node.
| Method	: Self-evident.
| Notes		: Used only once in code generator, called from match.c, in
|		  routine tshape().
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
| Output:
| Return:
|   1		: If node is of the appropriate shape.
|   0		: Otherwise.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
flshape( p ) register NODE *p; {
	return( p->in.op == REG || p->in.op == NAME || p->in.op == ICON ||
		p->in.op == OREG );
	}

/*============================== DESCRIPTION =================================
| Name		: shtemp
| Function	: Check that shape of node is suitable for expressing a 
|		  temporary storage location.
| Method	: Self-evident.
| Notes		: Called only once in code generator from routine tshape(),
|		  in match.c.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of node being processed.
| Output:
| Return:
|   1		: If node is of the appropriate shape.
|   0		: Otherwise.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
shtemp( p ) register NODE *p; {
	if( p->in.op == STARG ) p = p->in.left;
	return( p->in.op==NAME || p->in.op ==ICON || p->in.op == OREG || (p->in.op==UNARY MUL && shumul(p->in.left)) );
	}

/*============================== DESCRIPTION =================================
| Name		: shumul
| Function	: Check that node has indirection (OREG), and that the reg
|		  it addresses is in the current stack frame (ie holds local
|		  data).
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top of the tree currently being processed.
| Output:
| Return:
|   STARNM	: ???
|   0		: No indirect addressing or addresses global data.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   xdebug	: Debugging flag.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
shumul( p ) register NODE *p; {
	register o;
	extern int xdebug;

	if (xdebug) {
		 printf("\nshumul:op=%d,lop=%d,rop=%d", p->in.op, p->in.left->in.op, p->in.right->in.op);
		printf(" prname=%s,plty=%d, prlval=%lD\n", p->in.right->in.name, p->in.left->in.type, p->in.right->tn.lval);
		}

	o = p->in.op;
	/* this is the only form of indirect addressing on ND500 */
	if( o == OREG && p->tn.rval == FP) return( STARNM);
	return( 0 );
	/* STARREG is really auto incr/decr */
	/* this is not possible to do on ND500 */

	}

/*============================== DESCRIPTION =================================
| Name		: adrcon
| Function	: Output a constant/absolute address.
| Method	: Self-evident.
| Notes		: Called once from expand(), in match.c.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   val		: Absolute address.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
adrcon( val ) CONSZ val; {
	output( CONFMT, val );
	}

/*============================== DESCRIPTION =================================
| Name		: conput
| Function	: Output a constant.
| Method	: If ICON node call acon() to output constant.
|		  If REG node output the reg number token.
|		  Otherwise output error message and terminate.
| Notes		: Called only once from expand(), match.c.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnames[]	: Array of pointers to register number tokens.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
conput( p ) register NODE *p; {
	switch( p->in.op ){

	case ICON:
		acon( p );
		return;

	case REG:
		output( rnames[p->tn.rval] );
		return;

	default:
		cerror( "illegal conput" );
		}
	}

/*============================== DESCRIPTION =================================
| Name		: adrput
| Function	: Output code for constants, or an address with offsets from p
| Method	: If the operator at node p is a bit field op, move down
|		  the left subtree (address of bitfield).
|		  Switch on the operator of p, outputing the appropriate
|		  code.
|		  If the op is a constant type, then output code.
|		  If a register type of node (REG,OREG..) is found,
|			Output the address (right value), or constant if
|			the type is NULL.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnames[]	: Array of pointers to reg number tokens.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
adrput( p ) register NODE *p; {
	register int r;

	if( p->in.op == FLD ){
		p = p->in.left;
		}
	switch( p->in.op ){

	case NAME:
		acon( p );
		return;

	case ICON:
		/* Change in the Assembler used by Unix => addressable value
		 * and constant value both prefixed by '$' */
		output( "$" );
		acon( p );
		return;

	case FCON:
		output("$%.20e", p->fpn.dval);
		return;

	case REG:
		output( rnames[p->tn.rval] );
		return;

	case OREG:
		r = p->tn.rval;
		output( "%s.", rnames[ p->tn.rval ] );
		if( p->tn.lval != 0 || p->in.name != NULL)
			acon( p );
		else	output("0");
		return;

	case UNARY MUL:
		/* STARNM or STARREG found */
		if( tshape(p, STARNM) ) {
			output( "ind(");
			adrput( p->in.left);	/* Call adrput() recursively
						 * on left subtree	*/
			output(")");
			}
		else {	/* STARREG - really auto inc or dec */
			register NODE *q;
			fprintf ( stderr,"illegal adrput auto inc or dec \n");
			output("%s(%s)%s", (p->in.left->in.op==INCR ? "" : "-"),
				rnames[p->in.left->in.left->tn.rval], 
				(p->in.left->in.op==INCR ? "+" : "") );
			p->in.op = OREG;
			p->tn.rval = p->in.left->in.left->tn.rval;
			q = p->in.left;
			p->tn.lval = (p->in.left->in.op == INCR ? -p->in.left->in.right->tn.lval : 0);
			p->in.name = NULL;
			tfree(q);
		}
		return;

	default:
		cerror( "illegal address" );
		return;

		}

	}

/*============================== DESCRIPTION =================================
| Name		: acon
| Function	: Actually output the assembler code for a constant.
| Method	: If the node p, actually contains the value of the constant
|		  (name is NULL), then output the constant.
|		  Else if the constant is named (labelled), and no offset is
|		  present, output the label.
|		  Else output the label + the offset to the value of the 
|		  constant.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
acon( p ) register NODE *p; {

	if( p->in.name == NULL ){	/* Normal constant	*/
		output( CONFMT, p->tn.lval);
		}
	else if( p->tn.lval == 0 ) {	/* Labelled constant	*/
		output( "%s", p->in.name );
		}
	else {		/* Labelled constant with offset to the value	*/
		output( "%s+", p->in.name );
		output( CONFMT, p->tn.lval );
		}
	}

/*============================== DESCRIPTION =================================
| Name		: genscall
| Function	: Generate structure valued call.
| Method	: Make a call to gencall().
| Notes		: Appears to do nothing more than gencall().
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cookie	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: If call node reduced successfully and result in A or B  reg.
|   0		: If cannot reduce call node and put result in a A or B  reg.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
genscall( p, cookie ) register NODE *p; {
	return( gencall( p, cookie ) );
	}

/*============================== DESCRIPTION =================================
| Name		: gencall
| Function	: Generate code for the call node at p.
| Method	: If arguments exist setup argument size.
|		  Otherwise set argsize to 0.
|		  If the call is a structure call then check the structure
|		  size and update the argument size if necessary.
|		  Update maxargs if no. args is > maxargs.
|		  If there are arguments, make a temporary node, put in 
|		  	the offset, and generate the code for the args.
|			Free the temp node.
|		  Generate code for the left subtree of the call node.
|		  Set the operator of the call node to UNARY CALL.
|		  Call match to match the remaining tree, and put the result
|		  in an A or B reg.
|		  Returns 0 if successfully matched ,1 otherwise.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cookie	: Preferred objective of processing tree p.
| Output:
| Return:
|   0		: If successfully generated code and put result in an A or B
|		  reg.
|   1		: Otherwise.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   maxargs	: Max no. arguments.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
gencall( p, cookie ) register NODE *p; {
	register NODE *p1, *ptemp;
	register temp, temp1;
	register m;

	if( p->in.right ) temp = argsize( p->in.right );
	else temp = 0;

	if( p->in.op == STCALL || p->in.op == UNARY STCALL ){
		/* set aside room for structure return */

		if( p->stn.stsize > temp ) temp1 = p->stn.stsize;
		else temp1 = temp;
		}

	if( temp > maxargs ) maxargs = temp;
	SETOFF(temp1,4);

	if( p->in.right ){ /* make temp node, put offset in, and generate args */
		ptemp = talloc();
		ptemp->in.op = OREG;
		ptemp->tn.lval = ARGINIT / SZCHAR;	/* offset */
		ptemp->tn.rval = FP;
		ptemp->in.name = NULL;
		ptemp->in.rall = NOPREF;
		ptemp->in.su = 0;
		genargs( p->in.right, ptemp );
		free_node( ptemp );
		}

	p1 = p->in.left;
	if( p1->in.op != ICON ){
		if( p1->in.op != REG ){
			if( p1->in.op != OREG ){
				if( p1->in.op != NAME ){
					order( p1, INAREG );
					}
				}
			}
		}


	p->in.op = UNARY CALL;
	m = match( p, INTAREG|INTBREG );
	return(m != MDONE);
	}

/* tbl */
char *
ccbranches[] = {
       "	if =  go	L%d:h\n",
       "	if >< go	L%d:h\n",
       "	if <= go	L%d:h\n",
       "	if <  go	L%d:h\n",
       "	if >= go	L%d:h\n",
       "	if >  go	L%d:h\n",
       "	if <<= go	L%d:h\n",
       "	if << go	L%d:h\n",
       "	if >>= go	L%d:h\n",
       "	if >> go	L%d:h\n",
       };
/* tbl */

/*============================== DESCRIPTION =================================
| Name		: cbgen
| Function	: Output conditional or unconditional branch code.
| Method	: If o = 0 then output unconditional code.
|		  Else output the appropriate code by referencing ccbranches[]
|		  relative to EQ (ie o-EQ).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   o		: Type of condition indicator. 0 = unconditional ,o>0 
|		  one of the conditional codes in ccbranches[].
|   lab		: Label.
|   mode	: Parameter is never used !!!
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   opst[]	: Array of pointers to operator strings. 
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
cbgen( o, lab, mode ) {

/* tbl */
       if( o == 0 ) output( TJMPLABN, lab );
/* tbl */
       else {
             if( o > UGT ) cerror( "bad conditional branch: %s", opst[o] );
             output( ccbranches[o-EQ], lab );
             }
       }

/*============================== DESCRIPTION =================================
| Name		: nextcook
| Function	: Return alternative cookies, if the match with the
|		  previous cookie has failed.
|		  Otherwise return the rewrite cookie FORREW.
| Method	: If the original cookie is for rewrite, and this has failed
|		  then return 0, hopeless case.
|		  Try to return alternative cookies according to the original
|		  cookie.
|		  If all else fails return the rewrite cookie FORREW.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cookie	: Preferred objective of processing tree p.
| Output:
| Return:
|   An alternative cookie.
|   0 		: If original cookie was for rewrite FORREW.	
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
nextcook( p, cookie ) NODE *p; {
	/* we have failed to match p with cookie; try another */
	if( cookie == FORREW ) return( 0 );  /* hopeless! */
	if( !(cookie&(INTAREG|INTBREG)) ) return( INTAREG|INTBREG );
	if( !(cookie&INTEMP) && asgop(p->in.op) ) return( INTEMP|INAREG|INTAREG|INTBREG|INBREG );
	return( FORREW );
	}

/*============================== DESCRIPTION =================================
| Name		: lastchance
| Function	: Suppose to give a last chance alternative to matching the
|		  expression tree, but not implemented.- DOES NOTHING
| Method	: Self-evident.
| Notes		: Does nothing.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   0		: Does nothing.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
lastchance( p, cook ) NODE *p; {
	/* forget it! */
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: optim2
| Function	: Perform local tree transformations and optimisations.
| Method	: Looks at op at node p.
|		  If AND operator found, try to swap left and right sons.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
optim2( p ) register NODE *p; {

	register NODE *r;

	switch( p->in.op ) {

	case AND:
		/* commute L and R to eliminate compliments and constants */
		if( (p->in.left->in.op==ICON&&p->in.left->in.name==NULL) || p->in.left->in.op==COMPL ) {
			r = p->in.left;
			p->in.left = p->in.right;
			p->in.right = r;
			}
		break;
	case SCONV:
		if( p->in.type == UNDEF ) {
			/*
			 * remove SCONV to VOID
			 */
			r = p->in.left;
			*p = *r;
			free_node( r );
		}
		break;
		}
	}

/*============================== DESCRIPTION =================================
| Name		: main
| Function	: Entry point of code generator.
| Method	: Exit with status from mainp2 (in reader.c).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   argc	: No. arguments.
|   argv	: Pointer to argument string. 
| Output:
| Return:
|   Exits with return status from mainp2( argc, argv )
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
# if !defined( ONEPASS ) && !defined( FONEPASS )

main( argc, argv ) char *argv[]; {
	exit( mainp2( argc, argv ) );
	}

# endif ( ONEPASS && FONEPASS )

/*============================== DESCRIPTION =================================
| Name		: myreader
| Function	: Put in OREG nodes, put tree in canonical form and try to 
|		  optimise tree by attempting to swap swapable subtrees.
| Method	: Call canon(), to canonicalise tree and put in OREG nodes.
|		  Call walkf(p,optim2), to perform a post-order traversal
|		  calling optim2() at each node .
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
myreader(p) register NODE *p; {
	canon( p );		/* expands r-vals for fileds */
	walkf( p, optim2 );
	}

/*============================== DESCRIPTION =================================
| Name		: special
| Function	: Check that the values associated with node p , are valid for
|		  a special shape.
| Method	: Switch on the shape given for p.
|		  Check that the special shape and operator conditions
|	   	  are fulfilled.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   shape	: Shape of node p.
| Output:
| Return:
|   1		: If node p is consistant with special shape 'shape'.
|   0		: Not consistant with special shape.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
special( p, shape ) register NODE *p; {

	switch( shape ){

	case SSCON:
	case SCCON:
		if( p->in.op != ICON || p->in.name ) return(0);
		if( p->tn.lval > -129 && p->tn.lval < 128 && shape == SCCON ) return(1);
		else if( p->tn.lval > -32769 && p->tn.lval < 32768 && shape == SSCON ) return(1);
		else return(0);

	case SSOREG:	/* non-indexed OREG */
		if( p->in.op == OREG ) return(1);
		else return(0);

	default:

		cerror( "bad special shape" );

		}

	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: swptree
| Function	: To swap the two left and right subtrees of node p, if
|		  permissable.
| Method	: Self-evident.
| Notes		: Can be used in MYCANON to do special canonicalisation.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
swptree( p )	NODE *p;{
	NODE *temp;

	if (p->in.op == PLUS && ISPTR( p->in.type ) && p->in.left->in.op != OREG && p->in.right->in.op == OREG ) {

		temp = p->in.left;
		p->in.left = p->in.right;
		p->in.right = temp;
	}
}

/*============================== DESCRIPTION =================================
| Name		: output
| Function	: Output to file given by 'fout', the strings given pointed
|		  to by the parameters.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   a1		: Pointer to string to be output.
|   a2		: Pointer to string to be output.
|   a3		: Pointer to string to be output.
|   a4		: Pointer to string to be output.
|   a5		: Pointer to string to be output.
|   a6		: Pointer to string to be output.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
/* VARARGS */
void
output( char *s, ...)
{
	va_list ap;

	va_start(ap, s);
	vfprintf( fout, s, ap);
}
