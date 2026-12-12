
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) utility.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"
#include "externals.h"

/*============================== DESCRIPTION =================================
| Function: int plbit(n)
|           int prbit(n)
|   Returns position of the leftmost/rightmost 1-bit of a 4-byte sized value n.
| Notes:
|   May be called with an int, unsigned int, long, unsigned long (or any
|   variable that is 4 bytes long) as the input parameter.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   n           : Any 4-byte value, may be 0
| Output:
|   none.
| Return:
|   int         : 0-31: Position of left/right -most 1-bit (0=lsb, 31=msb)
|               :  -1 : If none of the bits were set (ie: n == 0)
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
|   none.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-09-11  | Ian H James      | Created.
|   1.1    | 1984-11-12  | Ian H James      | plbit: "pos--" not "pos++"
`----------'-------------'------------------'-------------------------------*/
int		/* Position of leftmost 1-bit (0 - 31, -1 if none) */
plbit(n)
int n;		/* Input bit pattern */
{
	int pos = 31;
	if (n) {
		while (n > 0) {
			n <<= 1;
			pos--;
		}
		return (pos);
	} else {
		return (-1);
	}
}

int		/* Position of rightmost 1-bit (0 - 31, -1 if none) */
prbit(n)
unsigned int n;	/* Input bit pattern */
{
	int position = 0;
	if (n) {
		n &= ~(n-1);	/* select rightmost 1-bit */
		while (n >>= 1) position++;
		return (position);
	} else {
		return (-1);
	}
}

nr_bits_set(mask)
unsigned int mask;
{
	int c;

	for (c=0 ; mask ; mask >>= 1) {
		if (mask & 1) c++;
	}
	return(c);
}

/*
 * Output n bytes of a evaluated expression to the data or text segment:
 * If the final value is known in pass 1, then n bytes as a literal.
 * Else the expression is passed to pass 2.
 */
put_value(file_nr,xn_p,vtype,n)
int file_nr;		/* Which intermediate file TXTFILE or DATFILE */
struct xnode *xn_p;	/* xnode containing evaluated expression */
int vtype;		/* Type of value T_S_INT to T_DOUBLE */
int n;			/* Number of bytes to issue */
{
	if (xn_p->n_type < N_BSS) {
		/* Send an n byte long representation of the value */
#		ifdef DEBUG
		TRACE("put_value",1,"literal 0x%x", xn_p->x.num.value.i);
#		endif
		lit_add(file_nr, n, v_str_cvt(vtype, n, &(xn_p->x.num)));
	} else {
		/* send expression to intermediate file */
#		ifdef DEBUG
		TRACE("put_value",2,"bss (expr) n_type = 0x%x",
			xn_p->n_type);
#		endif
		xpr_add (file_nr, xn_p);

		xpr_end (file_nr, vtype, n, NOT_PCREL);
	}
}

put_reloc(file_nr, reloc, address, pcrel, n)
int file_nr;		/* intermediate file number RETXTFILE or REDATFILE */
struct symtab *reloc;	/* symbol to relocate with */
int address;		/* address within segment of data being relocated */
int pcrel;		/* PCREL if this is a possibility, else NOT_PCREL */
int n;			/* size of relocated data: 1=byte, 2=half, 4=word */
{
	struct rldt__relocation_datum rd;
#	ifdef DEBUG
	TRACE("put_reloc",1,
		"file_nr = %d, reloc=%s, address=0x%x, pcrel=%d, n = %d",
		file_nr, reloc->name, address, pcrel, n);
#	endif

	rd.r_address = address;
	rd.r_length = n >> 1;
	rd.symtab_ptr = reloc;
	rd.pcrel_poss = pcrel;
	rel_add(file_nr, &rd);
}

put_xnode_list (file_nr, end_xn_p, vtype, n, pcrel)
int file_nr;		/* intermediate file number TXTFILE or DATFILE */
struct xnode *end_xn_p;	/* last xnode of expression */
int vtype;		/* type of result T_S_INT to T_DOUBLE */
int n;			/* size of result (number of bytes) */
int pcrel;		/* terminator flags pcrel if TRUE */
{
	struct xnode *xn_p;

	/*
	 * Put all nodes from first node to xn_p, plus terminator
	 * to file_nr's intermediate file.
	 */
#	ifdef DEBUG
	TRACE("put_xnode_list",1,"end with n_type 0x%x", end_xn_p->n_type);
#	endif
	for (xn_p = next_xnode(NULL);	/* from the first xnode */
	     xn_p != end_xn_p;		/* while not the last xnode */
	     xn_p = next_xnode(xn_p) )
	{
#		ifdef DEBUG
		TRACE ("put_xnode_list",2,"n_type 0x%x, i = 0x%x",
			xn_p->n_type, xn_p->x.num.value.i);
#		endif
		xpr_add (file_nr, xn_p);
	}
#	ifdef DEBUG
	TRACE ("put_xnode_list",3,"n_type 0x%x, i = 0x%x",
		end_xn_p->n_type, end_xn_p->x.num.value.i);
#	endif
	xpr_add (file_nr, end_xn_p);
#	ifdef DEBUG
	TRACE ("put_xnode_list",4,"restype = 0x%x, size = %d", vtype, n);
#	endif
	xpr_end (file_nr, vtype, n, pcrel);
}

/*
 * Send expression to pass 2, as literal or expression, depending on whether
 * it has been fully evaluated yet.
 * Also send any relocation necessary.
 * Increment the appropriate segment's size.
 */

put_expr (file_nr,xn_p,vtype,n, pcrel)
int file_nr;		/* Which intermediate file TXTFILE or DATFILE */
struct xnode *xn_p;	/* last xnode of expression */
int vtype;		/* Type of value T_S_INT to T_DOUBLE */
int n;			/* Size of result in bytes */
int pcrel;		/* expression flagged as pcrel in terminator if TRUE */
{
	if (C_SEG == B_SEG) {
	    yyerror("cannot initialise bss segment");
	    return;
	}
	if (P1_LIT(xn_p)) {
#      	    ifdef DEBUG
	    TRACE("put_expr",1,"is P1_LIT");
#	    endif
	    /* 
	     * If the value is relocatable, then relocate it.
	     * Local Displacements must not be relocated.
	     * Non-Local Displ.s not processed here since not yet evaluated.
	     * Don't attempt to relocate a ".stab" expression.
	     */
	    if (xn_p->rel_p && !pcrel && (file_nr != STABFILE) ) {
		/* -- Non-Local Displacements will not be evaluated here yet */
#		ifdef DEBUG
		TRACE("put_expr",2,"is relocatable");
#		endif
		put_reloc(file_nr+IRELS, xn_p->rel_p, SEG_SIZE(C_SEG),NOT_PCREL,n);
	    }
	    put_value (file_nr, xn_p, vtype, n);
	} else {
	    /* (No relocation issued - pass2 will do this) */
#	    ifdef DEBUG
	    TRACE("put_expr",3,"must output xnode list");
#  	    endif
	    put_xnode_list (file_nr, xn_p, vtype, n, pcrel);
	    /*
	     * Flag current input line may generate error in Pass 2.
	     */
	    l_unresolved = TRUE;
	}
	if (file_nr == TXTFILE) {
	    INC_SEG(T_SEG, n);
	} else if (file_nr == DATFILE) {
	    INC_SEG(D_SEG, n);
	}
}


#ifdef DEBUG

int allocated = 0;

#undef calloc
char *
Calloc(x, y, f, l)
unsigned x, y;
char *f;
int l;
{
    TRACE ("calloc",1,
	   "calloc(%d,%d) in \"%s\"(%d), line %d\t=> sbrk(0) = (%d)\n",
	   x, y, f, l, lineno, sbrk(0));
    allocated += (x * y);
    return((char *)calloc(x,y));
}

#undef malloc
char *
Malloc(x, f, l)
unsigned x;
char *f;
int l;
{
	TRACE ( "malloc", 1,
		"malloc(%d) in \"%s\"(%d), line %d\t=> sbrk(0) = %d\n",
		x, f, l, lineno, sbrk(0));
	allocated += x;
	return ((char *)malloc(x));
}


char *
Strdup(s, f, l)
char *s;
char *f;
int l;
{
	char *strdup();

    TRACE("strdup",1,
	  "strdup(%s) in \"%s\"(%d), line %d\t=> sbrk(0) = %d\n",
	  s, f, l, lineno, sbrk(0));
	allocated += (strlen(s) + 1);
	return ((char*)strdup(s));
}
#endif

#undef strdup
#undef malloc
/*
 * The following definition of strdup was stolen by Ian James from
 * ~norsk/n5/usr/src/bin/as/utility.c on 1985-06-14.
 */
/*
 * strdup - added by stevem for compilation on true 4.2BSD systems , as
 * it is only available on XENIX.
 *
 * Entry from XENIX manual :
 *
 * char *strdup(s);
 * char *s;
 *
 * strdup creates a copy of s in static memory ( obtained from sbreak(3)).
 * strdup returns NULL if s is NULL, thus preserving the difference between
 * an empty and a null string.  strdup returns NULL if there was insufficient
 * memory to hold the duplicate string.
 *
 * Implementation :
 *
 * We use the heap ( via malloc() ) instead of sbreak().
 * Otherwise, self-evident.
 */
char *strdup(s)
char *s;
{
	char *new = s ;

	if ( new )
	{
		new = (char *)malloc( strlen(s) + 1 );
		if ( new )
			strcpy( new, s );
	}
	return( new );
}
