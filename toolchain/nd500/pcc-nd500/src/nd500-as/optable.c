/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) optable.c 3.1 87/12/15\n";
#endif	/* lint */


#include <stdlib.h>
#include "literals.h"
#include "structs.h"
#include "externals.h"

static struct pdop__parsed_operand **ops_retired_p = &ops_list;
struct pdop__parsed_operand *ops_list = NULL;
/*
 * Must ONLY be Set by known_operand(), and
 * must ONLY be Used by desc_pi_reg().
 */
static struct pdop__parsed_operand *curr_op = NULL;

static int op_count = 0; 	/* number of operands encountered */
static int op_rep_count;	/* number of repeating operands still to come */
/* Operand-emission tracing, left over from the O_SS / lit_add investigation.
 * It fired for every operand of every instruction, so a single assembly buried
 * the real output in thousands of lines. Kept because that code is fiddly, but
 * silent unless ND500AS_DEBUG is set in the environment. */
static int as_opdbg(void)
{
	static int on = -1;
	if (on < 0) {
		char *e = getenv("ND500AS_DEBUG");
		on = (e && e[0] && e[0] != '0') ? 1 : 0;
	}
	return on;
}

static unsigned int prefixes = 0;	/* [O_ALT] + [O_DESC + rn] */

zops()
{
	op_count = 0;
}

char *
dpls_str(n)
int n;
{
	switch (n) {
	case O_SS:
		return (":s");
	case O_BS:
		return (":b");
	case O_HS:
		return (":h");
	case O_WS:
		return (":w");
	case O_DS:
		return (":d");
	default:
		return ("??");
	}
}

/*
 * Called by parser as soon as it accepts an ALT or DESC token, so that
 * the type of operand specifier can be checked by decide_operand().
 * ( Some instructions implicitly disallow ALT or DESC forms )
 */
prefix_to_operand(pre)
unsigned int pre;	/* O_ALT, O_DES + rn, O_ALT + O_DES + rn or 0 */
{
	prefixes = pre;
#	ifdef DEBUG
	TRACE("prefix_to_operand",1,"(0x%x) prefixes = 0x%x", pre, prefixes);
#	endif
}

/*
 * For the DESC case, the parser must call this once more after it has
 * identified the descriptor post-indexing register, so that ops_out
 * will know how to form the correct DESC prefix.
 */
desc_pi_reg(rn)
int rn;
{
	curr_op->prefix += rn;
}

/*============================== DESCRIPTION =================================
| Function: known_operand(op_type, xp, rn, dpls);
|   1st stage in forming an operand specifier record once operand type is known.
| Notes:
|   When the parser has recognised an expression as an operand specifier, but
|   not knowing whether the expression represents an Absolute or a Direct one,
|   it may call this routine with op_type == O_ABS | O_DIR, the dilemma being
|   resolved here.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   unsigned int op_type : Must have ONLY 1 bit set (O_LOC to O_DIR) OR
|                          both O_ABS and O_DIR (if not known which).
|   xp                   : points to RPN expression list (may be NULL)
|   int rn               : Register Number -
|                            0   : none specified
|                            1-4 : Address Mode uses specified register
|   int dpls             : Data Part Length Specifier (DPLS) -
|                            0         : No DPLS Explicitly selected.
|                            O_SS-O_DS : (Only 1 set bit) Explicit DPLS.
| Output:
|   <type name 1>   : <description, assumptions and usage>
|   <type name 2>   : <description, assumptions and usage>
| Return:
|   none.
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   prefixes     : prefixes to operand specifier (alt or desc) if any.
| Modified:
|   int op_count : incremented by each new operand.
|   prefixes     : cleared after being accessed.
|   operand record list : a new record is added to end if successful.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-11-05  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/

known_operand(op_type, xp, rn, dpls)
unsigned int op_type;
struct xnode *xp;
int rn;
int dpls;
{
    static struct pdop__parsed_operand *op;
    static unsigned int op_mask;	/* mask for current operand */

    /*
     * Get the mask for the operand, make an operand record available,
     * and increment the count of operands for this instruction.
     */

    /* Return if we have an unknown instruction (a NULL pointer). Let 
       the parser continue with this statement and report the error. */
    if (instr.instr == NULL)
	return;

    if (instr.instr->nr_oprnd) {
	if (op_count < instr.instr->nr_oprnd) {
	    /* get the next mask */
	    op_mask = *(instr.instr->operands + op_count);
	} else {
	    /* This is only okay if the last op_mask was a repeating one */
	    op_mask = *(instr.instr->operands + instr.instr->nr_oprnd - 1);
	    if (op_mask & O_REP) {
		/* This is a repeating arg. Count is checked in ops_resolve() */
#		ifdef DEBUG
        	TRACE("known_operand",2,"op %1d is a repeating arg",op_count+1);
#		endif
	    } else {
		/* Too many operands - no excuse! */
		yyerror("too many operands");
		prefixes = 0;	/* MUST reset before returning */
		return;
	    }
	}
    } else {
	yyerror("\"%s\" should have no operands",instr.instr->name);
    }
    op_count++;

    /*
     * A constant in a place that is written to (w1 =: $5, w stz $6,
     * w move n,$5). The ND-500 Reference Manual ND-05.009.4 (page
     * numbers are those of the scanned pages, as in the NDInsight text
     * of the manual) page 118, section on constant operands, says
     * constant operands are illegal for write instructions, and
     * page 75 lists "constant operands as destination" under the IOS
     * (Illegal Operand Specifier) trap: the CPU refuses the operand
     * when the instruction runs. The operand itself has an encoding,
     * the same as for a constant that is read (page 118: a 6-bit
     * literal, or CD/CE/CF with one, two or four bytes), and the real
     * ND-500 PLANC compiler (PLANC-500 G) writes exactly that for
     * $* W1 =: 5 (20 05), W STZ 6 (4A 06), W MOVE n,5 (1A <n> 05),
     * W1 =: 100 (20 CD 64), W1 =: 1000 (20 CE 03 E8) and
     * W1 =: 100000 (20 CF 00 01 86 A0), measured on its object. So
     * the operand is assembled the same way, with a warning that the
     * CPU will trap on it.
     */
    if ((op_type & O_CON) && !(op_mask & O_CON) &&
	((op_mask & O_DEST) == O_DEST)) {
	op_mask |= O_CON;
	yywarn("Operand %d - a constant where the CPU allows none: it traps (IOS)", op_count);
    }

    /*
     * Check operand specifier fits the bill,
     * resolving O_ABS/O_DIR dilemma at the same time.
     */
    op_type &= op_mask;
    if ( /* --- non-prefix part is unacceptable or... --- */
	 ((op_type & op_mask) == 0) ||
	 /* --- ...prefix part is unacceptable --- */
	 ((prefixes & op_mask) != prefixes)
       ) {
	yyerror("Operand %d - invalid type", op_count);
	prefixes = 0;	/* MUST reset before returning */
	return;
    }

    /*
     * Bring a retired operand record into use if possible. If there are no
     * more available, then a new operand record will have to be created.
     * op is set to point to this new operand record.
     */
    if (*ops_retired_p == NULL) {
	/* Create a new (retired) operand record */
	*ops_retired_p = (struct pdop__parsed_operand *)
	    calloc(1, sizeof(struct pdop__parsed_operand));
	if (*ops_retired_p == NULL) {
		crash_error ("Could not allocate space for operand record!");
		prefixes = 0;	/* MUST reset before returning */
		return;
	}
    }
    op = *ops_retired_p;	     /* op points to the new record */

    /* Change ops_retired_p so that the record comes out of retirement */
    ops_retired_p = &(op->next);

    op_type |= prefixes;	/* OR in O_ALT, O_DES, O_ALT + O_DES or 0 */
    curr_op = op;		/* For desc_pi_reg() to adjust prefix */
    op->prefix = prefixes;

    prefixes = 0;	/* MUST reset before returning */
    decide_operand(op_type, rn, xp, dpls, op_mask, op);
}

/*============================== DESCRIPTION =================================
| Function: decide_operand()
|   Check the elements of an Operand Specifier which define the resultant
|   Address Code and form the Operand Record.
|   The elements are: Operand Type, Register Number and/or Data Part Expression
|     and Data Part Length Specifier (DPLS).
| Notes:
|   This is used during the first sweep through the operands, which is
|   necessary to decide which variant of an Instruction Code is required.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   unsigned int o_type   : Operand Type, must specify exactly 1 VALID Address
|                           Mode and 0 or more Operand Specifier Prefixes.
|   int rn                : Register Number -
|                            0   : none specified
|                            1-4 : Address Mode uses specified register
|   struct xnode *expr_p  : Points to expression (may be NULL)
|   int dpls              : Data Part Length Specifier (DPLS) -
|                            0         : No DPLS Explicitly selected.
|                            O_SS-O_DS : (Only 1 set bit) Explicit DPLS.
|   unsigned int template : Mask defining currently valid Operand Types.
|                            Only O_DISP and O_DPLS bits used.
|   struct pdop__parsed_operand *or_p :
|                           Points to current Operand Record to be built up.
|
| Output:
|   *or_p->eval  : TRUE/FALSE - expression has been evaluated/not evaluated.
|   *or_p->expr  : Points to end of expression list, NULL if no Data Part.
|   *or_p->sz    : Size of Data Part decided upon, 0 if no Data Part.
|   *or_p->maybe_pcrel :
|                  May have to be pcrel (relocating sym. not in text seg.)
|
| Return:
|              : OK     - successful.
|              : NOT_OK - Operand Type, Reg. Nr or DPLS was bad.
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   none.
| Modified:
|   instr.d_o_var_nr  : may be set to the instruction's subvariant number (0-3)
|                          if the operand is direct, acording to its size.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-11  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/
int
decide_operand (o_type, rn, expr_p, dpls, template, or_p)
unsigned int o_type;
int rn;
struct xnode *expr_p;
int dpls;
unsigned int template;
struct pdop__parsed_operand *or_p;
{
#   ifdef DEBUG
    TRACE ("decide_operand",1, "o_type = 0x%x", o_type);
    TRACE ("decide_operand",2, "rn = 0x%x", rn);
    TRACE ("decide_operand",3, "dpls = 0x%x", dpls);
    TRACE ("decide_operand",4, "template = 0x%x", template);
#   endif

    or_p->mask = o_type;
    or_p->rn = rn;
    or_p->maybe_pcrel = FALSE;

    /*-----------------------------------------------------------------------:
    | If the Operand Template says that the Operand is a Displacement,       |
    | Convert the expression to a displacement (by subtracting address of    |
    |   the start of the current instruction)                                |
    `-----------------------------------------------------------------------*/
    if (template & O_DISP) {
	/* ---- Only Direct Operands can be displacements ---- */
	if (o_type & O_DIR) {
	    make_disp(or_p);
	    expr_p = last_xnode();
	    o_type |= O_DISP;	/* for min_size() */
	} else {
	    yyerror("Operand %d should be Direct", op_count);
	    return;
	}
    }

    /*-----------------------------------------------------------------------:
    | Now process the expression associated with the operand.                |
    | If expr_p is NULL:                                                     |
    |   or_p->expr = NULL  and  or_p->eval = FALSE.                          |
    | If the expression at expr_p is evaluated:                              |
    |   The expression list will be compressed to 1 node at or_p->expr.      |
    |   or_p->eval is set to TRUE.                                           |
    | Else                                                                   |
    |   or_p->expr points to the end of the expression list.                 |
    |   or_p->eval = FALSE.                                                  |
    `-----------------------------------------------------------------------*/
    or_p->expr = expr_p;
    /*-----------------------------------------------------------------------:
    | If there is no expression, it is NOT marked as evaluated. The 1988     |
    |   line had no NULL check and P1_LIT() dereferences expr_p, so a NULL   |
    |   expr_p crashed (commit ee25853). eval must stay FALSE for NULL       |
    |   because the evaluated branch below reads or_p->expr->x.num; the      |
    |   size then comes from the not-evaluated branch (commit da6a8ce).      |
    | If there is an expression that has been evaluated so that its          |
    |   post-linker value is already known (ie: a non-relocating             |
    |   literal value) then it is safe to mark it as evaluated.              |
    `-----------------------------------------------------------------------*/
    or_p->eval = (expr_p && P1_LIT(expr_p) && !(expr_p->rel_p));

    /*-------------------------------------------------------------------:
    | Determine the smallest possible Data Part size.                    |
    `-------------------------------------------------------------------*/
    if (or_p->eval) {
	/*---------------------------------------------------------------:
	| Expression was evaluated. Determine smallest possible Data     |
	| Part Length according to Operand Specifier, any Implicit Data  |
	| Type restrictions (IDT), Data Part Value and instruction DTS.  |
	`---------------------------------------------------------------*/
#	ifdef DEBUG
	TRACE("decide_operand",5,"evaluated Data Part");
#	endif
	if (!min_size(o_type & (O_ALL + O_DISP), template & O_DPLS,
		      &or_p->expr->x.num, &or_p->sz)) {

		/* 
		 *  Data Part might be -128:127 or 0:255 (produced by compiler) 
		 * 
		 *	Warning suppressed to avoid to get it with instructions such
		 *  as "by1 := $250" or "h1 := $65500".
		 *  iywarn("Operand %d - Data Part too large", op_count);  
		 */
		/*
		 * A CONSTANT WITH AN EXPLICIT DATA PART LENGTH THAT IS BIGGER THAN
		 * THE INSTRUCTION'S DATA TYPE ("by2 := $128:h")
		 *
		 * The value is written in the length the text asks for: 128 for a
		 * BY instruction is the halfword literal CE 00 80. PLANC-500 G, the
		 * real ND-500 PLANC compiler, writes exactly that for ABS of a set
		 * of 128 members (BY2 := CE 00 80), and the program runs on the
		 * machine, so the ND-500 takes a halfword literal for a BY
		 * instruction. Without the length in the text nothing changes: the
		 * largest size of the data type is chosen below, as it always was.
		 * Added 2026-10-14 for the new-planc compiler (its BUGS.md C16,
		 * probe be/BE22). The writer of the text is trusted to give a
		 * length the value fits in, as with every other ":h".
		 */
		if (dpls && (o_type & O_CON)) {
		    or_p->sz = dpls;
		    return;
		}
		/* -- Choose largest possible -- */
		max_size(o_type & O_ALL, template & O_DPLS, &or_p->sz);
		return;
	    }
	    if (dpls) {
		/*---------------------------------------------------------------:
		| DPLS was stated explicitly, if too small - warn & override.    |
		`---------------------------------------------------------------*/
		if (dpls < or_p->sz) {
		    /* next 5 lines added enable force single prec.  85-01-15 IHJ */
		    if ((or_p->expr->x.num.type == T_DOUBLE) && (dpls == O_WS)) {
			/* --- Can make it a single-precision float --- */
			or_p->sz = dpls;
		    } else {
			/* --- Data Part is too big --- */
			yywarn("Operand %d: %s is too small - overridden by %s",
				op_count, dpls_str(dpls), dpls_str(or_p->sz));
		    }
		} else {
		    /*-----------------------------------------------------------:
		    | DPLS was not too small, but is it too big ?                |
		    `-----------------------------------------------------------*/
		    or_p->sz = dpls;
		    if (!check_size(o_type & O_ALL, template & O_DPLS, dpls)) {
			yyerror("Operand %d - invalid Data Part Length Specifier",
				 op_count);
			return;
		    }
		}
	    }
    } else {
	/*-------------------------------------------------------------------:
	| Expression cannot be evaluated in pass 1.                          |
	`-------------------------------------------------------------------*/
	if (dpls) {
	    /*---------------------------------------------------------------:
	    | DPLS was stated explicitly, so this is used if it is OK.       |
	    `---------------------------------------------------------------*/
	    or_p->sz = dpls;
	    if (!check_size(o_type & O_ALL, template & O_DPLS, dpls)) {
		yyerror("Operand %d - invalid Data Part Length Specifier",
			op_count);
		return;
	    }
	} else {
	    /*---------------------------------------------------------------:
	    | Leave as large a hole as possible for the Data Part according  |
	    | to Operand Specifier and DTS or IDT.                           |
	    `---------------------------------------------------------------*/
	    max_size(o_type & O_ALL, template & O_DPLS, &or_p->sz);
	}
    }

    /*-----------------------------------------------------------------------:
    | If this Operand is a Direct operand, its size determines which variant |
    |   variant of the instruction is used.                                  |
    `-----------------------------------------------------------------------*/
    if (o_type & O_DIR) {
	instr.d_o_var_nr = nr_bits_set((template & O_DPLS) & (or_p->sz - 1));
    }

    if (o_type & O_CON) {
	or_p->dptype = T_YIELDED;	/* type yielded by expression */
    } else {
	or_p->dptype = T_S_INT;
    }

    /*-----------------------------------------------------------------------:
    | Now know all the elements that decide the Operand Specifier, with the  |
    | possible exception of the value of the Data Part.                      |
    | After all operands have been decided the instruction can be resolved   |
    | and output, followed by the already decided Operand Specifiers.        |
    `-----------------------------------------------------------------------*/
#   ifdef DEBUG
    TRACE ("decide_operand",6, "       mask = 0x%x", or_p->mask);
    TRACE ("decide_operand",7, "     prefix = 0x%x", or_p->prefix);
    TRACE ("decide_operand",8, "     dptype = 0x%x", or_p->dptype);
    TRACE ("decide_operand",9, "         sz = 0x%x", or_p->sz);
    TRACE ("decide_operand",10, "         rn = 0x%x", or_p->rn);
    TRACE ("decide_operand",11,"       eval = 0x%x", or_p->eval);
    TRACE ("decide_operand",12,"maybe_pcrel = 0x%x", or_p->maybe_pcrel);
#   endif
}

/* =============== TABLES For OPERAND CHECKING And FORMATION =============== */

/*----------------------------------------------------------------------------:
| Defines the Data Part Lengths possible for each of the Operand Specifier    |
|   Types.                                                                    |
| For each Operand Specifier, there is a mask of allowed Data Part Lengths,   |
|   the minimum Length possible, and the maximum Length possible.             |
`----------------------------------------------------------------------------*/
#define POSS	0	/* Index into dpl [<op-type>] for POSSible DPLSs mask */
#define LOW	1	/* Index into dpl [<op-type>] for LOWest DPLS */
#define HIGH	2	/* Index into dpl [<op-type>] for HIGHest DPLS */
unsigned char dpl [N_OTYPS] [3] =
	{
	/*--------------:-----------------------------------:------:--------:
	| Operand Type  |     Allowed Data Part Lengths     | Min. |  Max.  |
	|---------------+-----------------------------------+------|--------|
	| LOCAL         */ O_SS + O_BS + O_HS + O_WS        , O_SS , O_WS, /*
	| LOCAL PI.     */        O_BS + O_HS + O_WS        , O_BS , O_WS, /*
	| LOC. IND.     */        O_BS + O_HS + O_WS        , O_BS , O_WS, /*
	| LOC. IND. PI. */        O_BS + O_HS + O_WS        , O_BS , O_WS, /*
	| RECORD        */ O_SS + O_BS + O_HS + O_WS        , O_SS , O_WS, /*
	| PRE-IND.      */        O_BS + O_HS + O_WS        , O_BS , O_WS, /*
	| ABSOLUTE      */                      O_WS        , O_WS , O_WS, /*
	| ABSOLUTE PI.  */                      O_WS        , O_WS , O_WS, /*
	| CONSTANT      */ O_SS + O_BS + O_HS + O_WS + O_DS , O_SS , O_DS, /*
	| REGISTER      */                 0                ,  0   ,  0,   /*
	| DESCRIPTOR    */                 0                ,  0   ,  0,   /*
	| ALTERNATIVE   */                 0                ,  0   ,  0    /*
	`---------------'-----------------------------------'------'-------*/
	};

/*----------------------------------------------------------------------------:
| Many Operand types are determined according to the Data Type Specifier.     |
| The size of Data for each of these DTSs is given in the table below.        |
`----------------------------------------------------------------------------*/
unsigned int dts_sz [] =
	{
	/*------:---------:
	|  DTS  |  DPLS   |
	|-------+---------|
	| D_BI  */ O_BS, /*
	| D_BY  */ O_BS, /*
	| D_H   */ O_HS, /*
	| D_W   */ O_WS, /*
	| D_F   */ O_WS, /*
	| D_D   */ O_DS  /*
	`-------`--------*/
	};

/*============================== DESCRIPTION =================================
| Function: int check_size()
|   Check a specified size of Data Part according to DTS or Implicit Data Type
|     and Operand Specifier type.
| Notes:
|   Disregards the size of Data Part expression value (even if it is known).
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   o_type      : The Operand Specifier being formed (only 1 bit set).
|   dt_mask     : > 0  - defines the Data Type (if Implicit),
|                 = 0  - Data Type is specified (explicitly) by the DTS.
|   dpls        : selected Data Part Length. (1 bit set; O_SS to O_DS)
| Output:
|   none.
| Return:
|   int         : OK     - selected DPLS is ok.
|                 NOT_OK - selected DPLS is not ok.
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   dpl [] []  : Defines Data Part Lengths valid for each Operand Specifier.
|   dts_sz []  : Defines Data Sizes valid for each Data Type Specifier.
|   instr.dts  : DTS associated with the (already parsed) instruction.
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-24  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/
int
check_size(o_type, dt_mask, dpls)
unsigned int o_type;
unsigned int dt_mask;
int dpls;
{
	
	/*
	 * Check dpls against Data Type restrictions if necessary:
	 * (Data Type restrictions only affect Constant & Direct Operands)
	 */
#	ifdef DEBUG
	TRACE("check_size",1,"o_type = 0x%x, dt_mask=0x%x, dpls=0x%x",
		o_type, dt_mask, dpls);
#	endif

	if (o_type & O_CON) {
	    if (dt_mask) {
		/* -- Data Type is Implicit -- */
		if (dpls > dt_mask)
			return (NOT_OK);
	    } else {
		/* -- Data Type is determined by DTS -- */
		if (dpls > (dts_sz [ prbit (instr.dts) ]))
			return (NOT_OK);
	    }

	} else if (o_type & O_DIR) {
	    /* -- Direct Operand MUST have Implicitly restricted data type -- */
	    if (!(dpls & dt_mask))
		    return (NOT_OK);

	} else {
	    /* ---- Check dpls against the type of the operand ---- */
	    if ( !(dpl [prbit(o_type >> N_DPLS)] [POSS] & dpls) )
		return(NOT_OK);
	}
	return (OK);
}

/*============================== DESCRIPTION =================================
| Function: max_size()
|   Choose the maximum possible size for the Data Part.
| Notes:
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   o_type      : The operand being formed (only 1 bit set).
|   dt_mask     : > 0  - defines the data type (if Implicit).
|                 = 0  - data type defined explicitly by DTS.
|   sz_p        : pointer to max. size output.
| Output:
|   *sz_p       : max. size possible (if function succeeds)
| Return:
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   dpl [] []  : Defines Data Part Lengths valid for each Operand Specifier.
|   dts_sz []  : Defines Data Sizes valid for each Data Type Specifier.
|   instr.dts  : Data Type Specifier for (already parsed) instruction.
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-24  | Ian H James      | Created.
|   1.1    | 1985-06-21  | Ian H James      | Simplified.
`----------'-------------'------------------'-------------------------------*/
max_size(o_type, dt_mask, sz_p)
unsigned int o_type;
unsigned int dt_mask;
unsigned char *sz_p;
{
	unsigned char max_sz;		/* Max. Size of Data allowed */
	
	/*
	 * Max. DPLS is restricted Implicitly or by Data Type Specifier if
	 * the Operand Specifier is Constant or Direct.
	 */
#	ifdef DEBUG
	TRACE("max_size",1,"o_type = 0x%x, dt_mask = 0x%x",o_type,dt_mask);
#	endif
	if (o_type & O_CON) {
		if (dt_mask) {
			/* -- Data Type is Implicit -- */
			max_sz = 1 << (plbit(dt_mask));
#			ifdef DEBUG
			TRACE("max_size",2,"Cons, Implicit Size = %d",max_sz);
#			endif
		} else {
			/* -- Data Type is determined by DTS -- */
			max_sz = dts_sz [ prbit(instr.dts) ];
#			ifdef DEBUG
			TRACE("max_size",3,"Cons, DTS Size = %d",max_sz);
#			endif
		}
	} else if (o_type & O_DIR) {
		/* -- Data Type MUST be Implicit -- */
		max_sz = 1 << (plbit(dt_mask));

	} else  {
		/* ---- Determine max dpls by operand specifier type ---- */
		max_sz = dpl [prbit(o_type >> N_DPLS)] [HIGH];
	}

	*sz_p = max_sz;
#	ifdef DEBUG
	TRACE("max_size",2,"max size for operand 0x%x is 0x%x",o_type,max_sz);
#	endif
}
	
/*============================== DESCRIPTION =================================
| Function: int min_size()
|   Choose the minimum possible size for the Data Part.
| Notes:
|   Must only be called if the final post-linker value of the Data Part is
|   already known.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   o_type      : specifies the operand being formed.
|   dt_mask     : > 0  - defines the data type (if Implicit).
|                 = 0  - data type defined explicitly by DTS.
|   data_p      : points to the value (known in pass 1)
|                 May be NULL ONLY IF o_type is O_REG.
|   sz_p	: minumum possible size is written in here (if successful).
| Output:
|   sz          : size chosen (if routine succeeded)
| Return:
|   int         : OK     - success
|                 NOT_OK - failure
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   dpl [] []  : Defines Data Part Lengths valid for each Operand Specifier.
| Modified:
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-19  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/
int
min_size(o_type, dt_mask, data_p, sz_p)
unsigned int o_type;
unsigned int dt_mask;
struct typval *data_p;
unsigned char *sz_p;
{
	unsigned char min_d_sz;	/* Min. Size wrt. Data Part */
	unsigned char min_o_sz;	/* Min. Size wrt. Operand Specifier */
	unsigned char min_sz;	/* Min. Size wrt. both restrictions */
	unsigned char sz_ceiling;	/* Ceiling for *sz_p */

#	ifdef DEBUG
	TRACE("min_size",1,"o_type = 0x%x, dt_mask = 0x%x", o_type, dt_mask);
#	endif

	if (o_type & O_REG) {
		/* --- No Data Part for Register Operands --- */
#		ifdef DEBUG
		TRACE("min_size",2,"Register: size = O_WS");
#		endif
		*sz_p = O_WS;	/* anything as long as not O_SS */
		return(OK);
	}

	/*
	 * Establish minimum size allowed by Data Part value.
	 */
	if (o_type & (O_CON | O_DISP)) {      /* | O_DISP added 84-12-12 */
		/* --- Data Part is signed --- */
#		ifdef DEBUG
		TRACE("min_size",3,"Constant: ");
#		endif
		switch (data_p->type) {
		case T_S_INT:
			if ((data_p->value.i <= 0x1f)
			&& (data_p->value.i >= -0x20))
				min_d_sz = O_SS;
			else
			if ((data_p->value.i <= 0x7f)
			&& (data_p->value.i >= -0x80))
				min_d_sz = O_BS;
			else
			if ((data_p->value.i <= 0x7fff)
			&& (data_p->value.i >= -0x8000))
				min_d_sz = O_HS;
			else
				min_d_sz = O_WS;
			break;
		case T_FLOAT:
			min_d_sz = O_WS;
			break;
		case T_DOUBLE:
			min_d_sz = O_DS;
			break;
		}
#		ifdef DEBUG
		TRACE("min_size",4,"Constant: min_d_sz = %d",min_d_sz);
#		endif
	} else {
		/* --- Data Part is Unsigned --- */
		unsigned int dp;	/* temp Data Part Value */
#		ifdef DEBUG
		TRACE("min_size",5,"Not Constant:");
#		endif
		if (data_p->type == T_S_INT) {
			dp = data_p->value.i;
			if (dp <= 0xff) {
			    if (((dp >> 2) << 2) == dp)
				min_d_sz = O_SS;
			    else
				min_d_sz = O_BS;
			} else
			if (dp <= 0xffff) {
				min_d_sz = O_HS;
			} else {
				min_d_sz = O_WS;
			}
		} else {
			return(NOT_OK);
		}
#		ifdef DEBUG
		TRACE("min_size",6,"Not Constant: min_d_sz = %d",min_d_sz);
#		endif
	}

	/*
	 * Direct Operands have Implicitly restricted minimum Data Part lengths.
	 */
	if (o_type & O_DIR) {
		/* Implicit minimum size is rightmost bit of dt_mask */
		min_o_sz = (dt_mask & (dt_mask - 1)) ^ dt_mask;
#		ifdef DEBUG
		TRACE("min_size",7,"Direct: min_o_sz = %d",min_o_sz);
#		endif
		min_sz = MAX(min_o_sz, min_d_sz);
	} else {
		/*
		 * Establish minimum size allowed by Operand Specifier type.
		 */
		min_o_sz = dpl [prbit(o_type >> N_DPLS)] [LOW];
#		ifdef DEBUG
		TRACE("min_size",8,"Not Direct: min_o_sz = %d",min_o_sz);
#		endif
		min_sz = MAX(min_o_sz, min_d_sz);
	}
	
	/*
	 * Check that the Min. Size possible is not too big.
	 */
	max_size(o_type, dt_mask, &sz_ceiling);
	if (min_sz > sz_ceiling) {
		if ((data_p->type == T_DOUBLE) && (sz_ceiling == O_WS)) {
			/* --- Can make it a single-precision float --- */
			min_sz = sz_ceiling;
		} else {
			/* --- Data Part is too big --- */
			return(NOT_OK);
		}
	}

	*sz_p = min_sz;
#	ifdef DEBUG
	TRACE("min_size",9,"min size for operand 0x%x is 0x%x",o_type,min_sz);
#	endif
	return(OK);
}
	
/*============================== DESCRIPTION =================================
| Function: make_disp(or_p)
|   makes an operand record's Data Part into a displacement, and make sure
|   it can be made pcrel if necessary.
| Notes:
|   <Assumptions and special notes on usage>
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   or_p : points to the Operand record
|
| Output:
|   or_p->maybe_pcrel : TRUE if displacement cannot be calculated right now.
|                       FALSE if displacement can be calculated right now.
| Return:
|   int               : OK (succeeded)
|                       NOT_OK (failed)
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   Top of Expression heap : Expression nodes for the Data Part.
|   Location Counter       : Assumed to be at start of current instruction.
| Modified:
|   Top of Expression heap : Expression nodes for the Data Part.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-18  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/
int
make_disp(or_p)
struct pdop__parsed_operand *or_p;
{
	struct xnode *x;

	/*
	 * The direct operand is a displacement, so subtract the current
	 * size of the current segment from the RPN expression.
	 */
	/* puts a numeric value at end of RPN list.  num_node's last parameter
	 * is a "union uval" BY VALUE with no prototype in scope - pass the
	 * union, never a bare scalar (see the note in parse.y:_expr INTNUM). */
	{
	    union uval uv;
	    uv.i = SEG_SIZE(C_SEG);
	    num_node(N_ABS, NULL, T_S_INT, uv);
	}

	op_node(OP_SUB);		/* subtract it */
	if (P1_LIT(x = last_xnode())) {
		x->rel_p = NULL;
	}
	/*
	 * A PCREL relocation will be sent to pass 2.
	 * If the relocating symbol is defined by pass 2, then the
	 * displacement value will not need to be relocated, so the
	 * relocation will be ignored.
	 */
	or_p->maybe_pcrel = TRUE;
}

retire_ops() {
	/* Make ops_retired_p point to ops_list, thus making all the used
	 * operand records part of the retired operand records list.
	 */
#	ifdef DEBUG
	TRACE("retire_ops",1,"Retiring %d operands",op_count);
#	endif
	ops_retired_p = &ops_list;
	op_count = 0;	  /* no operands encountered yet */
	op_rep_count = 0; /* no repeating operands allowed yet */
}

/*----------------------------------------------------------------------------:
| Defines the Address codes for each of the valid combinations of Operand     |
|   Specifiers and Data Part Lengths.                                         |
`----------------------------------------------------------------------------*/

unsigned char op_code [N_OTYPS] [N_DPLS+1] =
	{
	/*--------------:------------------------------------------------:
	|               |               Size of Data Part                |
	|---------------+-------:-------:-------:-------:-------:--------|
	| Operand Type  |  :s   |  :b   |  :h   | :w/:f |  :d   | none   |
	|---------------+-------+-------+-------+-------+-------+--------|
	| LOCAL         */ 0x40 , 0xc1  , 0xc2  , 0xc3  ,  0    ,  0,   /*
	| LOCAL PI.     */  0   , 0xd4  , 0xd8  , 0xdc  ,  0    ,  0,   /*
	| LOC. IND.     */  0   , 0xc5  , 0xc6  , 0xc7  ,  0    ,  0,   /*
	| LOC. IND. PI. */  0   , 0xe4  , 0xe8  , 0xec  ,  0    ,  0,   /*
	| RECORD        */ 0x80 , 0xc9  , 0xca  , 0xcb  ,  0    ,  0,   /*
	| PRE-IND.      */  0   , 0xf4  , 0xf8  , 0xfc  ,  0    ,  0,   /*
	| ABSOLUTE      */  0   ,  0    ,  0    , 0xc4  ,  0    ,  0,   /*
	| ABSOLUTE PI.  */  0   ,  0    ,  0    , 0xe0  ,  0    ,  0,   /*
	| CONSTANT      */ 0x00 , 0xcd  , 0xce  , 0xcf  , 0xcc  ,  0,   /*
	| REGISTER      */  0   ,  0    ,  0    ,  0    ,  0    , 0xd0, /*
	| DESCRIPTOR    */  0   ,  0    ,  0    ,  0    ,  0    , 0xf0, /*
	| ALTERNATIVE   */  0   ,  0    ,  0    ,  0    ,  0    , 0xc8  /*
	`---------------'-------'-------'-------'-------'-------'-------*/
	};
/*
 * Useful Indexes into op_code [] []
 */
#define OC_S		0	/* Short (6 bit) Data Part */
#define OC_NO_DP	5	/* no Data Part */
#define OC_REG		9	/* Register */
#define OC_DES		10	/* DESC Prefix */
#define OC_ALT		11	/* ALT Prefix */

ops_out()
{
    /*
     * Takes the used operand list anchored on ops_list, and sends
     * the Address Code and Data Part of each one to pass 2.
     */
    struct pdop__parsed_operand *op;
    unsigned char addr_code;	/* for prefixes and address code */
    int i;			/* nr of args needed or bytes in Data Part */

    /*
     * Were there sufficient arguments?
     */
    if (op_count < (i = instr.instr->nr_oprnd)) {
	/*
	 * If this is a repeating arg. instruction,
	 * one less operand will still be sufficient.
	 */
	if (*(instr.instr->operands + i - 1) & O_REP) {
	    if (op_count < i - 1) {
		yyerror("too few operands, should be at least %d", i-1);
		return;
	    }
	} else {
	    yyerror("too few operands, should be %d", i);
	    return;
	}
    }

    /* for each operand record */
    for (op = ops_list; op != *ops_retired_p; op = op->next) {

	/*
	 * Output any prefixes.
	 */
	if (op->prefix & O_ALT) {
        	lit_add (if_nr, 1, &op_code[OC_ALT] [OC_NO_DP]);
		INC_SEG(C_SEG,1);
	}
	if (op->prefix & O_DES) {
		/* code for DESC, + (rn - 1) */
		addr_code = op_code[OC_DES] [OC_NO_DP] + (op->prefix & 0x7) - 1;
        	lit_add(if_nr, 1, &addr_code);
		INC_SEG(C_SEG,1);
	}
	
	
	/*
	 * Output rest of address code.
	 */

	/*
	 * Output Address Code:
	 * ( If Operand is Direct, then no address code;
	 *   If Data Part is 6-bit (:s), then address code and Data Part
	 *   are together)
	 */
	if ( !(op->mask & O_DIR) && (op->sz != O_SS)) {
	    if (op->mask & O_REG) {
		addr_code = op_code [OC_REG] [OC_NO_DP] + (op->rn - 1);
	    } else if (op->rn) {
		addr_code = op_code [prbit(op->mask>>N_DPLS)] [prbit(op->sz)] +
								(op->rn-1);
	    } else {
		addr_code = op_code [prbit(op->mask>>N_DPLS)] [prbit(op->sz)];
	    }
	    lit_add(if_nr, 1, &addr_code);
	    INC_SEG(C_SEG,1);
	}

	/* ------------------ Output Data Part ------------------- */

	i = op->sz >> 1;	/* This gives 0 if O_SS, but is fixed later */
	if (as_opdbg())
		fprintf(stderr, "[DEBUG] ops_out: op->eval=%d op->expr=%p op->sz=0x%x op->mask=0x%x\n",
			op->eval, op->expr, op->sz, op->mask);
	if (op->eval && op->expr) {
	    /*
	     * If the Data Part is a 6-bit (:s) non-Constant,
	     * the address code will be the top 2 bits.
	     */
	    if (op->sz == O_SS) {
		if (as_opdbg())
			fprintf(stderr, "[DEBUG] O_SS detected! value before=%d\n", op->expr->x.num.value.i);
		/*
		 * The displacement must become a word displacement.
		 */
		i = 1;
		if ( !(op->mask & O_CON)) {
		    op->expr->x.num.value.i >>= 2;
		}
		/* ------- Mask out all but the lower 6 bits ------- */
		op->expr->x.num.value.i &= 0x3f;

		/* ------ OR in the address code (top 2 bits) ------ */
		op->expr->x.num.value.i |=
			op_code [prbit(op->mask >> N_DPLS)] [OC_S];
		if (as_opdbg())
			fprintf(stderr, "[DEBUG] O_SS value after OR=%d (0x%x)\n",
				op->expr->x.num.value.i, op->expr->x.num.value.i);
	    }
	    if (as_opdbg())
		fprintf(stderr, "[DEBUG] Calling lit_add with i=%d\n", i);
	    lit_add (if_nr, i, v_str_cvt (op->dptype, i, &(op->expr->x.num)));
	    INC_SEG(C_SEG,i);

	} else if (op->expr) {
	    if (as_opdbg())
		fprintf(stderr, "[DEBUG] Taking else branch (put_expr)\n");
	    put_expr (if_nr, op->expr, op->dptype, i, op->maybe_pcrel);
	} else {
	    if (as_opdbg())
		fprintf(stderr, "[DEBUG] NO EXPR! Skipping output\n");
	}
	clr_to_xnode(op->expr);
    }
}
