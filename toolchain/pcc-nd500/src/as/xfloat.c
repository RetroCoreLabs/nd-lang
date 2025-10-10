#ifdef NOTDEF


/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) xfloat.c 3.1 87/12/15\n";
#endif	/* lint */

/* This procedure is only useful when developing a cross-assembler. */

#include "literals.h"

/* Convert Double Precision Floating Point numbers in Bleasdale format into
 * ND500 Double Float format.
 *
 * The ND500 Double Float format is :
 *
 *  63 62 61 60 59 58 57 56 55 54 53 52 51  .  .  .      .  .  .  34 33 32
 * :--:--------------------------:----------- -- --      -- -- -----------:
 * | S|             E            |                    F                   |
 * |--'--------------------------'----------- -- --      -- -- -----------|
 * |                                 F                                    |
 * `----------------------------------------- -- --      -- -- -----------'
 *  31 30 29 28 27 26 25 24 23 22 21 20 19  .  .  .      .  .  .   2  1  0
 *
 * where the number is defined as (-1)^S * 2^(E-256) * 0.1F
 *
 *
 * The Bleasdale Double Float format is :
 *
 *  63 62 61 60 59 58 57 56 55 54 53 52 51  .  .  .      .  .  .  34 33 32
 * :--:--------------------------------:----- -- --      -- -- -----------:
 * | S|             E                  |              F                   |
 * |--'--------------------------------'----- -- --      -- -- -----------|
 * |                                 F                                    |
 * `----------------------------------------- -- --      -- -- -----------'
 *  31 30 29 28 27 26 25 24 23 22 21 20 19  .  .  .      .  .  .   2  1  0
 *
 * where the number is defined as (-1)^S * 2^(E-1023) * 1.F
 *
 */

/* VARARGS1 */
dblconv(Bleas, ND_p)
double Bleas;
unsigned int *ND_p;
{
	unsigned int *m;	/* for accessing Bleasdale format */
	int e;			/* ND exponent */

	m = (unsigned int *)&Bleas;
#	ifdef DEBUG
	TRACE("dblconv",1,"Bleas = 0x%8x%8x",*m, *(m+1));
#	endif

	/*
	 * Check for special case of 0.0
	 */
	if (Bleas == 0.0)
		ND_p[0] = ND_p[1] = 0;
	else {
		/*
		 * Compute exponent for ND500. This is 9 bits rather
		 * than 11, and has a bias of 256 rather than 1024.
		 * Also, the Implicit bit is a 1 for Bleasdale, but a 0.5
		 * for the ND500 - hence the "+ 1" .
		 * Note: 9 bits may not be big enough!
		 */
		e = ((m[0] >> 20) & 0x7ff) - (1023 - 256) + 1;
#		ifdef DEBUG
		TRACE ("dblconv",2,"exponent = %d\n", e);
#		endif
		if (e > 511)
			return (1);	/* exponent too big ! */
		else if (e < 0)
			return (-1);	/* exponent too small ! */
		else {
			ND_p[0] = (m[0] & 0x80000000)		/* Sign */
				| ((e << 22) & 0x7fc00000)	/* Exponent */
				| ((m[0] << 2) & 0x003fffff)
				| (m[1] >> 30);			/* Mantissa */
			ND_p[1] = m[1] << 2;			/* Mantissa */
		}
	}
#	ifdef DEBUG
	TRACE("dblconv",3,"ND500 = 0x%8x%8x",*ND_p, *(ND_p+1));
#	endif
	return (0);
}

#endif
