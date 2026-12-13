/*
 * nd100/types.h - Machine-specific type definitions for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _ND100_TYPES_H
#define _ND100_TYPES_H

/*
 * ND-100 data model:
 *   int    = 16 bits (1 word)
 *   long   = 32 bits (2 words)
 *   char   = 8 bits, unsigned
 *   float  = 48 bits (3 words)
 *   double = 48 bits (3 words)
 *
 * Word-addressed machine, all pointers are 16-bit
 * except char* which is 32-bit (TX register pair).
 */

typedef unsigned char	uint8_t;
typedef int		int16_t;
typedef unsigned int	uint16_t;
typedef long		int32_t;
typedef unsigned long	uint32_t;

typedef unsigned int	size_t;
typedef int		ptrdiff_t;
typedef unsigned int	uintptr_t;

/* Word address type (16-bit) */
typedef unsigned int	wordaddr_t;

#endif /* _ND100_TYPES_H */
