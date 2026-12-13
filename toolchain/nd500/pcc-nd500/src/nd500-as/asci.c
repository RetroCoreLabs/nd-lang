
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) asci.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "externals.h"

char
escaped_char (cpp)
char **cpp;
{
	register char *cp;
	char ch;

	cp = *cpp;

	switch( *cp ) {
	default:
		return(*cp);
	case 'n':
		return('\n');
	case 'r':
		return('\r');
	case 'b':
		return('\b');
	case 't':
		return('\t');
	case 'f':
		return('\f');
	case 'v':
		return('\013');
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
		ch = *cp-'0';
		cp++;  /* try for 2 */
		if((*cp >= '0') && (*cp <= '7')) {
			ch = (ch<<3) | (*cp-'0');
			cp++;  /* try for 3 */
			if((*cp >= '0') && (*cp <= '7')){
				ch = (ch<<3) | (*cp-'0');
			} else {
				cp--;
			}
		} else {
			cp--;
		}
		*cpp = cp;
		return (ch);
	}
}

ascii(str)
char *str;
{
	char *from;
	char ch;
	int len = 0;

#	ifdef DEBUG
	TRACE("ascii",1,"assemble %s", str);
#	endif

	from = str;
	while (*from) {
		if (*from == '\\') {
			from++;
			ch = escaped_char(&from);
		} else {
			ch = *from;
		}
		lit_add(if_nr, 1, &ch);
		len++;
		from++;
	}
	INC_SEG(C_SEG,len);
	free(str);
}

asciz(str)
char *str;
{
	char *from;
	char ch;
	int len = 0;

#	ifdef DEBUG
	TRACE("ascii",1,"assemble %s", str);
#	endif

	from = str;
	while (*from) {
		if (*from == '\\') {
			from++;
			ch = escaped_char(&from);
		} else {
			ch = *from;
		}
		lit_add(if_nr, 1, &ch);
		len++;
		from++;
	}
	ch = 0;
	lit_add(if_nr, 1, &ch);
	INC_SEG(C_SEG,++len);
	free(str);
}

char *savename(str)
char *str;
{
	char *p;
	p = (char *)malloc(strlen(str)+1);
	if (p == NULL) {
		crash_error ("Can't allocate space for %s", str);
	}
	strcpy (p, str);
	return(p);
}
