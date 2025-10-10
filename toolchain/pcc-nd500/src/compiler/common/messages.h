/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)messages.h	3.1	 88/08/24
| Function	: Error message definitions.
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 30-JUL 1985	| Steve Marsden	| Increment message count
`---------------------------------------------------------------------------*/
#define	NUMMSGS	126

#ifndef WERROR
#    define	WERROR	werror
#endif

#ifndef UERROR
#    define	UERROR	uerror
#endif

#ifndef MESSAGE
#    define	MESSAGE(x)	msgtext[ x ]
#endif

extern char	*msgtext[ ];
