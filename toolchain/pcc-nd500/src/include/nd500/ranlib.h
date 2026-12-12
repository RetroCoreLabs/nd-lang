/*
 * ND-500 ranlib.h - Archive table of contents
 *
 * Created from: Code analysis + BSD format
 * Date: October 10, 2025
 * Source: Derived from ld.c field usage
 *
 * Defines ND-500 archive index format
 */

#ifndef _ND500_RANLIB_H_
#define _ND500_RANLIB_H_

#include <sys/types.h>

/* Archive table of contents entry */
struct ranlib {
    union {
        long    ran_strx;   /* String table index */
        char   *ran_name;   /* Symbol name (in memory) */
    } ran_un;
    long ran_off;           /* Archive member file offset */
};

#define ran_name    ran_un.ran_name
#define ran_strx    ran_un.ran_strx

#endif /* _ND500_RANLIB_H_ */

