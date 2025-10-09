# ifndef STORCLASS_H
# define STORCLASS_H
static char storclh_sccsid[] = "@(#)storclass.h	4.1	85/11/01	(c) ACE";
/*
 *
 * This source file is part of the ACE Compiler Family.
 * Copyright reserved. This source file, or parts of it, may not
 * be reproduced or transmitted in any form, including reprinting,
 * photocopying of microfilming, or by any means, electronic,
 * mechanical or otherwise, or stored in a retrieval system,
 * or used for any purpose, without the prior written permission
 * of ACE Associated Computer Experts bv.
 * This source file is derived from UNIX System 5.0 (Copyright AT&T)
 *
 * (c) 1985 ACE Associated Computer Experts bv, Amsterdam
 *
 */
/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)storclass.h	3.1	 88/08/24
| Function	: Storage classes definitions
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 29-JAN 1985	| Eric Padua	| Documentation.
|  2.1	| 05-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 20-NOV 1985	| Steve Marsden	| Integrate ACE changes.
`---------------------------------------------------------------------------*/

/*
 *   STORAGE CLASSES
 */

# define  C_EFCN          -1    /* physical end of function */
# define  C_NULL          0
# define  C_AUTO          1     /* automatic variable */
# define  C_EXT           2     /* external symbol */
# define  C_STAT          3     /* static */
# define  C_REG           4     /* register variable */
# define  C_EXTDEF        5     /* external definition */
# define  C_LABEL         6     /* label */
# define  C_ULABEL        7     /* undefined label */
# define  C_MOS           8     /* member of structure */
# define  C_ARG           9     /* function argument */
# define  C_STRTAG        10    /* structure tag */
# define  C_MOU           11    /* member of union */
# define  C_UNTAG         12    /* union tag */
# define  C_TPDEF         13    /* type definition */
# define  C_USTATIC       14    /* undefined static */
# define  C_ENTAG         15    /* enumeration tag */
# define  C_MOE           16    /* member of enumeration */
# define  C_REGPARM       17    /* register parameter */
# define  C_FIELD         18    /* bit field */
# define  C_BLOCK         100   /* ".bb" or ".eb" */
# define  C_FCN           101   /* ".bf" or ".ef" */
# define  C_EOS           102   /* end of structure */
# define  C_FILE          103   /* file name */

        /*
         * The following storage class is a "dummy" used only by STS
         * for line number entries reformatted as symbol table entries
         */

# define  C_LINE          104
# define  C_ALIAS         105   /* duplicate tag */
# define  C_HIDDEN        106   /* special storage class for external */
                               /* symbols in dmert public libraries  */

# endif STORCLASS_H
