/*============================== DESCRIPTION ================================= | SCCS ID	: @(#)rdic.c	3.3	88/08/24
| Function	: Read and act upon IC codes.
| Notes		: 
|		(c) ACE-Associated Computer Experts bv,
|		    Amsterdam.
|
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|	retlab	: label at function return.
|	heapsw	: array holding information for generating heap switches.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 30-JAN-1985	| Steve Marsden	| Documentation.
|  2.1	| 01-FEB-1985	| Steve Marsden	| Update rdic()
|  2.2	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.3	| 07-FEB-1985	| Steve Marsden	| Replace LABFMT by AS_LABFMT.
|  2.4	| 11-FEB-1985	| Steve Marsden	| Change output using TBYTES to use
|	|		|		| standard escape sequences + produce
|	|		|		| null character at the end of string.
|  2.5	| 19-FEB-1985	| Steve Marsden	| Remove the output of TFEND by ICFEND 
|	|		|		| as 'ret' instruction is now produced
|	|		|		| by eobl2().
|  2.6	| 22-FEB-1985	| Steve Marsden	| Integrate ACE changes.
|  2.7	| 21-MAR-1985	| Eric Padua	| Implement the ICLCOMM ic code.
|					| Add extra escape chars in ICBYTES.
|  2.8	| 02-APR-1985	| Steve Marsden	| Use new version strings in ICVERS.
|  2.9	| 03-MAY-1985	| Steve Marsden	| Integrate ACE changes.
|  2.10	| 07-MAY-1985	| Steve Marsden	| Use signed comparisons in code
|					| generated for switch statements.
|  2.11	| 07-MAY-1985	| Steve Marsden	| Use unsigned comparisons in jump
|					| table switches.
|  2.12	| 04-SEP-1985	| Eric Padua	| Altered ICBYTES to run correctly
|	|		|		| when compiled using itself !!
|  3.2	| 10-APR-1986	| Steve Marsden	| Correct code for profiling (ICFBEG)
|	|		|		| and use TJMPLABN for unconditional go.
|	|		|		| Fixed ICBYTES again!
`---------------------------------------------------------------------------*/

# include "mfile2.h"
/* read the machine independent 'assembly' instructions */
# include "assdefs.h"

static char *sccs_id = "@(#)rdic.c	3.3(NDIX 1.1)	86/08/07" ;

static void rdstrng( int, char * );
static void genswitch( struct sw *p, int );
static void makeheap(struct sw *, int, int);
static void walkheap(int, int);
static int select(int);

CONSZ retlab = NOLAB;

extern char *version[] ;

#define MAXSTRING 80

/*============================== DESCRIPTION =================================
| Name		: rdic
| Function	: Read IC code + perform appropriate output.
| Method	: Read the code + switch on it.
| Notes		:
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|	retlab	: set by ICFBEG.
|	language: set by ICLANGUAGE ( C,F77,PASCAL,SPL,COBOL allowed ).
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 01-FEB-1985	| Steve Marsden	| ICBSS is not supported.
`---------------------------------------------------------------------------*/
void
rdic()
{
register int code;
register int i;
register int n;
register char *p1, *p2;
register FILE *fp = finp;
long prof;
register long lval;
static int swx; /* count number of cases */
static int swxt; /* total number of cases allowed */
static struct sw swtab[SWITSZ];  /* table for cases within a switch */
static char string1[2*MAXSTRING+1], string2[2*MAXSTRING+1]; /* to handle strings */
	/* read decimal code */
	code = rdin( 10 );
	switch( code ) {
	case ICALIGN:
		output( TALIGN, rdin( 10 ) );
	eoltst:
		if ( getc( fp ) != '\n' )
			cerror( "EOLN not found" );
		break;
	case ICTEXT:
		output( TTEXT );
		goto eoltst;
	case ICDATA:
		output( TDATA );
		goto eoltst;
# ifdef TBSS
	case ICBSS:
		output( TBSS );
		goto eoltst;
# endif TBSS
	case ICLONG:
		output( TXLONG, rdin( 16 ) );
		goto eoltst;
	case ICWORD:
		output( TWORDD, rdin( 10 ) );
		goto eoltst;
	case ICBYTE:
		output( TBYTE, rdin( 10 ) );
		goto eoltst;
	case ICBYTES:
		/* read nuber of bytes in string */
		n = rdin( 10 );
		if( n > MAXSTRING )
			cerror("string too long for ICBYTES");
# ifdef TBYTES
		/*
		 * rewrote this stuff - stevem 9 Sept 1985
		 */
		for (i=0, p1=string1; i<n; i++)
		{
			*p1 = (char)rdin( 10 );
			if ( *p1 >= ' ' && *p1 <= '~' )
				++p1 ;
			else
			{
				*(p1 + 1) = *p1;
				*p1++ = '\\' ;
				switch ( *p1 )
				{
					case '\b' : *p1++ = 'b' ; break ;
					case '\f' : *p1++ = 'f' ; break ;
					case '\n' : *p1++ = 'n' ; break ;
					case '\r' : *p1++ = 'r' ; break ;
					case '\t' : *p1++ = 't' ; break ;
					case '\v' : *p1++ = 'v' ; break ;
					default :   sprintf(p1,"%03o",*p1) ;
						    p1 += 3 ;
				}
			}
		}
		*p1 = '\0';
		output( TBYTES, string1 );
# else TBYTES
		for (i=0; i<n; i++)
		{
			/* select format for output - stevem */
			output( (i == 0) ? TBYTE : TBYTFMT, (char)rdin( 10 ) );
			if (i == (n-1))
				output( "\n" );
			else	output( "," );
		}
# endif TBYTES
		goto eoltst;
	case ICDLABN:
		output( TLABELN, rdin( 10 ) );
		goto eoltst;
	case ICDLABS:
		/* define symbolic label, first read name */
		rdstrng( '\n', string1 );
		output( TLABELS, string1);
		break;
	case ICJLABN:
		output( TJMPLABN, rdin( 10 ) );
		goto eoltst;
	case ICJLABS:
		/* jump to symbolic label */
		rdstrng( '\n', string1 );
# ifdef BRANCHT
		output( TJMPLABS, BRANCHT, string1 );
# else BRANCHT
		output( TJMPLABS, string1 );
# endif BRANCHT
		break;
	case ICFBEG:
		/* read function number */
		n = rdin( 10 );
		/* read return label number */
		retlab = rdin( 10 );
		/* read profile flag */
		prof = rdin( 10 );
		/* read name of function */
		rdstrng( '\n', string1 );
		output( TLABELS, string1 );	/* define name */
		output( TFBEG, n );		/* prologue */
		if( prof ) {			/* do profiling */
			long lab = getlab();
			output( TDATA );
			output( TALIGN, 4 );
			output( TLABELN, lab );
			output( TXLONG, 0L );
			output( TPROF, lab, n );
		}
/*		init_rout( string1, n ); */
		break;
	case ICFEND:
		/*
		This code is immediately followed by BEND,
		defining the common function end.
		No jumping or other code needed
		*/
		/*
		 * Only the C front-end produces ICFEND.
		 * All the others only produce a BEND.
		 * So the 'ret' instruction should be produced
		 * in routine eobl2() (local2.c)
		 * ACE-WFW 850201
		 */
		goto eoltst;
	case ICSKIP:
		output( TSKIP, rdin( 10 ) );
		goto eoltst;
	case ICCOMM:
		lval = rdin( 10 );
		rdstrng( '\n', string1 );
		output( TCOMM, string1, lval);
		break;
# ifdef ND500
	/* ICLCOMM used to put uninitialised local data in the 
	 * bss segment 	-EP
	 */
	case ICLCOMM:
		lval = rdin( 10 );
		rdstrng( '\n', string1 );
		output( TLCOMM, string1, lval);
		break;
# endif ND500
	case ICINIT:
		output( TINIT );
		goto eoltst;
	case ICSWTCH:
		/* start of switch */
		if (swxt != 0) cerror("Illegal start of SWITCH code");
		swxt = rdin( 10 );
		if (swxt >= SWITSZ) cerror("Switch array overflow");
		/* init pointers and counters */
		swx = 1;
		/* no default yet */
		swtab[ 0 ].slab = -1;
		goto eoltst;
	case ICSWDEF:
		if (swtab[ 0 ].slab >= 0)
			cerror("More than one default in case");
		swtab[ 0 ].slab = rdin( 10 );
		goto eoltst;
	case ICSWENT:
		if (swx > swxt)
			cerror("Too many SWITCH entries");
		swtab[swx].slab = rdin( 10 );
		swtab[swx++].sval = rdin( 10 );
		goto eoltst;
	case ICSWEND:
		if (--swx != swxt)
			cerror("Not enough SWITCH entries seen");
		genswitch( swtab, swxt );
		/* mark switch end */
		swxt = 0;
		goto eoltst;
	case ICCOM:
		/* produce comment */
		rdstrng( '\n', string1 );
		output( TCOM, string1 );
		break;
	case ICGLOBL:
		rdstrng( '\n', string1 );
		output( TGLOBL, string1 );
		break;
	case ICFILE:
		rdstrng( '\n', string1 );
		output( "\t.file\t%s\n", string1 );
		break;
	case ICJFEND:
		/* jump to common function end */
# ifdef BRANCHT
		output( TJFEND, BRANCHT, retlab );
# else BRANCHT
		output( TJFEND,  retlab );
# endif BRANCHT
		goto eoltst;
	case ICNEQU:
		lval = rdin( 10 );
		rdstrng( '\n', string1 );
		output( TNEQU, string1, lval );
		break;
	case ICSEQU:
		rdstrng( '\t', string1 );
		rdstrng( '\n', string2 );
		output( TSEQU, string1, string2 );
		break;
	case ICVERS:
		output( TVERSION, version[0], version[1] );
		goto eoltst;
	case ICADDR:
		rdstrng( '\n', string1 );
		output( TADDRC, string1 );
		break;
	case ICSTRING:
		rdstrng( '\n', string1 );
		output( TSTRING, string1 );
		break;
# ifdef STATREG
	case ICSTATREG:
		strmask |= (1 << rdin( 10 ));
		goto eoltst;
# endif STATREG
	case ICLANGUAGE:
		n = (int)rdin( 10 );
		switch( n ) {
		case L_F77:
		case L_C:
		case L_PASCAL:
		case L_SPL:
		case L_COBOL:
			language = n;
			break;
		default:
			cerror( "Unknown language code %d", n);
		}
		goto eoltst;
	case ICI_NOP:
		output( TNOP );
		goto eoltst;
	case ICI_JSR:
		rdstrng( '\n', string1 );
		output( TJSR, string1 );
		break;
	case ICI_RTS:
		output( TRTS );
		goto eoltst;
	case ICFLOAT:
		/* pass the argument as a string */
		rdstrng( '\n', string1 );
		output( TFLT, string1);
		break;
	case ICDOUBLE:
		/* pass the argument as a string */
		rdstrng( '\n', string1 );
		output( TDBL, string1);
		break;
# ifdef TIMPORT
	case ICIMPORT:
		rdstrng( '\n', string1 );
		output( TIMPORT, string1 );
		break;
# endif TIMPORT
# ifdef TEXPORT
	case ICEXPORT:
		rdstrng( '\n', string1 );
		output( TEXPORT, string1 );
		break;
# endif TEXPORT
# ifdef DBX
	case ICSTABS:
		rdstrng( '\n', string1 );
		output( TSTABS, string1 );
		break;
	case ICSTABD:
		rdstrng( '\n', string1 );
		output( TSTABD, string1 );
		break;
	case ICSTABN:
		rdstrng( '\n', string1 );
		output( TSTABN, string1 );
		break;
# endif DBX
	default:
# ifdef COFF
		if( coff2( code ) == 0 )
# endif COFF
		cerror( "Unknown IC code %d\n", code );
	}
}

/*============================== DESCRIPTION =================================
| Name		: rdstrng
| Function	: Read a string from the intermediate code file.
| Method	: Reads characters into the given buffer , until a
|		  specified character is reached.
|		  Generate a compiler error if EOF encountered.
| Notes		: String must be terminated by character chr.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|	chr	: Character to stop reading at.
| Output:
|	string	: Buffer to read into.
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
static void
rdstrng( chr, string ) register char * string; register chr; {
register c;
register FILE *fp = finp;
	while ( (c=getc( fp ))> 0) {
		if( c==chr ) break;
		*string++ = (char)c;
	}
	if (c<0)
		cerror( "Unexpected EOF" );
	else
		/* terminate string */
		*string = 0;
}

/*============================== DESCRIPTION =================================
| Name		: genswitch
| Function	: Output code for a switch statement.
| Method	: Calculate the range of cases in the switch.
|		  If ( 0 < range <= 3*n ) AND ( n >= 4 ) then
|			output code for a direct switch with jump table.
|			return.
|		  If ( n > 8 ) then
|			build heap switch structure.
|			output heap switch code.
|			return.
|		  Otherwise output code for a simple switch.
|
| Notes		:
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|	p	: p points to an array of structures, each consisting
|		  of a constant value and a label.
|		  The first is >=0 if there is a default label;
|		  its value is the label number
|		  The entries p[1] to p[n] are the nontrivial cases
|	n	: Number of entries in p[].
| Output:
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|	heapsw	: used to store default case label.
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
struct sw heapsw[SWITSZ];	/* heap for switches */

static void
genswitch( p, n ) register struct sw *p; {
	register i;
	register CONSZ j, range;
	register dlab, swlab;

	/* Normalize the case values to the TARGET's signed 32-bit form and re-sort.
	 *
	 * Pass 1 sorts the cases with CONSZ (host long, 64-bit on a modern host), so
	 * a target constant like 0x80067409 - which is NEGATIVE as a 32-bit int -
	 * arrives as a large positive value sorted ABOVE the 0x4xxxxxxx cases. The
	 * comparisons emitted here and by walkheap() are the target's SIGNED 32-bit
	 * tests ("if >"), so ordering and tests disagreed and the binary search took
	 * the wrong branch for every such case. Real-world symptom: the NDIX kernel's
	 * ttioctl() switch mis-dispatched every ioctl whose command carries IOC_IN
	 * (0x8.......) and fell through to "default: ENOTTY", so TIOCGETP/gtty failed
	 * on a perfectly good tty - no shell prompt, isatty()==0, ls -l crashing.
	 * Re-establishing the agreement here fixes the direct-jump range test, the
	 * heap layout and the comparisons in one place. */
	for( i=1; i<=n; ++i ){
		CONSZ v = p[i].sval & 0xFFFFFFFF;
		if( v & 0x80000000 ) v -= 0x100000000;
		p[i].sval = v;
		}
	for( i=2; i<=n; ++i ){		/* insertion sort: n is small, keeps value/label paired */
		struct sw tmp;
		register int k;
		tmp = p[i];
		for( k=i-1; k>=1 && p[k].sval > tmp.sval; --k )
			p[k+1] = p[k];
		p[k+1] = tmp;
		}

	range = p[n].sval-p[1].sval;

	if( range>0 && range <= 3*n && n>=4 ){ /* implement a direct switch */

		swlab = getlab();
		dlab = p->slab >= 0 ? p->slab : getlab();

		/* already in r0 */
		output("\tw1 - $");
		output( CONFMT, p[1].sval);
		output("\n\tw1 comp $%ld\n", range);
		output("\tif >> go L%d:h\n", dlab);
		output("\tjumpg L%d (r1)\n", swlab = getlab() );

		output(TDATA);
		output(AS_LABFMT, swlab);
		for( i=1,j=p[1].sval; i<=n; j++) {
			output("\t.long L%d\n",(j == p[i].sval) ?
		                	p[i++].slab : dlab);
			}
		output(TTEXT);

		if( p->slab < 0 ) deflab( dlab );
		return;

		}

	if( n>8 ) {	/* heap switch */

		heapsw[0].slab = dlab = p->slab >= 0 ? p->slab : getlab();
		makeheap(p, n, 1);	/* build heap */

		walkheap(1, n);	/* produce code */

		if( p->slab >= 0 )
			output( TJMPLABN, dlab );
		else
			output(AS_LABFMT, dlab);
		return;
	}

	/* debugging code */

	/* out for the moment
	if( n >= 4 ) werror( "inefficient switch: %d, %d", n, (int) (range/n) );
	*/

	/* simple switch code */

	for( i=1; i<=n; ++i ){
		/* already in r0 */

		output( "\tw1 comp $" );
		output( CONFMT, p[i].sval );
		output( "\n\tif = go L%d:h\n", p[i].slab );
		}

	if( p->slab>=0 ) output( TJMPLABN, p->slab );
	}

/*============================== DESCRIPTION =================================
| Name		: makeheap
| Function	: Construct heap switch structure
| Method	: Select middle case for given range.
|		  Store label for selected case.
|		  If selected case > 1 then
|			call makeheap to fill next even slot in heapsw.
|		  If selected case < no. of cases then
|			call makeheap to fill next odd slot in heapsw.
|		  return.
| Notes		: Recursive.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|	p	: pointer to switch label array.
|	m	: number of cases.
|	n	: slot in heapsw to fill.
| Output:
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|	heapsw[n] : holds data for switch case.
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
static void
makeheap(p, m, n)
register struct sw *p;
{
	register int q;

	q = select(m);
	heapsw[n] = p[q];
	if( q>1 ) makeheap(p, q-1, 2*n);
	if( q<m ) makeheap(p+q, m-q, 2*n+1);
}

/*============================== DESCRIPTION =================================
| Name		: select
| Function	: Select the switch label to use in heapsw slot.
| Method	: Self-evident.
| Notes		:
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|	m	: top of range to select from.
| Output:
| Return:
|	?	: selected label in range 1 - m .
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
static int
select(m) {
	register int l,i,k;

	for(i=1; ; i*=2)
		if( (i-1) > m ) break;
	l = ((k = i/2 - 1) + 1)/2;
	return( l + (m-k < l ? m-k : l));
}

/*============================== DESCRIPTION =================================
| Name		: walkheap
| Function	: Output code from heap switch structure.
| Method	: If the start pointis out of range , return.
|		  Output code for comparison against start case.
|		  If start is over half way to limit then
|			output code for jump to default label and return.
|		  If start is less than half of limit then
|			define new label,
|			output code to jump to new label.
|		  else	output code to jump to default case.
|		  call walkheap with new start point ( 2 * start ).
|		  If start is less than half of limit then
|			output label defined above,
|			call walkheap with new start point ( 2*start +1 ).
|
| Notes		: Recursive
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|	start	: starting index in heapsw.
|	limit	: maximum index in heapsw.
| Output:
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|	heapsw	: heap switch structure.
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
static void
walkheap(start, limit)
{
	int label;


	if( start > limit ) return;
	/* CONFMT, not %d: sval is CONSZ (long) and passing it to %d truncates
	 * through varargs on a 64-bit host. */
	output("\tw1 comp $");
	output(CONFMT, heapsw[start].sval);
	output("\n");
	output("\tif = go L%d:h\n", heapsw[start].slab);
	if( (2*start) > limit ) {
		output(TJMPLABN, heapsw[0].slab);
		return;
	}
	if( (2*start+1) <= limit ) {
		label = getlab();
		output("\tif > go L%d:h\n", label);
	} else
		output("\tif > go L%d:h\n", heapsw[0].slab);
	walkheap( 2*start, limit);
	if( (2*start+1) <= limit ) {
		output(AS_LABFMT, label);
		walkheap( 2*start+1, limit);
	}
}

