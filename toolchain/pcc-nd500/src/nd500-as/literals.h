
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 *
 * static char *sccsid = "@(#) Release 3 NDIX    @(#) literals.h 3.1 87/12/15"
 */

/* ------------------- LITERALS FOR THE WHOLE ASSEMBLER -------------------- */

#include <stdio.h>

#include "../include/nd500/a.out.h"	/* "a.out" format structures and literals */

/* ---------------------------- GENERAL PURPOSE ---------------------------- */

#define TRUE	1
#define FALSE	0

#define PCREL		1	/* if relocation is pc relative */
#define NOT_PCREL	0	/* if relocation is not pc relative */

#define OK	1	/* Successful return status */
#define NOT_OK	0	/* Unsuccessful return status */

#define BSS		2

/*
 * Maximum and Minimum macros. Beware of side effects !
 */
#define MAX(x,y)	((x) > (y) ? (x) : (y) )
#define MIN(x,y)	((x) < (y) ? (x) : (y) )

/* ----------------------------- INSTRUCTIONS ------------------------------ */

#define LINSTR	20	/* max nr. characters in instruction name */

/*
 * Data Type Specifier (DTS) prefix - bit positions.
 */
#define D_BI	0x01	/* bit */
#define D_BY	0x02	/* byte */
#define D_H	0x04	/* halfword */
#define D_W	0x08	/* word */
#define D_F	0x10	/* float */
#define D_D	0x20	/* double */

#define D_MASK  0x3f	/* Mask for all the DTS bits */

#define R_N	0x40	/* Register number prefix is required */
#define R_1	0x80	/* Register number prefix is required and must be 1 (W1 SEND) */

#define LINESIZE	2048	/* max size of assembler source line input */

/* -------------------------------- SYMBOLS -------------------------------- */

#define NHASH		1024	/* size of symbol hash table */

#define NAMESIZE	32	/* characters of significance in a name */

/* ------------------------------ EXPRESSIONS ------------------------------ */

/*
 * Numeric Value Types.
 * (Must be contiguous from zero in this order - they index into arrays)
 */
#define T_S_INT		0	/* Signed Integral Values   */
#define T_FLOAT		1	/* Single precision Real Values */
#define T_DOUBLE	2	/* Double precision Real Values */
#define T_YIELDED	3	/* The type yielded by the expression */

#define N_TYPS		3	/* Number of (defined) Numeric Types */

/*
 * Operators.
 * (Must be contiguous from zero in this order - they index into an array)
 */
#define OP_ADD		0	/* addition */
#define OP_SUB		1	/* subtraction */
#define OP_MUL		2	/* multiplication */
#define OP_DIV		3	/* division */
#define OP_MOD		4	/* modulo */
#define OP_AND		5	/* bitwise and */
#define OP_OR		6	/* bitwise or */
#define OP_XOR		7	/* bitwise exclusive or */
#define OP_ORNOT	8	/* bitwise or not */
#define OP_RSH		9	/* logical right shift */
#define OP_LSH		10	/* logical left shift */
#define OP_UMIN		11	/* unary minus (2s comp.) */
#define OP_NOT		12	/* bitwise not */

#define N_OPS		13	/* number of operators */

#define OP_EQ		13	/* special operator terminates expression */

/* Is an operator binary?
 * OP_UMIN must be the first unary operator in the list above.
 */
#define IS_BINARY(operator)	(operator < OP_UMIN)

/*
 * Is an RPN expression list pointed to by x an absolute value in pass 1 ?
 *  ie: x points to a numeric node with n_type == N_ABS [+N_EXT].
 *  (x must not be NULL)
 */
#define P1_ABS(x)	(((x)->n_type | N_EXT) == N_ABS+N_EXT)

/*
 * Is an RPN expression at x suitable for generating a literal value in pass 1 ?
 *  ie: The value is known, and it does not have a N_BSS [+N_EXT] n_type.
 *  (x must not be NULL)
 */
#define P1_LIT(x)	(((x)->n_type >=N_ABS) && ((x)->n_type < N_BSS))

/*
 * Does an RPN expression list pointed to by x have a value in pass 1 ?
 *  ie: x points to a numeric node with defined value. (x must not be NULL)
 */
#define P1_VAL(x)	(((x)->n_type >=N_ABS) && ((x)->n_type <=N_BSS+N_EXT))

#define SZ_X_STACK	10	/* RPN Expression evaluation Stack size */

/* --------------------------- OPERAND DATA PARTS -------------------------- */

/*
 * Data Part Length Specifiers (DPLSs) - Bit positions
 */
#define O_SS	0x1	/* short (6 bit) size	(:s) */
#define O_BS	0x2	/* byte size		(:b) */
#define O_HS	0x4	/* halfword size	(:h) */
#define O_WS	0x8	/* word size	  (:w or :f) */
#define O_DS	0x10	/* double size		(:d) */

#define O_DPLS	0x1f	/* mask for all DPLSs */
#define N_DPLS	5	/* number of DPLSs */

/*
 * Size in bytes of a DPLS ?  - is zero for O_SS (:s)
 */
#define O_SIZE(sz) (sz >> 1)

/* ----------------------------- OPERAND TYPES ----------------------------- */

/*
 * Operand Types - Bit positions
 */
#define O_LOC		0x20	/* Local */
#define O_LOCPI		0x40	/* Local Post-Indexed */
#define O_LOCIND	0x80	/* Local Indirect */
#define O_LIP__O_LOCINDPI	0x100	/* Local Indirect Post-Indexed */
#define O_REC		0x200	/* Record */
#define O_PRE		0x400	/* Pre-Indexed */
#define O_ABS		0x800	/* Absolute */
#define O_ABSPI		0x1000	/* Absolute */
#define O_CON		0x2000	/* Constant */
#define O_REG		0x4000	/* Register */
#define O_DES		0x8000	/* Descriptor */
#define O_ALT		0x10000	/* Alternative */
#define O_DIR		0x20000	/* Direct */

#define N_OTYPS		13

/*
 * Special bits in Operand Template
 */
#define O_DISP	0x40000 /* Direct Operand is a displacement */
#define O_REP	0x80000	/* Applies to 0 or more operands (eg: "call" etc.) */

/*
 * Masks for various Operand Type categories
 */
#define O_ALL	0x3ffe0	/* all operand types */
#define O_GEN	0x1ffe0	/* general (non-direct) types */
#define O_BASIC	0x07fe0	/* basic types (general without prefixes) */
#define O_ADDR	0x01fe0 /* addressable basic types (basic without reg/const) */
#define O_DEST	0x1dfe0	/* writable general types (general without constant) */

/* ------------------------- OPERAND ADDRESS CODES ------------------------- */

#define ADDR_SPEC_MAX	3	/* max length of operand address specifier */

/* -------------------------------- ERRORS --------------------------------- */

#define ERRLIM	30	/* Maximum number of errors messages to be displayed */

/*
 * Returned values from pass2()
 */
#define NO_ERROR	0	/* Ok - succeeded! */
#define USER_ERROR	1	/* Incorrect Assembler input */
#define IO_ERROR	2	/* File accessing faults */

/* -------------------- LOCATION COUNTERS and SEGMENTS --------------------- */

#define C_SEG		Segment
#define T_SEG		0
#define D_SEG		1
#define B_SEG		2

/***************************************
*       Set the Current Segment        *
***************************************/
#define SET_SEG(seg)	(if_nr = (Segment=(seg))==T_SEG ? TXTFILE : DATFILE)

/***************************************
*      Determine a Segment's Size      *
***************************************/
#define SEG_SIZE(seg)	(Dot[seg])

/***************************************
* Advance a Segment's Location Counter *
***************************************/
#define INC_SEG(seg,x)	(Dot[seg] += (x))

/***************************************
*  N_TYPE of a Label within a Segment  *
***************************************/
#define SEG_N_TYPE(seg)	N_type[seg]

/* -------------------------- INTERMEDIATE FILES --------------------------- */

#define TXTFILE		0   /* must be		*/
#define DATFILE		1   /* contiguous	*/
#define STABFILE	2   /* for "intfiles.c"	*/
#define RETXTFILE	3
#define REDATFILE	4

/* add IRELS to DATFILE or TXTFILE for corresonding relocation intermediate file */
#define IRELS		RETXTFILE - TXTFILE

#define NR_INT_FILES	5	/* text, data, t_rel, d_rel and stab */

/*
 * Record types for text and data Intermediate Files.
 */
#define MACHINE_CODE	'M'	/* Literal bytes */
#define RELOCATABLE	'R'	/* Relocation */
#define SOURCE_CODE	'S'	/* Assembler source line string */
#define ERROR		'E'	/* Error message string */
#define   FATAL		  'F'	/*   Fatal error message */
#define   WARNING	  'W'	/*   Non-Fatal error message */
#define EXPRESSION	'X'	/* RPN Expression */

/* -------------------- For Checking Memory Allocation --------------------- */

#ifdef DEBUG
# define malloc(x) Malloc(x, __FILE__, __LINE__)

# define strdup(a) Strdup(a, __FILE__, __LINE__)

# define calloc(a, b) Calloc(a, b, __FILE__, __LINE__)
#endif

/* ---------------------- END OF LITERAL DEFINITIONS ----------------------- */
