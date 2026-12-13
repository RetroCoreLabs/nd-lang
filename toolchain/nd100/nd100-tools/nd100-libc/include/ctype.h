/*
 * ctype.h - Character classification for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _CTYPE_H
#define _CTYPE_H

/* Classification bit flags */
#define _CT_U	0x01	/* upper case */
#define _CT_L	0x02	/* lower case */
#define _CT_D	0x04	/* digit */
#define _CT_S	0x08	/* whitespace */
#define _CT_P	0x10	/* punctuation */
#define _CT_C	0x20	/* control */
#define _CT_X	0x40	/* hex digit (a-f, A-F) */
#define _CT_B	0x80	/* blank (space, tab) */

extern unsigned char _ctype[];

#define isalpha(c)	(_ctype[(unsigned char)(c)] & (_CT_U | _CT_L))
#define isupper(c)	(_ctype[(unsigned char)(c)] & _CT_U)
#define islower(c)	(_ctype[(unsigned char)(c)] & _CT_L)
#define isdigit(c)	(_ctype[(unsigned char)(c)] & _CT_D)
#define isxdigit(c)	(_ctype[(unsigned char)(c)] & (_CT_D | _CT_X))
#define isalnum(c)	(_ctype[(unsigned char)(c)] & (_CT_U | _CT_L | _CT_D))
#define isspace(c)	(_ctype[(unsigned char)(c)] & _CT_S)
#define ispunct(c)	(_ctype[(unsigned char)(c)] & _CT_P)
#define isprint(c)	(!(_ctype[(unsigned char)(c)] & _CT_C) && (c) != 0)
#define iscntrl(c)	(_ctype[(unsigned char)(c)] & _CT_C)
#define isgraph(c)	(isprint(c) && (c) != ' ')

int	toupper(int c);
int	tolower(int c);

#endif /* _CTYPE_H */
