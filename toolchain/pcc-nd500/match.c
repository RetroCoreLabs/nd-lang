/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)match.c	3.1	 88/08/24
| Function	: Control the matching of code templates with subtrees
|		  and expressions.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   fldsz	: Size of a bitfield.
|   fldshf	: Bitfield shift.
|   rwtable	: Pointer to the top of rewrite table.
|   opptr[]	: Array of pointers into the template match table, corresponding
|		  to operators in dope array.
|   rtyflg      : rewrite register type flag.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2  | 15-JAN 1985	|  E.M.Padua	| Insert module, and file headers.
|  1.3	| 22-JAN-1985	| Steve Marsden	| Bug fixes.
|  1.4	| 23-JAN-1985	| Steve Marsden	| Bug fixes.
|  1.5	| 25-JAN-1985	| Eric Padua	| Documentation.
|  1.6	| 31-JAN-1985	| Steve Marsden	| Documentation.
|  2.1	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-MAY-1985	| Steve Marsden	| Now allow various types for bitfields,
|					| so calculate fldshf in tshape()
|					| accordingly.
`---------------------------------------------------------------------------*/
# include "mfile2.h"

static char *sccs_id = "@(#)match.c	3.1(NDIX 1.1)  88/08/24" ;

int fldsz, fldshf;

static int mamask[] = { /* masks for matching dope with shapes */
	SIMPFLG,		/* OPSIMP */
	SIMPFLG|ASGFLG,		/* ASG OPSIMP */
	COMMFLG,	/* OPCOMM */
	COMMFLG|ASGFLG,	/* ASG OPCOMM */
	MULFLG,		/* OPMUL */
	MULFLG|ASGFLG,	/* ASG OPMUL */
	DIVFLG,		/* OPDIV */
	DIVFLG|ASGFLG,	/* ASG OPDIV */
	UTYPE,		/* OPUNARY */
	TYFLG,		/* ASG OPUNARY is senseless */
	LTYPE,		/* OPLEAF */
	TYFLG,		/* ASG OPLEAF is senseless */
	0,		/* OPANY */
	ASGOPFLG|ASGFLG,	/* ASG OPANY */
	LOGFLG,		/* OPLOG */
	TYFLG,		/* ASG OPLOG is senseless */
	FLOFLG,		/* OPFLOAT */
	FLOFLG|ASGFLG,	/* ASG OPFLOAT */
	SHFFLG,		/* OPSHFT */
	SHFFLG|ASGFLG,	/* ASG OPSHIFT */
	SPFLG,		/* OPLTYPE */
	TYFLG,		/* ASG OPLTYPE is senseless */
	};

/*============================== DESCRIPTION =================================
| Name		: tshape
| Function	: Check if node p matches a specified 'shape'.
| Method	: 'shape' used as bitfield, and tested against appropriate 
|		  bit masks to see if 'shape' describes node p correctly.
| Note		: side effect for SFLD is to set up fldsz,etc
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree p being tested.
|   shape	: Bit field representing the 'shape' being tested against.
| Output:
| Return:
|   0		: Shape not appropriate for node p.  
|   1		: Shape appropriate for node p.  
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   fldsz	: Bit field size if FIELD shape. 
|   fldshf	: Bit field shift/offset if FIELD shape.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 07-MAY-85	| Steve Marsden	| Bitfields in structures can be any
|					| scalar type , so set fldshf according
|					| to the type, instead of using SZINT.
`---------------------------------------------------------------------------*/
tshape( p, shape ) register NODE *p; {
	register o, mask;

	o = p->in.op;  /* operand of node p */

	if( sdebug ){
		printf( "tshape( %p, %o), op = %d\n", p, shape, o );
		}

/* 	Special constants: zero,one,minus one		*/
	if( shape & SPECIAL ){

		switch( shape ){

		case SZERO:
		case SONE:
		case SMONE:
			if( o != ICON || p->in.name ) return(0);
			if( p->tn.lval == 0 && shape == SZERO ) return(1);
			else if( p->tn.lval == 1 && shape == SONE ) return(1);
			else if( p->tn.lval == -1 && shape == SMONE ) return(1);
			else return(0);

		default:
# ifdef MULTILEVEL
			if( shape & MULTILEVEL )
		/* mlmatch: tests for a multilevel match of p with shape */
				return( mlmatch(p,shape,0) );
			else
# endif MULTILEVEL
			return( special( p, shape ) );
			}
		}

	if( shape & SANY ) return(1);

	if( (shape&INTEMP) && shtemp(p) ) return(1);

	if( (shape&SWADD) && (o==NAME||o==OREG) ){
		if( BYTEOFF(p->tn.lval) ) return(0);
		}

	switch( o ){

	case NAME:
		return( shape&SNAME );
	case ICON:
	case FCON:
		mask = SCON;
		return( shape & mask );

	case FLD: 	/* Shape is FIELD */
		if( shape & SFLD ){
			if( !flshape( p->in.left ) ) return(0);
			/* it is a FIELD shape; make side-effects */
			o = p->tn.rval;
			fldsz = UPKFSZ(o);
			switch ( BTYPE(p->in.type) )
			{
				case CHAR :
				case UCHAR :
					fldshf = SZCHAR ; break ;
				case SHORT :
				case USHORT :
					fldshf = SZSHORT ; break ;
				default :
					fldshf = SZINT ; break ;
			}
			fldshf -= (fldsz + UPKFOFF(o));
			return(1);
			}
		return(0);

	case CCODES:	/* Condition Codes */
		return( shape&SCC );

	case REG:
		/* distinctions:
		SAREG	any scalar register
		STAREG	any temporary scalar register
		SBREG	any lvalue (index) register
		STBREG	any temporary lvalue register
		*/
		mask = isbreg( p->tn.rval ) ? SBREG : SAREG;
		if( istreg( p->tn.rval ) && busy[p->tn.rval]<=1 ) mask |= mask==SAREG ? STAREG : STBREG;
		return( shape & mask );

	case OREG:
		return( shape & SOREG );

	case UNARY MUL:
		/* return STARNM or STARREG or 0 */
		return( shumul(p->in.left) & shape );

		}

	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: ttype
| Function	: Check if type of node is of type tword.
| Method	: 'tword' used as bitfield, and tested against appropriate 
|		  bit masks to see if 'tword' is of type t.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   tword	: Bit field representing the type being tested against.
|   t		: Type of the node being tested.
| Output:
| Return:
|   1		: If type of node matches tword.
|   0		: If type of node does not match tword.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
ttype( t, tword ) register TWORD t; register tword; {

	if( tword & TANY ) return(1);

	if( t == UNDEF ) t=INT; /* void functions eased thru tables */
	if( tdebug ){
		printf( "ttype( %o, %o )\n", t, tword );
		}
/* If there is pointer or array information, in the type field, we
 * want to strip it out first so that we are left with only type info   */
	if( ISPTR(t) && (tword&TPTRTO) ) {
		do {
			t = DECREF(t);
		} while ( ISARY(t) );
			/* arrays that are left are usually only
			   in structure references... */
		return( ttype( t, tword&(~TPTRTO) ) ); /* Recursively */
		}
	if( t != BTYPE(t) ) return( tword & TPOINT ); /* TPOINT means not simple! */
	if( tword & TPTRTO ) return(0);

	switch( t ){

	case CHAR:
		return( tword & TCHAR );
	case SHORT:
		return( tword & TSHORT );
	case STRTY:
	case UNIONTY:
		return( tword & TSTRUCT );
	case INT:
		return( tword & TINT );
	case UNSIGNED:
		return( tword & TUNSIGNED );
	case USHORT:
		return( tword & TUSHORT );
	case UCHAR:
		return( tword & TUCHAR );
	case ULONG:
		return( tword & TULONG );
	case LONG:
		return( tword & TLONG );
	case FLOAT:
		return( tword & TFLOAT );
	case DOUBLE:
		return( tword & TDOUBLE );
		}

	return(0);  /* Type of node t is not matched with tword  */
	}

/*============================== DESCRIPTION =================================
| Name		: setrew
| Function	: Set rwtable to the start of the rewrite rules in table
|		  match array. Set up opptr[] (operator pointer array),
|		  to point to 1st template match corresponding to the operators 
|		  in the 'dope' array.
| Method	: Move down matching table ,until needs field == REWRITE,
|		  (ie. start of rewrite table).
|		  Set rwtable (pointer), to point to the head of the
|		  rewrite rules.
|		  Loop through dope array and try and match operator with
|		  operand templates in matching table.
|		  If a match is found set the opptr (operator pointer array)
|		  to point to the entry in the template match table.	
|		  	
| Notes		: The matching tables are defined in table.c.
|		  The rewrite rules are held at the end of these tables ,and 
|		  the end of the tables are marked by FREE entries.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   table	: Template match table (defined in table.c)
|   dope[]	: Array holding operator types and other operator info.
| Modified:
|   opptr[]	: Array of pointers into the template match table, corresponding
|		  to operators in dope array.
|   rwtable	: Pointer to first of the rewriting rules.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
struct optab *rwtable;
struct optab *opptr[DSIZE];

void
setrew(){
	register struct optab *q;
	register int i;

# ifdef MULTILEVEL
	/* also initialize multi-level tree links */
	mlinit();
# endif MULTILEVEL

	/* Go through template match table until rewrite rules are found */
	for( q = table; q->op != FREE; ++q ){
		if( q->needs == REWRITE ){
			rwtable = q;
			goto more;
			}
		}
	cerror( "bad setrew" );


	more:
	for( i=0; i<DSIZE; ++i ){
	/* dope array holds node types and other operator info 
	 * Loop through dope array and try and match operator with
	 * operand templates in matching table.
	 * If a match is found set the opptr (operator pointer array)
	 * to point to the entry in the template match table.
	 */
		if( dope[i] ){ /* there is an op... */
			for( q=table; q->op != FREE; ++q ){
				/*  beware; things like LTYPE that match
				    multiple things in the tree must
				    not try to look at the NIL at this
				    stage of things!  Put something else
				    first in table.c  */
				/* at one point, the operator matching was 15% of the
				    total compile time; thus, the function
				    call that was here was removed...
				*/

				/* Simple operator found */
				if( q->op < OPSIMP ){
					if( q->op==i ) break;
					}
				else {
					register opmtemp;
					if((opmtemp=mamask[q->op - OPSIMP])&SPFLG){
						if( i==NAME || i==ICON || i==OREG ) break;
						else if( shltype( i, NIL ) ) break;
						}
					else if( (dope[i]&(opmtemp|ASGFLG)) == opmtemp ) break;
					}
				}
			opptr[i] = q; 	/* set op pointer to point to entry in
					   template match table  */
			}
		}
	}


/*============================== DESCRIPTION =================================
| Name		: match
| Function	: Try and and find match in table for operator at node p, and
|		  generate code if found unless REWRITE is specified. 
|		  If REWRITE specified, rewrite node to help future match.
| Method	: Count number of recursions (rcount().).
|		  If the cookie is for rewrite set start of search at head of
|		  rewrite table.
|		  Else set start of search (in match table),at first operator
|		  template match, as specified by opptr (operator pointer).
|		  Go through table trying to match subtree p.
|		  If a match is found, check that the required resources
|		  are available . 
|		  If resources are OK, generate code,reclaim resources,
|		  and exit.
|		  Otherwise exit indicating no match.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Try to match tree p.
|   cookie	: Preferred objective of processing tree p.
| Return:
|   MDONE	: If matched tree p successfully. 
|   MNOPE	: Tree p not matched successfully.
|   q->rewrite  : Rewrite specification from table if REWRITE specified.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rwtable	: Pointer into rewrite table.
|   dope[]	: Array containing operator types and other operator info.
|   opptr[]	: Array of pointers into the template match table, corresponding
|		  to operators in dope array.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
match( p, cookie ) register NODE *p; {

	register struct optab *q;
	register NODE *r;

	if (mdebug)
	{
		printf("Match (cookie = " ); prcook( cookie );
		printf(" ):\n");
		fwalk( p, eprint, 0 );
	}

	rcount();
	if( cookie == FORREW ) q = rwtable;
	else q = opptr[p->in.op];

	/* Search through match table and try and match operator.
	 * If cannot match template try to match next template (++q),
	 * If match is found proceed to match children			*/
	for( ; q->op != FREE; ++q ){

		/* at one point the call that was here was over 15% of the total time;
		    thus the function call was expanded inline */
		if( q->op < OPSIMP ){
			if( q->op!=p->in.op ) continue;
			}
		else {
			register opmtemp;
			if((opmtemp=mamask[q->op - OPSIMP])&SPFLG){
				if( p->in.op!=NAME && p->in.op!=ICON && p->in.op!= OREG &&
					! shltype( p->in.op, p ) ) continue;
				}
			else if( (dope[p->in.op]&(opmtemp|ASGFLG)) != opmtemp ) continue;
			}

		if( !(q->visit & cookie ) ) continue;
		r = getlr( p, 'L' );			/* see if left child matches */
		if( !tshape( r, q->lshape ) ) continue;
		if( !ttype( r->in.type, q->ltype ) ) continue;
		r = getlr( p, 'R' );			/* see if right child matches */
		if( !tshape( r, q->rshape ) ) continue;
		if( !ttype( r->in.type, q->rtype ) ) continue;

			/* REWRITE means no code from this match but go ahead
			   and rewrite node to help future match */
		if( q->needs & REWRITE ) return( q->rewrite );
		/* Check that resource allocation is alright  */
		if( !allo( p, q ) ) continue;			/* if can't generate code, skip entry */

		/* resources are available */

		expand( p, cookie, q->cstring );		/* generate code */
		reclaim( p, q->rewrite, cookie );  /*  Reclaim resources
						       for processed subtree */

		if (mdebug) {
			printf("Match: DONE on %p\n", p);
		}
		return(MDONE);

		}

	if (mdebug) {
		printf("Match: NOPE on %p\n", p);
	}
	return(MNOPE);
	}

int rtyflg = 0;

/*============================== DESCRIPTION =================================
| Name		: expand
| Function	: Generate code by expanding table entries.
| Method	: The match table output string is passed to 'expand' when
|		  a match has been found.
|		  This string is read character at a time, and the
|		  appropriate assembler codes produced.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
|   cookie	: Preferred objective of processing the tree.
|   cp		: Pointer to the match table output string.
| Output:
|   Assembler code output according to the match table output string.
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   fldsz	: Bit field size indicator.
|   fldshf	: Bit field shift indicator.
| Modified:
|   rtyflag	: rewrite register flag.
|
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
expand( p, cookie, cp ) register NODE *p;  register char *cp; {

	register char c;
	CONSZ val;

	rtyflg = 0;

	for( ; *cp; ++cp ){
		switch( *cp ){

		default:
			PUTCHAR( *cp );
			continue;  /* this is the usual case... */

		case 'T':
			/* rewrite register type is suppressed */
			rtyflg = 1;
			continue;

		case 'Z':  /* special machine dependent operations */
			zzzcode( p, *++cp );
			continue;

		case 'F':  /* this line deleted if FOREFF is active */
			if( cookie & FOREFF )
				while( *++cp != '\n' ) ; /* VOID */
			continue;

		case 'S':  /* field size */
			/* Added $ before constant output -stevem */
			output( "$%d", fldsz );
			continue;

		case 'G':  /* negative field shift - stevem */
			output( "$%d", -fldshf );
			continue;

		case 'H':  /* field shift */
			/* Added $ before constant output -stevem */
			output( "$%d", fldshf );
			continue;

		case 'M':  /* field mask */
		case 'N':  /* complement of field mask */
			val = 1;
			val <<= fldsz;
			--val;
			val <<= fldshf;
			adrcon( *cp=='M' ? val : ~val );
			continue;

		case 'L':  /* output special label field */
			output( "%d", p->bn.label );
			continue;

		case 'O':  /* opcode string */
			hopcode( *++cp, p->in.op );
			continue;

		case 'B':  /* byte offset in word */
			val = getlr(p,*++cp)->tn.lval;
			val = BYTEOFF(val);
			adrcon( val );
			continue;

		case 'C': /* for constant value only */
			conput( getlr( p, *++cp ) );
			continue;

		case 'A': /* address of */
			adrput( getlr( p, *++cp ) );
			continue;

			}

		}

	}


/*============================== DESCRIPTION =================================
| Name		: getlr
| Function	: Return pointer to the left or right son of tree p, or to
|		  one of p's resources , or p itself.
| Method	: Switch on c and return relevant pointer.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
|   c		: Indicates which subtree to be returned.
| Output:
| Return:
|   p		: p is set to point to the top of the required subtree.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
NODE *
getlr( p, c ) NODE *p; {

	switch( c ) {

	case '1':
	case '2':
	case '3':
		return( &resc[c-'1'] );

	case 'L':
		return( optype( p->in.op ) == LTYPE ? p : p->in.left );

	case 'R':
		return( optype( p->in.op ) != BITYPE ? p : p->in.right );

		}
	cerror( "bad getlr: %c", c );
	/* NOTREACHED */
	}
# ifdef MULTILEVEL

# define MLSZ 30

extern union mltemplate mltree[];
int mlstack[MLSZ];
int *mlsp; /* pointing into mlstack */
NODE * ststack[MLSZ];
NODE **stp; /* pointing into ststack */

mlinit(){
	union mltemplate **lastlink;
	register union mltemplate *n;
	register mlop;

	lastlink = &(mltree[0].mlhead.nexthead);
	n = &mltree[0];
	for( ; (n++)->mlhead.tag != 0;
		*lastlink = ++n, lastlink = &(n->mlhead.nexthead) ){
# ifndef BUG3
		if( vdebug )printf("mlinit: %d\n",(n-1)->mlhead.tag);
# endif BUG3
	/* wander thru a tree with a stack finding
	 * its structure so the next header can be located.
	 */
		mlsp = mlstack;

		for( ;; ++n ){
			if( (mlop = n->mlnode.op) < OPSIMP ){
				switch( optype(mlop) ){

					default:
						cerror("(1)unknown opcode: %o",mlop);
					case BITYPE:
						goto binary;
					case UTYPE:
						break;
					case LTYPE:
						goto leaf;
					}
				}
			else{
				if( mamask[mlop-OPSIMP] &
					(SIMPFLG|COMMFLG|MULFLG|DIVFLG|LOGFLG|FLOFLG|SHFFLG) ){
				binary:
					*mlsp++ = BITYPE;
					}
				else if( ! (mamask[mlop-OPSIMP] & UTYPE) ){/* includes OPANY */

				leaf:
					if( mlsp == mlstack )
						goto tree_end;
					else if ( *--mlsp != BITYPE )
						cerror("(1)bad multi-level tree descriptor around mltree[%d]",
						n-mltree);
					}
				}
			}
		tree_end: /* n points to final leaf */
		;
		}
# ifndef BUG3
		if( vdebug > 3 ){
			printf("mltree={\n");
			for( n= &(mltree[0]); n->mlhead.tag != 0; ++n)
				printf("%o: %d, %d, %o,\n",n,
				n->mlhead.tag,n->mlhead.subtag,n->mlhead.nexthead);
			printf("\t}\n");
			}
# endif BUG3
	}

mlmatch( subtree, target, subtarget ) NODE * subtree; int target,subtarget;{
	/*
	 * does subtree match a multi-level tree with
	 * tag "target"?  Return zero on failure,
	 * non-zero subtag on success (or MDONE if
	 * there is a zero subtag field).
	 */
	union mltemplate *head; /* current template header */
	register union mltemplate *n; /* node being matched */
	NODE * st; /* subtree being matched */
	register int mlop;

# ifndef BUG3
	if( vdebug ) printf("mlmatch(%o,%d)\n",subtree,target);
# endif BUG3
	for( head = &(mltree[0]); head->mlhead.tag != 0;
		head=head->mlhead.nexthead){
# ifndef BUG3
		if( vdebug > 1 )printf("mlmatch head(%o) tag(%d)\n",
			head->mlhead.tag);
# endif BUG3
		if( head->mlhead.tag != target )continue;
		if( subtarget && head->mlhead.subtag != subtarget)continue;
# ifndef BUG3
		if( vdebug ) printf("mlmatch for %d\n",target);
# endif BUG3

		/* potential for match */

		n = head + 1;
		st = subtree;
		stp = ststack;
		mlsp = mlstack;
		/* compare n->op, ->nshape, ->ntype to
		 * the subtree node st
		 */
		for( ;; ++n ){ /* for each node in multi-level template */
			/* opmatch */
			if( n->mlnode.op < OPSIMP ){
				if( st->in.op != n->mlnode.op )break;
				}
			else {
				register opmtemp;
				if((opmtemp=mamask[n->mlnode.op-OPSIMP])&SPFLG){
					if(st->in.op!=NAME && st->in.op!=ICON && st->in.op!=OREG && 
						! shltype(st->in.op,st)) break;
					}
				else if((dope[st->in.op]&(opmtemp|ASGFLG))!=opmtemp) break;
				}
			/* check shape and type */

			if( ! tshape( st, n->mlnode.nshape ) ) break;
			if( ! ttype( st->in.type, n->mlnode.ntype ) ) break;

			/* that node matched, let's try another */
			/* must advance both st and n and halt at right time */

			if( (mlop = n->mlnode.op) < OPSIMP ){
				switch( optype(mlop) ){

					default:
						cerror("(2)unknown opcode: %o",mlop);
					case BITYPE:
						goto binary;
					case UTYPE:
						st = st->in.left;
						break;
					case LTYPE:
						goto leaf;
					}
				}
			else{
				if( mamask[mlop - OPSIMP] &
					(SIMPFLG|COMMFLG|MULFLG|DIVFLG|LOGFLG|FLOFLG|SHFFLG) ){
				binary:
					*mlsp++ = BITYPE;
					*stp++ = st;
					st = st->in.left;
					}
				else if( ! (mamask[mlop-OPSIMP] & UTYPE) ){/* includes OPANY */

				leaf:
					if( mlsp == mlstack )
						goto matched;
					else if ( *--mlsp != BITYPE )
						cerror("(2)bad multi-level tree descriptor around mltree[%d]",
						n-mltree);
					st = (*--stp)->in.right;
					}
				else /* UNARY */ st = st->in.left;
				}
			continue;

			matched:
			/* complete multi-level match successful */
# ifndef BUG3
			if( vdebug ) printf("mlmatch() success\n");
# endif BUG3
			if( head->mlhead.subtag == 0 ) return( MDONE );
			else {
# ifndef BUG3
				if( vdebug )printf("\treturns %d\n",
					head->mlhead.subtag );
# endif BUG3
				return( head->mlhead.subtag );
				}
			}
		}
	return( 0 );
	}
# endif MULTILEVEL

/*------------------------------- END --------------------------------------*/
