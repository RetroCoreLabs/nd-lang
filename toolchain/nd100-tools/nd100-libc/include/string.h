/*
 * string.h - String and memory functions for ND-100
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _STRING_H
#define _STRING_H

#include <stddef.h>

size_t	strlen(char *s);
char	*strcpy(char *dst, char *src);
char	*strncpy(char *dst, char *src, size_t n);
int	strcmp(char *s1, char *s2);
int	strncmp(char *s1, char *s2, size_t n);
char	*strcat(char *dst, char *src);
char	*strncat(char *dst, char *src, size_t n);
char	*strchr(char *s, int c);
char	*strrchr(char *s, int c);

void	*memcpy(void *dst, void *src, size_t n);
void	*memset(void *s, int c, size_t n);
int	memcmp(void *s1, void *s2, size_t n);
void	*memmove(void *dst, void *src, size_t n);

#endif /* _STRING_H */
