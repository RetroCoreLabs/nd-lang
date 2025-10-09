/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)order.c	3.3	 88/08/24
| Function	: Controls the machine dependent details of the code
|		  generation strategy.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   int maxargs	: Maximum number of call arguments.
|   int crslab  : Set up local label marker as 9999, then work downwards
| 		  as labels are allocated.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 30-JAN-1985	| Eric Padua	| Documentation
|  1.3	| 31-JAN-1985	| Steve Marsden	| Documentation
|  2.1	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-FEB-1985	| Steve Marsden	| Replace LABFMT by AS_LABFMT in deflab
|  2.3	| 27-MAR-1985	| Steve Marsden	| Update setasop() to remove type
|	|		|		| dependent stuff.
|  2.5	| 20-JAN-1986	| Steve Mayer	| Optimisation of sucomp(), mkadrs().
|	|		|		| Use alignment in genargs() for STARG.
|  2.6	| 10-FEB-1986	| Steve Marsden	| Align arguments correctly for
|	|		|		| languages other than C.
|  2.7	| 28-MAY-1986	| Steve Mayer	| Bug fix in sucomp()
|	|		|		| in calculation for LS & RS operations
`---------------------------------------------------------------------------*/
# include "mfile2.h"

static char *sccs_id = "@(#)order.c	3.3(NDIX 1.1)  86/08/07" ;

int maxargs = -1 ;

/*============================== DESCRIPTION =================================
| Name		: stoasg
| Function	: Should the assignment op p be stored, given that it lies
|		  as the right operand of o (or the left, if o==UNARY MUL)
| Method	: Does nothing
|------------------------------- PARAMETERS ----------------------------------
| Input:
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
stoasg( p, o ) register NODE *p; {
	}

/*============================== DESCRIPTION =================================
| Name		: deltest
| Function	: Determine whether an incr/decr  node can be delayed.
| Method	: Examine the operator of the left subtree of p.
|		  If the op is REG, NAME, or OREG, then return 1, node can
|		  be delayed. 
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
| Output:
| Return:
|   1		: Incr/Decr node can be delayed.
|   0		: Node cannot be delayed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
deltest( p ) register NODE *p; {
	p = p->in.left;
	return( p->in.op == REG || p->in.op == NAME || p->in.op == OREG );
	}

/*============================== DESCRIPTION =================================
| Name		: mkadrs
| Function	: Allocate temporary storage for the left or right subtree
|		  of p.
| Method	: Look at operator of p.
|		  If it is an assignment operator then,
|			If the Sethi-Ulman no. of the left son >= the SU no.
|			of the right son then,
|				If the left son is a UNARY MUL node, allocate
|				temp storage for that subtree.
|				Else if the left son is a field op, and the left
|				son of the field op is UNARY MUL, then
|				allocate temp storage for the UNARY MUL subtree.
|				Else we should have a structure assignment.
|				Allocate temp storage for left subtree of p.
|			SU no. of left < SU of right, allocate temp storage
|			for right subtree.
|		  Else if not assignment op.,
|		  If SU no. of left subtree of p > SU of right, set temp 
|		  storage for left subtree.
|		  Else set temp storage for right subtree.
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
|  1.2	| 13-JAN-86	| Steve Marsden	| Check in case both subtrees are
|	|		|		| already INTEMP.
`---------------------------------------------------------------------------*/
/*
 * - use approximation that OREG from B reg is INTEMP.
 */
# define ISINTEMP(p)	( (p)->in.op == OREG && isbreg((p)->tn.rval) )

void
mkadrs(p) register NODE *p; {
	register o;

	o = p->in.op;

	/*
	 * Check if both sides are already INTEMP
	 */
	if ( ISINTEMP(p->in.left) && ISINTEMP(p->in.right) ) {
		SETSTO( p, INTEMP );
		return;
	}
	if ( asgop(o) ) {
		/*
		 * Only do lhs first if it actually needs more than rhs.
		 */
		if ( p->in.left->in.su >= p->in.right->in.su ) {
			switch( p->in.left->in.op ) {
			case UNARY MUL:
				SETSTO( p->in.left->in.left, INTEMP );
				return;
			case FLD:
				if ( p->in.left->in.left->in.op == UNARY MUL )
					SETSTO( p->in.left->in.left->in.left,
						INTEMP );
				return;
			case OREG:
				if ( !ISINTEMP(p->in.right) ) {
					SETSTO( p->in.right, INTEMP );
					return;
				}
				break;
			default:
				/* should be only structure assignment */
				if ( !ISINTEMP(p->in.left) ) {
					SETSTO( p->in.left, INTEMP );
					return;
				}
				break;
			}
		}
		else {
			if ( !ISINTEMP(p->in.right) ) {
				SETSTO( p->in.right, INTEMP );
				return;
			}
		}
	}
	else {
		if( p->in.left->in.su > p->in.right->in.su ) {
			if ( !ISINTEMP(p->in.left) ) {
				SETSTO( p->in.left, INTEMP );
				return;
			}
		}
		else {
			if ( !ISINTEMP(p->in.right) ) {
				SETSTO( p->in.right, INTEMP );
				return;
			}
		}
	}
	SETSTO( p, INTEMP );
}

/*============================== DESCRIPTION =================================
| Name		: notoff
| Function	: Check if it is possible to make an OREG or NAME node with
|		  offset 'off' , from register r for a thing of type t.
| Method	: If the register REG (or constant ICON) pointed to by cp,
|		  is NULL then return 1,Cannot make OREG.
|		  Otherwise return 0, can make an OREG.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   t		: Type t.
|   r		: Register r.
|   off		: Offset to register.
|   cp		: Pointer to register or ICON node.
| Output:
| Return:
|   1		: Can create an OREG node.
|   0		: Cannot create an OREG node.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
notoff( TWORD t, int r, CONSZ off, char *cp) {

	/* offset must be a ICON with a absolute value (literal) */
	if( cp != NULL ) return( 1 );  /* NO */
	return(0);  /* YES */
	}

/*============================== DESCRIPTION =================================
| Name		: sucomp
| Function	: Setup the su field (Sethi-Ulman no.), in the node p, to
|		  the Sethi-Ulman no. or local equivalent.
| Method	: Get the operator and operator type at node p.
|		  Set the SU no. to 1 (assume always need 1 reg. at least).
|		  For details of the estimation procedures, see the code.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   fregs	: No. of free registers available.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 31-DEC-85	| Steve Mayer	| Optimise for NDIX.
|  1.3	| 28-MAY-1986	| Steve Mayer	| Bug fix  in calculation
|	|		|		| for LS & RS operations - PLE_1
`---------------------------------------------------------------------------*/
# define max(x,y) ((x)<(y)?(y):(x))
# define tystr(t) (((t)==LTYPE) ? "LTYPE" : ((t)==UTYPE) ? "UTYPE" : "BITYPE")

void
sucomp( p ) register NODE *p; {

	register o, ty, sul, sur, r;
	extern int udebug;

	o = p->in.op;
	ty = optype( o );
	p->in.su = szty( p->in.type );   /* always 1 */

	if ( udebug )
		printf( "sucomp(%p): o %s ty %s\n", p, opst[o], tystr(ty) );

	if ( ty == LTYPE ) {
		/*
		 * OREG cost is (worst case)
		 * 1 + number of temp registers used
		 */
		if ( o == OREG && istreg( p->tn.rval ) )
				++p->in.su;
		/*
		 * Otherwise, provided it is not a REG node using a temporary
		 * register, it needs none.
		 */
		if ( p->in.su == szty( p->in.type )
		&& ( p->in.op!=REG || !istreg(p->tn.rval) ) )
			p->in.su = 0;
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;
	}
	else if ( ty == UTYPE ) {
		switch( o ) {
		case UNARY CALL:
		case UNARY STCALL:
			/*
			 * Subroutine calls effectively use all registers
			 */
			p->in.su = fregs;
			if ( udebug )
				printf( "sucomp(%p): su %d\n", p, p->in.su);
			return;
		case FLD:
		case UNARY MUL:
			/* 
			** FLD & UNARY MUL added.
			** Same as SCONV
			** Steve Mayer (PLE) 17 Jan 1985
			*/
		case SCONV:
			/*
			 * Conversion requires a register, but could be made
			 * to share with the subtree, thus making it :
			 * p->in.su = max( 1, p->in.left->in.su );
			 */
			p->in.su = max( 1, p->in.left->in.su);
			if ( udebug )
				printf( "sucomp(%p): su %d\n", p, p->in.su);
			return;

		default:
			/*
			 * Otherwise, use the subtree value.
			 */
			p->in.su =  p->in.left->in.su ;
			if ( udebug )
				printf( "sucomp(%p): su %d\n", p, p->in.su);
			return;
		}
	}

	/*
	 * General cases :
	 *	sul is result of SU computation for lhs
	 *	sur is result of SU computation for rhs
	 */
	sul = p->in.left->in.su;
	sur = p->in.right->in.su;

	switch ( o ) {
	case ASSIGN:
		/*
		 * If subtree doesn't need any, then assign without using
		 * a register - 31 Dec 1985 stevema 
		 * Otherwise, the expression is computed by doing rhs,
		 * then lhs, then doing assignment, so need enough to
		 * store result of rhs while doing lhs.
		 */
		if ( udebug )
			printf("sucomp(%p): ASSIGN\n",p);
		if ( sul == 0 && sur == 0 )
			p->in.su = 0;
		else	p->in.su = max( sul + szty( p->in.right->in.type ),
					sur );
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;

	case CALL:
	case STCALL:
		/*
		 * in effect, takes all free registers
		 */
		if ( udebug )
			printf("sucomp(%p): (ST)CALL\n",p);
		p->in.su = fregs;
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;

	case STASG:
		/*
		 * expression is computed by doing rhs,
		 * then lhs, with space for result of rhs.
		 */
		if ( udebug )
			printf("sucomp(%p): STASG\n",p);
		p->in.su = max( sul+1, sur);
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;

	case ANDAND:
	case OROR:
	case QUEST:
	case COLON:
	case COMOP:
		/*
		 * expression is computed by doing rhs,
		 * then lhs.
		 * Need at least 1 register.
		 */
		if ( udebug )
			printf("sucomp(%p): ANDAND..COMOP\n",p);
		p->in.su = max( max(sul,sur), 1);
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;
	
	case LS:
	case RS:
		/*
		** Need at least 2 registers for left or right shift.
		** Steve Mayer (PLE) 17 Jan 1986
		*/
		if ( udebug )
			printf("sucomp(%p): LS,RS\n",p);
		p->in.su = max( max(sul,sur) + 1, 2) ; /* PLE_1: "+ 1" added */
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;
	  
	case MUL:
	case PLUS:
/*	case AND: does not work due to problems with FORCE nodes */
	case OR:
	case ER:
		/*
		 * expression is modified to get the harder subtree
		 * on the lhs.
		 * Then leave computation to later.
		 */
		if ( udebug )
			printf("sucomp(%p): MUL..ER\n",p);
		/* commutative ops; put harder on left */
		if ( p->in.right->in.su > p->in.left->in.su
		&& !istnode(p->in.left) ) {
			register NODE *temp;
			temp = p->in.left;
			p->in.left = p->in.right;
			p->in.right = temp;
		}
		break;

	case ASG PLUS:
	case ASG MINUS:
		if ( udebug )
			printf("sucomp(%p): ASG +/-\n",p);
		if ( p->in.left->in.op == OREG )
			sul = 0;
		if ( (p->in.right->in.op == REG ) ||         
		     (p->in.right->in.op == OREG) || 
		     (p->in.right->in.op == ICON) )
			sur = 0;
		if ( sul == 0 && sur == 0 )
			p->in.su = 0;
		else	if ( p->in.right->in.op == REG )
				p->in.su = 1 + sul;
			else	p->in.su = max( sur,
						1 + sul +
						szty( p->in.right->in.type ) );
		if ( udebug )
			printf( "sucomp(%p): su %d\n", p, p->in.su);
		return;

	case INCR:
	case DECR:
		/* Increments & Decrements by 1 just need a SU no. of 
		** the decendents. - Steve Mayer, 8 Jan 86
		*/
		if((optype(p->in.right->in.op)==LTYPE) && 
		   (p->in.right->in.op==ICON) &&
		   (p->in.right->tn.lval==1) )
		   	{
			if ( udebug )
				printf("sucomp(%p): INCR/DECR by 1\n",p);
			p->in.su = max(sul,sur);
			if ( udebug )
				printf( "sucomp(%p): su %d\n", p, p->in.su);
			return;
			}

		else	/* Drop thru to the default */
			if ( udebug )
				printf("sucomp(%p): INCR/DECR != 1\n",p);

	default:
		if ( asgop(o) ) {
			/*
			 * expression is computed by doing rhs,
			 * doing lhs address(1), doing lhs(sul),
			 * then operation and store.
			 */
			if ( udebug )
				printf("sucomp(%p): asgop\n",p);
			if ( p->in.right->in.op == REG )
				p->in.su = sul + 1;
			else
				p->in.su = max( sur,
						1 + sul +
						szty( p->in.right->in.type ) );
			if ( udebug )
				printf( "sucomp(%p): su %d\n", p, p->in.su);
			return;
		}
	}

	/*
	 * General binary operators :
	 * Computed by doing lhs, then rhs, then do operator.
	 */
	if ( udebug )
		printf("sucomp(%p): General binary operators\n",p);
	p->in.su = max( sul, szty( p->in.right->in.type ) + sur);
	if ( (o==MUL || o==DIV)
	&& (ISUNSIGNED( p->in.type )) ){
		if ( udebug )
			printf("sucomp(%p): Unsigned MUL/DIV\n",p);
		p->in.su = max( p->in.su, fregs );
	}
	if ( udebug )
		printf("sucomp(%p): su %d\n", p, p->in.su);
	return;
}

/*============================== DESCRIPTION =================================
| Name		: rallo
| Function	: Set up register needs of tree p.
| Method	: Set the reg allocation field in node p.
|		  look at operator, op type of node p.
|		  Check the operator at p, and save the reg alloc info 
|		  according to the op, for recursion purposes.
|		  If unary node then recursively call rallo() on left subtree.
|		  If binary node, call rallo() recursively on left then right
|		  subtrees.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   down	: Register allocation information, added to the reg alloc 
|		  field of node p.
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
rallo( p, down ) NODE *p; {

	register o, type, down1, down2, ty;

	if( radebug ) printf( "rallo( %p, %d )\n", p, down );

	down2 = NOPREF;
	p->in.rall = down;
	down1 = ( down &= ~MUSTDO );

	ty = optype( o = p->in.op );
	type = p->in.type;


	switch( o ) {
	case ASSIGN:	
		down1 = NOPREF;
		down2 = down;
		break;

	case CALL:
	case STASG:
	case EQ:
	case NE:
	case GT:
	case GE:
	case LT:
	case LE:
	case NOT:
	case ANDAND:
	case OROR:
		down1 = NOPREF;
		break;

	case FORCE:	
		down1 = R1|MUSTDO;
		break;

		}

	if( ty != LTYPE ) rallo( p->in.left, down1 );
	if( ty == BITYPE ) rallo( p->in.right, down2 );

	}

/*============================== DESCRIPTION =================================
| Name		: offstar
| Function	: Evaluate tree p, or subtrees of p (by seeing if we can process
|		  further down first,offset),  and control the generation
|		  of assembler for those trees.
| Method	: If p is a PLUS node then, see if we can process further down
|			If the SU no. of the left son = no. of free registers
|				Process left subtree of p (call order()).
|				Then return.
|			Else if SU no. of right son = no. free regs, process
|				right subtree of p(call order()), and return.
|			If the left/right son of p is a left shift op (LS) then,
|				If the left son of the LS node is not REG
|				process that subtree (call order()).Return.
|		If p is UNARY MUL and you cannot take the address of the 
|		descendants, process the left subtree of p (call order()), and
|		return.
|		Otherwise process tree p (call order() on tree p), since we
|		cannot offset any processes.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   fregs	: No. free registers available.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
offstar( p, cook ) register NODE *p; {
	if( p->in.op == PLUS ) {
		if( p->in.left->in.su == fregs ) {
			order( p->in.left, INTAREG|INAREG );
			return;
		} else if( p->in.right->in.su == fregs ) {
			order( p->in.right, INTAREG|INAREG );
			return;
		}
		if( p->in.left->in.op==LS && 
		  (p->in.left->in.left->in.op!=REG || tlen(p->in.left->in.left)!=sizeof(int) ) ) {
			order( p->in.left->in.left, INTAREG|INAREG );
			return;
		}
		if( p->in.right->in.op==LS &&
		  (p->in.right->in.left->in.op!=REG || tlen(p->in.right->in.left)!=sizeof(int) ) ) {
			order( p->in.right->in.left, INTAREG|INAREG );
			return;
		}

	}

	if( p->in.op == UNARY MUL && !canaddr(p) ) {
		offstar( p->in.left, cook );
		return;
	}

	order( p, INTAREG|INAREG );
	}

/*============================== DESCRIPTION =================================
| Name		: setincr
| Function	: Try and process left subtree of an increment/decrement (++/--)
|		  node.
| Method	: Look at the left son of p.
|		  If the op is a UNARY MUL (needs processing), then process
|		  the left subtree (call offstar()), Return 1 (processed.)
|		  Otherwise if not UNARY MUL (already processed), return 0.
| Notes		: If the left subtree has been processed then the unary mul 
|		  node would have been reduced to a REG or ICON ...
|		  Called once only from order(), in reader.c
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: Tree processed .
|   0		: Tree not processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
setincr( p, cook ) register NODE *p; {
	p = p->in.left;
	if( p->in.op == UNARY MUL ){
		offstar( p, cook );
		return( 1 );
		}
	return( 0 );
	}

/*============================== DESCRIPTION =================================
| Name		: setbin
| Function	: Try to process the descendants of a binary node.
| Method	: Find conditions where you can process binary node p.
|		  Process by calling offstar(), or order().
|		  Return 1, if can process 0 otherwise.
| Notes		: Called once from order(), in reader.c .
|		  Calls offstar(), if there is indirection (UNARY MUL),
|		  otherwise calls order().
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: If Tree has been processed.
|   0		: If Tree has not been processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
setbin( p, cook ) register NODE *p; {
	register ro, rt;

	rt = p->in.right->in.type;
	ro = p->in.right->in.op;

	if( canaddr( p->in.left ) && !canaddr( p->in.right ) ) { /* address rhs */
		if( ro == UNARY MUL ) {
			offstar( p->in.right->in.left, cook );
			return(1);
		} else {
			order( p->in.right, INAREG|INTAREG|SOREG );
			return(1);
		}
	}
	if( !istnode( p->in.left) ) { /* try putting LHS into a reg */

		if( p->in.left->in.op == UNARY MUL ) {
			offstar( p->in.left, cook );
			return(1);
			}
		else {
			order( p->in.left, INAREG|INTAREG|INBREG|INTBREG|SOREG );
			return(1);
			}
		}
	else if( ro == UNARY MUL && rt != CHAR && rt != UCHAR ){
		offstar( p->in.right->in.left, cook );
		return(1);
		}
	else if( rt == CHAR || rt == UCHAR || rt == SHORT || rt == USHORT || (ro != REG &&
			ro != NAME && ro != OREG && ro != ICON ) ){
		order( p->in.right, INAREG|INBREG );
		return(1);
		}
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: setstr
| Function	: Try and process the subtrees of a structure assignment node.
| Method	: Look for the case where we can process the sons of p.
|		  If right is not REG, process right son (call order()).
|		  Return 1 (tree processed).
|		  Move down left son.
|		  If node is NAME or OREG return 0 (not processed).
|		  If node is not UNARY MUL, output error and terminate .
|		  Call order(), (processing tree),and return 1 (processed).
| Notes		: Called only once from order(), in reader.c .
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: If Tree has been processed.
|   0		: If Tree has not been processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
setstr( p, cook ) register NODE *p; {
	if( p->in.right->in.op != REG ){
		order( p->in.right, INTAREG );
		return(1);
		}
	p = p->in.left;
	if( p->in.op != NAME && p->in.op != OREG ){
		if( p->in.op != UNARY MUL ) cerror( "bad setstr" );
		order( p->in.left, INTAREG );
		return( 1 );
		}
	return( 0 );
	}

equnode( p1, p2 ) register NODE *p1, *p2;
{
	if( p1->in.op != p2->in.op )
		return( 0 );
	if( p1->in.type != p2->in.type )
		return( 0 );
	if( optype( p1->in.op ) != LTYPE )
		/*
		 * Only leaves for the moment
		 */
		return( 0 );
	if( p1->in.name ) {
		if( p2->in.name == NULL )
			return( 0 );
		if( strcmp( p1->in.name, p2->in.name ) )
			return( 0 );
	} else {
		if( p2->in.name )
			return( 0 );
	}
	if( p1->tn.lval != p2->tn.lval )
		return( 0 );
	if( p1->tn.rval != p2->tn.rval )
		return( 0 );
	return( 1 );	/* these are equal */
}

/*============================== DESCRIPTION =================================
| Name		: setasg
| Function	: Try to process assignment operator tree.
| Method	: If cannot take the address of right son (not yet processed),
|			If op of right son is UNARY MUL, process right son
|			of UNARY MUL node (call offstar()).
|			Else process right son (call order()).
|			Return 1, tree processed.
|	 	  If op of left son is UNARY MUL (indirection), process left
|		  subtree of UNARY MUL node(call offstar()).Return 1.
|		  If op of left subtree is field op and left son of field op
|		  is UNARY MUL, process left subtree of field op (offstar()).
|		  Return 1 (tree processed).
|		  If left subtree of p is field op, process left subtree,
|		  (call order()). Return 1 (tree processed.).
|		  Otherwise return 0 - Tree not processed.
| Notes		: Called only once in order(), from reader.c .
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: If Tree has been processed.
|   0		: If Tree has not been processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
setasg( p, cook ) register NODE *p; {
	register NODE *q;

	 q = p->in.right;

	if( (cook != FORARG) &&
		((dope[ q->in.op] & (SIMPFLG|ASGFLG)) == SIMPFLG) &&
		equnode( p->in.left, q->in.left ) )
	{
		/*
		 * rewrite 'op1 = op1 simp_op op2;'
		 * to      'op1 simp_op= op2;'
		 * WFW 860807
		 */
		free_node( p->in.left );
		*p = *q;
		free_node( q );
		p->in.op = ASG p->in.op;
		return( 1 );
	}

	if( !canaddr(p->in.right) ) {
		if( p->in.right->in.op == UNARY MUL )
			offstar(p->in.right->in.left, cook);
		else
			order( p->in.right, INAREG|INBREG|SOREG );
		return(1);
		}
	if( p->in.left->in.op == UNARY MUL ) {
		offstar( p->in.left->in.left, cook );
		return(1);
		}
	if( p->in.left->in.op == FLD ) {
		if ( p->in.left->in.left->in.op == UNARY MUL )
			offstar( p->in.left->in.left->in.left, cook );
		else	order( p->in.right, INAREG);
		return(1);
		}
	return(0);
	}

/*============================== DESCRIPTION =================================
| Name		: setasop
| Function	: Try to process an assignment plus/minus (ASG PLUS), tree.
| Method	: Look at right subtree, for cases where we can process subtree.
|		  If we can process right subtree (calling order(),or offstar())
|		  Return 1 if we can process right subtree.
|		  Move down left subtree of p,
|		  Look for cases where we can process this subtree, call order()
|		  or offstar(), if possible and return 1 , tree processed.
|		  If we have not been able to process the tree return 0.
| Notes		: Called only once from order(), in reader.c .
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed.
|   cook	: Preferred objective of processing tree p.
| Output:
| Return:
|   1		: If Tree has been processed.
|   0		: If Tree has not been processed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 27-MAR-85	| Steve Marsden	| Changed the conditions for calling
|					  order() on the RHS : now always
|					  done if RHS is not a REG already.
`---------------------------------------------------------------------------*/
setasop( p, cook ) register NODE *p; {
	register rt, ro;

	rt = p->in.right->in.type;
	ro = p->in.right->in.op;

	if( ro == UNARY MUL && rt != CHAR ){
		offstar( p->in.right->in.left, cook );
		return(1);
		}

/*
 * Get the RHS into a register if it is not already - stevem.
 */
	if( ro != REG ) {
		order( p->in.right, INAREG|INBREG );
		return(1);
		}

	p = p->in.left;
	if( p->in.op == FLD ) p = p->in.left;

	switch( p->in.op ){

	case REG:
	case ICON:
	case NAME:
	case OREG:
		return(0);

	case UNARY MUL:
		if( p->in.left->in.op==OREG )
			return(0);
		else
			offstar( p->in.left, cook );
		return(1);

		}
	cerror( "illegal setasop" );
	}

/*============================== DESCRIPTION =================================
| Name		: getlab
| Function	: Return the next available label number.
| Method	: Labels output by backend of the compiler start at 9999, and
|		  and work backwards.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|   Returns the next available label , and resets to next label.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   crslab  	: Local label marker ,set as 9999, then works backwards
| 		  as labels are allocated.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
int crslab = 9999;  /* Honeywell */

getlab(){
	return( crslab-- );
	}

/*============================== DESCRIPTION =================================
| Name		: deflab
| Function	: Output label l, in the correct label format.
| Method	: Self-evident. 
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   l		: Label to be output.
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
deflab( l ){
	output( AS_LABFMT, l );
	}

/*============================== DESCRIPTION =================================
| Name		: genargs
| Function	: Generate code for arguments of a call node, from left to right
| Method	: Look at op of p, while the operator is comma CM, then
|			Call genargs() recursively on left subtree (process
|			arguments from the left side first).
|			Move down right subtree, set p to be the next op on
|			the right side.
|		  When you've moved down to the last op (not comma) on the
|		  left side, if the op is not a structure valued arg (usual,
|		  ordinary case), then set up temp node as ASSIGN,
|		  assigning the argument to a location on the stack.
|		  Process the assignment node immediately(calling order()),
|		  generating the code for the argument.
|		  Update the stack pointer by the size of the argument just put
|		  on to the stack. Move back to the previous level of recursion
|		  (Up to next argument), or exit if all args processed.
|		  If a structure valued argument is found, log the size and
|		  alignment of the structure.
|		  If the left son of the structure val. arg. is ICON,
|		  set this node up as the temp node.
|		  Else if not ICON, make the struct val arg a UNARY MUL node,
|		  and call canon(), to try and make it an OREG node and 
|		  reducing the subtree by calling offstar().
|		  Set up temp node as a structure asignment STASG.
|		  assigning the argument to a location on the stack.
|		  Process the assignment node immediately(calling order()),
|		  generating the code for the argument.
|		  Update the stack pointer by the size of the argument just put
|		  on to the stack. Move back to the previous level of recursion
|		  (Up to next argument), or exit if all args processed.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top tree being processed
|   ptemp	: Pointer to temporary storage on the stack to hold arguments.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 16-JAN-86	| Steve Marsden	| Align structure arguments according
|	|		|		| to the requested alignment.
|  1.3	| 10-FEB-86	| Steve Marsden	| Align arguments correctly for
|	|		|		| languages other than C.
`---------------------------------------------------------------------------*/
void
genargs( p, ptemp ) register NODE *p, *ptemp; {
       register NODE *pasg;
       register align;
       register size;

       /*  first, do the arguments on the left */
       while( p->in.op == CM ){
             genargs( p->in.left, ptemp );
	     pasg = p->in.right;
	     free_node( p );
	     p = pasg;
             }

       if( p->in.op == STARG ){ /* structure valued argument */

             size = p->stn.stsize;
             align = p->stn.stalign;
             if( p->in.left->in.op == ICON ){
                             pasg = p->in.left;
			     free_node( p );
			     p = pasg;
                             }
             else {
                             /* make it look beautiful... */
                             p->in.op = UNARY MUL;
                             canon( p );  /* turn it into an oreg */
                             if( p->in.op != OREG ){
                                       offstar( p->in.left, 0 );
                                       canon( p );
                                       if( p->in.op != OREG ){
                                                 offstar( p->in.left, 0 );
                                                 canon( p );
                                                 if( p->in.op != OREG ) cerror( "stuck starg" );
                                                 }
                                       }
                             }

             pasg = talloc();
             pasg->in.op = STASG;
             pasg->stn.stsize = size;
             pasg->stn.stalign = align;
             pasg->in.right = p;
	     /*
	      * Make use of the requested alignment
	      * - stevem 16 Jan 1986
	      */
	     SETOFF(ptemp->tn.lval,align);
             pasg->in.left = tcopy( ptemp );

             order( pasg, FORARG );
             ptemp->tn.lval += size;
	     /*
	      * For languages other than C,
	      * the next argument must be aligned on an even boundary.
	      */
	     if ( language != L_C )
		     SETOFF(ptemp->tn.lval,2);
             return;
             }

       /* ordinary case, construct assignment node and order forargument */

       size = argsize(p);    /* remember size of argument */
       pasg = talloc();
       pasg->in.op = ASSIGN;
       pasg->in.right = p;
       pasg->in.left = tcopy(ptemp);
       pasg->in.name = NULL;
       pasg->in.rall = NOPREF;
       pasg->in.su = 0;
       pasg->in.type = pasg->in.left->in.type = 
		( p->in.type == FLOAT || p->in.type == DOUBLE ) ? DOUBLE : INT ;

       order(pasg,FORARG);

       ptemp->tn.lval += size;

       }

/*============================== DESCRIPTION =================================
| Name		: argsize
| Function	: Calculate the size of p as the size of all the args in
|		  tree p.
| Method	: Move down to the left most arg (by calling argsize() 
|		  recursively).
|		  Calculate the offset/alignment.
|		  Return the size of the args so far plus the size of the
|		  next arg. according to the type of arg (DOUBLE,FLOAT..etc).
| Notes		: Size is given in bytes.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to argument node.
| Output:
| Return:
|   Returns the total size of all args in tree p,in bytes.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
argsize( p ) register NODE *p; {
       register t;
       t = 0;
       if( p->in.op == CM ){
             t = argsize( p->in.left );
             p = p->in.right;
             }

       if( p->in.type == DOUBLE || p->in.type == FLOAT ){
             SETOFF( t, 4 );
             return( t+8 );
             }
       else if( p->in.op == STARG ){
             SETOFF( t, 4 );  /* alignment */
             return( t + ((p->stn.stsize+3)/4)*4 );  /* size */
             }
       else {
             SETOFF( t, 4 );
             return( t+4 );
             }
       }

/*------------------------------- END --------------------------------------*/
