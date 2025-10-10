
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) filleddata.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "externals.h"
#include "structs.h"

/* ------------------------------- .align --------------------------------- */

align(align_x,fill_x)
struct xnode *align_x;
struct xnode *fill_x;
{
  int al;
  int incr;
  int mask;
  int i;

# ifdef DEBUG
  TRACE("align",1,"align() current dot = %d", SEG_SIZE(C_SEG));
# endif

	if (!P1_ABS(align_x)) {
	    yyerror ("\".align\" align_expr must be defined and absolute");
	    return;
	}

	al = align_x->x.num.value.i;
#	ifdef DEBUG
	TRACE("align",2,"align(%d,?)", al);
#	endif
	if (al >= 32) {
	    yyerror ("\".align\" align_expr too large");
	    return;
	}

	if (al >= 1) {
	    mask = (1 << al) - 1;
	    incr = (-SEG_SIZE(C_SEG) & mask);
    	} else {
	    incr = 0;
	}

	if (fill_x) {
	    for (i = 0; i < incr; i++) {
		put_expr(if_nr,fill_x,T_S_INT,1,NOT_PCREL);
	    }
	} else {
	    for (i = 0; i < incr; i++) {
		/* put a zero byte */
		lit_add(if_nr,1,"");
	    }
	    INC_SEG(C_SEG,incr);
	}
}

/* -------------------------------- .org ---------------------------------- */

org(org_x, fill_x)
struct xnode *org_x;
struct xnode *fill_x;
{
	register int nr_bytes;

	if (!P1_ABS(org_x)) {
		yyerror("org_expr must be defined and absolute");
		return;
	} else {
		nr_bytes = org_x->x.num.value.i - SEG_SIZE(C_SEG);
#		ifdef DEBUG
		TRACE("org",1,"advance location counter by %d bytes",nr_bytes);
#		endif
		clr_to_xnode(org_x);
		if (nr_bytes < 0) {
			yyerror ("org_expr too small");
			return;
		}
		if (fill_x) {
			while (nr_bytes--) {
				put_expr(if_nr,fill_x,T_S_INT,1,NOT_PCREL);
			}
		} else {
			INC_SEG(C_SEG,nr_bytes);
			while (nr_bytes--) {
				lit_add(if_nr, 1, "");
			}
		}
	}
}
	
/* ------------------------------- .space --------------------------------- */

space (space_p, fill_p)
struct xnode *space_p;
struct xnode *fill_p;
{
	int space;
	int i;

	if (P1_ABS(space_p)) {
		space = space_p->x.num.value.i;
		clr_to_xnode(space_p);
		if (C_SEG == B_SEG) {
		    INC_SEG(B_SEG,space);
		    return;
		}
		if (fill_p) {
		    for (i = 0; i < space; i++) {
			put_expr(if_nr,fill_p,T_S_INT,1,NOT_PCREL);
		    }
		} else {
		    for (i = 0; i < space; i++) {
			lit_add(if_nr, 1, "");
		    }
		    INC_SEG(C_SEG,space);
		}
	} else {
		yyerror ("Unknown \".space\" expression");
	}
}

fill (rep, size, fill)
struct xnode *rep;
struct xnode *size;
struct xnode *fill;
{
	int len;
	int r;

	if (P1_ABS(rep)) {
		r = rep->x.num.value.i;
		if (P1_ABS(size)) {
			len = size->x.num.value.i;
			clr_to_xnode(size);
			while (r--) {
				put_expr(if_nr,fill,T_S_INT,len,NOT_PCREL);
			}
		} else {
			yyerror ("Unknown \".fill\" size expression");
		}
	} else {
		yyerror("Unknown \".fill\" rep expression");
	}
}
