
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) xnodes.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "externals.h"
#include "structs.h"

struct xnode *
num_node(n_type, relocator, a_type, val)
unsigned int n_type;	/* n_type of Value:
			 *   must be N_ABS to (N_BSS + N_EXT).
			 */
struct symtab *relocator;	/* Symbol to relocate Value with. May be NULL */
unsigned char a_type;		/* arithmetic type of value */
union uval val;			/* numeric value */
{
	char dummy[100]; /* Save space on stack for all arguements */

	/* make a integer expression node */
	struct xnode *x;

#	ifdef DEBUG
	TRACE (	"num_node",1,
	    "n_type=0x%x, type = %d, val.i=%d/val.f = %f, rel=%s",
	    n_type, a_type, val.i, val.f, relocator ? relocator->name : "NULL");
#	endif

	x = new_xnode();
	x->n_type = n_type;
	x->x.num.type = a_type;
	/* Only the member of the union that a_type names is copied; the rest of
	 * the value stays 0 (new_xnode cleared it). Every caller builds the union
	 * on its stack and sets one member, so a whole-union copy brought the
	 * other bytes along as stack garbage, and xpr_add wrote them into the
	 * intermediate file (valgrind; new-planc BUGS.md C21). */
	if (a_type == T_FLOAT)
		x->x.num.value.f = val.f;
	else if (a_type == T_DOUBLE)
		x->x.num.value.d = val.d;
	else
		x->x.num.value.i = val.i;
	x->rel_p = relocator;
#	ifdef DEBUG
	TRACE("num_node",2,
	    "n_type=0x%x, type = %d, val.i=%d/val.d=%f, rel=%s",
	    x->n_type, x->x.num.type, x->x.num.value.i, x->x.num.value.d,
	    x->rel_p ? x->rel_p->name : "NULL");
#	endif
	return (x);
}

struct xnode *
op_node(op)	/* perform operation if poss., else make an operator node */
char op;
{
	struct xnode *x;


#	ifdef DEBUG
	TRACE("op_node",1,"op=%d", op);
#	endif

	if (IS_BINARY(op)) {
	    if ( op1(op, prev_xnode(), last_xnode(), prev_xnode()) ) {
		x = disp_xnode();
	    } else {
		x = new_xnode();
		x->n_type = N_STAB + op;
	    }
	} else {
	    if ( !op1(op, last_xnode(), NULL, last_xnode() )) {
		x = new_xnode();
		x->n_type = N_STAB + op;
	    } else {
		x = last_xnode();
	    }
	}
	return (x);
}

struct xnode *
sym_node(sym)
struct symtab *sym;	/* points to symbol table entry */
{
	/*
	 * make a symbolic value expression node * with n_type = N_UNDF
	 */
	struct xnode *x;

#	ifdef DEBUG
	TRACE("sym_node",1,"name=%s", sym->name);
#	endif

	x = new_xnode();
	x->n_type = N_UNDF;
	x->x.sym = sym;
	x->rel_p = sym;
	return (x);
}
