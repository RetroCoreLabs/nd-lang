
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
};
