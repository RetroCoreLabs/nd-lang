/*
 * assert.h - Diagnostics for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _ASSERT_H
#define _ASSERT_H

#ifdef NDEBUG
#define assert(expr)	((void)0)
#else
void __assert_fail(char *expr, char *file, int line);
#define assert(expr)	((expr) ? (void)0 : \
			__assert_fail(#expr, __FILE__, __LINE__))
#endif

#endif /* _ASSERT_H */
