
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) stab.c 3.1 87/12/15\n";
#endif	/* lint */

#include "nd500/a.out.h"
#include "literals.h"
#include "structs.h"
#include "externals.h"

/* -------------------------- .stabs String Saving -------------------------- */

typedef char* STABSTR;

static STABSTR *first_p = NULL;
static STABSTR **curr_pp = &first_p;

/*
 *   STABSTR**     STABSTR *
 *  .---------.   .---------.
 *  | curr_pp |-->| first_p |--0      INITIALLY
 *  `---------'   `---------'
 * _________________________________________________________
 *
 *                 STABSTR *
 *                .---------.     .---------.--------------.
 *  SUBSEQUENTLY  | first_p |--.->|    .    |"first string"|
 *                `---------'  |  `----+----'--------------'
 *                             |       |
 *                 STABSTR**   |       V
 *                .---------.  |  .---------.---------------.
 *                | curr_pp |--'  |    0    |"second string"|
 *                `---------'     `---------'---------------'
 */

save_stabstr(str)
char *str;
{
    *curr_pp = (STABSTR*) malloc (sizeof(STABSTR) + strlen(str) + 1);
    **curr_pp = NULL;
    /* copy string into bytes after the NULL */
    strcpy(*curr_pp + 1, str);
    curr_pp = (STABSTR**)(*curr_pp);
    free(str);			/* free space allocated by lex */
}

/* ------------------------ .stabs String Retrieval ------------------------ */

char *
next_stabstr(p)
STABSTR *p;
{
    if (p) {
#	ifdef DEBUG
	TRACE("next_stabstr",1,"p = 0x%x",p);
#	endif
	if (*--p) {
	    p = (STABSTR *)*p;
#	    ifdef DEBUG
	    TRACE("next_stabstr",2,"return \"%s\"",(char *)(p + 1) );
#	    endif
	    return( (char *)(++p) );
	} else {
	    return (NULL);
	}
    } else if (first_p) {
#	ifdef DEBUG
	TRACE("next_stabstr",2,"return \"%s\"",(char *)(first_p+1) );
#	endif
	return((char *)(first_p + 1));
    } else {
#	ifdef DEBUG
	TRACE("next_stabstr",3,"no more stab strings");
#	endif
	return (NULL);
    }
}

/* ------------------------- SEND .stabs TO PASS 2 -------------------------- */

int
stabs(str, xn_type, xn_other, xn_desc, xn_value)
char *str;
struct xnode *xn_type;
struct xnode *xn_other;
struct xnode *xn_desc;
struct xnode *xn_value;
{
#	ifdef DEBUG
	TRACE("stabs",1,"");
#	endif
	lit_add(STABFILE, 1, "S");
	save_stabstr(str);
	put_expr (STABFILE,xn_type, T_S_INT, 1, NOT_PCREL);	/* n_type */
	clr_to_xnode(xn_type);
	put_expr (STABFILE,xn_other, T_S_INT, 1, NOT_PCREL);	/* n_other */
	clr_to_xnode(xn_other);
	put_expr (STABFILE,xn_desc, T_S_INT, 2, NOT_PCREL);	/* n_desc */
	clr_to_xnode(xn_desc);
	put_expr (STABFILE,xn_value,T_S_INT, 4, NOT_PCREL);	/* n_value */
	clear_xnodes();
	seg_info.sym_tab_entries++;
}

/* ------------------------- SEND .stabn TO PASS 2 ------------------------- */

stabn(xn_type, xn_other, xn_desc, xn_value)
struct xnode *xn_type;
struct xnode *xn_other;
struct xnode *xn_desc;
struct xnode *xn_value;
{
#	ifdef DEBUG
	TRACE("stabn",1,"");
#	endif
	lit_add(STABFILE, 1, "N");
	put_expr (STABFILE,xn_type, T_S_INT, 1, NOT_PCREL);	/* n_type */
	clr_to_xnode(xn_type);
	put_expr (STABFILE,xn_other, T_S_INT, 1, NOT_PCREL);	/* n_other */
	clr_to_xnode(xn_other);
	put_expr (STABFILE,xn_desc, T_S_INT, 2, NOT_PCREL);	/* n_desc */
	clr_to_xnode(xn_desc);
	put_expr (STABFILE,xn_value,T_S_INT, 4, NOT_PCREL);	/* n_value */
	clear_xnodes();
	seg_info.sym_tab_entries++;
}

/* ------------------------- SEND .stabd TO PASS 2 ------------------------- */

stabd(xn_type, xn_other, xn_desc)
struct xnode *xn_type;
struct xnode *xn_other;
struct xnode *xn_desc;
{
#	ifdef DEBUG
	TRACE("stabd",1,"");
#	endif
	lit_add(STABFILE, 1, "D");
	put_expr (STABFILE,xn_type, T_S_INT, 1, NOT_PCREL);	/* n_type */
	clr_to_xnode(xn_type);
	put_expr (STABFILE,xn_other, T_S_INT, 1, NOT_PCREL);	/* n_other */
	clr_to_xnode(xn_other);
	put_expr (STABFILE,xn_desc, T_S_INT, 2, NOT_PCREL);	/* n_desc */
	clear_xnodes();
	/*
	 * n_value of a .stabd is the location counter of the text segment.
	 * Every other number in the stab intermediate file comes from
	 * v_str_cvt(), which writes it in ND-500 byte order (big-endian), and
	 * mk_stab_table() reads all of them that way. So the location counter
	 * goes in as 4 big-endian bytes too, never as the host's own int.
	 */
	{
	    unsigned char dot_be[4];

	    aout_be_put32(dot_be, (uint32_t)SEG_SIZE(C_SEG));
	    lit_add(STABFILE, sizeof(dot_be), dot_be);		/* n_value */
	}
	seg_info.sym_tab_entries++;
}

/* ---------------------- Get an Integer from Pass 1 ----------------------- */

/*
 * Integer values may come as Literal Bytes (if fully resolved in Pass 1)
 * or as Expressions (which have to be resolved now).
 * Source Lines and Error Messages may be interspersed.
 */
int			/* OK=success, NOT_OK=failure */
i_get(dest, nbytes)
unsigned char *dest;		/* place to put the bytes */
int nbytes;		/* number of bytes (in case Literal Bytes) */
{
    unsigned char *p;	/* temp used to copy expression result to dest */
    char et;		/* intermediate file entry type	*/
    struct xnode *rp;	/* result node of expression	*/
    struct xnode *tp;	/* expression terminator node	*/

    /* literal bytes in an entry remaining to be read */
    static unsigned char lb = 0;

#   ifdef DEBUG
    TRACE("i_get", 1, "get %d bytes of integer (lb = %d)", nbytes, lb);
#   endif
    while (lb == 0) {
	if (!fread (&et, sizeof(char), 1, int_stream[STABFILE]))
	    return(NOT_OK);
#	ifdef DEBUG
	TRACE("i_get", 2, "et = %c (0%o)", et, et);
#	endif
	switch (et) {
	case 'M':
	    if (!fread (&lb, sizeof(lb), 1, int_stream[STABFILE]))
		return(NOT_OK);
#	    ifdef DEBUG
	    TRACE("i_get", 3, "lb = %d", lb);
#	    endif
	    break;
	case 'X':
#	    ifdef DEBUG
	    TRACE("i_get", 4, "expression", lb);
#	    endif
	    rp = resolve_exp(STABFILE, &tp);
	    if (rp) {
		if (P1_LIT(rp)) {
		    if (nbytes != tp->x.res.size) {
			return(NOT_OK);
		    } else {
			/* copy nbytes to dest */
			for (	p = v_str_cvt(T_S_INT, nbytes, &(rp->x.num));
				nbytes--;
				*dest++ = *p++ );
			return (OK);
		    }
		} else {
		    user_error("stab argument must be defined");
		    return (OK);
		}
	    } else {
		return(NOT_OK);
	    }
	case 'S':
#	    ifdef DEBUG
	    TRACE("i_get", 7, "source line", lb);
#	    endif
	    p2_src(STABFILE);
	    continue;
	default:
	    /* bad stab intermediate file entry type */
	    return(NOT_OK);
	}
    }	/* if lb == 0 then try again for expression or literal bytes */

    if ((lb >= nbytes) &&
	(nbytes == fread(dest, 1, nbytes, int_stream[STABFILE]))) {
	lb -= nbytes;
#	ifdef DEBUG
	TRACE("i_get", 9, "new lb = %d", lb);
#	endif
	return (OK);
    } else {
	return(NOT_OK);
    }
}

/* --------------------- Form stab Symbol Table Entries ------------------- */

int32_t
mk_stab_table(stroff, obj_fptr)
int32_t stroff;	/* string table offset to start with (32-bit for portability) */
FILE *obj_fptr;
{
    struct nlist stab;
    char stab_type;		/* read type of stab 'S' 'N' or 'D' */
    unsigned char desc_be[2];	/* n_desc as it is in the intermediate file */
    unsigned char value_be[4];	/* n_value as it is in the intermediate file */
    char *stabstr = NULL;	/* Points to saved .stabs string */

#   ifdef DEBUG
    TRACE ("mk_stab_table", 1, "make stab table");
#   endif
    while (i_get(&stab_type, sizeof(stab_type))) {
#	ifdef DEBUG
	TRACE ("mk_stab_table", 2, "reading stab %c", stab_type);
#	endif
	if (!i_get(&stab.n_type, sizeof(stab.n_type)))		/* expr1 */
	    crash_error("mk_stab_table(): can't get stab.n_type");
	if (!i_get(&stab.n_other, sizeof(stab.n_other)))	/* expr2 */
	    crash_error("mk_stab_table(): can't get stab.n_other");
	/*
	 * n_desc and n_value are in ND-500 byte order (big-endian) in the
	 * intermediate file: v_str_cvt() for expressions, stabd() for the
	 * location counter. Read them as bytes and turn them into numbers.
	 */
	if (!i_get(desc_be, sizeof(desc_be)))			/* expr3 */
	    crash_error("mk_stab_table(): can't get stab.n_desc");
	/*
	 * All stab entries have an n_value: stabs, stabn have explicit
	 * expr4, stabd has implicit location counter value sent by Pass 1.
	 */
	if (!i_get(value_be, sizeof(value_be)))			/* expr4 */
	    crash_error("mk_stab_table(): can't get stab.n_value");
	stab.n_desc = (short)aout_be_get16(desc_be);
	stab.n_value = aout_be_get32(value_be);

	switch (stab_type) {
	case 'S':			/* .stabs */
	    stab.n_un.n_strx = stroff;	/* offset of string in string table */
	    stroff += strlen (stabstr = next_stabstr(stabstr)) + 1;
	    break;
	case 'D':			/* .stabd */
	case 'N':			/* .stabn */
	    stab.n_un.n_strx = 0;
	    break;
	default:
	    crash_error("mk_stab_tab(): bad intfile stab type \\0%o",stab_type);
	}
	/*
	 * Write the stab entry in disk format: 12 bytes, no n_hash, every
	 * field big-endian like the symbols of mk_symbol_table() and as
	 * nd500-ld reads them (aout_unpack_nlist).
	 */
	{
	    struct nlist_ondisk disk_stab;
	    disk_stab.n_strx = stab.n_un.n_strx;
	    disk_stab.n_type = stab.n_type;
	    disk_stab.n_other = stab.n_other;
	    disk_stab.n_desc = stab.n_desc;
	    disk_stab.n_value = stab.n_value;
#ifdef DEBUG_STAB
	    fprintf(stderr, "[AS-DEBUG] Writing stab: type=%c strx=%d n_type=0x%02x n_value=0x%08x (disk_size=%d)\n",
		    stab_type, disk_stab.n_strx, disk_stab.n_type, disk_stab.n_value, NLIST_SIZE);
#endif
	    {
		unsigned char stabbuf[AOUT_NLIST_DISK_SIZE];

		aout_pack_nlist(stabbuf, &disk_stab);
		fwrite(stabbuf, AOUT_NLIST_DISK_SIZE, 1, obj_fptr);
	    }
	}
    }
#   ifdef DEBUG
    TRACE ("mk_stab_table", 3, "finished: new stroff = %d", stroff);
#   endif
    return (stroff);	/* indicates final size of string table */
}
