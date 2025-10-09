/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)mac2defs.h	3.1	88/08/24
| Function	: Macro definitions particular to the code generator (pass2).
| Notes		: 
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	| 06-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-FEB 1985	| Steve Marsden	| Define AS_LABFMT
|  2.3	| 07-OCT 1985	| Eric Padua	| L001: altered to allow use of 'r', 
|	|		|		| the record register.
`---------------------------------------------------------------------------*/
# ifndef MAC2DEFS_H
# define MAC2DEFS_H

/*	ND 500 Registers */
	/* scratch registers */
# define R1 0	/* BJN 831007 */
# define R2 1	/* BJN 831007 */
	/* register variables */
# define R3 2	/* BJN 831007 */
# define R4 3	/* BJN 831007 */
	/* special purpose */
# define FP 4	/* frame pointer */
# define RR 5	/* record pointer EMP L001 */

	/* floating registers */

	/* the floating point registers on the ND500 */
	/* have not got separate names */


# define BYTEOFF(x) ((x)&03)
# define wdal(k) (BYTEOFF(k)==0)
# define BITOOR(x) ((x)>>3)  /* bit offset to oreg offset */

# define REGSZ 6	/* EMP L001 */

# define TMPREG FP

# define MAX_RESOURCE 3 /* maximum number of registers used by any op. */

# define STOARG(p)     /* just evaluate the arguments, and be done with it... */
# define STOFARG(p)
# define STOSTARG(p)
# define genfcall(a,b) gencall(a,b)

# define MYREADER(p) myreader(p)
# define MYCANON(p)

# define SCCON (SPECIAL|3)	/* -128 <= constant < 128 */
# define SSCON (SPECIAL|4)	/* -32768 <= constant < 32768 */
# define SSOREG (SPECIAL|5)	/* non-indexed OREG */
# define NAMBUFL 2048		/* name buffer length */

# define AS_LABFMT "L%d:\n"	/* assembler label format */

# endif MAC2DEFS_H
