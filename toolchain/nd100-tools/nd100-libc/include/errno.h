/*
 * errno.h - Error codes for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _ERRNO_H
#define _ERRNO_H

extern int errno;

#define EDOM	1	/* math argument out of domain */
#define ERANGE	2	/* result too large */
#define ENOMEM	3	/* not enough memory */
#define EINVAL	4	/* invalid argument */

#endif /* _ERRNO_H */
