
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) inline.c 3.1 87/12/15\n";
#endif	/* lint */

/* Handle the Source Line Text and Line Nr. */

#include "literals.h"
#include "externals.h"

/* Write the Source Line Text to the intermediate file, reset in_line_p */

flush_in_line(stab_flag)
int stab_flag;			/* stab directive on this line ? */
{
	*inlnp__in_line_p = '\0';
#	ifdef DEBUG
	TRACE("flush_in_line",1,"%6d: %s", lineno, in_line);
#	endif
	

	/* source line to stab intermediate file */
	if (stab_flag)
		src_add(STABFILE, in_line);
	/*
	 * Always send to text/data intermediate file in case unresolved stab
	 * argument AND other forward references are on the SAME source line.
	 */
	src_add(if_nr, in_line);
	zinline();
}

zinline() {	/* Also used by end_line() */
	inlnp__in_line_p = in_line;
}
