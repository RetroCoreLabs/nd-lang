/*
 * This is the YACC input which defines the ND assembler language and
 * takes the appropriate action for each rule.
 *
 * There are 6 reduce/reduce conflicts at the last count. These were to do
 * with ".quad" BIGNUMS, where if a BIGNUM is encountered, it could be
 *   1) On its own, and therefore valid.
 *   2) In part of an expression and therefore not valid.
 * 
 */

/* Value returned by lexical scanner */
%union {
	char *str;		/* pointer to a STRING in memory
				 * allocated by lexical analyser.
				 */
	struct symtab *sym;	/* other symbols (labels and symbolic
				 * constants) lookup()-ed by lex
				 */
	struct xnode *xp;	/* points to end of RPN expression list */
	double d;		/* for floating point numbers */
	unsigned int n;		/* for integers */
	struct {
		unsigned int high;
		unsigned int low;
	} big;			/* for 64 bit numbers */
}

/* General purpose tokens */
	
%token <sym> NAME
%token <sym> LABEL
%token INSTR
%token <n> INTNUM
%token <big> BIGNUM
%token <d> FLOATNUM
%token <str> STRING	/* saved with savename() - must free storage */

/* Single character, general purpose tokens */

%token NL
%token EQ
%token PLUS
%token MINUS
%token STAR
%token SLASH
%token PERCENT
%token AMPERSAND
%token VERTICAL
%token UP_ARROW
%token EXCLAMATION
%token TILDE
%token COMMA
%token SEMI
%token COLON
%token LP
%token RP
%token DOLLAR

/* Tokens forming part of an instruction */

%token <n> DTS
%token IF
%token COND
%token GO
%token RET

/* Tokens forming part of Load/Store instructions */

%token LOAD
%token STORE

/* Tokens forming part of operand */

%token BDOT
%token RDOT
%token <n> R1234
%token <n> RnDOT
%token ALT
%token DESC
%token IND
%token ADDR
%token <n> SIZE

/* Unix style directive tokens */

%token ABORT
%token F_ILE
%token LINE
%token DATA
%token TEXT
%token BSS_SEG
%token ALIGN
%token ORG
%token SPACE
%token FILL
%token BYTE
%token HALF
%token LONG
%token QUAD
%token FLOAT
%token DOUBLE
%token ASCII
%token ASCIZ
%token COMM
%token LCOMM
%token GLOBL
%token SET
%token STABS
%token STABN
%token STABD

/* Precedences */
%right	EQ
%left	LEFTSHIFT, RIGHTSHIFT
%left	PLUS, MINUS
%left	VERTICAL, AMPERSAND, UP_ARROW, EXCLAMATION
%left	STAR, SLASH, PERCENT
%left	TILDE
%left	LP RP

/* Additional type declarations for rules */
%type <n> _esize
%type <n> _post_index
%type <xp> _expr

/* Start Symbol */
%start	_stat_elist

%{

/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) parse.y 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"
#include "externals.h"

#define NMOD 0

extern char instring[];	/* lex tie in - lex accumulates instruction names
			 * in this buffer, parser must reset it to ""
			 */
int iflag = 1;		/* lex tie-in - parser sets iflag to tell lex that
			 * the next name is an instruction, lex resets it.
			 */
char stab_flag = FALSE;	/* if there are stabs on the current input line, then
			 * this flag is set so that the source line is sent
			 * to the Stab Intermediate File if any unresolveds
			 */
%}

%%

_stat_elist :
	/* empty */
    |	_stat_elist _statement
	{
		end_statement();
	}

_sep :
	_nl
    |	SEMI

_statement :
	_elabel
	_instruction
	{
	    if (C_SEG == B_SEG) {
		yyerror("instruction not allowed in bss segment");
	    } else {
		zops();
		/* If an unknown instruction is encountered then report the
		   error and continue to parse the current statement. Do not
		   check the instruction. */
		if ((instr.instr = ilookup(instring)) == NULL) {
		    yyerror("unknown instruction");
		} else {
		    check_instr();
		}
	    }
	}
	_operand_elist
	{
#	    ifdef DEBUG
	    TRACE("_statement",1,"dts:%d, rn:%d, instr:%s",
		   instr.dts, instr.rn, instring);
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("instruction not allowed in bss segment");
	    } else {
		p_instr();
	    }
	}
	_sep
    |	_directive
	{
#		ifdef DEBUG
		TRACE("_statement",2,"FINISHED DIRECTIVE");
#		endif
	}
	_sep
    |	_elabel
	{
#		ifdef DEBUG
		TRACE("_statement",4,"LABEL");
#		endif
	}
	_sep
    |	error
	{
		zops();
		yyerror("bad statement");
	}
	_sep
	{
		yyerrok;
	}

_elabel :
	/* empty */
    |	LABEL
	{
#	ifdef DEBUG
	TRACE("_elabel",1,"<%s>", $1->name);
#	endif
	set_symbol($1, SEG_N_TYPE(C_SEG), T_S_INT, SEG_SIZE(C_SEG));
	}

_instruction :
	DTS
	INTNUM
	_instr
	{
		instr.dts = $1;
		instr.rn = $2;
	}
    |	DTS
	INSTR
	{
		instr.dts = $1;
		instr.rn = 0;
	}
    |	INSTR
	{
		instr.dts = 0;
		instr.rn = 0;
	}
    |	IF
	COND
	GO
	{
		instr.dts = 0;
		instr.rn = 0;
	}
    |	IF
	COND
	RET
	{
		instr.dts = 0;
		instr.rn = 0;
	}
    |	INSTR LOAD
	{
#		ifdef DEBUG
		TRACE("_instr",6,"instring = %s",instring);
#		endif
		instr.dts = 0;
		instr.rn = 0;
	}
    |	INSTR STORE
	{
#		ifdef DEBUG
		TRACE("_instr",7,"instring = %s",instring);
#		endif
		instr.dts = 0;
		instr.rn = 0;
	}

_instr :
	INSTR
    |	PLUS
    |	MINUS
    |	STAR
    |	SLASH
    |	LOAD
    |	STORE

_operand_elist :
	/* empty */
    |	_operand_list

_operand_list :
	_operand
    |	_operand_list
	COMMA
	{
#		ifdef DEBUG
		TRACE("_operand_list",2,"next operand...");
#		endif
	}
	_nl_elist _operand

_nl_elist :
	/* empty */
    |	_nl_elist _nl

_directive :
	ABORT
	{
#	    ifdef DEBUG
	    TRACE("_directive",1,".ABORT directive encountered");
#	    endif
	    a_bort();
	}
    |	F_ILE STRING
	{
#	    ifdef DEBUG
	    TRACE("_directive",2,".file %s directive encountered",$2);
#	    endif
	    file($2);
	}
    |	LINE _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",3,".line directive encountered");
#	    endif
	    line($2);
	}
    |	DATA
	{
#	    ifdef DEBUG
	    TRACE("_directive",4,".data directive encountered");
#	    endif
	    SET_SEG(D_SEG);	/* switch to data segment */
	}
    |	TEXT
	{
#	    ifdef DEBUG
	    TRACE("_directive",4,".text directive encountered");
#	    endif
	    SET_SEG(T_SEG);	/* switch to text segment */
	}
    |	BSS_SEG
	{
#	    ifdef DEBUG
	    TRACE("_directive",4,".bss directive encountered");
#	    endif
	    SET_SEG(B_SEG);	/* switch to text segment */
	}
    |	_elabel ALIGN _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ALIGN _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".align\" not allowed in bss segment");
	    } else {
		align($3,NULL);
	    }
	}
    |	_elabel ALIGN _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ALIGN _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".align\" not allowed in bss segment");
	    } else {
		align($3,$5);
	    }
	}
    |	_elabel ORG _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ORG _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".org\" not allowed in bss segment");
	    } else {
		org($3,NULL);
	    }
	}
    |	_elabel ORG _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"ORG _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".org\" not allowed in bss segment");
	    } else {
		org($3,$5);
	    }
	}
    |	_elabel SPACE _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"SPACE _expr");
#	    endif
	    space ($3,NULL);
	}
    |	_elabel SPACE _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"SPACE _expr, _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("not allowed to initialise space in bss segment");
	    } else {
		space ($3,$5);
	    }
	}
    |   _elabel FILL _expr COMMA _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"FILL _expr, _expr, _expr");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".fill\" not allowed in bss segment");
	    } else {
		fill ($3, $5, $7);
	    }
	}
    |	_elabel
	{
#	    ifdef DEBUG
	    TRACE("_directive",5,"\".byte\" directive.");
#	    endif
	}
	BYTE _byte_expr_list
    |	_elabel
	HALF _half_expr_list
    |	_elabel
	LONG _long_expr_list
    |	_elabel
	QUAD _quad_expr_list
    |	_elabel
	FLOAT _float_expr_list
    |	_elabel
	DOUBLE _double_expr_list
    |   _elabel ASCII _ascii_list
    |   _elabel ASCIZ _asciz_list
    |	COMM NAME COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",13,".lcomm directive encountered");
#	    endif
	    if (P1_ABS($4)) {
		set_symbol($2, N_EXT, $4->x.num.type, $4->x.num.value);
	    } else {
		yyerror ("\".comm\" expression not absolute");
	    }
	}
    |	LCOMM NAME COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",14,".lcomm directive encountered");
#	    endif
	    if (P1_ABS($4)) {
		set_symbol($2, N_BSS, T_S_INT, SEG_SIZE(B_SEG));
		INC_SEG (B_SEG, $4->x.num.value.i);
	    } else {
		yyerror ("\".lcomm\" expression not absolute");
	    }
	}
    |	GLOBL _globl_name_list
	{
#	    ifdef DEBUG
	    TRACE("_directive",15,".globl");
#	    endif
	}
    |	SET NAME COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",16,".set %s, expr(n_type = 0x%x, i=0x%x)",
		   $2->name, $4->n_type, $4->x.num.value.i);
#	    endif
	    if (P1_VAL($4)) {
		set_symbol($2, $4->n_type & N_TYPE, $4->x.num.type, $4->x.num.value);
	    } else {
		yyerror ("illegal \".set\" expression");
	    }
	}
    |	STABS STRING COMMA _expr COMMA _expr COMMA _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",17,".stabs %s ....", $2);
#	    endif
	    stab_flag = TRUE;
	    stabs($2, $4, $6, $8, $10);
	}
    |	STABN _expr COMMA _expr COMMA _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",18,".stabn ....");
#	    endif
	    stab_flag = TRUE;
	    stabn($2, $4, $6, $8);
	}
    |	STABD _expr COMMA _expr COMMA _expr
	{
#	    ifdef DEBUG
	    TRACE("_directive",19,".stabd ....");
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".stabd\" not allowed in bss segment");
	    } else {
		stab_flag = TRUE;
		stabd($2, $4, $6);
	    }
	}

_byte_expr_list :
	_expr
	{
#		ifdef DEBUG
		TRACE("_byte_expr_list",1,"next \".byte\" expression...");
#		endif
		put_expr (if_nr,$1,T_S_INT,1,NOT_PCREL);
		clear_xnodes();
	}
    |	_byte_expr_list
	COMMA
	_expr
	{
#		ifdef DEBUG
		TRACE("_byte_expr_list",2,"next \".byte\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,1,NOT_PCREL);
		clear_xnodes();
	}

_half_expr_list :
	_expr
	{
#		ifdef DEBUG
		TRACE("_half_expr_list",1,"next \".half\" expression...");
#		endif
		put_expr (if_nr,$1,T_S_INT,2,NOT_PCREL);
		clear_xnodes();
	}
    |	_half_expr_list
	COMMA
	_expr
	{
#		ifdef DEBUG
		TRACE("_half_expr_list",2,"next \".half\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,2,NOT_PCREL);
		clear_xnodes();
	}

_long_expr_list :
	_expr
	{
#		ifdef DEBUG
		TRACE("_long_expr_list",1,"next \".long\" expression...");
#		endif
		put_expr (if_nr,$1,T_S_INT,4,NOT_PCREL);
		clear_xnodes();
	}
    |	_long_expr_list
	COMMA
	_expr
	{
#		ifdef DEBUG
		TRACE("_long_expr_list",2,"next \".long\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_S_INT,4,NOT_PCREL);
		clear_xnodes();
	}

_quad_expr_list :
	BIGNUM
	{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",1,"\".quad\" bignum 0x%x %x",
		   $1.high, $1.low);
#	    endif
	    if (C_SEG == B_SEG) {
		yyerror("\".quad\" not allowed in bss segment");
	    } else {
		lit_add(if_nr, 4, &($1.high));
		lit_add(if_nr, 4, &($1.low));
		INC_SEG(C_SEG,8);
	    }
	}
    |   _expr
	{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",2,"\".quad\" expression");
#	    endif
	    if (P1_ABS($1)) {
		put_expr (if_nr,$1,T_S_INT,8,NOT_PCREL);
	    } else {
		yyerror ("\".quad\" expression must be defined and absolute");
	    }
	    clear_xnodes();
	}
    |	_quad_expr_list
	COMMA
	BIGNUM
	{
#		ifdef DEBUG
		TRACE("_quad_expr_list",3,"\".quad\" bignum 0x%x %x",
			$3.high, $3.low);
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".quad\" not allowed in bss segment");
		} else {
		    lit_add(if_nr, 4, &($3.high));
		    lit_add(if_nr, 4, &($3.low));
		    INC_SEG(C_SEG,8);
		}
	}
    |   _quad_expr_list
	COMMA
	_expr
	{
#	    ifdef DEBUG
	    TRACE("_quad_expr_list",4,"\".quad\" expression");
#	    endif
	    if (P1_ABS($3)) {
		put_expr (if_nr,$3,T_S_INT,8,NOT_PCREL);
	    } else {
		yyerror ("\".quad\" expression must be defined and absolute");
	    }
	    clear_xnodes();
	}

_float_expr_list :
	_expr
	{
#		ifdef DEBUG
		TRACE("_float_expr_list",1,"next \".float\" expression...");
#		endif
		put_expr (if_nr,$1,T_FLOAT,4,NOT_PCREL);
		clear_xnodes();
	}
    |	_float_expr_list
	COMMA
	_expr
	{
#		ifdef DEBUG
		TRACE("_float_expr_list",2,"next \".float\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_FLOAT,4,NOT_PCREL);
		clear_xnodes();
	}

_double_expr_list :
	_expr
	{
#		ifdef DEBUG
		TRACE("_double_expr_list",1,"next \".double\" expression...");
#		endif
		put_expr (if_nr,$1,T_DOUBLE,8,NOT_PCREL);
		clear_xnodes();
	}
    |	_double_expr_list
	COMMA
	_expr
	{
#		ifdef DEBUG
		TRACE("_double_expr_list",2,"next \".double\" expression...");
#		endif
		put_expr (if_nr,last_xnode(),T_DOUBLE,8,NOT_PCREL);
		clear_xnodes();
	}

_ascii_list :
	STRING
	{
#		ifdef DEBUG
		TRACE("_ascii_list",1,"\".ascii\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".ascii\" not allowed in bss segment");
		} else {
		    ascii($1);
		}
	}
    |	_ascii_list COMMA STRING
	{
#		ifdef DEBUG
		TRACE("_ascii_list",2,"\".ascii\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".ascii\" not allowed in bss segment");
		} else {
		    ascii($3);
		}
	}

_asciz_list :
	STRING
	{
#		ifdef DEBUG
		TRACE("_asciz_list",1,"\".asciz\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".asciz\" not allowed in bss segment");
		} else {
		    asciz($1);
		}
	}
    |	_asciz_list COMMA STRING
	{
#		ifdef DEBUG
		TRACE("_asciz_list",2,"\".asciz\" directive.");
#		endif
		if (C_SEG == B_SEG) {
		    yyerror("\".asciz\" not allowed in bss segment");
		} else {
		    asciz($3);
		}
	}

_globl_name_list :
	NAME
	{
#		ifdef DEBUG
		TRACE("_globl_name_list",1,"first .globl name: %s", $1->name);
#		endif
		($1)->n_type |= N_EXT;
	}
    |	_globl_name_list
	COMMA
	NAME
	{
#		ifdef DEBUG
		TRACE("_globl_name_list",2,"Another .globl name: %s", $3->name);
#		endif
		($3)->n_type |= N_EXT;
	}

_operand :
	_alt_op			/* alt (*)				*/
    |	_desc_op		/* desc (*) (r[1234])			*/
    |	_not_dacr		/* not desc, alt, constant or register	*/
    |	DOLLAR _expr _esize
	{
		/* Constant */
		known_operand(O_CON,$2,0,$3);
	}
    |	R1234
	{
		/* Register */
		known_operand(O_REG,NULL,$1,0);
	}

_alt_op :
	ALT
	{
		prefix_to_operand(O_ALT);
	}
	LP _not_acr RP

_not_acr :			/* not alt, constant or register */
	_desc_op
    |	_not_dacr

_desc_op :
	DESC
	{
		prefix_to_operand(O_DES);
	}
	LP _not_dacr RP _post_index
	{
		desc_pi_reg($6);
	}

_not_dacr :			/* not desc, alt, constant or register */
	RnDOT
	_expr
	_esize
	{
		/* Pre-Indexed */
		known_operand(O_PRE,$2,$1,$3);
	}
    |	_expr _esize _post_index
	{
		known_operand(O_ABSPI,$1,$3,$2);
	}
    |	_expr _esize
	{
		/* Could be Absolute or Direct */
		known_operand( O_ABS | O_DIR, $1, 0, $2);
	}
    |	RDOT _expr _esize
	{
		known_operand(O_REC,$2,0,$3);
	}
    |	IND LP BDOT _expr _esize RP _post_index
	{
		known_operand(O_LIP__O_LOCINDPI,$4,$7,$5);
	}
    |	IND LP BDOT _expr _esize RP
	{
		known_operand(O_LOCIND,$4,0,$5);
	}
    |	BDOT _expr _esize _post_index
	{
		known_operand(O_LOCPI,$2,$4,$3);
	}
    |	BDOT _expr _esize
	{
		known_operand(O_LOC,$2,0,$3);
	}

_post_index :
	LP
    	R1234
    	RP
	{
#		ifdef DEBUG
		TRACE("_post_index",1,"LP r%ld RP", $2);
#		endif
		$$ = $2;
	}

_expr :
	_expr EQ _expr
	{
#		ifdef DEBUG
		TRACE("_expr",1,"_expr EQ _expr");
#		endif
		yyerror("<expr> = <expr> not implemented");
	}
    |	_expr PLUS _expr
	{
#		ifdef DEBUG
		TRACE("_expr",2,"%d PLUS %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_ADD);
	}
    |	_expr MINUS _expr
	{
#		ifdef DEBUG
		TRACE("_expr",3,"%d MINUS %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_SUB);
	}
    |	_expr STAR _expr
	{
#		ifdef DEBUG
		TRACE("_expr",4,"%d STAR %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_MUL);
	}
    |	_expr SLASH _expr
	{
#		ifdef DEBUG
		TRACE("_expr",5,"%d SLASH %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_DIV);
	}
    |	_expr PERCENT _expr
	{
#		ifdef DEBUG
		TRACE("_expr",6,"%d PERCENT %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_MOD);
	}
    |	PLUS _expr    	%prec STAR
	{
#		ifdef DEBUG
		TRACE("_expr",7,"PLUS %d", $2->x.num.value.i);
#		endif
		$$ = $2;
	}
    |	MINUS _expr    	%prec STAR
	{
#		ifdef DEBUG
		TRACE("_expr",7,"MINUS %d", $2->x.num.value.i);
#		endif
		$$ = op_node(OP_UMIN);
	}
    |	_expr AMPERSAND _expr
	{
#		ifdef DEBUG
		TRACE("_expr",8,"%d AMPERSAND %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_AND);
	}
    |	_expr VERTICAL _expr
	{
#		ifdef DEBUG
		TRACE("_expr",9,"%d VERTICAL %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_OR);
	}
    |	_expr UP_ARROW _expr
	{
#		ifdef DEBUG
		TRACE("_expr",10,"_expr UP-ARROW _expr ",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_XOR);
	}
    |	_expr EXCLAMATION _expr
	{
#		ifdef DEBUG
		TRACE("_expr",11,"%d EXCLAMATION %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_ORNOT);
	}
    |	TILDE _expr
	{
#		ifdef DEBUG
		TRACE("_expr",12,"TILDE _expr", $2->x.num.value.i);
#		endif
		$$ = op_node(OP_NOT);
	}
    |	_expr LEFTSHIFT _expr
	{
#		ifdef DEBUG
		TRACE("_expr",13,"%d LEFTSHIFT %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_LSH);
	}
    |	_expr RIGHTSHIFT _expr
	{
#		ifdef DEBUG
		TRACE("_expr",14,"%d RIGHTSHIFT %d",
			$1->x.num.value.i,$3->x.num.value.i);
#		endif
		$$ = op_node(OP_RSH);
	}
    |	LP _expr RP
	{
#		ifdef DEBUG
		TRACE("_expr",15,"LP %d RP", $2->x.num.value.i);
#		endif
		$$ = $2;
	}
    |	NAME
	{
	    unsigned int nt;
#	    ifdef DEBUG
	    TRACE("_expr",16,"%s", $1->name);
#	    endif
	    nt = $1->n_type;
	    if ((nt | N_EXT) == N_ABS + N_EXT) {
		$$ = num_node (nt, NULL, $1->data.type, $1->data.value);
	    } else if ((nt >= N_TEXT) && (nt <= N_BSS + N_EXT)) {
		$$ = num_node (nt, $1, $1->data.type, $1->data.value);
	    } else {
		$$ = sym_node($1);
	    }
	}
    |	INTNUM
	{
	    /* num_node's 4th parameter is a "union uval" passed BY VALUE and
	     * there is no prototype (K&R).  Handing it a bare int/double lets
	     * the caller and callee disagree about where the argument lives:
	     * on the SysV AMD64 ABI the union classifies INTEGER (its int
	     * member wins the merge) and travels in a general register, while
	     * a bare double travels in xmm0 - so every .double/.float in the
	     * source assembled to garbage.  Always build the union first. */
	    union uval uv;
	    uv.i = $1;
#	    ifdef DEBUG
	    TRACE("_expr",17,"0x%x", $1);
#	    endif
	    $$ = num_node (N_ABS, NULL, T_S_INT, uv);
	}
    |	FLOATNUM
	{
	    union uval uv;
	    uv.d = $1;			/* see the INTNUM note above */
#	    ifdef DEBUG
	    TRACE("_expr",18,"%e", $1);
#	    endif
	    $$ = num_node(N_ABS, NULL, T_DOUBLE, uv);
	}
    |	BIGNUM
	{
	    union uval uv;
	    uv.i = 0;			/* see the INTNUM note above */
#	    ifdef DEBUG
	    TRACE("_expr",19,"bad bignum 0x%x %x", $1.high, $1.low);
#	    endif
	    yyerror("number is too large for expression");
	    $$ = num_node(N_ABS, NULL, T_S_INT, uv);
	}

_esize :
	/* empty */
	{
	/* No explicit size - use default (all sizes are possible) */
	$$ = 0;
	}
    |	SIZE
	{
#	ifdef DEBUG
	TRACE("_esize",2," %ld", $1);
#	endif
	$$ = $1;
	}

_nl :
	NL
	{
		end_line();
	}

%%

/* --------------------------------------------------------------------- */

	            	/* PROGRAM SECTION */

end_statement() {
	/* Called to finish off processing the parsed statement */
#	ifdef DEBUG
	TRACE("end_statement",1,"Finished the statement");
#	endif

	clear_xnodes();

	iflag = 1;	 	/* tell lex ready for next instruction name */
	instring[0] = '\0';	/* So that lex doesn't concatenate parts of
				 * an instruction name to a residual old one
				 */
	s_errs = FALSE;		/* reset for next statement */
	s_warns = FALSE;	/* reset for next statement */
	s_unresolved = FALSE;	/* reset for next statement */
}

end_line() {
	/* if current line has errors or potential for pass2 errors... */
#	ifdef DEBUG
	TRACE("end_line",1,"Finished the line");
#	endif

	if (l_errs || l_warns || l_unresolved || mapflag) {
		/*
		 * Output source text:
		 * If there were stab directives on the source line,
		 * then stab_flag is TRUE, so source is sent to Stab
		 * Intermediate File (as well as Text/Data Int. File)
		 * If mapflag is set, write source lines for map file generation
		 */
		flush_in_line(stab_flag);

		/* if pass1 found any errors... */
		if (l_errs || l_warns) {
			err_out();	 /* then output error message and... */
			l_errs = FALSE;	 /* reset flag for next line. */
			l_warns = FALSE; /* reset flag for next line. */
		}
		l_unresolved = FALSE;	/* reset l_unresolved for next line. */
	} else {
		zinline();	/* Just throw away text of current line */
	}
	stab_flag = 0;

	/* Save current Dot as starting address for NEXT line (for accurate map generation) */
	{
		extern unsigned char Segment;
		extern unsigned int Dot[];
		extern unsigned int line_start_addr;
		line_start_addr = Dot[Segment];
	}

	lineno++;
}
