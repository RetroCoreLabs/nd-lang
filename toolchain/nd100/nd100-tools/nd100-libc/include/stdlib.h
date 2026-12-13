/*
 * stdlib.h - General utilities for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _STDLIB_H
#define _STDLIB_H

#include <stddef.h>

#define RAND_MAX	32767

int	abs(int n);
int	atoi(char *s);
char	*itoa(int val, char *buf, int base);
void	div_r(int *result, int numer, int denom);
int	div_quot(int numer, int denom);
int	div_rem(int numer, int denom);

void	*malloc(size_t size);
void	free(void *ptr);

int	rand(void);
void	srand(unsigned int seed);

void	exit(int status);
void	abort(void);

#endif /* _STDLIB_H */
