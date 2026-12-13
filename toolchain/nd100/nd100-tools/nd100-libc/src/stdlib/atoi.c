/*
 * atoi.c - ASCII to integer
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int
atoi(s)
	char *s;
{
	int n;
	int neg;

	n = 0;
	neg = 0;

	/* Skip whitespace */
	while (*s == ' ' || *s == '\t' || *s == '\n')
		s++;

	/* Optional sign */
	if (*s == '-') {
		neg = 1;
		s++;
	} else if (*s == '+') {
		s++;
	}

	/* Convert digits */
	while (*s >= '0' && *s <= '9') {
		n = n * 10 + (*s - '0');
		s++;
	}

	return neg ? -n : n;
}
