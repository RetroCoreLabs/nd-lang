
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) tables.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"

unsigned short code_tab[] = {
#include "codetab.h"
};

unsigned int oprnd_tab[] = {
#include "oprndtab.h"
};

struct instr instr_tab[] = {
#include "instrtab.h"
	,
	/*
	 * End mark. nd500-as walks the first NINSTR entries only, but
	 * nd500-opcodes (which builds the table of nd500-dis) walks until a
	 * NULL name. Without this entry it read on into whatever memory
	 * follows the table: with 256 entries that was not zero and it wrote
	 * a garbage instruction into nd500_instructions.h.
	 */
	{ NULL }
};
