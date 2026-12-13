/*
 * stdio.h - Standard I/O for ND-100
 *
 * Bare-metal console I/O via IOX instructions.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _STDIO_H
#define _STDIO_H

#include <stddef.h>

#define EOF	(-1)

int	putchar(int c);
int	getchar(void);
int	puts(char *s);
int	printf(char *fmt, ...);
int	sprintf(char *buf, char *fmt, ...);
int	fputs(char *s, void *stream);
char	*fgets(char *s, int n, void *stream);

#endif /* _STDIO_H */
