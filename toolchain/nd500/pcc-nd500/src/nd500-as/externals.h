
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 *
 * static char *sccsid = "@(#) Release 3 NDIX    @(#) externals.h 3.1 87/12/15"
 */

/* ------- EXTERN DECLARATIONS - common to the whole of the assembler ------- */

#include <stdio.h>
#include "structs.h"

/* --------------------------- Intermediate Files --------------------------- */

extern FILE	*int_stream[];		/* intermediate file descriptors */
extern char	*intfilename[];		/* intermediate file names */
extern int	if_nr;			/* Current int. file number,
					 * TXTFILE, DATFILE, RTXTFILE etc.
					 */

/* ------------------------------ Input Files ------------------------------- */

extern char	**in_file_names;	/* names of files being assembled */
extern char	nr_in_files;		/* number of files for assembly */
extern char	*infilename;		/* name of current input file */
extern FILE	*infile;		/* pointer to current input file */

/* ------------------------------ Output Files ------------------------------ */

extern char	*otfn__outfilename;	/* name of current object file */

/* ------------------ Current Source Line Text and Line Nr ------------------ */

extern char	in_line[];
extern char	*inlnp__in_line_p;
extern int	lineno;

/* ------------- Instruction, Operand Template and Code Tables -------------- */

extern struct instr	instr_tab[];
extern unsigned int	oprnd_tab[];
extern unsigned short	code_tab[];

/* -------------- Current parsed instruction and operand list --------------- */

extern struct pdin__parsed_instr instr;		/* current instruction */
extern struct pdop__parsed_operand *ops_list;	/* current operand list */

/* ------------------------------ Error Flags ------------------------------- */

extern int l_errs;	/* Flag between yyerror() and end_line() tells
			 * if there is a pass1 error in current line
			 */
extern int l_warns;	/* Flag between yywarns() and end_line() tells
			 * if there is a pass1 warning in current line
			 */
extern int l_unresolved;/* Flag between pexpr() and end_line(), tells of
			 * potential for a pass2 error in current line.
			 */
extern int s_errs;	/* Flag between yyerror() and end_statement() tells
			 * if there is a pass1 error in current statement.
			 */
extern int s_warns;	/* Flag between yywarns() and end_statement() tells
			 * if there is a pass1 warning in current statement.
			 */
extern int s_unresolved;/* Flag between expression processing and
			 * end_statement(), tells of potential for a pass2
			 * error in the current statement.
			 */

/* --------------------- Number of Errors and Warnings ---------------------- */

extern int	nrerrs;		/* count of errors */
extern int	nrwarns;	/* count of warnings */

/* ------------------- Values set by Pass1, used by Pass2 ------------------- */

extern struct segmentation_info seg_info;

/* --------------------------- Command Line Flags --------------------------- */

extern int	silent;
extern int	savelabels;
extern int	unlim_errs;	/* set with -E for acceptance testing */
extern int	mapflag;	/* -am: generate map file */
extern FILE	*mapfd;		/* map file descriptor */
extern char	source_string[];	/* source line buffer from errors.c */
extern char	*c_source_file;	/* Current C source file (from N_SOL stab) */
extern int	c_source_line;	/* Current C source line (from N_SLINE stab) */

/* ------------------------------- FUNCTIONS -------------------------------- */

extern struct symtab *next_nlist_sym();	/* find next symbol for symbol table */
extern struct symtab *lookup();		/* find/create symbol */
extern struct instr *ilookup();		/* find instruction */

extern unsigned char *to_char_p();	/* convert uval to n characters    */
extern char *savename();		/* mallocs space to store a string */
extern char *next_stabstr();		/* next of saved ".stabs" strings */
extern struct xnode *resolve_exp();	/* evaluate an expression */

/* --------------------------- Functions in Pass2 --------------------------- */

extern long make_symbol_table();	/* construct the a.out symbol table */
extern unsigned char *v_str_cvt();	/* byte string version of typed value */

/* ---------------------------- Expression Nodes ---------------------------- */

extern struct xnode *num_node();	/* add numeric xnode */
extern struct xnode *sym_node();	/* add symbolic xnode */
extern struct xnode *op_node();		/* perform op or add op xnode */

extern struct xnode *new_xnode();	/* add xnode to end */
extern struct xnode *disp_xnode();	/* dispose of last xnode */
extern struct xnode *last_xnode();	/* last xnode */
extern struct xnode *prev_xnode();	/* penultimate xnode */
extern struct xnode *next_xnode();	/* to sequence through xnode list */

/* --------------------------- Memory Allocation ---------------------------- */

#undef strdup
extern char *strdup();			/* duplicate string in allocated mem. */
#ifdef DEBUG
	extern char *Malloc();
	extern char *Calloc();
	extern char *Strdup();
	extern int allocated;
#endif

/* --------------------- Location Counter and Segments ---------------------- */

extern unsigned char Segment;		/* Current Segment         */
extern unsigned int Dot[];		/* Location Counters       */
extern unsigned char N_type[];		/* N_TYPEs of each Segment */

/* ------------------------- Messages (errors.c) ----------------------------- */

/* printf-style; variadic so a pointer argument keeps its full width. */
extern void yyerror(const char *fmt, ...);
extern void yywarn(const char *fmt, ...);
extern void warn_msg(const char *fmt, ...);
extern void fatal_msg(const char *fmt, ...);
extern void crash_error(const char *fmt, ...);
