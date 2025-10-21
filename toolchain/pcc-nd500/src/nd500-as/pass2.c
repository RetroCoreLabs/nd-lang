
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) pass2.c 3.1 87/12/15\n";
#endif	/* lint */

/*
 *	Pass2 of the ND500 assembler - produces a.out from /tmp/as*
 */
#include <stdio.h>
#include "literals.h"
#include "structs.h"
#include "externals.h"

#define	FINISHED	-1

static struct exec	hdr;

/*	Object file pointer	*/
FILE	*obj_fptr;

pass2()
{
	long str_tab_size;
	long mk_symbol_table();

	/*	Open object file for writing.  Build header file
	*	and write to the object file.
	*/
	opn_obj_file();

	mk_header();

	/*
	*	Output Text file to a.out file.
	*/
#	ifdef DEBUG
	TRACE("pass2",1,"Rewind intermediate text file");
#	endif
	if (rewind_int_file(TXTFILE)) {
		proc_int_file(TXTFILE);
	}

	/*
	*	Output Data file to a.out file.
	*/

#	ifdef DEBUG
	TRACE("pass2",2,"Rewind intermediate data file");
#	endif

	if (rewind_int_file(DATFILE)) {
		proc_int_file(DATFILE);
	}
	/*
	*	Output Relocatable text file to a.out file.
	*/
#	ifdef DEBUG
	TRACE("pass2",3,"Rewind intermediate relocatable text file");
#	endif
	fflush(int_stream[RETXTFILE]);
	if (rewind_int_file(RETXTFILE)) {
		proc_rel_file(RETXTFILE);
	}
	/*
	*	Output Relocatable data file to a.out file.
	*/
#	ifdef DEBUG
	TRACE("pass2",4,"Rewind intermediate relocatable data file");
#	endif
	fflush(int_stream[REDATFILE]);
	if (rewind_int_file(REDATFILE)) {
		proc_rel_file(REDATFILE);
	}
	/*
	*	write symbol table to a.out and determine size of string table
	*	(the minimum size of the string table is 4)
	*/
	str_tab_size = mk_symbol_table();
	fflush(int_stream[STABFILE]);
	if (rewind_int_file(STABFILE)) {
		str_tab_size = mk_stab_table(str_tab_size, obj_fptr);
	}

#	ifdef DEBUG
	TRACE("pass2",5,"form string table of size %d.",str_tab_size);
#	endif
	mk_string_table(str_tab_size);

	/*	Close the output file and then exit.
	*/
#	ifdef DEBUG
	TRACE("pass2",6,"Close the object file %s", otfn__outfilename);
#	endif

	/* Close map file */
	if (mapflag && mapfd) {
#		ifdef DEBUG
		TRACE("pass2",7,"Close the map file");
#		endif
		fclose(mapfd);
		mapfd = NULL;
	}

	fclose (obj_fptr);
	return(p2_end());
}

/* -------------------------- opn_obj_file() -------------------------------- */

/*
 *	Open the a.out file for write.  Check for any open error and then 
 *	get its file pointer.
 */

opn_obj_file()
{
	obj_fptr = fopen(otfn__outfilename, "w");
#	ifdef DEBUG
	TRACE("opn_obj_file",1,"Object file pointer = %d", obj_fptr);
#	endif
	if (obj_fptr == NULL) {
		fatal_msg("Can't open file %s for writing\n",otfn__outfilename);
		otfn__outfilename = NULL;	/* prevent removal */
		as_abort(2);
	}

	/* Create map file if -am flag set */
	if (mapflag) {
		char *mapname = malloc(strlen(otfn__outfilename) + 5);
		if (!mapname) {
			crash_error("Can't allocate memory for map filename");
		}
		strcpy(mapname, otfn__outfilename);

		/* Remove existing extension */
		char *dot = strrchr(mapname, '.');
		if (dot) *dot = '\0';

		/* Add .map extension */
		strcat(mapname, ".map");

		mapfd = fopen(mapname, "w");
		if (!mapfd) {
			crash_error("Can't create map file %s", mapname);
		}

		/* Write header */
		fprintf(mapfd, "; Map file for %s\n", otfn__outfilename);
		fprintf(mapfd, "; Format: filename:line -> address (octal)\n");
		fprintf(mapfd, ";\n");

#		ifdef DEBUG
		TRACE("opn_obj_file",2,"Created map file: %s", mapname);
#		endif

		free(mapname);
	}
}

putobj(ptr, sz, n)
char *ptr;
int sz;
int n;
{
    if (fwrite(ptr, sz, n, obj_fptr) != n) {
	crash_error("%s: write error", otfn__outfilename);
    }
}

/* --------------------------- mk_header() --------------------------------*/


mk_header()
{
#   ifdef DEBUG
    TRACE("mk_header",1,"Build the a.out header");
#   endif

    hdr.a_magic  = IMAGIC;

    /* pad all segments to even nr. bytes - for DMA etc */
    hdr.a_text   = (SEG_SIZE(T_SEG) + 1) & ~1;
    hdr.a_data   = (SEG_SIZE(D_SEG) + 1) & ~1;
    hdr.a_bss    = (SEG_SIZE(B_SEG) + 1) & ~1;

    hdr.a_syms   = seg_info.sym_tab_entries * sizeof(struct nlist);
    hdr.a_entry  = 4;
    hdr.a_trsize = seg_info.rel_items[TXTFILE] *
                   sizeof(struct relocation_info);
    hdr.a_drsize = seg_info.rel_items[DATFILE] *
                   sizeof(struct relocation_info);

    putobj((char *)&hdr, sizeof(hdr), 1);

#   ifdef DEBUG
    TRACE("mk_header",2,"a_magic=%x, a_text=%x, a_data=%x, a_bss=%x",
           hdr.a_magic, hdr.a_text, hdr.a_data,hdr.a_bss);
    TRACE("mk_header",3,"a_syms=%x, a_entry=%x, a_trsize=%x, a_drsize=%x",
           hdr.a_syms, hdr.a_entry, hdr.a_trsize, hdr.a_drsize);
#   endif
}

/* ----------------------- rewind_int_file(file_name) ------------------------*/
	
rewind_int_file(file_nr)
int file_nr;
{
	char c;

#	ifdef DEBUG
	TRACE("rewind_int_file",1,"file_nr = %d", file_nr);
#	endif
	fclose (int_stream[file_nr]);

	/* Re-open for reading after pass1 is completed */
	if ( !(int_stream[file_nr] = fopen(intfilename[file_nr], "r")) ) {
	    fatal_msg("Can't read temporary file %s\n",intfilename[file_nr]);
	    as_abort(2);
	}
#	ifdef DEBUG
	TRACE("rewind_int_file",2,"New stream: 0x%x",int_stream[file_nr]);
#	endif

	if ( fread(&c, sizeof(char), 1, int_stream[file_nr]) != 1){
	    /*  Can't read: File is empty.  */
#	    ifdef DEBUG
	    TRACE("rewind_int_file",3,"File is empty");
#	    endif
	    return(NOT_OK);
	}

	rewind (int_stream[file_nr]);
#	ifdef DEBUG
	TRACE("rewind_int_file",4,"File %s is ready", intfilename[file_nr]);
#	endif
	return(OK);
}

/* -------------------------- proc_int_file() --------------------------------*/

proc_int_file(file_nr)
int file_nr;
{
    char c;
    unsigned char machine_len;
    int i;
    /* Count bytes output in the segment, for padding and checking */
    unsigned int seg_size = 0;

#   ifdef DEBUG
    TRACE("proc_int_file",1,"file_nr = %d", file_nr);
#   endif
    while ( fread(&c, sizeof(char), 1, int_stream[file_nr]) ) {
   
	switch(c){
	case 'M' :
#	    ifdef DEBUG
	    TRACE("proc_int_file",2,"Machine code is read.");
#	    endif
	    fread(&machine_len, sizeof(machine_len), 1, int_stream[file_nr]);
	    for(i = machine_len; i >= 1; i--){
		fread(&c, sizeof(char), 1, int_stream[file_nr]);
		putobj(&c, sizeof(char), 1);
		seg_size++;
	    }
	    break;

	case 'X' : {
	    struct xnode *r_p;		/* result */
	    struct xnode *term_p;	/* terminator */

#	    ifdef DEBUG
	    TRACE("proc_int_file",3,"Expression.");
#	    endif
	    r_p = resolve_exp(file_nr, &term_p);
	    if (!r_p) {
		user_error ("Bad expression");
	    } else {
	        putobj (v_str_cvt(term_p->x.res.type, term_p->x.res.size, &(r_p->x.num)),
			sizeof(char), term_p->x.res.size);
#		ifdef DEBUG
		TRACE("proc_int_file",4,"Expr complete: n_type %x, size %d",
		   term_p->n_type, term_p->x.res.size);
#		endif
		if (r_p->rel_p) {
		    if (term_p->x.res.pcrel) {
			/* -- A pcrel type of relocation may be necessary -- */
			if (r_p->rel_p->n_type > N_EXT) {
			    /* Local displacement - no pcrel relocation */
#			    ifdef DEBUG
			    TRACE("proc_int_file",5, "No pcrel needed");
#			    endif
			} else {
			    /* Non-Local displacement needs pcrel reloc. */
#			    ifdef DEBUG
			    TRACE("proc_int_file",6, "pcrel needed");
#			    endif
			    put_reloc ( file_nr+IRELS, r_p->rel_p, seg_size,
					PCREL, term_p->x.res.size);
			}
		    } else {
#			ifdef DEBUG
			TRACE("proc_int_file",7, "normal relocation");
#			endif
			put_reloc (file_nr+IRELS, r_p->rel_p, seg_size,
				   NOT_PCREL, term_p->x.res.size);
		    }
		}
	    }
	    seg_size += term_p->x.res.size;
	    break;
	}
	case 'S' : {
	    int src_lineno;

#	    ifdef DEBUG
	    TRACE("proc_int_file",8,"Source string is read.");
#	    endif

	    /* Call p2_src() to read source line into source_string */
	    p2_src(file_nr);

	    /* Write map entry AFTER p2_src() reads the line */
	    if (mapflag && mapfd) {
		/* Parse line number from source_string (format: "%6d: text" - 'S' already consumed) */
		if (sscanf(source_string, " %d:", &src_lineno) == 1) {
		    /* Write map entry with current segment address */
		    fprintf(mapfd, "%s:%d -> %06o\n",
			    infilename, src_lineno, seg_size);
#		    ifdef DEBUG
		    TRACE("proc_int_file", 9, "Map entry: %s:%d -> %06o",
			  infilename, src_lineno, seg_size);
#		    endif
		}
	    }
	    break;
	}

	case 'E' :
#	    ifdef DEBUG
	    TRACE("proc_int_file",9,"Error.");
#	    endif
	    p2_err(file_nr);
	    break;

	default :
	    crash_error("proc_int_file():1st char=(0%o) \"%c\"",c,c);
	}
    }
    /* Pad the segment to an even number of bytes */
    if (seg_size & 1) {
#	ifdef DEBUG
	TRACE("proc_int_file",10,"segment size %d (0x%x) is padded with 0",
	       seg_size, seg_size);
#	endif
	c = 0;
	putobj(&c, sizeof(char), 1);
	seg_size++;
    }
#   ifdef DEBUG
    TRACE("proc_int_file",11,"segment size is %d (0x%x)", seg_size, seg_size);
    TRACE("proc_int_file",12,
	  "pass1 put: text seg size %d (0x%x) & data seg size %d (0x%x)",
	   hdr.a_text, hdr.a_text, hdr.a_data, hdr.a_data);
#   endif

    /* check segment size */
    if (  ( (file_nr == TXTFILE) && (seg_size != hdr.a_text) )
       || ( (file_nr == DATFILE) && (seg_size != hdr.a_data) )  ) {
	/* output segment size disagrees with header - crash_error() aborts */
	crash_error("proc_int_file(): segment size mismatch");
    } 
}

/* ------------------------ gobble_xnodes() -------------------------------- */

unsigned char			/* size (bytes) result would have been */
gobble_xnodes(file_nr)		/* consume xnodes until terminator */
int file_nr;			/* nr of intermediate file to eat */
{
    struct xnode xn;

#   ifdef DEBUG
    TRACE("gobble_xnodes",1,"!! gobbling file %d !!", file_nr);
#   endif
    while (fread(&xn, sizeof(struct xnode), 1, int_stream[file_nr])) {
	if (xn.n_type == N_STAB + OP_EQ) {
		/*
		 * Couldn't calculate expression, but
		 * keep track of segment size anyway.
		 */
#		ifdef DEBUG
		TRACE("gobble_xnodes",2,"size returned = %d", xn.x.res.size);
#		endif
		return (xn.x.res.size);
	}
    }
    return (0);
}

/* -------------------------- resolve_exp() --------------------------------- */

static struct xnode x [SZ_X_STACK];	/* Stack for Expression Values	 */

struct xnode *			/* result xnode, NULL if failed */
resolve_exp(file_nr, term_pp)
int file_nr;			/* TXTFILE, DATFILE or STABFILE */
struct xnode **term_pp;		/* return pointer to terminator node */
{
    struct xnode *xn_p;	/* Pointer into xnode stack */

#   ifdef DEBUG
    TRACE("resolve_exp",1,"Resolving expression.");
#   endif

    xn_p = x;
    while ( fread(xn_p, sizeof(struct xnode), 1, int_stream[file_nr]) ) {
#	ifdef DEBUG
	TRACE("resolve_exp",2, "Expression type = %x", xn_p->n_type);
#	endif
	if (xn_p->n_type < N_ABS) {
	    /*
	     * Replace symbolic node with a numeric one
	     */
	    xn_p->n_type = xn_p->x.sym->n_type;
	    if ((xn_p->n_type & N_TYPE) == N_ABS) {
		/*
		 * Absolute values are not relocatable:
		 */
		xn_p->rel_p = NULL;
	    }
	    if (xn_p->n_type < N_ABS) {
		/*
		 * ".comm" symbol (value is size of space to be reserved, not
		 * its address. Replace here by 0) OR undefined external.
		 * Let it relocate - address value will be supplied by ld.
		 */
		xn_p->x.num.type = T_S_INT;
		xn_p->x.num.value.i = 0;
	    } else {
		xn_p->x.num.type = xn_p->x.sym->data.type;
		xn_p->x.num.value = xn_p->x.sym->data.value;
	    }
	}
	else if (xn_p->n_type == N_STAB + OP_EQ)
	{
	    /*
	     * Expression is Complete.
	     */
	    /*
	     * Bump bss values up by the size of the data segment.
	     */
	    if ((x[0].n_type & N_TYPE) == N_BSS) {
		x[0].x.num.value.i += hdr.a_data;
	    }
	    *term_pp = xn_p;	/* return parameters of result */
	    return (x);
	}
	else if (xn_p->n_type > N_BSS + N_EXT)
	{
	    /*
	     * xnode is an operation.
	     */
	    unsigned char op;		/* temp for operand */
#	    ifdef DEBUG
	    TRACE("resolve_exp",5, "n_type = 0x%x (op %d)", xn_p->n_type,
		   xn_p->n_type - N_STAB);
#	    endif
	    op = xn_p->n_type - N_STAB;
	    if (IS_BINARY(op)) {
		if (op2 (op, xn_p-2, xn_p-1, xn_p-2)) {
			xn_p -= 2;	/* remove operator & rval */
		} else {
			/* Return parameters result should have had */
			xn_p->x.res.size = gobble_xnodes(file_nr);
	    		*term_pp = xn_p;
			return (NULL);
		}
	    } else {
		if (!op2 (op, xn_p-1, NULL, xn_p-1)) {
			xn_p--;		/* remove operator */
			/* Return parameters result should have had */
			xn_p->x.res.size = gobble_xnodes(file_nr);
	    		*term_pp = xn_p;
			return (NULL);
		}
	    }
	}
	xn_p++;
	if (xn_p >= &(x[SZ_X_STACK])) {
		/* Return parameters result should have had */
		xn_p->x.res.size = gobble_xnodes(file_nr);
	    	*term_pp = xn_p;
		return(NULL);
	}
    }
    fatal_msg("premature end of temp file %s, want xnode\n",
	      intfilename[file_nr]);
    as_abort(2);
#ifdef lint
    /* stop lint complaining about return(e); and return; */
    return(NULL);
#endif
}

/* ------------------------ proc_rel_file() ----------------------------- */ 

proc_rel_file(file_nr)
int file_nr;		/* should be RETXTFILE or REDATFILE */
{
	/*
	 * "static" declaration ensures that the 4 unused bits are
	 * always zero for acceptance testing purposes.
	 */
	static struct relocation_info rel_inf;
	struct rldt__relocation_datum rel_dat;
	unsigned short flags;	/* symtab flags */
	int rel_count = 0;
	int place;

	while ( fread(&rel_dat, sizeof(struct rldt__relocation_datum), 1,
		      int_stream[file_nr])
	      ){
		rel_inf.r_address = rel_dat.r_address;
		flags = rel_dat.symtab_ptr->n_type;
		/* if symbol is defined in this module */
		if (flags & N_TYPE) {
			/* r_symbolnum is actually a n_type for relocation */
#			ifdef DEBUG
			TRACE("proc_rel_file",1,"local %s rel at 0x%x",
				rel_dat.symtab_ptr->name,
				rel_inf.r_address);
#			endif
			rel_inf.r_extern = 0;
			rel_inf.r_symbolnum = flags & (N_TYPE | N_EXT);
			rel_inf.r_pcrel = 0;
		} else {
			/* r_symbolnum is ordinal of the symbol table entry */
			rel_inf.r_extern = 1;
#			ifdef DEBUG
			TRACE("proc_rel_file",2,"non-local %s rel at 0x%x",
				rel_dat.symtab_ptr->name,
				rel_inf.r_address);
#			endif
			rel_inf.r_symbolnum = rel_dat.symtab_ptr->r_symbolnum;
			rel_inf.r_pcrel = rel_dat.pcrel_poss;
		}
		rel_inf.r_length = rel_dat.r_length;
		
		putobj(&rel_inf, sizeof(struct relocation_info), 1);
		rel_count++;
	}
	if (file_nr == RETXTFILE) {
		place = (char *)&hdr.a_trsize - (char *)&hdr;
	} else {
		place = (char *)&hdr.a_drsize - (char *)&hdr;
	}
	overwrite(rel_count * sizeof(struct relocation_info), place, obj_fptr);
}

overwrite (value, location, stream)
int value, location;
FILE *stream;
{
	long ftell();
	long current;

	fflush(stream);				/* Flush buffer */
	current = ftell(stream);		/* Remember where we are */
  	fseek (stream, (long)location, 0);	/* move to new position */
	putobj (&value, sizeof(value), 1);
	fflush(stream);				/* Flush buffer */
	fseek (stream, current, 0);		/* Back to original place */
} 	

/* ------------------------- mk_symbol_table() ----------------------------- */

/* form a symbol table entry for each external symbol */

long
mk_symbol_table()
{
    struct nlist entry;
    struct symtab *sym;

    /* 1st 4 bytes of string table is the string table's size */
    entry.n_un.n_strx = sizeof(entry.n_un.n_strx);

    /* the n_other field is always zero */
    entry.n_other = 0;

    /* the n_desc field is always zero in version 1.0 */
    entry.n_desc = 0;

    while(sym = next_nlist_sym()) {

#	ifdef DEBUG
	TRACE("mk_symbol_table",1,"symbol %s n_type=0x%x",
                sym->name, sym->n_type);
#	endif
	entry.n_type = sym->n_type;

	if ((sym->data.type) >= T_FLOAT && (sym->n_type >= N_TEXT)) {
		crash_error("mk_symbol_table(): %s should not be %s",
			    sym->name,
			    (sym->data.type == T_FLOAT ? "float" : "double"));
	} else {
		if ((entry.n_type & N_TYPE) == N_BSS) {
			entry.n_value = sym->data.value.i + hdr.a_data;
		} else {
			entry.n_value = sym->data.value.i;
		}
	}

	/* output the symbol table entry */
	putobj(&entry, sizeof(struct nlist), 1);

	/* set up index into string table for next symbol table entry */
	entry.n_un.n_strx += strlen(sym->name) + 1;
    }
    /* return size of entire string table (including 1st 4 bytes) */
    return (entry.n_un.n_strx);
}

/* -------------------------- mk_string_table() ----------------------------- */

/*
*	Form a string table of length size, and write to the a.out file.
*	If there are to be no symbols in the table, then size will be 4
*       (ie: the length of the string table's size field (a long)).
*	Also output all the string of the stab list.
*/

mk_string_table(size)
long size;
{
	struct symtab *sym;
	char *stabstr = NULL;

	putobj (&size, sizeof(size), 1);

#	ifdef DEBUG
	TRACE("mk_string_table",1,"size of string table = %d", size);
#	endif

	while (sym = next_nlist_sym()) {
		putobj(sym->name , strlen(sym->name) + 1, 1);
	}
#	ifdef DEBUG
	TRACE("mk_string_table",2,"done non-stab strings");
#	endif
	while (stabstr = next_stabstr(stabstr)) {
	    putobj(stabstr, strlen(stabstr)+1, 1);
	}
#	ifdef DEBUG
	TRACE("mk_string_table",3,"finished whole string table");
#	endif
}
