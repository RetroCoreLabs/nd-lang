/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)allo.c	3.1	88/08/24
| Function	: Allocation ( and deallocation ) of resources.
| Notes		: In this file a temporary location ( known as tl ) is size
|		  of an integer.
|
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   NODE resc[]	: Array of nodes holding resources of tree being processed
|   busy[]	: Flags showing whether a register is busy or free
|   mina,maxa,minb,maxb : Minimum and maximum number of A reg and B reg nos.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:          Notes
|  1.1	| 14-JAN-1985 	|		| Initial version
|  1.2	| 14-JAN-1985	| Steve Marsden	| Documentation
|  1.3  | 15-JAN-1985	| Eric Padua	| Documentation
|  1.4	| 25-JAN-1985	| Eric Padua	| Documentation
|  1.5	| 30-JAN-1985	| Steve Marsden	| Documentation
|  2.1	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-MAR-1985	| Eric Padua	| Remove condition code in reclaim()
`---------------------------------------------------------------------------*/
# include "mfile2.h"

static char *sccs_id = "@(#)allo.c	3.1(NDIX 1.1)	88/08/24" ;

NODE resc[MAX_RESOURCE];

int busy[REGSZ];

int maxa, mina, maxb, minb;

/*============================== DESCRIPTION =================================
| Name		: allo0
| Function	: Free all registers
| Method	: self evident
| Notes		: Assumes ordering of A and B registers in own blocks. 
|------------------------------- PARAMETERS ----------------------------------
| Input		:
| Output	:
| Return	:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rstatus[]   : used to check type of reg.
| Modified:
|   busy[]      : all set to 0.
|   mina , maxa : set to minimum and maximum A reg nos.
|   minb , maxb : set to minimum and maximum B reg nos.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
allo0(){

	register i;

	maxa = maxb = -1;
	mina = minb = 0;

	REGLOOP(i){
		busy[i] = 0;
		if( rstatus[i] & STAREG ){
			if( maxa<0 ) mina = i;
			maxa = i;
			}
		if( rstatus[i] & STBREG ){
			if( maxb<0 ) minb = i;
			maxb = i;
			}
		}
	}

/*============================== DESCRIPTION =================================
| Name		: allo
| Function	: Try to allocate resources needed by an operand.
| Method	: Allocate any A registers wanted.
|		  If needs require only one type of allocation ( A , B or
|		  TEMP ) then
|		    If allocation successful jump to OK
|		  Allocate any B registers wanted.
|		  If needs require only one type of allocation then
|		    If allocation successful jump to OK
|		  Allocate any TEMP space wanted.
|		  OK :Reset busy flags.
|		      Check all resources allocated and return 1 if ok 0 if
|		      not able to allocate successfully.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:Pointer to top of tree being processed
|   q	:Pointer to structure optab (operand processing information)
| Return:
|   1	:If all registers are allocated successfully
|   0	:If register allocation failed
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   resc[]	:resource information for registers allocated
|   busy[]	:Reset at end of function
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
allo( p, q ) NODE *p; struct optab *q; {

	register n, i, j;
	int either;

	if (rdebug) {
		printf("allo: (%p needs %o)\n", p, q->needs);
	}
	n = q->needs;
	either = ( EITHER & n );
	i = 0;

	while( n & NACOUNT ){
		resc[i].in.op = REG;
		resc[i].tn.rval = freereg( p, n&NAMASK );
		resc[i].tn.lval = 0;
		resc[i].in.name = NULL;
		resc[i].in.type = 0;
		n -= NAREG;
		++i;
		}

	if (either) { /* all or nothing at all */
		for( j = 0; j < i; j++ )
			if( resc[j].tn.rval < 0 ) { /* nothing */
				i = 0;
				break;
				}
		if( i != 0 ) goto ok; /* all */
		}

	while( n & NBCOUNT ){
		resc[i].in.op = REG;
		resc[i].tn.rval = freereg( p, n&NBMASK );
		resc[i].tn.lval = 0;
		resc[i].in.name = NULL;
		resc[i].in.type = 0;
		n -= NBREG;
		++i;
		}
	if (either) { /* all or nothing at all */
		for( j = 0; j < i; j++ )
			if( resc[j].tn.rval < 0 ) { /* nothing */
				i = 0;
				break;
				}
		if( i != 0 ) goto ok; /* all */
		}

/* 	If allocating a temporary storage, use OREG node for access.
 *	Resource op is OREG , rval is stack pointer register number ,
 *	lval is offset from stack pointer ( in bytes ) .
 *	If the operand is of type structure, calculate the no. of tl's
 *	needed for structure (as the argument to freetemp).
 *	Else get the no. of tl's from needs field.
 */
	if( n & NTMASK ){
		resc[i].in.op = OREG;
		resc[i].tn.rval = TMPREG;
		if( p->in.op == STCALL || p->in.op == STARG || p->in.op == UNARY STCALL || p->in.op == STASG ){
			resc[i].tn.lval = freetemp( (SZCHAR*p->stn.stsize + (SZINT-1))/SZINT );
			}
		else {
			resc[i].tn.lval = freetemp( (n&NTMASK)/NTEMP );
			}
		resc[i].in.name = NULL;
		/* convert bytes to bits for OREG */
		resc[i].tn.lval = BITOOR(resc[i].tn.lval);
		/*
		 * save the type - stevem 3 Sep 1985
		 * resc[i].in.type = 0;
		 */
		 resc[i].in.type = p->in.type ;
		++i;
		}

	/* turn off "temporarily busy" bit */

	ok:
	REGLOOP(j){
		busy[j] &= ~TBUSY;
		}

	for( j=0; j<i; ++j ) if( resc[j].tn.rval < 0 ) return(0);
	if( rdebug )
		printf("allo succeeds on %p\n", p);
	return(1);

	}

/*============================== DESCRIPTION =================================
| Name		: freetemp
| Function	: Allocate temporary storage space.
| Method	: If more than one tl wanted , align tmpoff on double boundary.
|		  Increase tmpoff by no. of bits being allocated.
|		  Check for stack overflow.
|		  Reset maxoff and maxtemp if required.
|		  Return offset to allocated space(in bits).
| Notes		: All offsets held in bits.
|		  Alignment on double boundaries may waste space.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   k	k integers of space needs to be allocated. 
| Return:
|   t	offset in bits to allocated temporary space.  
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   offsz	:Maximum allowed offset.
|   baseoff	:Base offset of current block ???
| Modified:
|   tmpoff	:Offset to the next free tl.
|   maxoff	:Maximum current offset.
|   maxtemp	:Maximum current offset from baseoff.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
freetemp( k ){
	int t;

	if( k>1 ){
		SETOFF( tmpoff, ALDOUBLE );
		}

	t = tmpoff;
	tmpoff += k*SZINT;	/* No. bits in total needed for k integers
				   of space  */
	if( tmpoff > maxoff ) maxoff = tmpoff;
	if( tmpoff >= offsz )
		cerror( "stack overflow" );
	if( tmpoff-baseoff > maxtemp ) maxtemp = tmpoff-baseoff;
	return(t);

	}

/*============================== DESCRIPTION =================================
| Name		:freereg
| Function	: Allocate a register.
| Method	: If node is a call node try to allocate a particular reg
|		  and return that register if allocated.
|		  If there is any particular register required, try to
|		  allocate it , and return that register if allocated.
|		  If an A reg is needed loop through all the A registers
|		  and try to allocate, return that register if allocated.
|		  If a B reg is needed loop through all the B registers
|		  and try to allocate, return that register if allocated.
|		  Otherwise return -1 (unable to allocate register).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:Pointer to the top of the tree being processed.
|   n	:Need of the node.
| Return:
|   j	:Register allocated.
|  -1	:If no reg allocated.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   mina,maxa,minb,maxb: Minimum and maximum A and B reg numbers.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
freereg( p, n ) register NODE *p; {

	register j;

	/* not general; means that only one register (the result) OK for call */
	if( callop(p->in.op) ){
		j = callreg(p);
		if( usable( p, n, j ) ) return( j );
		/* have allocated callreg first */
		}
	j = p->in.rall & ~MUSTDO;
	if( j!=NOPREF && usable(p,n,j) ){ /* needed and not allocated */
		return( j );
		}
	if( n&NAMASK ){
		for( j=mina; j<=maxa; ++j ) if( rstatus[j]&STAREG ){
			if( usable(p,n,j) ){
				return( j );
				}
			}
		}
	else if( n &NBMASK ){
		for( j=minb; j<=maxb; ++j ) if( rstatus[j]&STBREG ){
			if( usable(p,n,j) ){
				return(j);
				}
			}
		}

	return( -1 );
	}

/*============================== DESCRIPTION =================================
| Name		: useable
| Function	: Determine if a register is useable.
| Method	: If the reg required is busy (and not shareable) 
|		  return 0(reg not useable).
|		  If the required reg is a B reg and the node needs an 
|		  A reg, return 0 (reg not useable).
|		  Else if the required reg is an A reg and the node needs a 
|		  B reg, return 0 (reg not useable).
|		  If the required reg is not busy set it to temporarily
|		  busy and return 1 (reg useable).
|		  If the required reg is busy but there is a chance of
|		  sharing it, check if shareable and return either 0 or 1.
| Notes		: Only allowed to check for "temp" registers
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:Tree p.
|   n	:Need n.
|   r	:Register r.
| Return:
|   0	:Cannot use register.
|   1	:Can use register.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   busy[]	:Check if reg is busy, free, or busy but may be shareable.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
usable( p, n, r ) NODE *p; {

	if( rdebug > 1 )
		printf("usable p=%p, need=%o, reg=%o, busy[r]=%o, rstatus[r]=%o\n",
			p, n, r, busy[r], rstatus[r]);

	/* checks, for the moment */
	if( !istreg(r) ) cerror( "usable asked about nontemp register %d", r );

	if( busy[r] > 1 ) return(0);
	if( isbreg(r) ){
		if( n&NAMASK ) return(0);
		}
	else {
		if( n & NBMASK ) return(0);
		}
	if( busy[r] == 0 ) {
		busy[r] |= TBUSY;
		return(1);
		}

	/* busy[r] is 1: is there chance for sharing */
	return( shareit( p, r, n ) );

	}

/*============================== DESCRIPTION =================================
| Name		: shareit
| Function	: Check if a reg is shareable for given need.
| Method	: Self-evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:Tree p.
|   r	:Register no.
|   n	:Need n.
| Return:
|   1		:If shareable.
|   0		:Not shareable.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
shareit( p, r, n ) NODE *p; {

	if( (n&(NASL|NBSL)) && ushare( p, 'L', r ) ) return(1);
	if( (n&(NASR|NBSR)) && ushare( p, 'R', r ) ) return(1);
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: ushare
| Function	: Determine if a register is shareable on a given side of
|		  the tree.
| Method	: Get the required subtree p.
|		  If the node pointed to by p is a REG node, using the 
|		  required reg, return 1 (reg can be shared).
|		  If the node pointed to by p is an OREG node, using the 
|		  required reg, return 1 (reg can be shared).
|		  Otherwise return 0 (reg cannot be shared). 
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:Pointer to the top of the tree being processed.
|   f	:Subtree indicator ('L' or 'R').
|   r	:Register being tested.
| Output:
| Return:
|   1	:Can be shared.
|   0	:Cannot be shared.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
int
ushare( p, f, r ) NODE *p; {

	p = getlr( p, f );
	if( p->in.op == UNARY MUL )
		p = p->in.left;
	if( p->in.op == REG )
		return( r == p->tn.rval );
	else	if( p->in.op == OREG )
			return( r == p->tn.rval );
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: recl2
| Function	: Reclaim any registers used by a given node.
| Method	: If the node pointed to by p is a REG node, then free 
|		  any registers used by the node.
|		  If the node pointed to by p is an OREG node, then free
|		  any registers used by the node.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p	:pointer to the top of the tree being processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
recl2( p ) register NODE *p; {

	register r = p->tn.rval;

	if( p->in.op == REG )
		rfree( r, p->in.type );
	else	if( p->in.op == OREG )
			rfree( r, PTR+INT );
	}

/*============================== DESCRIPTION =================================
| Name		: rfree
| Function	: Free a given register.
| Method	: Decrement busy flag of required register.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   r	:Register r.
|   t	:Type of register.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnames[]	:Register names.
| Modified:
|   busy[]	:Busy flag decremented to indicate free register.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
rfree( r, t ) TWORD t; {

	if( rdebug ){
		printf( "rfree( %s ), size %d\n", rnames[r], szty(t) );
		}

	if( istreg(r) )
		if( --busy[r] < 0 ) cerror( "register overfreed");
	}

/*============================== DESCRIPTION =================================
| Name		: rbusy
| Function	: Mark a given register as busy.
| Method	: Increment busy flag for register.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   r	: Register number.
|   t	: Type of register.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnames[]	:Register names.
| Modified:
|   busy[]	:Busy flag decremented to indicate free register.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
rbusy(r,t) TWORD t; {

	if( rdebug ){
		printf( "rbusy( %s ), size %d\n", rnames[r], szty(t) );
		}

	if( istreg(r) )
		++busy[r];
	}


/*============================== DESCRIPTION =================================
| Name		: rwprint
| Function	: Print out rewriting rules.
| Method	: rw holds the rewrite rules as a bit field.
|		  Rewrite rules printed out according to this field.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   rw		: Bit field containing rewrite information.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
rwprint( rw ){
	register i, flag;
	static char * rwnames[] = {

		"RLEFT",
		"RRIGHT",
		"RESC1",
		"RESC2",
		"RESC3",
		0,
		};

	if( rw == RNULL ){
		printf( "RNULL" );
		return;
		}

	if( rw == RNOP ){
		printf( "RNOP" );
		return;
		}

	if( rw == RESCC ){
		printf( "RESCC" );
		return;
		}

	flag = 0;
	for( i=0; rwnames[i]; ++i ){
		if( rw & (1<<i) ){
			if( flag ) printf( "|" );
			++flag;
			printf( rwnames[i] );
			}
		}
	}


/*============================== DESCRIPTION =================================
| Name		: reclaim
| Function	: Reclaim resources for a given tree .
| Method	: If rewrite rules show no operator at node, or node pointed
| 		  to by p is already free (and no rewrite/reclaim rules),
|		  then exit doing nothing.
|		  Traverse the tree p, freeing any registers used at each node.
|		  If the node at p is a call operator, check that all temp
|		  registers are free.
|		  If node is for effect or the rewrite/reclaim rules are NULL,
|		  free everything, and return.
|		  If condition node and result is a condition code reg,
|		  free relevent nodes  according to operator types,then return.
|		  Log resource requirements of node p.
|		  Try to match the cookie(where to put the processed subtree)
|		  with the best available resource. Put result in q.
|	   	  When found, If operator is a structure argument ( STARG )
|		  	      move down left subtree.
|		  Get a fresh copy of q with new reg allocation info.
|		  Assign reg allocation info of p to q.
|		  Replace node p by q (result of processed subtree p).
|		  Free node q.
|		  If the result (operator of p), is a register set the
|		  appropriate register types.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of subtree being reclaimed.
|   rw		: Bit field representing rewrite/reclaim info.
|   cookie	: desired result of processing subtree p.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   respref 	: array of structures (respref), holding result preference info.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  2.1	| 07-MAR-85	| Eric Padua	| Condition code for !rtyflg removed
`---------------------------------------------------------------------------*/
void
reclaim( p, rw, cookie ) register NODE *p; {
	register NODE **qq;
	register NODE *q;
	register i;
	NODE *recres[5];
	struct respref *r;
	int ty;

	/* get back stuff */

	if( rdebug ){
		printf( "reclaim( %p, ", p );
		rwprint( rw );
		printf( ", " );
		prcook( cookie );
		printf( " )\n" );
		if ( rdebug > 1 ) {
			fwalk( p, eprint, 0 );
			}
		}

	if( rw == RNOP || ( p->in.op==FREE && rw==RNULL ) ) return;  /* do nothing */

	walkf( p, recl2 );

	if( callop(p->in.op) ){
		/* check that all scratch regs are free */
		callchk(p);  /* ordinarily, this is the same as allchk() */
		}

	if( rw == RNULL || (cookie&FOREFF) ){ /* totally clobber, leaving nothing */
		tfree(p);
		return;
		}

	/* handle condition codes specially */

	if( (cookie & FORCC) && (rw&RESCC)) {
		/* result is CC register */
		if( (ty = optype( p->in.op )) != LTYPE) tfree(p->in.left);
		if( ty == BITYPE ) tfree( p->in.right );
		p->in.op = CCODES;
		p->tn.lval = 0;
		p->tn.rval = 0;
		return;
		}

	/* locate results */

	qq = recres;

	if( rw&RLEFT) *qq++ = getlr( p, 'L' );
	if( rw&RRIGHT ) *qq++ = getlr( p, 'R' );
	if( rw&RESC1 ) *qq++ = &resc[0];
	if( rw&RESC2 ) *qq++ = &resc[1];
	if( rw&RESC3 ) *qq++ = &resc[2];

	if( qq == recres ){
		cerror( "illegal reclaim");
		}

	*qq = NIL;

	/* now, select the best result, based on the cookie */
	/* Try to match the cookie (where to put result of processed subtree)
	 * with most preferred available resource (shape), result held in q   */
	for( r=respref; r->cform; ++r ){
		if( cookie & r->cform ){
			for( qq=recres; (q= *qq) != NIL; ++qq ){
				if( tshape( q, r->mform ) ) goto gotit;
				}
			}
		}

	/* we can't do it; die */
	cerror( "cannot reclaim");

	gotit:

	if( p->in.op == STARG ) p = p->in.left;  /* STARGs are still STARGS */

	q->in.type = p->in.type;
			/* to make multi-register allocations work */
			/* maybe there is a better way! */

	q = tcopy( q );	/* a fresh copy of q with new free/busy reg info */

	/*
	 * remove redundant branches from original node, but
	 * keep p as top node
	 */
	if( (ty = optype( p->in.op )) != LTYPE) tfree(p->in.left);
	if( ty == BITYPE ) tfree( p->in.right );

	q->in.rall = p->in.rall;
			/* keep register allocation information */
	*p = *q; 	/* Copy result back into p	*/

	free_node( q );

	/* if the thing is in a register, adjust the type */

	switch( p->in.op ){

	case REG:
		if( !rtyflg ){
			/* the C language requires intermediate results to change type */
			/* this is inefficient or impossible on some machines */
			/* the "T" command in match supresses this type changing */
			/* This type changing is now not allowed, so the code
			 * relating to rtyflg has been removed. -EP 
		

			if( p->in.type == CHAR || p->in.type == SHORT ) p->in.type = INT;	
			else if( p->in.type == UCHAR || p->in.type == USHORT ) p->in.type = UNSIGNED;	
			else if( p->in.type == FLOAT ) p->in.type = DOUBLE;
			*/
			}
		if( ! (p->in.rall & MUSTDO ) ) return;  /* unless necessary, ignore it */
		i = p->in.rall & ~MUSTDO;
		if( i & NOPREF ) return;
		if( i != p->tn.rval ){
			if( busy[i] ){
				cerror( "faulty register move %d", i );
				}
			rbusy( i, p->in.type );
			rfree( p->tn.rval, p->in.type );
			rmove( i, p->tn.rval, p->in.type );
			p->tn.rval = i;
			}

	case OREG:
		if( (busy[p->tn.rval]>1) && istreg(p->tn.rval) )
			cerror( "potential register overwrite");

		}

	}


/*============================== DESCRIPTION =================================
| Name		: ncopy
| Function	: Copy contents of node p into node q.
| Method	: Self evident
| Notes		: This code assumes that copying rval and lval does the job;
|		  in general , it might be necessary to make the special cases
|		  for some operator types.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: NODE type p to be copied.
|   q		: NODE type q , the actual copy.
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
ncopy( q, p ) NODE *p, *q; {

	q->in.op = p->in.op;
	q->in.rall = p->in.rall;
	q->in.type = p->in.type;
	q->tn.lval = p->tn.lval;
	q->tn.rval = p->tn.rval;
	q->in.name = p->in.name;

	}


/*============================== DESCRIPTION =================================
| Name		: tcopy
| Function	: Get a fresh copy of tree p
| Method	: Copy p into q, allocating space for q.
|		  Check the operator of the right son.
|		  If the right son is a REG node, mark that reg busy.
|		  Else if the right son is OREG, mark relevent registers busy.
|		  Inspect the type of the operator,
|		  If the type is binary (BITYPE) or unary (UTYPE) then
|		  move down the right or left subtree respectively, calling
|		  tcopy recursively (checking each node).
|		  Return the fresh tree q, with all the updated busy/free info.
| Notes		: <Assumptions and special notes on usage>
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree to be copied.
| Output:
| Return:
|   q		: Pointer to the top of the fresh tree made from p.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
NODE *
tcopy( p ) register NODE *p; {

	register NODE *q;
	register r;

	ncopy( q=talloc(), p );

	r = p->tn.rval;
	if ( p->in.op == REG )
		rbusy( r, p->in.type );
	else	if( p->in.op == OREG )
			rbusy( r, PTR+INT );

	switch( optype(q->in.op) ){

	case BITYPE:
		q->in.right = tcopy(p->in.right);
	case UTYPE:
		q->in.left = tcopy(p->in.left);
		}

	return(q);
	}
/*============================== DESCRIPTION =================================
| Name		: allchk
| Function	: Check that all temporary registers are free.
| Method	: Loop round the registers.
|		  If a temp reg is found which is busy output error.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   busy[]	: Array containing busy/free information.
|   rnames[]	: Array of register names.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
allchk(){

	register i;

	REGLOOP(i){
		if( istreg(i) && busy[i] ){
			cerror( "register allocation error on reg %s", rnames[i]);
			}
		}

	}
/*------------------------------- END --------------------------------------*/
