static char sccsid[] = "@(#)mcommon.c	4.2	85/11/03	(c) ACE";
/*
 * This source file is part of the ACE Compiler Family.
 * Copyright reserved. This source file, or parts of it, may not
 * be reproduced or transmitted in any form, including reprinting,
 * photocopying of microfilming, or by any means, electronic,
 * mechanical or otherwise, or stored in a retrieval system,
 * or used for any purpose, without the prior written permission
 * of ACE Associated Computer Experts bv.
 * This source file is derived from UNIX System 5.0 (Copyright AT&T)
 *
 * (c) 1985 ACE Associated Computer Experts bv, Amsterdam
 *
 */
/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)mcommon.c	3.1	 88/08/24
| Function	: Service routines common to both pass1 and pass2
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|  int nerrors		: Number of errors detected.
|  unsigned int offsz	: Maximum offset for temporary storage ( in bits).
|  NODE *lastfree	: Pointer to last free node.
|  int dope[]		: Array containing operator types and other op info
|  char *opst[]		: Array of pointers to the operator string.
|  char *ticcode[]	: Array of pointers to intermadiate code strings.
|--------------------------------- HISTORY -----------------------------------
|Version:   Date	:    Author	:         Notes
|  1.1	| 14-JAN-1985	|		| Initial version.
|  1.2	| 14-JAN-1985	| Steve Marsden	| Add documentation.
|  1.3	| 14-JAN-1985	| Eric Padua	| Documentation.
|  1.4	| 24-JAN-1985	| Eric Padua	| Documentation.
|  1.5	| 24-JAN-1985	| Eric Padua	| Documentation.
|  1.6	| 25-JAN-1985	| Eric Padua	| Documentation.
|  1.7	| 25-JAN-1985	| Steve Marsden	| Integrate ACE changes.
|  1.8	| 31-JAN-1985	| Steve Marsden	| Documentation.
|  2.1	| 06-FEB-1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-MAY-1985	| Steve Marsden	| Integrate ACE changes.
|  2.4	| 18-NOV-1985	| Steve Marsden	| Integrate ACE changes.
|  2.5	| 06-JAN-1986	| Steve Marsden	| Bug fix for werror().
`---------------------------------------------------------------------------*/

# ifdef vms
# include ssdef
# include stsdef
#  ifdef PCC1
#   include "[-.c.common.include]mfile1.h"
#  endif
#  ifdef PCC2
#   include "[-.codegen.common.include]mfile2.h"
#  endif
#  ifdef INTCONV
#   include "[-.intconv.common.include]intconv.h"
#  endif
# else
#  ifdef PCC1
#   include "mfile1.h"
#  endif
#  ifdef PCC2
#   include "mfile2.h"
#  endif
#  ifdef INTCONV
#   include "intconv.h"
#  endif
# endif
# ifndef EXIT
# define EXIT exit
# endif

#ifdef vms
# define CR "\r"
#else
# define CR "\n"
#endif

#include <unistd.h>
#include <stdlib.h>

int nerrors = 0;  /* number of errors */

unsigned int offsz;

NODE *lastfree = NULL;  /* pointer to last free node; (for allocator) */
node_cnt = 0; /* number of nodes currently in use */
node_use = 0; /* number of nodes allocated */
max_recur = 0;	/* max number of routine calls per expression */

int dope[ DSIZE ];
char *opst[DSIZE];
extern struct dopest indope[];

/*============================== DESCRIPTION =================================
| Name		: caloff
| Function	: Calculate maximum permissible offset.
| Method	: Left shift 1 until the sign bit gets set, and count the
|		  no. of shifts.
|		  Set offset to be all bits set apart from the sign bit,
|		  (using the no. shifts previously).
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return: 
|   off		: The maximum offset allowed.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
unsigned caloff(){
	register int i;
	register int temp;
	unsigned int off;
	temp = 1;
	i = 0;
	do {
		temp <<= 1;
		++i;
		} while( temp > 0 );
	off = (unsigned)((1 << i)-1);
	return (off);
	}

/*============================== DESCRIPTION =================================
| Name		: uerror
| Function	: Output non-fatal error messages.
| Method	: Increment the no. errors.
|		  Output 'where' the error occured.
|		  Output error message to stderror.
|		  If the number of errors exceeds 30 output fatal error message.
| Notes		: where(), in pass1(code.c), outputs the program name ,
|		  function name and line no. (if a compiler error
| 		  occurs). Pass2 (local2.c), only outputs file name and 
|		  line no.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|  char *s	: Pointer to error message string.
|  a		: For other error information that may be used. 
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|  nerrors	: No. errors currently found (incremented).
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
	/* VARARGS1 */
void
uerror( char *s, ... ) { /* nonfatal error message */
	/* the routine where is different for pass 1 and pass 2;
	/*  it tells where the error took place */
	va_list ap;

	va_start(ap, s);

	++nerrors;
# ifdef vms
	fprintf( stderr, "\n" );
# endif
	where('u');
	vfprintf( stderr, s, ap );
	fprintf( stderr, CR );
	if( nerrors > 30 ) cerror( "too many errors");
	}

/*============================== DESCRIPTION =================================
| Name		: cerror
| Function	: Output fatal compiler error.
| Method	: Output 'where' the error took place.
|		  If using Lint output fatal message.
|		  Output error messages.
|		  If in pass1 unlink any temporary files.
|		  Exit terminating compilation.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|  char *s	: Pointer to error message.
|  a		: For other error information that may be used. 
|  b		: For other error information that may be used. 
|  c		: For other error information that may be used. 
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|  tmpname	: Name of active temporary.
|  nerrors	: Count of number of errors.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
	/* VARARGS1 */
void
cerror( char *s, ... ) { /* compiler error: die */
	va_list ap;

	va_start(ap, s);
# ifdef vms
	fprintf( stderr, "\n" );
# endif
	where('c');
	if( nerrors && nerrors <= 30 ){ /* give the compiler the benefit of the doubt */
		fprintf( stderr, "cannot recover from earlier errors: goodbye!%s", CR);
		}
	else {
		fprintf( stderr, "compiler error: " );
		vfprintf( stderr, s, ap);
		fprintf( stderr, CR );
		}
# ifdef PASS1
# ifndef LINT
	unlink(tmpname);
# endif LINT
# endif PASS1
# ifdef vms
	EXIT(SS$_ABORT|STS$M_INHIB_MSG);
# else
	EXIT(1);
# endif
	}

/*============================== DESCRIPTION =================================
| Name		: werror
| Function	: Output warning message.
| Method	: If warning flag (Wflag) is set then return (supress warnings).
|		  Output 'where' the warning situation occured.
|		  Output warning messages.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|  char *s	: Pointer to warning message.
|  a		: For other error information that may be used. 
|  b		: For other error information that may be used. 
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|  Wflag	: Warning supression flag.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
|  1.2	| 06-JAN-86	| Steve Marsden	| Check Wflag before annoying the
|	|		|		| customer.
`---------------------------------------------------------------------------*/
	/* VARARGS1 */
void
werror( char *s, ... ) {  /* warning */
	va_list ap;

# ifdef PCC2
	extern int Wflag;
	if ( Wflag )
		return;
# endif
	va_start(ap, s);
# ifdef vms
	fprintf( stderr, "\n" );
# endif
	where('w');
	fprintf( stderr, "warning: " );
	vfprintf( stderr, s, ap );
	fprintf( stderr, CR );
}

/*============================== DESCRIPTION =================================
| Name		: tinit
| Function	: Initialize expression tree search.
| Method	: Does nothing at all !!! (dummy function).
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
tinit(){ /* initialize expression tree search */
	}

/*============================== DESCRIPTION =================================
| Name		: talloc
| Function	: Set up and initialise more/new tree space.
| Method	: Find out where the last free node is.
|		  If it is NULL (new tree or all nodes in last tree used) then
|		     Allocate space for a default (50) no. nodes(TREE_INCR).
|		     Check that there is space.
|		     Set up initial tree structure (left son of node points to
|		     next node, last node points to NULL).
|		     Set up node count,max. no. recursions (8*no. nodes).
|		  Increment the node usage counter.
|		  Reset the last free node to be left son of last free node,
|		  (node to be used).
|		  Initialise new node , and return pointer to new node.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|   q		: Pointer to new node.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   lastfree	: Pointer to last free node on tree.
|   node_cnt	: No. of nodes currently in tree.
|   node_use	: No. nodes currently in use in tree.
|   max_recur	: Max. no. of allowable recursions (8 * no. nodes in tree).
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
NODE *
talloc(){
	register NODE *p, *q;
	register int i;
# ifdef vms
	register char *z;	/* for cleaning purposes */
# else
	static NODE zero;	/* for cleaning purposes */
# endif

	q = lastfree;
	if( q == NULL ) {
		q = (NODE *)calloc( TREE_INCR, sizeof( NODE ) );
		if( q == NULL )
			cerror("Run out of treespace");
		for( i = 0, p = q; i < TREE_INCR-1; i ++ ) {
			p->in.left = p+1;
			p++;
		}
		p->in.left = NULL;
		node_cnt += TREE_INCR;
		max_recur = 8 * node_cnt;
		if( aadebug ) printf("node_cnt : %d\n", node_cnt );
		}
	node_use++;
	lastfree = q->in.left;
	if( aadebug > 2 ) printf("talloc: %p\n", q );
# ifdef vms
	for( i = sizeof( union ndu ), z = (char *)q; i; i--)
		*z++ = '\0';
# else
	*q = zero;
# endif
	return( q );
	}

/*============================== DESCRIPTION =================================
| Name		: tcheck
| Function	: Check that all nodes have been freed. 
| Method	: If there are no errors and there are still nodes marked as
|		  in use ,
|		  output fatal error message and exit.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   nerrors	: No. of errors.
|   node_use	: No. of nodes currently in use.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
tcheck(){ /* ensure that all nodes have been freed */

	if( !nerrors )
		if( node_use != 0 ) cerror( "wasted space: %d", node_use );
	if( aadebug > 2 ) printf("tcheck\n");
	tinit();
	}

/*============================== DESCRIPTION =================================
| Name		: tfree
| Function	: Free all of tree p.
| Method	: If node at p is not free, then traverse the tree p,
|		  freeing each node as it is encountered.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top of the tree being freed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
tfree( p )  NODE *p; {
	/* free the tree p */

	if( p->in.op != FREE ) walkf( p, free_node );
	}

/*============================== DESCRIPTION =================================
| Name		: free_node
| Function	: Free a single node pointed to by p.
| Method	: Check that tree is not empty, or that tree is not already free
|		  Set the operator at p to be FREE.
|		  Reset last free node info.
|		  Decrement node usage counter.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to node to be freed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   lastfree 	: Pointer to last free node in tree.
|   node_use	: Node usage counter (decremented as a node is freed).
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
free_node(p) register NODE *p; {
	if( p == 0 ) cerror( "freeing blank tree!");
	if( p->in.op == FREE ) return;
	if( aadebug > 2 ) printf("free_node: %p\n", p );
	p->in.op = FREE;
	p->in.left = lastfree;
	lastfree = p;
	node_use--;
	}

/*============================== DESCRIPTION =================================
| Name		: fwalk
| Function	: Perform a pre-order traversal on tree t,
|		  calling function f at each node , with info about 
|		  the level down the tree traversed.
| Method	: Initialise tree level information.
|		  Call the function f, with tree level info as parameters.
|		  If t is empty (NIL, a leaf node), then return (back 1 level
|		  of recursion).
|		  Look at the operator type.
|		  If it is Binary(2 sons),
|			Call fwalk() recursively retaining tree level info.
|			Set t to the right son of t (ready to process right son)
|			Update tree level info.
|			Goto initialisation step.
|		  If it is Unary type(1 son only, the left),
|			Set t to be the left son,
|			Update tree level info,
|			goto initialisation step.
| Notes		: fwalk() gives info about tree level. 
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   t		: tree to traverse.
|   f		: Pointer to address of function to be executed at each node.
|   down	: The level down the tree being processed we are.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
fwalk( NODE *t, void (*f)(NODE *, int, int *, int *), int down ) {

	int down1, down2;

	more:
	down1 = down2 = 0;

	(*f)( t, down, &down1, &down2 );
	if( t == NIL ) return;

	switch( optype( t->in.op ) ){

	case BITYPE:
		fwalk( t->in.left, f, down1 );
		t = t->in.right;
		down = down2;
		goto more;

	case UTYPE:
		t = t->in.left;
		down = down1;
		goto more;

		}
	}

/*============================== DESCRIPTION =================================
| Name		: walkf
| Function	: Perform a post-order traversal of tree t, executing 
|		  function f (in a post-order manner),at each node.
| Method	: If t is empty (NIL, a leaf node) then return (back to the 
|		  previous level of recursion).
|		  Look at the operator type at t.
|		  If operator type is not LTYPE (leaf) then,
|			Recursively call walkf() on left subtree of t.
|		  If operator type is binary (2 sons) then,
|			Recursively call walkf() on right subtree of t.
|		  Execute function f on node pointed to by t.
| Notes		: Gives no info about how far down the tree you are.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   t		: Pointer to tree to be traversed.
|   f		: Pointer to the address of the function to executed at each
|		  node.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
walkf( NODE *t, void (*f)(NODE *) ) {
	register int opty;

	if( t == NIL ) return;
	opty = optype(t->in.op);

	if( opty != LTYPE ) walkf( t->in.left, f );
	if( opty == BITYPE ) walkf( t->in.right, f );
	(*f)( t );
	}

/*============================== DESCRIPTION =================================
| Name		: mkdope
| Function	: Setup dope[], and opst[].
|		  dope[] Is an array of node types and other operator info.
|		  opst[] Is an array of pointers to strings representing
|		    	 these node types.
| Method	: Extract the appropriate field from indope[] (an array of 
|		  structures holding all the op information), and setup
|		  the arrays dope[] and opst[].
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   dope[]	: Array containing node types and other op info.
|   opst[]	: Array of pointers to strings representing node types.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
mkdope(){
	register struct dopest *q;

	for( q = indope; q->dopeop >= 0; ++q ){
		dope[q->dopeop] = q->dopeval;
		opst[q->dopeop] = q->opstring;
		}
	}

/*============================== DESCRIPTION =================================
| Name		: tprint
| Function	: Output a full description of the type of t.
| Method	: Setup array tnames[], containing the full type names .
|		  Get the type information from t (carrying out appropriate
|		  masking operations).
|		  Output appropriate types.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 14-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
tprint( f, t )  FILE *f; TWORD t;
{ /* output a nice description of the type of t */

	static char * tnames[] = {
		"undef",
		"farg",
		"char",
		"short",
		"int",
		"long",
		"float",
		"double",
		"strty",
		"unionty",
		"enumty",
		"moety",
		"uchar",
		"ushort",
		"unsigned",
		"ulong",
		"?", "?"
		};

	for(;; t = DECREF(t) ){

		if( ISPTR(t) ) fprintf( f, "PTR " );
		else if( ISFTN(t) ) fprintf( f, "FTN " );
		else if( ISARY(t) ) fprintf( f, "ARY " );
		else {
			fprintf( f, "%s", tnames[t] );
			return;
			}
		}
	}
/* intermediate code interface */

char * ticcode[] = { /* keep in sequence with iccode.h definitions */
	"ICUNDEF",
	"ICALIGN",	/* 1 alignement */
	"ICTEXT",	/* 2 text segment */
	"ICDATA",	/* 3 data segment */
	"ICBSS",	/* 4 bss segment */
	"ICLONG",	/* 5 long storage definition */
	"ICWORD",	/* 6 word storage definition */
	"ICBYTE",	/* 7 byte storage definition */
	"ICBYTES",	/* 8 byte string definition */
	"ICDLABN",	/* 9 numeric label definition */
	"ICDLABS",	/* 10 symbolic label definition */
	"ICJLABN",	/* 11 jump to numeric label */
	"ICJLABS",	/* 12 jump to symbolic label */
	"ICFBEG",	/* 13 function prologue code */
	"ICFEND",	/* 14 function exit code */
	"obsolete",	/* 15 obsolete */
	"ICSKIP",	/* 16 reserve space */
	"ICCOMM",	/* 17 define common variable */
	"ICINIT",	/* 18 first segment definition */
	"ICSWTCH",	/* 19 define switch code */
	"ICSWDEF",	/* 20 default switch label */
	"ICSWENT",	/* 21 switch table entry */
	"ICSWEND",	/* 22 end of a switch */
	"ICCOM",	/* 23 comment string */
	"ICGLOBL",	/* 24 global definition */
	"ICJFEND",	/* 25 jump to function end */
	"ICNEQU",	/* 26 numeric equate */
	"ICSEQU",	/* 27 symbolic equate */
	"ICVERS",	/* 28 version */
	"ICADDR",	/* 29 address constant */
	"ICSTRING",	/* 30 string constant */
	"ICSTATREG",	/* 31 static_register code */
	"obsolete",	/* 32 obsolete */
	"ICLANGUAGE",	/* 33 language identification */
	"ICI_NOP",	/* 34 produce a no-op instruction */
	"ICI_JSR",	/* 35 produce a jump-to-subroutine instr. */
	"ICI_RTS",	/* 36 produce a return-from-subroutine instr */
	"ICFILE",	/* 37 COFF only */
	"ICLN",		/* 38 COFF only */
	"ICDEF",	/* 39 COFF only */
	"ICENDEF",	/* 40 COFF only */
	"ICVALN",	/* 41 COFF only */
	"ICTYPE",	/* 42 COFF only */
	"ICSCL",	/* 43 COFF only */
	"ICTAG",	/* 44 COFF only */
	"ICLINE",	/* 45 COFF only */
	"ICSIZE",	/* 46 COFF only */
	"ICDIM",	/* 47 COFF only */
	"ICVALS",	/* 48 COFF only */
	"ICHEX",	/* 49 COFF only */
	"ICFLOAT",	/* 50 float storage definition */
	"ICDOUBLE",	/* 51 double storage definition */
	"ICCOBOL",	/* 52 PDS only */
	"ICINCOMM",	/* 53 PDS only */
	"ICIMPORT",	/* 54 import definition */
	"ICEXPORT",	/* 55 export definition */
	"ICSTABS",	/* 56 DBX only */
	"ICSTABD",	/* 57 DBX only */
	"ICSTABN",	/* 58 DBX only */
	"ICLCOMM",	/* 59 ND500 only */
	"ICRODATA",	/* 60 */
	"ICIDENT",	/* 61 PDS only */
	};

/*------------------------------- END --------------------------------------*/
