/*	@(#)NDIX 1.1	local.c	3.1	(86/02/11)	*/
/*
name - local.c
function- pass 1 code output from the c compiler + other things
revised -
	31/5/84 by D. Bowers to:
		-convert directives to lower case
		-output standard format Unix global names
		-version 1.5 of ND500 local.c
*/


# include "mfile1.h"
# ifdef sin3
# include storclass:h
# else
# include "storclass.h" /* for unix environment */
# endif

static ftest = 0; /* AL 831107 */

/* static char sccsid[] = "@(#)local.c	1.5"; */

# ifdef COFF
extern int oldln, lastloc, startln;
extern char startfn[];
extern int bb_flags[];
extern int gdebug;
# define LINENO lineno
# endif COFF

static void defimp(char *, int);

NODE *
cast( p, t ) register NODE *p; TWORD t; {
	/* cast node p to type t */

	p = buildtree( CAST, block( NAME, NIL, NIL, t, 0, (int)t ), p );
	p->in.left->in.op = FREE;
	p->in.op = FREE;
	return( p->in.right );
	}

NODE *
clocal(p) NODE *p; {
	/* this is called to do local transformations on
	   an expression tree preparitory to its being
	   written out in intermediate code.
	*/

	/* the major essential job is rewriting the
	   automatic variables and arguments in terms of
	   REG and OREG nodes */
	/* conversion ops which are not necessary are also clobbered here */
	/* in addition, any special features (such as rewriting
	   exclusive or) are easily handled here as well */

	register struct symtab *q;
	register NODE *r, *l;
	register o;
	register m, ml;

	switch( o = p->in.op ){

	case NAME:
		if( p->tn.rval<0 || p->tn.rval==NONAME ) {
			/* already processed; ignore... */
			return(p);
			}
		q = &stab[p->tn.rval];
		switch( q->sclass ){

		case AUTO:
		case PARAM:
			/* fake up a structure reference */
			r = block( REG, NIL, NIL, PTR+STRTY, 0, 0 );
			r->tn.lval = 0;
			r->tn.rval = STKREG;
			p = stref( block( STREF, r, p, 0, 0, 0 ) );
			break;

		case ULABEL:
		case LABEL:
		case STATIC:
			if( q->slevel == 0 ) break;
			p->tn.lval = 0;
			p->tn.rval = -q->offset;
			break;

		case REGISTER:
			p->in.op = REG;
			p->tn.lval = 0;
			p->tn.rval = q->offset;
			break;

			}
		break;

	case PCONV:
		/* do pointer conversions for char and longs */
		ml = p->in.left->in.type;
		if( ( ml==CHAR || ml==UCHAR || ml==SHORT || ml==USHORT ) && p->in.left->in.op != ICON ) break;

		/* pointers all have the same representation; the type is inherited */

	inherit:
		l = p->in.left;
		l->in.type = p->in.type;
		l->fn.cdim = p->fn.cdim;
		l->fn.csiz = p->fn.csiz;
		free_node( p );
		return( l );

	case SCONV:
		m = (p->in.type == FLOAT || p->in.type == DOUBLE );
		ml = (p->in.left->in.type == FLOAT || p->in.left->in.type == DOUBLE );
		if( m != ml ) break;

		/* now, look for conversions downwards */

		m = (int)p->in.type;
		ml = (int)p->in.left->in.type;
		if( p->in.left->in.op == ICON && !ISPTR(ml) ){
					/* simulate the conversion here */
					/* ICON PTR has a name keep the SCONV */
			CONSZ val;
			val = p->in.left->tn.lval;
			switch( m ){
			case CHAR:
				p->in.left->tn.lval = (char) val;
				break;
			case UCHAR:
				p->in.left->tn.lval = val & 0XFF;
				break;
			case USHORT:
				p->in.left->tn.lval = val & 0XFFFFL;
				break;
			case SHORT:
				p->in.left->tn.lval = (short)val;
				break;
			case UNSIGNED:
				p->in.left->tn.lval = val & 0xFFFFFFFFL;
				break;
			case INT:
				p->in.left->tn.lval = (int)val;
				break;
				}
/* The following line is now back in fashion - stevem 19/3/85 */
			p->in.left->in.type = m;
/* The N500 assembler generates the appropriate operand specifier for 
   constants of different magnitude.			*/	
/* Don't bank on it - stevem 19/3/85 */
/*			p->in.left->in.type = INT;	*/
			}
		/*
		 * Added condition for floating constants
		 * stevem 29 August 1985
		 */
		else if ( p->in.left->in.op == FCON )
			p->in.left->in.type = m;
/* Otherwise , leave conversions as they are - stevem 19/3/85 */
		else break ;

		/* clobber conversion */
/*		if( tlen(p) == tlen(p->in.left) ) goto inherit;
		Remove SCONV, type of result is type of SCONV node
		ACE-WFW 850415
*/
		l = p->in.left;
		free_node( p );
		return( l ); /* conversion gets clobbered */

	case PVCONV:
	case PMCONV:
		if( p->in.right->in.op != ICON ) cerror( "bad conversion", 0);
		l = p->in.left; r = p->in.right; free_node( p );
		return( buildtree( o==PMCONV?MUL:DIV, l, r ) );

		}

	return(p);
	}

andable( p ) NODE *p; {
	return(1);  /* all names can have & taken on them */
	}

void
cendarg(){ /* at the end of the arguments of a ftn, set the automatic offset */
	autooff = AUTOINIT;
	}

cisreg( t ) TWORD t; { /* is an automatic variable of type t OK for a register variable */
# ifndef NOREGVARS
	switch (t) {
# ifdef ACE
	  case LONG:
	  case ULONG:	/* why not these ?? */
# endif ACE
	  case INT:
	  case UNSIGNED:
	  case SHORT:
	  case USHORT:
	  case CHAR:
	  case UCHAR:	return(1);

	  default:	if ( ISPTR(t) ) return(1);
			return(0);
	}
# else
	return( 0 );
# endif
}

NODE *
offcon( off, t, d, s ) OFFSZ off; TWORD t; {

	/* return a node, for structure references, which is suitable for
	   being added to a pointer of type t, in order to be off bits offset
	   into a structure */

	register NODE *p;

	/* t, d, and s are the type, dimension offset, and sizeoffset */

	p = bcon(0);
	p->tn.lval = off/SZCHAR;
	return(p);

	}

static inwd	/* current bit offsed in word */;
static long word	/* word being built from fields */;

void
check_init()

{      
	if (ftest) {
		printf("checkinit()\n");
		printf("word = %lx inwd = %d inoff = %ld\n", word, inwd, inoff);
		}

       if (inwd == SZCHAR) {
             iclnumcode( ICBYTE, (CONSZ)(( word >> 24 ) & 0XFF ));
             word = inwd = 0;
             }
       else if (inwd == SZSHORT) {
             iclnumcode( ICWORD, (CONSZ)(( word >> 16 ) & 0XFFFF));
             word = inwd = 0;
             }
       else if (inwd == SZSHORT+SZCHAR) {
 /* high order halfword first */
             iclnumcode( ICWORD, (CONSZ)(( word >> 16 ) & 0XFFFF));
 /* rest of data */
             iclnumcode( ICBYTE, (CONSZ)(( word >> 8 ) & 0XFF));   
             word = inwd = 0;
             }
       else if (inwd == SZINT) {
             iclnumcode( ICLONG, (CONSZ)word);
             word = inwd = 0;
             }
	}

void
incode( p, sz ) register NODE *p; {

	/* generate initialization code for assigning a constant c
		to a field of width sz */
	/* we assume that the proper alignment has been obtained */
	/* inoff is updated to have the proper final value */
	/* we also assume sz  < SZINT */

	int nextword, nextinwd;

	if (ftest) {
		printf(" incode ( %ld, %d )\n", p->tn.lval, sz);
		printf("word = %lx inwd = %d inoff = %ld\n", word, inwd, inoff);
		}

	if((sz+inwd) > SZINT) {
		word |= ( unsigned )( p->tn.lval >> (sz+inwd-32) );
		nextword = ( unsigned )( p->tn.lval << ( 64- ( sz+inwd )));
		nextinwd = sz + inwd - 32;
		inwd = 32;
		check_init();
		word = nextword;
		inwd = nextinwd;
		inoff += sz;
		return;
	}

	word |= ( unsigned )( p->tn.lval << ( 32 - sz - inwd ));/* BJN 831107 */
	inwd += sz;
	inoff += sz;

	check_init();
}

void
fincode( d, sz ) double d; {
	char buf[30];
	/* output code to initialize space of size sz to the value d */
	/* the proper alignment has been obtained */
	/* inoff is updated to have the proper final value */

	/* sprintf( buf, "%-.20e\n", d );  Should not have \n in format -EP */
	sprintf( buf, "%-.20e", d );		/* Removed \n in format -EP */
	if( sz == dimtab[FLOAT] )
		ictxtcode( ICFLOAT, buf );
	else if( sz == dimtab[DOUBLE] )
		ictxtcode( ICDOUBLE, buf );
	else	cerror("fincode illegal size %d", sz );
	inoff += sz;
	}

void
cinit( p, sz ) NODE *p; {
	/* arrange for the initialization of p into a space of
	size sz */
	/* the proper alignment has been opbtained */
	/* inoff is updated to have the proper final value */
	ecode( p );
	inoff += sz;
	}

void
vfdzero( n ){ /* define n bits of zeros in a vfd */

	if (ftest) {
		printf(" vfdzero( %d )\n", n);
		printf("word = %lx inwd = %d inoff = %ld\n", word, inwd, inoff);
		}

	if( n <= 0 ) return;

	inwd += n;
	inoff += n;

	check_init();
	}

char *
exname( p ) register char *p; {
	/* make a name look like an external name in the local machine */
	/* names starting with an '_' are not possible under Sintran III */
	/* - under ND-UNIX however they will be permitted - */
	/* these names are changed to start with '#' which makes them to
	/* system-entries in ND500 asssembler */
	/* names ending with an '_' are not possible to the ND500 assembler */
	/* changed to '#' */
/*
31/5/84 version 1,5
  when VAX_UNIX or ND_UNIX is implicitly defined, then the names will take
  on a Unix like appearance
*/
	static char text[NCHNAM+2];
	register int i;

#ifdef sinboot || sin3	/* diddle name for sintran */

	for (i= 0; *p && i< NCHNAM; ++i)
		text [i] = *p++; /* move name to temp buffer */

	if ( text[0] == '_' )		/* test first char for '_' */
		text[0] = '#';


	if( i == NCHNAM )
		text [ i-1 ] = '#';
	else
		text [ i++ ] = '#';
# else

/* For UNIX the names are constrained to start with a leading underscore */

   	text[0] = '_';

	for ( i = 1; *p && i<NCHNAM; ++i )
		text[i] = *p++;

# endif
	/* If we are beyond the end of 32 chars, truncate */

	text[i]      = '\0';
	text[NCHNAM] = '\0';

	return( text );
	}

TWORD
ctype( type ) TWORD type; { /* map types which are not defined on the local machine */
	switch( BTYPE(type) ){

	case LONG:
		MODTYPE(type,INT);
		break;

	case ULONG:
		MODTYPE(type,UNSIGNED);
		}
	return( type );
	}

noinit() { /* curid is a variable which is defined but
	is not initialized (and not a function );
	This routine returns the storage class for an uninitialized declaration */

# ifdef ACE
	if( mflag == 0 )
		return(EXTDEF);		/* count as a real definition ! */
#endif ACE
	return(EXTERN);

	}

isitlong( cb, ce ){ /* is lastcon to be long or short */
	/* cb is the first character of the representation, ce the last */

	if( ce == 'l' || ce == 'L' ||
		lastcon >= (1L << (SZINT-1) ) ) return (1);
	return(0);
	}


isitfloat( s ) char *s; {
	double atof();
	dcon = atof(s);
	return( FCON );
	}

void
ecode( p ) register NODE *p; {

	/* walk the tree and write out the nodes.. */

	if( nerrors ) return;

# ifdef COFF
	/* generate a new line number breakpoint if
	 * the line number has not changed.
	 */
	if( gdebug && lineno != oldln ) {
		oldln = lineno;
		if( lastloc == PROG && strcmp( startfn, ftitle ) == 0 )
			icnumcode( ICLN, LINENO );
		}
# endif COFF

# ifdef ONEPASS
	p2tree( p );
	p2compile( p );
# else
	fprintf( outf, "%c%d\t%s\n", EXPR, lineno, ftitle );
	/*
	 * ACE debugging mode for pass1
	 * Give options with -Xaa
	 *
	 * Meaning:
	 *	option omitted : normal pass1 output
	 *	-Xa: only ACE printout
	 *	-Xaa : normal output followed by ACE output
	 */

	if	(adebug == 0) prtree( p );
	if	(adebug == 1) aceprtree( p, 0);
	if	(adebug == 2) {
		prtree( p );
		aceprtree( p, 0 );
	}
# endif ONEPASS
	}

fixdef(p) struct symtab *p; {

	/* print debugging info
	 *
	 * don't do params, externs, structure names or members
	 * at this time; they are delayed until more information
	 * is known about them
	 */
# ifdef COFF

	switch( p->sclass ) {

	case USTATIC:
	case EXTERN:
	case EXTDEF:
	case STNAME:
	case UNAME:
	case ENAME:
	case MOS:
	case MOE:
	case MOU:
		return;
	default:
		if( p->sclass & FIELD ) return;
		}

	/* parameters */
	if( p->slevel == 1 ) return;

	/* static externs */
	if( p->sclass == STATIC && p->slevel == 0 ) return;

	prdef(p,0);
# endif COFF
	}


strend( dimst ) int dimst; {
	/* called at the end of a structure declaration
	 * this routine puts out the structure tag, its members
	 * and an eos.  dimst is the index in dimtab of the
	 * structure description
	 */
	int member, size, saveloc;
	char savech;
	struct symtab *memptr, *tagnm, *strfind();

	if( !gdebug ) return;

# ifdef COFF
	/* set locctr to text */
	saveloc = locctr( PROG );

	/* set up tagname */
	member = dimtab[dimst + 1];
	tagnm = strfind(dimst);

	if( tagnm == NULL ) {
		/* create a fake if there is no tagname */
		/* use the local symbol table */
		tagnm = &mytable;
		if( ifake == FAKENM )
			cerror( "fakename table overflow" );

		/* generate the fake name and enter into the fake table */
		sprintf( mytable.sname, ".%dfake", ifake );
		mystrtab[ifake++] = dimst;
		memptr = &stab[dimtab[member]];

		/* fix up the fake's class, type, and sizoff based on class of its members */
		switch( memptr->sclass ) {
		case MOS:
			tagnm->sclass = STNAME;
			tagnm->stype = STRTY;
			break;
		case MOE:
			tagnm->sclass = ENAME;
			tagnm->stype = ENUMTY;
			break;
		case MOU:
			tagnm->sclass = UNAME;
			tagnm->stype = UNIONTY;
			break;
		default:
			if( memptr->sclass & FIELD ){
				tagnm->sclass = STNAME;
				tagnm->stype = STRTY;
				}
			else
				cerror( "can't identify type of fake tagname" );
			}
		tagnm->slevel = 0;;
		tagnm->sizoff = dimst;
		}

	/* print out the structure header */
	savech = tagnm->sname[0];
	if( savech == '$' )
		tagnm->sname[0] = '_';
	prdef(tagnm,0);
	tagnm->sname[0] = savech;

	/* print out members */
	while( dimtab[member] >= 0 ) {
		memptr = &stab[dimtab[member++]];
		savech = memptr->sname[0];
		if( savech == '$' )
			memptr->sname[0] = '_';
		prdef(memptr,0);
		memptr->sname[0] = savech;
		}

	/* print eos */
	size = (unsigned)dimtab[dimst] / SZCHAR;
	fprintf( outfile, "	.def	.eos;	.val	%d;	.scl	%d;", size, C_EOS );
	fprintf( outfile, "	.tag	%.8s;	.size	%d;	.endef\n",
		exname( tagnm->sname ), size );

	/* return to old locctr */
	locctr( saveloc );
# endif COFF
	}

# ifdef COFF
struct symtab *
strfind( key ) int key; {
	/* find the structure tag in the symbol table, 0 == not found
	 */
	struct symtab *sptr;
	char spc;
	for( sptr = stab; sptr < stab + SYMTSZ; ++sptr ) {
		spc = sptr->sclass;
		if( (spc == STNAME || spc == ENAME || spc == UNAME ) && sptr->sizoff == key && sptr->stype != TNULL )
			return( sptr );
		}
	/* not found */
	return( NULL );
	}

char *
strname( key ) int key; {
	/* return a pointer to the tagname,
	 * the fake table is used if not found by strfind
	 */
	int i;
	struct symtab *tagnm, *strfind();
	tagnm = strfind( key );
	if( tagnm != NULL )
		return( tagnm->sname );

	for( i = 0; i < FAKENM; ++i )
		if( mystrtab[i] == key ) {
			sprintf( tagname, ".%dfake", i );
			return( tagname );
			}

	cerror( "structure tagname not found" );
	return(NULL);
	}
# endif COFF

/* 
* since there exist contexts where the length of the FCON zero needs
* to stay as it is now, cannot change FCON zero to ICON zero.  An
* example is when an FCON is an argument to a function call.
*
setdcon(p)
register NODE *p;
{
	if( !p->fpn.dval ){	/* make FCON zero into ICON zero *//*
		p->tn.op = ICON;
		p->tn.type = INT;
		p->tn.name[0] = '\0';
		p->tn.lval = 0;
		p->tn.rval = NONAME;
		}
	return(1);
}
  */

#ifndef ONEPASS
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
#endif
inpexp (p)  struct symtab *p;          {

       if (p->sclass == EXTERN )       {
             defimp(exname(p->sname), ISFTN(p->stype));
       }
}                               

/* extern a;                 gives a call defimp("a",data);
 *
 * later on a declaration
 * int a;    gives a call defexp("a");
 */

# define ITABSIZE            500       /* size of imptab */

       /* possible modes of a name */
# define UNDEFINED          -1         /* undefined used in lookup */
# define IMP_D               0         /* name imorted as data */
# define IMP_P               1         /* name imported as program */
# define EXP                 2         /* exported name */

impdebug = 0;
libmode = 0; /* set in scan.c if compiling in library mode l-option */

static struct imptable {
       char extname[NCHNAM+1];
       short mode;
       } imptab[ITABSIZE] = { 0 };

static ffree = 0;            /* first free element in itab */

static int
xlookup(name) char *name;
{
       int i;
       
       imptab[ffree].mode = UNDEFINED;     /* sentinel in list searching */
       strcpy(imptab[ffree].extname, name);

       for (i = 0; strcmp(name, imptab[i].extname) !=0; ++i)
             ;
       return(i);
}

void
undefimp(name) char *name;
{
       int i,j;
       if (impdebug) printf("undefimp (%s) \n", name);

       switch (imptab[ i = xlookup(name) ].mode) {
       case UNDEFINED:                     /* name not declared */
             break;
       case IMP_D:                     /* imported name is defined as */
       case IMP_P:                     /* a static delete from table  */
             for (j = i+1; j < ffree; j ++) {
                             /* move element j to j-1 */
                             strcpy(imptab[ j-1 ].extname,imptab[ j ].extname);
                             imptab[ j-1 ].mode = imptab[ j ].mode;
                             }
             ffree--;
             break;
       case EXP:
             cerror("undefimp( %s ) on exported name", name);
       default:
             cerror("undef switch in undefimp");
       }
}

void
defimp(name, isprog) char *name;

{
       int i;
       if (impdebug) printf("defimp (%s) \n",name);

       switch (imptab[ i = xlookup(name) ].mode) {
       case UNDEFINED:
             imptab[i].mode = (isprog ? IMP_P : IMP_D);
             if (++ffree >= ITABSIZE)
                             cerror("imp table overflow");
             break;
       case IMP_D:           /* redeclared import */
       case IMP_P:
             break;
       case EXP:             /* exported name redeclared as imported */
                             /* this is not possible */
             cerror("exported name ( %s ) redeclared as imported", name);
             break;
       default:
             cerror("illegal switch in defimp");
             break;
             }
}

void
defexp(name) char *name;
{
       int i;
       if (impdebug) printf("defexp (%s) \n",name);
       
       switch (imptab[ i = xlookup(name) ].mode) {
       case UNDEFINED:           /* new export declaration */
             imptab[i].mode = EXP;
             if (++ffree >= ITABSIZE)
                             cerror("imp table overflow");
             break;
       case IMP_P:           /* imported name redeclared as exported */
       case IMP_D:           /* this is possible */
             imptab[i].mode = EXP;
             break;
       case EXP:
             if (impdebug)
		printf("exported name ( %s ) redeclared", name);
             break;
       default:
             cerror("illegal switch in defexp");
             break;
             }
}

void
putimplist()
{
       int i;

       for (i = 0; i < ffree; ++i)

#ifdef VAX_UNIX
	     ictxtcode( ICGLOBL, imptab[i].extname);
#else
             switch (imptab[i].mode) {
             case IMP_D:
                             fprintf( outfile, "\timport-d %s\n",imptab[i].extname);
                             break;
             case IMP_P:
                             fprintf( outfile, "\timport-p %s\n",imptab[i].extname);
                             break;
             case EXP:
                             ictxtcode( ICEXPORT, imptab[i].extname);
                             if (libmode)
                                       fprintf( outfile, "\tlib %s\n",imptab[i].extname);
                             break;
             case UNDEFINED:
                             cerror("undefined name in putimplist");
                             break;
             default:
                             cerror("illegal mode in putimplist\n");
                             }
#endif
}
                    
