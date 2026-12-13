
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) expr2.c 3.1 87/12/15\n";
#endif	/* lint */

/* ------------------ Expression Evaluation during Pass 2 ------------------ */
#include "literals.h"
#include "structs.h"

static unsigned char add_result [10] [10] =
{
/*     |                              RIGHT                                  |
-------+-------:------:------:------:------:------:------:------:-----:------|
 LEFT  | n_undf N_UNDF n_abs  N_ABS  n_text N_TEXT n_data N_DATA n_bss N_BSS |
-------+-------+------+------+------+------+------+------+------+-----+------|
n_undf */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_UNDF */  0   ,  0   ,N_EXT ,N_EXT ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_abs  */  0   ,N_EXT ,N_ABS ,N_ABS ,N_TEXT,N_TEXT,N_DATA,N_DATA,N_BSS,N_BSS,/*
N_ABS  */  0   ,N_EXT ,N_ABS ,N_ABS ,N_TEXT,N_TEXT,N_DATA,N_DATA,N_BSS,N_BSS,/*
n_text */  0   ,  0   ,N_TEXT,N_TEXT,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_TEXT */  0   ,  0   ,N_TEXT,N_TEXT,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_data */  0   ,  0   ,N_DATA,N_DATA,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_DATA */  0   ,  0   ,N_DATA,N_DATA,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_bss  */  0   ,  0   ,N_BSS ,N_BSS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_BSS  */  0   ,  0   ,N_BSS ,N_BSS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0   /*
-------'---------------------------------------------------------------------*/
};

static unsigned char sub_result [10] [10] =
{
/*     |                              RIGHT                                  |
-------+-------:------:------:------:------:------:------:------:-----:------|
 LEFT  | n_undf N_UNDF n_abs  N_ABS  n_text N_TEXT n_data N_DATA n_bss N_BSS |
-------+-------+------+------+------+------+------+------+------+-----+------|
n_undf */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_UNDF */  0   ,  0   ,N_EXT ,N_EXT ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_abs  */  0   ,N_EXT ,N_ABS ,N_ABS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_ABS  */  0   ,N_EXT ,N_ABS ,N_ABS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_text */  0   ,  0   ,N_TEXT,N_TEXT,N_ABS ,N_ABS ,  0   ,  0   ,  0  ,  0,  /*
N_TEXT */  0   ,  0   ,N_TEXT,N_TEXT,N_ABS ,N_ABS ,  0   ,  0   ,  0  ,  0,  /*
n_data */  0   ,  0   ,N_DATA,N_DATA,  0   ,  0   ,N_ABS ,N_ABS ,  0  ,  0,  /*
N_DATA */  0   ,  0   ,N_DATA,N_DATA,  0   ,  0   ,N_ABS ,N_ABS ,  0  ,  0,  /*
n_bss  */  0   ,  0   ,N_BSS ,N_BSS ,  0   ,  0   ,  0   ,  0   ,N_ABS,N_ABS,/*
N_BSS  */  0   ,  0   ,N_BSS ,N_BSS ,  0   ,  0   ,  0   ,  0   ,N_ABS,N_ABS /*
-------'---------------------------------------------------------------------*/
};

static unsigned char other_result [10] [10] =
{
/*     |                              RIGHT                                  |
-------+-------:------:------:------:------:------:------:------:-----:------|
 LEFT  | n_undf N_UNDF n_abs  N_ABS  n_text N_TEXT n_data N_DATA n_bss N_BSS |
-------+-------+------+------+------+------+------+------+------+-----+------|
n_undf */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_UNDF */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_abs  */  0   ,  0   ,N_ABS ,N_ABS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_ABS  */  0   ,  0   ,N_ABS ,N_ABS ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_text */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_TEXT */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_data */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_DATA */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
n_bss  */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0,  /*
N_BSS  */  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0   ,  0  ,  0   /*
-------'---------------------------------------------------------------------*/
};

/*============================== DESCRIPTION =================================
| Function: int op2 (operator, l_p, r_p, res_p)
|    Performs operation on Values at l_p and r_p, putting the result Value
|     at res_p. Used during Pass 2 to fully resolve expressions.
|    Returns status.
| Notes:
|    Does not write Value at res_p if n_types are inappropriate.
|    r_p is not used with unary operations.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   unsigned char operator : operation to attempt (OP_ADD, OP_MUL, etc.)
|       if   n_type > N_BSS + N_EXT,  operation fails (left node is operator)
|       else n_type <= N_BSS + N_EXT, the node is a numeric.
|   struct xnode *r_p      :
|     if IS_BINARY(operator), MUST point to Right Value xnode:
|       if   n_type > N_BSS + N_EXT,  operation fails (right node is operator)
|       else n_type <= N_BSS + N_EXT, the node is a numeric.
|     otherwise it MUST be NULL.
|   struct xnode *res_p    : points to result Value, must point to an xnode.
| Output:
|   struct xnode res       : Value at res_p. n_type, value and rel_p are set if
|                            operation was successfully performed, otherwise
|                            the xnode at res_p is left unaltered.
| Return:
|   int                    : status OK     operation was performed successfully,
|                                NOT_OK operation failed - error.
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   <type name 1>    : <description, assumptions and usage>
|   <type name 2>    : <description, assumptions and usage>
| Modified:
|   <type name 1>    : <description, assumptions and usage>
|   <type name 2>    : <description, assumptions and usage>
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-10-24  | Ian H James      | Created
|   1.1    | 1985-06-21  | Ian H James      | Improve for Lint
`----------'-------------'------------------'-------------------------------*/

int
op2 (operator, l_p, r_p, res_p)
unsigned char operator;
struct xnode *l_p;
struct xnode *r_p;
struct xnode *res_p;
{
    unsigned char res_n_type;	/* Result n_type */
    unsigned int ln, rn;	/* Left and Right n_types */
    struct typval *lv, *rv;	/* Left and Right values */
    struct symtab *lr, *rr;	/* Symbols that relocate Left and Right */
    int status;			/* Return status */

    /*
     * Get the n_type, value and relocating symbol of the Left node.
     */
    
    if ((ln = l_p->n_type) > N_BSS + N_EXT) {
	return(NOT_OK);
    }
    lv = &(l_p->x.num);
    lr = l_p->rel_p;
#   ifdef DEBUG
    TRACE("op2",1,"LEFT: n_type %d, type = %d, val = 0x%x, rl=%s",
	  ln, lv->type, lv->value.i, lr->name);
#   endif

    /*
     * Get the value, n_type and relocating symbol of the Right node (if any).
     */
    if (r_p) {		/* MUST be a Binary operation */
	if ((rn = r_p->n_type) > N_BSS + N_EXT) {
	    return(NOT_OK);
	}
	rv = &(r_p->x.num);
	rr = r_p->rel_p;
#	ifdef DEBUG
	TRACE("op2",2,"RIGHT: n_type %d, type = %d, val = 0x%x, rl=%s",
	      rn, rv->type, rv->value.i, rr->name);
#	endif
    } else {		/* MUST be Unary operation */
	rn = N_ABS;	/* To derive res_n_type from other_result[] correctly */
	rv = NULL;	/* No value for null-node. */
	rr = NULL;	/* No relocating symbol for null-node */
#	ifdef DEBUG
	TRACE("op2",2,"RIGHT: n_type %d, NULL NODE", rn);
#	endif
    }

    if (operator == OP_ADD) {
	if (res_n_type = add_result [ln] [rn]) {
	    /* Valid combination of Types */
#	    ifdef DEBUG
	    TRACE("op2",3,"OP_ADD(%d,%d) -> type %d\n", ln, rn, res_n_type);
#	    endif
	    status = arith_op(operator, lv, rv, &res_p->x.num);
	} else {
	    /* Invalid combination of Types */
#	    ifdef DEBUG
	    TRACE("op2",4,"ADD did not work");
#	    endif
	    return (NOT_OK);
	}
    } else 
    if (operator == OP_SUB) {
	if (res_n_type = sub_result [ln] [rn]) {
	    /* Valid combination of Types */
#	    ifdef DEBUG
	    TRACE("op2",5,"OP_SUB(%d,%d) -> type %d\n", ln, rn, res_n_type);
#	    endif
	    status = arith_op(operator, lv, rv, &res_p->x.num);
	} else {
	    /* Invalid combination of Types */
#	    ifdef DEBUG
	    TRACE("op2",6,"SUB did not work");
#	    endif
	    return (NOT_OK);
	}
    } else	/* Some other Operator */
    if (res_n_type = other_result [ln] [rn]) {
	/* Valid combination of Types */
#	ifdef DEBUG
	TRACE("op2",7,"%d(%d,%d) -> type %d\n",operator, ln, rn, res_n_type);
#	endif
	status = arith_op(operator, lv, rv, &res_p->x.num);
    } else {
	/* Invalid combination of Types */
#	ifdef DEBUG
	TRACE("op2",8,"op %d did not work", operator);
#	endif
	return (NOT_OK);
    }

    if (status == OK) {
	res_p->n_type = res_n_type;
	if (lr) {
		if (rr)
			res_p->rel_p = NULL;
		else
			res_p->rel_p = lr;
	} else if (rr) {
		res_p->rel_p = rr;
	} else
		res_p->rel_p = NULL;
    }
    return (status);
}
