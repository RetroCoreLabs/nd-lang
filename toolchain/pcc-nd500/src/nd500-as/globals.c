
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) globals.c 3.1 87/12/15\n";
#endif	/* lint */

/* =========================== GLOBAL VARIABLES =========================== */

#include "literals.h"
#include "structs.h"

/* -------------------------- Intermediate Files -------------------------- */

FILE	*int_stream [NR_INT_FILES];	/* intermediate file pointers */
char	*intfilename[NR_INT_FILES];	/* intermediate file names */
int	if_nr;				/* Current intermediate file number.
					 * TXTFILE, DATFILE, RETXTFILE etc.
					 */

/* ----------------------------- Input Files ------------------------------ */

char	**in_file_names;	/* names of files being assembled */
char	nr_in_files;		/* number of files for assembly */
char	*infilename;		/* name of current input file */
FILE	*infile;		/* pointer to current input file */

/* ----------------------------- Output file ------------------------------ */

char	*otfn__outfilename = "a.out";	/* name of current object file */

/* ----------------- Current Source Line Text and Line Nr ----------------- */

char	in_line[LINESIZE];
char	*inlnp__in_line_p = in_line;
int	lineno;

/* ---------------------- Current parsed instruction ---------------------- */

struct pdin__parsed_instr instr = { 0, 0, 0, NULL };

/* ----------------------------- Parser Flags ----------------------------- */

int l_errs = FALSE;	/* Flag between yyerror() and end_line(), tells
			 * if there is a pass1 error in current line.
			 */
int l_warns = FALSE;	/* Flag between yywarns() and end_line(), tells
			 * if there is a pass1 warning in current line.
			 */
int l_unresolved =FALSE;/* Flag between pexpr() and end_line(), tells of
			 * potential for a pass2 error in current line.
			 */
int s_errs = FALSE;	/* Flag between yyerror() and end_statement(), tells
			 * if there is a pass1 error in current statement.
			 */
int s_warns = FALSE;	/* Flag between yywarns() and end_statement(), tells
			 * if there is a warning for the current statement.
			 */
int s_unresolved =FALSE;/* Flag between expression processing and
			 * end_statement(), tells of potential for a pass2
			 * error in the current statement.
			 */

/* -------------- Pass 1 Supplies Size of Segments to Pass 2 -------------- */

struct segmentation_info seg_info;

/* ------------------- Assembler Run-time Option Flags -------------------- */

int	silent = FALSE;
int	savelabels = FALSE;
int	unlim_errs = FALSE;
int	mapflag = FALSE;	/* -am: generate map file */
FILE	*mapfd = NULL;		/* map file descriptor */
char	*c_source_file = NULL;	/* Current C source file (from N_SOL stab) */
int	c_source_line = 0;	/* Current C source line (from N_SLINE stab) */

/* ---------------- Location Counters and Current Segment ----------------- */

unsigned char Segment = T_SEG;

unsigned int Dot[3] =
{
/*  segment  |  location counter |
-------------+-------------------|
    T_SEG    */		0,	/*
    D_SEG    */		0,	/*
    B_SEG    */		0	/*
-------------'------------------*/
};

/* Address at the start of current source line (for accurate map generation) */
unsigned int line_start_addr = 0;

unsigned char N_type[3] =
{
/*  segment  |  location counter |
-------------+-------------------|
    T_SEG    */      N_TEXT,	/*
    D_SEG    */      N_DATA,	/*
    B_SEG    */      N_BSS	/*
-------------'------------------*/
};
