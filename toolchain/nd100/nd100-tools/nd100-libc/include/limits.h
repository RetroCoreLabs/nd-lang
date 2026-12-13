/*
 * limits.h - Implementation limits for ND-100
 *
 * ND-100: 16-bit int, 32-bit long, unsigned char
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT	8
#define SCHAR_MIN	(-128)
#define SCHAR_MAX	127
#define UCHAR_MAX	255

/* char is unsigned on ND-100 (CHAR_UNSIGNED) */
#define CHAR_MIN	0
#define CHAR_MAX	UCHAR_MAX

#define SHRT_MIN	(-32768)
#define SHRT_MAX	32767
#define USHRT_MAX	65535U

/* int = 16 bits on ND-100 */
#define INT_MIN		(-32768)
#define INT_MAX		32767
#define UINT_MAX	65535U

/* long = 32 bits on ND-100 */
#define LONG_MIN	(-2147483648L)
#define LONG_MAX	2147483647L
#define ULONG_MAX	4294967295UL

#define MB_LEN_MAX	1

#endif /* _LIMITS_H */
