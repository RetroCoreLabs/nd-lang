/*
 * stdarg.h - Variable argument lists for ND-100
 *
 * On ND-100, all arguments are stack-passed at known offsets
 * from B. va_list is simply a word pointer that walks the
 * argument area starting after the last named parameter.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _STDARG_H
#define _STDARG_H

typedef int *va_list;

#define va_start(ap, last) \
	((ap) = (int *)&(last) + 1)

#define va_arg_int(ap) \
	(*(ap)++)

#define va_arg_ptr(ap) \
	(*(char **)(((ap) += 2) - 2))

#define va_arg_long(ap) \
	(*(long *)(((ap) += 2) - 2))

#define va_end(ap)	((void)0)

#endif /* _STDARG_H */
