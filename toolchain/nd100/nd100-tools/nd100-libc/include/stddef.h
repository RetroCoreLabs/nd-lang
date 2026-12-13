/*
 * stddef.h - Standard definitions for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _STDDEF_H
#define _STDDEF_H

#define NULL	((void *)0)

typedef unsigned int	size_t;
typedef int		ptrdiff_t;

#define offsetof(type, member)	((size_t)&((type *)0)->member)

#endif /* _STDDEF_H */
