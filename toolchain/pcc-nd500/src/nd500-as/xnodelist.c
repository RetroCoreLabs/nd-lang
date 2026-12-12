
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) xnodelist.c 3.1 87/12/15\n";
#endif	/* lint */

/*----------------------------------------------------------------------------:
|                         Expression Heap Management                          |
|                         ~~~~~~~~~~~~~~~~~~~~~~~~~~                          |
|------------------------------- DESCRIPTION ---------------------------------|
| new_xnode()     - returns pointer to new node at the end of the list.       |
| disp_xnode()    - removes node at end of list, returns ptr to new last one. |
| last_xnode()    - returns the last node in the list.                        |
| prev_xnode()    - returns pointer to the penultimate node.                  |
| clear_xnodes()  - removes all nodes from the list.                          |
| clr_to_xnode(x) - removes all nodes up to and including x.                  |
| next_xnode(x)   - returns pointer to the node following the one at x.       |
|                     if x == NULL, pointer to first node is returned.        |
`----------------------------------------------------------------------------*/

#include "literals.h"
#include "externals.h"
#include "structs.h"
#include <string.h>	/* memset in new_xnode */

/*
 *  Instead of allocating and freeing xnodes repetitively, xnodes are only
 *  ever allocated once. When they have been finished with, they are simply
 *  put out of use ( "retired" ), and may be re-used as required.
 *
 *  Initially:
 *    _______                      _______
 *   | use_p |--0              0--| end_p |
 *   `-------'                    `-------'
 *    _______
 *   | ret_p |--0
 *   `-------'
 *
 *  x_p = new_xnode();
 *    _______           ______           _____
 *   | use_p |-------->| body |<==:-----| x_p |
 *   `-------'         |______|   |     `-----'
 *    _______       0--| prev |   |      _______
 *   | ret_p |--0      |------|   `-----| end_p |
 *   `-------'         | next |--0      `-------'
 *                     `------'
 *
 *  x_p = new_xnode();
 *    _______           ______                          ______        _____
 *   | use_p |-------->| body |<-.     .-------------->| body |<==:--| x_p |
 *   `-------'         |______|  |     |               |______|   |  `-----'
 *    _______       0--| prev |  `-----+---------------| prev |   |   _______
 *   | ret_p |--0      |------|        |               |------|   `--| end_p |
 *   `-------'         | next |--------'               | next |--0   `-------'
 *                     `------'                        `------'   
 *
 *  x_p = prev_xnode();
 *                                    _____
 *                                .--| x_p |
 *    _______           ______    |  `-----'            ______        _______
 *   | use_p |-------->| body |<==|    .-------------->| body |<-----| end_p |
 *   `-------'         |______|   |    |               |______|      `-------'
 *    _______       0--| prev |   `----+---------------| prev |
 *   | ret_p |--0      |------|        |               |------|
 *   `-------'         | next |--------'               | next |--0
 *                     `------'                        `------'
 *
 *  disp_xnode();
 *
 *    _______           ______        _______           ______
 *   | use_p |-------->| body |<-----| end_p |  .----->| body |
 *   `-------'         |______|      `-------'  |      |______|
 *                  0--| prev |                 |   ?--| prev |
 *                     |------|                 |      |------|
 *                     | next |                 |      | next |--0
 *                     `------'                 |      `------'
 *    _______                                   |
 *   | ret_p |----------------------------------'
 *   `-------'
 *
 *  disp_xnode();
 *    _______                                                    _______
 *   | use_p |--0                                            0--| end_p |
 *   `-------'                                                  `-------'
 *    _______           ______                ______
 *   | ret_p |-------->| body |       .----->| body |
 *   `-------'         |______|       |      |______|
 *                  ?--| prev |       |   ?--| prev |
 *                     |------|       |      |------|
 *                     | next |-------'      | next |--0
 *                     `------'              `------'   
 */

struct expr_node {
	struct xnode x_body;	/* This is an operand, operator or terminator */
	struct expr_node *prev;	/* Previous element, for pass 1 evaluation */
	struct expr_node *next;	/* Next element, RPN ordering, ends with NULL */
};

static struct expr_node *use_p = NULL;
static struct expr_node *ret_p = NULL;
static struct expr_node *end_p = NULL;

struct xnode *
new_xnode()
{	/* ---- insert a new expression at the end of the list ---- */
	struct expr_node *new_p;
	struct expr_node **new_pp;

#	ifdef DEBUG
	TRACE("new_xnode",1,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	if (ret_p) {
		/* --- re-use a node by removing from retired list --- */
		new_p = ret_p;
		ret_p = new_p->next;
#		ifdef DEBUG
		TRACE("new_xnode",2,"Re-use node at 0x%x", new_p);
#		endif
	} else {
		/* --- no nodes to re-use, so allocate a new one --- */
		new_p = (struct expr_node *)malloc(sizeof(struct expr_node));
		if (!new_p)
			return (NULL);
#		ifdef DEBUG
		TRACE("new_xnode",3,"Allocate new xnode at 0x%x", new_p);
#		endif
	}

	/* --- every node starts empty: op_node sets only n_type, and xpr_add
	 * reads rel_p and x of every node. A fresh node from malloc held
	 * garbage there and a re-used one the fields of the node it was
	 * before - a stale rel_p made xpr_add copy a name through a pointer
	 * that was no longer good (the random crashes and wrong "unknown
	 * instruction" of new-planc BUGS.md C21). --- */
	memset(&new_p->x_body, 0, sizeof(new_p->x_body));

	if (end_p) {
		new_pp = &end_p->next;	/* must add new node after x */
#		ifdef DEBUG
		TRACE("new_xnode",4, "insert node after 0x%x\n", end_p);
#		endif
	} else {
		new_pp = &use_p;	/* must add new node at head of list */
#		ifdef DEBUG
		TRACE("new_xnode",5, "insert node at head of list\n");
#		endif
	}

	new_p->prev = end_p;
	new_p->next = NULL;
	*new_pp = new_p;
	end_p = new_p;
#	ifdef DEBUG
	TRACE("new_xnode",6,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	return((struct xnode *)new_p);
}

struct xnode *
disp_xnode()
{	/* --- remove the node at end_p (if NULL then remove nothing) --- */

#	ifdef DEBUG
	TRACE("disp_xnode",1, "use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	if (end_p) {
		end_p->next = ret_p;
		ret_p = end_p;
		if (end_p = end_p->prev)
			end_p->next = NULL;
		else
			use_p = NULL;
	}
#	ifdef DEBUG
	TRACE("disp_xnode",2, "use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	return ((struct xnode *)end_p);
}

struct xnode *
next_xnode(x)
struct expr_node *x;
{	/* ---- returns the node following x ---- */
#	ifdef DEBUG
	TRACE("next_xnode",1,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	if (x) {
#		ifdef DEBUG
		TRACE("next_xnode",2,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
			use_p, end_p, ret_p);
#		endif
		return ((struct xnode *)x->next);
	} else {
#		ifdef DEBUG
		TRACE("next_xnode",3,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
			use_p, end_p, ret_p);
#		endif
		return ((struct xnode *)use_p);
	}
}

struct xnode *
last_xnode()
{	/* ---- returns the last node in the list ---- */
#	ifdef DEBUG
	TRACE("last_xnode",1,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	return ((struct xnode *)end_p);
}

struct xnode *
prev_xnode()
{	/* ---- returns the penultimate node of the list ---- */

#	ifdef DEBUG
	TRACE("prev_xnode",1,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	if (end_p) {
#		ifdef DEBUG
		TRACE("prev_xnode",2,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
			use_p, end_p, ret_p);
#		endif
		return ((struct xnode *)end_p->prev);
	} else {
#		ifdef DEBUG
		TRACE("prev_xnode",3,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
			use_p, end_p, ret_p);
#		endif
		return (NULL);
	}
}

clear_xnodes()
{
#	ifdef DEBUG
	TRACE("clear_xnodes",1,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
	if (end_p) {
		end_p->next = ret_p;
		ret_p = use_p;
		end_p = use_p = NULL;
	}
#	ifdef DEBUG
	TRACE("clear_xnodes",2,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
}

clr_to_xnode(x)
struct expr_node *x;
{
	struct expr_node *t;
#	ifdef DEBUG
	TRACE("clr_to_xnode",1,
	      "(0x%x) use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
	      x, use_p, end_p, ret_p);
#	endif
	if (x) {
		if (end_p == x)
			end_p = NULL;
		t = use_p;
		use_p = x->next;
		x->next = ret_p;
		ret_p = t;
	}
#	ifdef DEBUG
	TRACE("clr_to_xnode",2,"use_p = 0x%x, end_p = 0x%x, ret_p = 0x%x",
		use_p, end_p, ret_p);
#	endif
}
