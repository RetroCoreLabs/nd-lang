
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) intfiles.c 3.1 87/12/15\n";
#endif	/* lint */

#include <string.h>
#include "literals.h"
#include "structs.h"
#include "externals.h"

#define M_LEN_MAX	255

static unsigned char	m_buff		[NR_INT_FILES - 2] [M_LEN_MAX + 2] ;
static unsigned int	m_count		[NR_INT_FILES - 2] = { 0, 0, 0 } ;
static unsigned char	state		[NR_INT_FILES - 2] = { 0, 0, 0 } ;

/* ------------------ Literal Bytes -> intermediate file ------------------- */

lit_add(f_no, nbytes, byte_p)
int f_no;			/* Must be TXTFILE or DATFILE */
int nbytes;			/* Must be < 256 */
unsigned char *byte_p;		/* bytes to be sent to intermediate file */
{
	char dummy[100]; /* Save space on stack for all arguements */

	register unsigned char *to, *from;
	register int i;

#	ifdef DEBUG
	TRACE("lit_add",1,"%d bytes: 0x%x 0x%x...",nbytes,*byte_p,*(byte_p+1));
#	endif
	if ( (m_count[f_no] + nbytes) > M_LEN_MAX ) {
#		ifdef DEBUG
		TRACE("lit_add",2,"must call lit_flush");
#		endif
		lit_flush(f_no);
	}

	for (from = byte_p, to = m_buff[f_no] + 2 + m_count[f_no], i = 0;
		 i < nbytes;
		 *to++ = *from++, i++
		);
	m_count[f_no] += nbytes;
#	ifdef DEBUG
	TRACE("lit_add",3,"m_count[%d] is now %d",f_no,m_count[f_no]);
#	endif
	state[f_no] = MACHINE_CODE;
}

lit_flush(f_no)
int f_no;
{
#	ifdef DEBUG
	TRACE("lit_flush",1,"m_count[%d] is %d",f_no,m_count[f_no]);
#	endif
	m_buff [f_no] [0] = MACHINE_CODE;
	m_buff [f_no] [1] = m_count [f_no];
	fwrite (m_buff[f_no], sizeof(unsigned char), m_count[f_no] + 2,
		int_stream[f_no] );
	m_count[f_no] = 0;
	state[f_no] = 0;
}

/* ------------------- Source Line -> intermediate file -------------------- */

src_add(f_no, src_p)
int f_no;
char *src_p;
{
	extern unsigned int line_start_addr;

#	ifdef DEBUG
	TRACE("src_add",1,"add src line %s", src_p);
#	endif
	if (state[f_no] == MACHINE_CODE) {
		lit_flush(f_no);
	}
	/* Write source line with address from line_start_addr for accurate map generation */
	fprintf(int_stream[f_no], "S%6d@%06o: %s", lineno, line_start_addr, src_p);
}

/* ------------------ Error Message -> intermediate file ------------------- */

err_add(f_no, severity, src_p)
int f_no;
int severity;
char *src_p;
{
#	ifdef DEBUG
	TRACE("err_add",1,"add err line %s, severity %c", src_p, severity);
#	endif
	if (state[f_no] == MACHINE_CODE) {
		lit_flush(f_no);
	}
	fprintf(int_stream[f_no],"E%c%s\n", severity, src_p);
}

/* ----------------- Expression Node -> intermediate file ------------------ */

xpr_add(f_no, xn_p)
int f_no;
struct xnode *xn_p;
{
	static unsigned char expression = EXPRESSION;
	struct xnode_disk disk_xn;
	int i;

	/* the whole record is cleared first: its padding and the parts of the union not set
	 * below went into the intermediate file as whatever memory held (valgrind), and
	 * nd500-as crashed or misread now and then (new-planc BUGS.md C21) */
	memset(&disk_xn, 0, sizeof disk_xn);

#	ifdef DEBUG
	TRACE("xpr_add",1,"add expression to file %d", f_no);
#	endif
	if (state[f_no] != EXPRESSION) {
#		ifdef DEBUG
		TRACE("xpr_add",2,"start of expression");
#		endif
		if (state[f_no] == MACHINE_CODE) {
#			ifdef DEBUG
			TRACE("xpr_add",3,"must lit_flush(%d)", f_no);
#			endif
			lit_flush(f_no);
		}
#		ifdef DEBUG
		TRACE("xpr_add",4,"write the X");
#		endif
		fwrite (&expression, sizeof(expression), 1, int_stream[f_no]);
		state[f_no] = EXPRESSION;
	}

	/* Convert in-memory xnode to disk format with symbol names */
	for (i = 0; i < MAXSYMLEN; i++) {
		disk_xn.x.sym_name[i] = 0;
		disk_xn.rel_sym_name[i] = 0;
	}
	disk_xn.n_type = xn_p->n_type;
	disk_xn.has_sym = 0;
	disk_xn.has_rel = 0;

	/* Handle union based on node type */
	if (xn_p->n_type < N_ABS) {
		/* Symbolic node - store symbol name */
		if (xn_p->x.sym != NULL && xn_p->x.sym->name != NULL) {
			strncpy(disk_xn.x.sym_name, xn_p->x.sym->name, MAXSYMLEN - 1);
			disk_xn.has_sym = 1;
		}
	} else if (xn_p->n_type == (N_STAB + OP_EQ)) {
		/* Terminator - copy result */
		disk_xn.x.res = xn_p->x.res;
	} else {
		/* Numeric node - copy typval */
		disk_xn.x.num = xn_p->x.num;
	}

	/* Store relocation symbol name if present */
	if (xn_p->rel_p != NULL && xn_p->rel_p->name != NULL) {
		strncpy(disk_xn.rel_sym_name, xn_p->rel_p->name, MAXSYMLEN - 1);
		disk_xn.has_rel = 1;
	}

	fwrite (&disk_xn, sizeof(struct xnode_disk), 1, int_stream[f_no]);
}

xpr_end(f_no, type, size, pcrel)
int f_no;
int type;
int size;
int pcrel;
{
	struct xnode_disk disk_terminator;
	int i;

	/* the whole record is cleared first: its padding and the parts of the union not set
	 * below went into the intermediate file as whatever memory held (valgrind), and
	 * nd500-as crashed or misread now and then (new-planc BUGS.md C21) */
	memset(&disk_terminator, 0, sizeof disk_terminator);

	/* Zero out the structure */
	for (i = 0; i < MAXSYMLEN; i++) {
		disk_terminator.x.sym_name[i] = 0;
		disk_terminator.rel_sym_name[i] = 0;
	}

	/* Set terminator fields */
	disk_terminator.n_type = N_STAB + OP_EQ;
	disk_terminator.has_sym = 0;
	disk_terminator.has_rel = 0;

	/* The terminator uses the x.res part of the union */
	disk_terminator.x.res.type = type;
	disk_terminator.x.res.size = size;
	disk_terminator.x.res.pcrel = pcrel;

	fwrite (&disk_terminator, sizeof(struct xnode_disk), 1, int_stream[f_no]);
	state[f_no] = 0;
}

/* ----------------- Relocation Info -> intermediate file ------------------ */

rel_add(f_no, rel_p)
int f_no;
struct rldt__relocation_datum *rel_p;
{
	struct rldt_disk disk_rel;

	memset(&disk_rel, 0, sizeof disk_rel);	/* see xpr_add */

#	ifdef DEBUG
	TRACE("rel_add",1,"write relocation to file %d",f_no);
#	endif

	/* Convert in-memory relocation to disk format with symbol name */
	disk_rel.r_address = rel_p->r_address;
	disk_rel.r_length = rel_p->r_length;
	disk_rel.pcrel_poss = rel_p->pcrel_poss;

	/* Store symbol name */
	disk_rel.sym_name[0] = '\0';
	if (rel_p->symtab_ptr != NULL && rel_p->symtab_ptr->name != NULL) {
		strncpy(disk_rel.sym_name, rel_p->symtab_ptr->name, MAXSYMLEN - 1);
		disk_rel.sym_name[MAXSYMLEN - 1] = '\0';
	}

	fwrite (&disk_rel, sizeof(struct rldt_disk), 1, int_stream[f_no]);
}
