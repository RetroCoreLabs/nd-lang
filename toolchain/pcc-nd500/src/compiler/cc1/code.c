/*	@(#)NDIX 1.1	code.c	3.2	(86/05/06)	*/
/*
name - code.c
function - generates assembler directives , among other things
revised -
	version 1.3 31/5/84 d.bowers
		converts ND directives to lower case and uniform format
*/
#include "mfile1.h"
#ifdef sin3
#include "storclass:h"
#else 
#include "storclass.h"
#ifdef DBX
# include "stab.h"
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* static char ID[] = "@(#)code.c	1.3"; */
static char uxrel[] = "NDIX 1.1";	/* stevem 9 Sept 1985 */

int proflag = 0;	/* are we generating profiling code? */
# include <signal.h>

int strftn = 0;	/* is the current function one which returns a structure ? */
int fdefflag;	/* are we within a function definition ? */
char NULLNAME[8];
int labelno;

# ifndef NOREGVARS
int w3off, w4off;	/* offset to savearea for regvar BJN 831007 */
# endif

# define LINENO  lineno-startln+1	/* local line number, opening { = 1 */
void
iccode( code ){
	/* output an intermediate code without argument */
	if(adebug!=1)
		fprintf( outfile, "%c%d\t\n", TIC, code );
	if (adebug!=0)
		printf( "%s\n", ticcode[ code ] );
}
void
icnumcode( code , val){
	/* output an intermediate code with a numeric argument */
	if(adebug!=1) {
		if( code==ICLONG )
			fprintf( outfile, "%c%d\t%x\t\n", TIC, code , val );
		else
			fprintf( outfile, "%c%d\t%d\t\n", TIC, code , val );
	}
	if (adebug!=0)
		printf( "%s\t%d\n", ticcode[ code ] , val );
}

int startln;		/* the editor line number of the opening '{' } */
int oldln;		/* remember the last line number printed */
char startfn[100] = "";	/* the file name of the opening '{' */
char fncname[NCHNAM];

int reg_use = MAXRVAR;

void
iclnumcode( code , val) long val; {
	/* output an intermediate code with a long numeric argument */
	if(adebug!=1) {
		if( code==ICLONG )
			fprintf( outfile, "%c%d\t%lX\t\n", TIC, code , val );
		else
			fprintf( outfile, "%c%d\t%ld\t\n", TIC, code , val );
	}
	if (adebug!=0)
		printf( "%s\t%ld\n", ticcode[ code ] , val );
}

int bb_flags[BCSZ];	/* remember whether or not bb is needed */
ic2numcode( code , con1, con2) CONSZ con1, con2; {
	/* output an intermediate code with two numeric (long) arguments */
	if(adebug!=1)
		fprintf( outfile, "%c%d\t%ld\t%ld\t\n", TIC, code , con1, con2 );
	if (adebug!=0)
		printf( "%s\t%ld\t%ld\n", ticcode[ code ] , con1, con2 );
}

void
ictxtcode( code , strng) char *strng; {
	/* output an intermediate code with a string argument */
	if(adebug!=1)
		fprintf( outfile, "%c%d\t%s\n", TIC, code , strng );
	if (adebug!=0)
		printf( "%s\t%s\n", ticcode[ code ] , strng );
}

//#if 1 // Original version that crashes in Ubuntu

icfbeg( con1, con2, con3, name ) CONSZ con1, con2, con3; char *name; {
	if( adebug!= 1)
		fprintf( outfile, "%c%d\t%ld\t%ld\t%ld\t%s\n",
			TIC, ICFBEG, con1, con2, con3, name );
	if( adebug!= 0)
		printf( "%s\t%ld\t%ld\t%ld\t%s\n",
			ticcode[ ICFBEG ], con1, con2, con3, name );
}
//#endif

#if 0
icfbeg( con1, con2, con3, name ) CONSZ con1, con2, con3; char *name; {
        if( adebug!= 1)
                fprintf( outfile, "%c%d\t%ld\t%ld\t%ld\t%s\n",
                        TIC, ICFBEG, (long)con1, (long)con2, (long)con3, name );
        if( adebug!= 0)
                printf( "%s\t%ld\t%ld\t%ld\t%s\n",
                        ticcode[ ICFBEG ], (long)con1, (long)con2, (long)con3, name );
}
#endif


/* tempfile is used to hold initializing strings that cannot be output
 * immediately -- they are read back in at the end and appended to
 * the intermediate text
 */
extern char *mktemp();

ictxtlnumcode( code , strng, val) char *strng; long val; {
	/* output an intermediate code with a string argument */
	if(adebug!=1)
		fprintf( outfile, "%c%d\t%ld\t%s\n", TIC, code, val, strng );
	if (adebug!=0)
		printf( "%s\t%s\t%ld\n", ticcode[ code ] , strng, val );
}

icarcode( code , strng, n ) char *strng; {
register char *cp;
register int j;
	/* output an intermediate code from a byte array */
	if(adebug!=1)
	{
		fprintf( outfile, "%c%d\t%d\t", TIC, code, n );
		for( cp=strng, j=1; j<=n; j++)
			fprintf( outfile, "%d\t", *cp++ );
		fprintf( outfile, "\n" );
	}
	if (adebug!=0)
	{
		printf( "%s\t%d\t", ticcode[ code ], n );
		for (cp=strng,j=1; j<=n; j++)
			printf( "%d%c", *cp++, (j!=n? '\t' : '\n') );
	}
}

void
branch( n ){
	/* output a branch to label n */
	/* exception is an ordinary function branching to retlab: then, return */
	if( n == retlab && !strftn ){
		iccode( ICJFEND );
		}
	else	icnumcode( ICJLABN, n );
	}

int lastloc = PROG;

void
defalign(n) {
	/* cause the alignment to become a multiple of n */
	n /= SZCHAR;
	if( lastloc != PROG && n > 1 )
		icnumcode( ICALIGN, (n > 2) ? 4 : 2 );
	}

locctr( l ){
	/* output the location counter
	 */
	register int temp;
	/* l is PROG, ADATA, DATA, STRNG, ISTRNG, or STAB */

	if( l == lastloc && outfile != tempfile) return(l);
	temp = lastloc;
	lastloc = l;
	switch( l ){

	case PROG:
		outfile = outf;

		/* Explicit .text directive required by Unix as. If we
		 * were writing to the  tempfile, no need for a .text
		 * directive */

		if ( l != temp ) iccode( ICTEXT );
		break;

	case DATA:
	case ADATA:
		outfile = outf;
		break;

	case STRNG:
	case ISTRNG:
		/* output string initializers to a tempory file for now
		 * don't update lastloc
		 */
		lastloc = temp;	/* put lastloc back to non-updated state -EP */
		outfile = tempfile;
		break;

	case STAB:
		cerror( "locctr: STAB unused" );
		break;

	default:
		cerror( "illegal location counter" );
		}

	return( temp );
	}

void
deflab( n ){
	/* output something to define the current position as label n
	 */
	if( lastloc != PROG ) iccode( ICDATA );
	icnumcode( ICDLABN, n );
	}

getlab(){
	/* return a number usable for a label
	 */
	static int crslab = 10;

	return( ++crslab );
	}

void
defnam( p ) register struct symtab *p; {
	/* define the current location as the name p->sname
	 * first give the debugging info for external definitions
	 */

# ifdef COFF
	if ( p->slevel == 0)	/* make sure its external */
		prdef (p,0);
# endif COFF
	if( p->sclass == EXTDEF ) defexp( exname( p->sname ));
	if( p->sclass == STATIC && p->slevel<=1 ) undefimp (exname(p->sname));
	if( p->sclass == STATIC && p->slevel > 1 ) deflab( p->offset );
	else {
		if( lastloc != PROG ) iccode( ICDATA );
		if( !ISFTN( p->stype ) )
			ictxtcode( ICDLABS, exname( p->sname ) );
		/* function names are defined on function begin via ICFBEG */
		}
	}

void
commdec( id ){
	/* make a common declaration for id, if reasonable
	 */
	register struct symtab *q;
	OFFSZ tsize();
	OFFSZ off;

	q = &stab[id];
	defexp( exname( q->sname));
	off = tsize( q->stype, q->dimoff, q->sizoff );
	ictxtlnumcode( ICCOMM, exname( q->sname ), off/SZCHAR );

	}

int ftlab1, ftlab2;

void
bfcode( a, n ) int a[]; {
	/* code for the beginning of a function
	 * a is an array of indices in stab for the arguments
	 * n is the number of arguments
	 */
	register i;
	register int temp;
	register struct symtab *p;
	register NODE *l, *r;
	int off, szargs;
	char *toreg();

	/* function prolog */

	locctr( PROG );
	p = &stab[curftn];
	defnam( p );
	szargs = 0;

	/* generate stackframe */

	retlab = getlab();	/* Define retlab before icfbeg -EP */
	/* Emit source filename for .file directive */
	ictxtcode( ICFILE, ftitle );
	icfbeg( (CONSZ) ftnno, (CONSZ) retlab, (CONSZ) proflag,
			exname( p->sname ) );
# ifdef DBX
	if( proflag )
		psline();
# endif
	temp = (int)p->stype;
	temp = DECREF(temp);
	strftn = (temp==STRTY) || (temp==UNIONTY);

/*	retlab = getlab();      Moved to before icfbeg - EP */

	/* routine prolog */

# ifdef COFF
	if( gdebug )
		icnumcode( ICLN, 1 );
# endif COFF
# ifdef DBX
	if( gdebug )
		pstabdot( N_SLINE, lineno );
# endif DBX

# ifndef NOREGVARS
	off = ARGINIT;	/* calculate offset to savearea */
	for( i=0; i<n; ++i ){
		p = &stab[a[i]];
		oalloc( p, &off);
	}
	w3off = off;	/* registers to savearea */
	printf ("%c	w3 =: b.%d\n", RPAR, w3off/SZCHAR);
	w4off = w3off + SZINT;
	printf ("%c	w4 =: b.%d\n", RPAR, w4off/SZCHAR);
# endif

	off = ARGINIT;
	for( i=0; i<n; ++i ){
		p = &stab[a[i]];
		if( p->sclass == REGISTER ){
			/* create a node for dest register */
			l = block( REG, NIL, NIL, INT, 0, 0);
			/* init lval and rval. rval is the register cookie */
			l->tn.lval = 0; l->tn.rval = p->offset;
			/* Create a block for the right hand register */
			temp = p->offset;  /* save register number */
			p->sclass = PARAM;  /* forget that it is a register */
			p->offset = NOOFFSET;
			oalloc( p, &off );
			idname = a[i]; r= buildtree( NAME, NIL, NIL);
			/* probably here we have to insert .. */
				bccode();
			/* since pass2 must be noted about the
			   register variables */
			/* adjust type of lefthand */
			l->in.type = r->in.type;
			/* and sizes */
			l->fn.cdim = r->fn.cdim;
			l->fn.csiz = r->fn.csiz;
			ecomp( clocal(
				buildtree( ASSIGN, l, r)
				));
			p->offset = temp;  /* remember register number */
			p->sclass = REGISTER;   /* remember that it is a register */
			}
		else if( p->stype == STRTY || p->stype == UNIONTY ) {
			p->offset = NOOFFSET;
			szargs += tsize(p->stype, p->dimoff, p->sizoff);
			if( oalloc( p, &off ) ) cerror( "bad argument" );
			SETOFF( off, ALSTACK );
			}
		else if ( p->stype == DOUBLE ){
			szargs += SZDOUBLE;
			if( oalloc( p, &off ) ) cerror( "bad argument" );
			}
		else {
			szargs += SZLONG;
			if( oalloc( p, &off ) ) cerror( "bad argument" );
			}

		}
	l = block( OREG, NIL, NIL, INT, 0, INT );
	l->tn.rval = STKREG; l->tn.lval = NARGOFFS;
	bccode();	/* force a [ intermediate code */
	ecomp( clocal (
		buildtree( ASSIGN, l,
			bcon( szargs/SZCHAR ) ) ) );
# ifdef NOREGVARS
	autooff = off;			/* init area for autos */
# else
	autooff = off + 2*SZINT;	/* init area for autos */
# endif
	fdefflag = 1;

# ifdef COFF
	coffparam( a, n );
# endif COFF

	/* initialize line number counters - Reinserted stevem 14-JAN-85 */
	oldln = startln = lineno;
	strcpy( startfn, ftitle );
	}

void
beg_file() {
	/* called as the very first thing by the parser to do machine
	 * dependent stuff
	 */
	register char * p;
	register char * s;

			/* note: double quotes already in ftitle... */
/*	p = ftitle + strlen( ftitle ) - 2;	BJN 831011
	s = p - 14;	/* max name length */
/*	while ( p > s && *p != '"' && *p != '/' )
		--p;
	ictxtcode( ICFILE, p+1 ); */
	entermodule();
	}

void
bccode() {
	/* called just before the first executable statement
	 * by now, the automatics and register variables are allocated
	 */

	SETOFF( autooff, SZCHAR );

	/* this is the block header:
	 * autooff is the max offset for auto and temps
	 * regvar is the least numbered register variable
	 */

# ifdef ONEPASS
	p2bbeg( autooff, regvar );
# else
	fprintf( outf, "%c%d\t%ld\t%d\t0\t\n", BBEG, ftnno, (long)autooff,
			regvar );
		/* dummy argument to conform with interm code */
# endif
	reg_use = (reg_use > regvar ? regvar : reg_use);

	}

void
ejobcode( flag ){
# ifdef ACE
	/* called just before final exit */
	/* flag is 1 if errors, 0 if none */
	register struct symtab *p;
	/* define something like import/export directives */
	for( p = stab; p < &stab[SYMTSZ]; p++ )
		if( (p->stype != TNULL) && (p->sclass == EXTERN) &&
					(p->suse < 0) )
			ictxtcode( ICGLOBL, exname( p->sname ) );
#endif ACE
	}

void
aobeg(){
	/* called before removing automatics from stab
	 */
	}

void
aocode(p) struct symtab *p; {
	/* called when automatic p removed from stab
	 */
	}

void
aoend(){
	/* called after removing all automatics from stab */
# ifdef COFF
	coffef();
# endif COFF
	}

void
efcode(){
	deflab( retlab );
	/* code for the end of a function
	 */
	if( strftn ){  /* copy output (in r0) to caller */
		register struct symtab *p;
		register int stlab;
		int size;
		register NODE *dst, *src;
		NODE *sdest;	/* keep a copy of destination */
		p = &stab[curftn];
		size = tsize( DECREF(p->stype), p->dimoff, p->sizoff ) / SZCHAR;
		/*
		 * First make a node for the reference to register 0
		 */
		src = block( REG, NIL, NIL,
				PTR|DECREF(p->stype), p->dimoff, p->sizoff);
		/* init the values to zero (again) */
		src->tn.lval = 0;
		/*
		 * source register cookie value is always zero
		 * by FORCE
		 */
		src->tn.rval = 0;
		reached = 1;
		/*
		 * Result is stored to space, allocated here.
		 */
		stlab = getlab();
		/*
		 * Now, create a label reference to stlab
		 * Remember that a label is represented by
		 * a negative value in rval
		 */
		dst = bcon( 0 ); dst->tn.rval = -stlab;
		/* keep a copy of dest */
		sdest = talloc();	/* allocate space for copy */
		*sdest = *dst;

		/*
		 * Convert type of destination to pointer to
		 * structure
		 */
		dst = makety( dst, PTR+STRTY, p->dimoff, p->sizoff );
		sdest = makety( sdest, PTR+STRTY, p->dimoff, p->sizoff );

		/* now write down the tree */
		ecomp(
			clocal(
				buildtree( ASSIGN,
						buildtree( UNARY MUL, dst, NIL),
						buildtree( UNARY MUL, src, NIL)
					)
				)
			);
		/*
		 * Prepare a return with r0 containing a
		 * pointer to the result
		 */
		dst = block( REG, NIL, NIL, sdest->in.type,
					sdest->fn.cdim, sdest->fn.csiz );
		dst->tn.lval = 0; dst->tn.rval = 0;
		ecomp(
			clocal(
				buildtree( ASSIGN,
						dst,
						sdest
					)
				)
			);
		/* define space in DATA segment at label stlab */
		iccode( ICDATA );
		deflab( stlab );
		icnumcode( ICSKIP, size );
		iccode( ICTEXT );
#		ifndef VAX_UNIX ||ND_UNIX /* this is for native Unix */
		fputs("\torg-p\n", stdout); /* for SINTRAN */
#		endif
# ifdef DBX
		psline();
# endif
		}
# ifdef COFF
	eofcoff();
# endif COFF
# ifdef ONEPASS
	branch( retlab );
	p2bend();
# else
	iccode( ICFEND );
	fprintf( outf, "%c\n", BEND );
# endif ONEPASS
	reg_use = MAXRVAR;
	fdefflag = 0;
	}

# ifdef ACE
# define MAXSTRING 64	/* strings longer than this are broken up */
# define STRINGL 68	/* some room for special chars */
bycode( t ) char t;{
static char bycoar[ STRINGL ];
		/* keep some room for special character combinations */
static int bypt;
register i = bypt;
	/* put next byte in a string */

	if( t < 0 ){ /* end of the string */
		if( i != 0 ) {
			if( bycoar[ i-1 ] )	/* string not regular ended */
				icarcode( ICBYTES, bycoar, i );
			else
				ictxtcode( ICSTRING, bycoar );
		}
		i = 0;
	}
	else { /* stash byte t into string */
		if( (i >= MAXSTRING) && (bycoar[ i-1 ] != '\\') ) {
			icarcode( ICBYTES, bycoar, i );
			i = 0;
		}
		bycoar[ i++ ] = t;
	}
	bypt = i;
}
# else
	/*
	 * Allow use of longer strings and ICSTRING
	 * This is a bodge - the compiler now converts "\n" etc to the
	 * correct ASCII code for internal use, and then converts them
	 * all back again for output, but the result is much more readable
	 * for humans when the assembler is produced.
	 * also - why use i when bypt would do just as well?
	 * - stevem 9 Sept 1985
	 */
# define MAXSTRING 64	/* strings longer than this are broken up */
# define STRINGL MAXSTRING+4	/* worst case is \ as MAXSTRING-1 character
				 * with a 3 digit octal to follow, so allow
				 * 4 extra places.
				 */

void
bycode( t, ignore )	/* put byte t in a string */
	char t;
	int ignore;
{
	static char bycoar[ STRINGL ];
		/* keep some room for special character combinations */
	static int bypt;
	char *cp;

	if( t == -1 ){ /* end of the string */
		if( bypt != 0 ) {
			if( bycoar[ bypt-1 ] )	/* string not regular ended */
				icarcode( ICBYTES, bycoar, bypt );
			else
				ictxtcode( ICSTRING, bycoar );
		}
		bypt = 0;
	}
	else {	/* stash byte t into string */
		cp = &bycoar[bypt] ;
		if ( (t >= ' ' && t <= '~' || t == '\0')
		&& (t != '"' && t != '\\') )
		{
			*cp++ = t ; ++bypt ;
		}
		else
		{
			*cp++ = '\\' ; ++bypt ;
			switch ( t )
			{
				case '\\' : *cp = '\\' ; ++bypt ; break ;
				case '"'  : *cp = '"' ; ++bypt ; break ;
				case '\b' : *cp = 'b' ; ++bypt ; break ;
				case '\f' : *cp = 'f' ; ++bypt ; break ;
				case '\n' : *cp = 'n' ; ++bypt ; break ;
				case '\r' : *cp = 'r' ; ++bypt ; break ;
				case '\t' : *cp = 't' ; ++bypt ; break ;
				case '\v' : *cp = 'v' ; ++bypt ; break ;
				default   : sprintf(cp,"%03o",(unsigned char)t);
					    bypt += 3; break ;
			}
		}
		if( (bypt >= MAXSTRING) && (bycoar[ bypt-1 ] != '\\') )
		{
			icarcode( ICBYTES, bycoar, bypt );
			bypt = 0;
		}
	}
}
# endif
# ifdef NOTDEF	/* the old stuff - stevem */
bycode( t, i ){
	/* put byte i+1 in a string */
	static char bycoar[ 8 ];

	i &= 07;
	if( t < 0 ){ /* end of the string */
		if( i != 0 ) icarcode( ICBYTES, bycoar, i);
		}

	else { /* stash byte t into string */
		bycoar[ i ] = (char)t;
		if( i == 07 ) icarcode( ICBYTES, bycoar, i+1);
		}
	}
# endif NOTDEF	/* stevem */

void
zecode( n ) register n; {
	/* n integer words of zeros */
	OFFSZ temp;

	if( n <= 0 ) return;
	icnumcode( ICSKIP, n*(SZINT/SZCHAR) );
	temp = n;
	inoff += temp*SZINT;
	}

fldal( t ) unsigned t; { /* return the alignment of field of type t */
	uerror( "illegal field type" );
	return( ALINT );
	}

void
fldty( p ) struct symtab *p; { /* fix up type of field p */
	;
	}

char *prog_name;
void
where(c){ /* print location of error  */
	/* c is either 'u', 'c', or 'w' */
	if( c == 'c' )
		fprintf( stderr, "%s: ", prog_name );
	fprintf( stderr, "%s, line %d: ", ftitle, lineno );
	}


/* toreg() returns a pointer to a char string
		  which is the correct  "register move" for the passed type 
 */
struct type_move {TWORD fromtype; char tostrng[8];} toreg_strs[] =
	{
	CHAR, "by",
	SHORT, "h",
	INT, "w",
	LONG, "w",
	FLOAT, "f",
	DOUBLE, "d",
	UCHAR,	"by",
	USHORT,	"h",
	UNSIGNED,	"w",
	ULONG,	"w",
	-1, ""
	};

char *
toreg(type) TWORD type; {
	struct type_move *p;

	for ( p=toreg_strs; p->fromtype > 0; p++)
		if (p->fromtype == type) return(p->tostrng);

	/* type not found, must be a pointer type */
	return("w");
}

void
genswitch(p,n) register struct sw *p;{
	/*	p points to an array of structures, each consisting
		of a constant value and a label.
		The first is >=0 if there is a default label;
		its value is the label number
		The entries p[1] to p[n] are the nontrivial cases
		*/
	register i;

	/* output switch code length */
	icnumcode( ICSWTCH, n );

	/* test if there is a default label, if so output number */
	if( p->slab >= 0 ) icnumcode( ICSWDEF, (int)p->slab );

	/* output the switch array */
	for (i=1; i<=n; i++ ) ic2numcode( ICSWENT,
					(CONSZ)p[i].slab, (CONSZ)p[i].sval );

	/* mark the end of the switch */
	iccode( ICSWEND );
}

# if sin3 || sinboot

jmp_buf env;
compmain( argc, argv )

# else

main( argc, argv )

# endif

int argc; register char *argv[]; {

	extern char *version[] ;
	register int i;
	void dexit(int);
void buserr(int);
	register int c;
	register char *cp;
	register int r;

# if sin3 || sinboot
	if ( setjmp(env) )
		return( 2 ); /* This is always an error return */
# else
# ifdef REPORT
	logVersion( version[0], version[1], version[2] );
# endif REPORT
# endif

	for( i=1; i<argc; ++i ){
		if( *(cp=argv[i]) == '-' && *++cp == 'X' ){
			while( *++cp ){ /* set flags and other local options */
				switch( *cp ){

				case 'r':	/* print UNIX release no. */
					fprintf( stderr, "Release: %s\n",
						uxrel );
					break;

				case 'P':	/* profiling */
					++proflag;
					break;

				case 'g':	/* SDB option */
					++gdebug;
					break;

				case 'V':
					logVersion( version[0], version[1], version[2] );
					break;
					}
				}
			}
		} /* end of for loop */

	maketemp(tmpname, "com");
	if(signal( SIGHUP, SIG_IGN) != SIG_IGN) signal(SIGHUP, dexit);
	if(signal( SIGINT, SIG_IGN) != SIG_IGN) signal(SIGINT, dexit);
	if(signal( SIGTERM, SIG_IGN) != SIG_IGN) signal(SIGTERM, dexit);
	signal(SIGBUS,buserr);
	tempfile = fopen( tmpname, "w" );
	if(tempfile == NULL) cerror( "Cannot open temp file" );

	prog_name = argv[0];
	r = mainp1( argc, argv );

	tempfile = freopen( tmpname, "r", tempfile );
	if( tempfile != NULL ){
		iccode( ICDATA );	/*  Output IC data node before printing
					    temp file  -EP  11.1.85   */
		while((c=getc(tempfile)) != EOF )
			putc(c, outf );
		}
	else cerror( "Lost temp file" );
	exitmodule();
	dexit( r );
	}
/* ARGSUSED */
void
dexit( int v ) {
	unlink(tmpname);
	exit( v ? 1 : 0 );
	}
/* ARGSUSED */
void
buserr( int v ) {
	where('c');
	fprintf(stderr,"Bus error in pcc1\n");
	dexit( 1 );
}

void
entermodule (){              /* generates start of compilation unit */

       /* module introduction no longer required - JHW 15-11-1984 */

/*       printf ("\tmodule\n\t$pack\n"); */

	iccode( ICTEXT );	/* Assume we start in the text segment */
       }
             
void
exitmodule (){               /* generates end of compilation unit */
       register char c;

       putimplist();
       
       /* exitmodule no longer required - JHW 15-11-1984 */
       
       /* printf ("\tendmodule\n"); */
       }
