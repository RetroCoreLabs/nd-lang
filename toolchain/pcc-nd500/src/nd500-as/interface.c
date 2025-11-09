
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) interface.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"
#include "externals.h"

a_bort()
{
	static char buff[256];

#	ifdef DEBUG
	TRACE("a_bort",1,"");
#	endif
	/*
	 * Consume rest of input.
	 */
	while (fread(buff, sizeof(*buff), sizeof(buff), infile)) ;

	end_pass1();		/* flush intermediate files */
	pass2();		/* Ensure errors up to now are displayed */
	as_abort(1);		/* unlink int. files, unlink output object */	
}

file(fname)
char *fname;
{
	static char *cp = NULL;
	extern char *c_source_file;

#	ifdef DEBUG
	TRACE("file",1,".file \"%s\"",fname);
#	endif
	if (cp) {
		free(cp);
	}
	/* Store in c_source_file for map generation */
	cp = c_source_file = fname;
}

line(xline)
struct xnode *xline;
{
#	ifdef DEBUG
	TRACE("line",1,".line ....");
#	endif
	if (P1_ABS(xline)) {
		lineno = xline->x.num.value.i;
	} else {
		yyerror ("\".line\" expression must be defined and absolute");
	}
}
