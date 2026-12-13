
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) wrap.c 3.1 87/12/15\n";
#endif	/* lint */

/********************************
*				*
*	yywrap			*
*				*
********************************/

int yywrap()	/* Temporary yywrap - should just return (1) */
{
#	ifdef DEBUG
	TRACE("yywrap",1," <<<< FINISH >>>> \n");
#	endif

	return (1);
}
