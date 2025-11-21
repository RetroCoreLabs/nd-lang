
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
	fwrite (xn_p, sizeof(struct xnode), 1, int_stream[f_no]);
}

xpr_end(f_no, type, size, pcrel)
int f_no;
int type;
int size;
int pcrel;
{
	struct xnode terminator;

	terminator.n_type = N_STAB + OP_EQ;
	terminator.x.res.type = type;
	terminator.x.res.size = size;
	terminator.x.res.pcrel = pcrel;
	fwrite (&terminator, sizeof(terminator), 1, int_stream[f_no]);
	state[f_no] = 0;
}

/* ----------------- Relocation Info -> intermediate file ------------------ */

rel_add(f_no, rel_p)
int f_no;
struct rldt__relocation_datum *rel_p;
{
#	ifdef DEBUG
	TRACE("rel_add",1,"write relocation to file %d",f_no);
#	endif
	fwrite (rel_p, sizeof(*rel_p), 1, int_stream[f_no]);
}
