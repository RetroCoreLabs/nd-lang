/*
 * itoa.c - Integer to ASCII string
 *
 * Non-standard extension. Converts integer to string in
 * the given base (2-16).
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

char *
itoa(val, buf, base)
	int val;
	char *buf;
	int base;
{
	char tmp[18];
	int len;
	int neg;
	unsigned int uval;

	if (base < 2 || base > 16) {
		buf[0] = '\0';
		return buf;
	}

	neg = 0;
	if (val < 0 && base == 10) {
		neg = 1;
		uval = -val;
	} else {
		uval = val;
	}

	len = 0;
	do {
		int d;
		d = uval % base;
		if (d < 10)
			tmp[len] = d + '0';
		else
			tmp[len] = d - 10 + 'a';
		len++;
		uval = uval / base;
	} while (uval != 0);

	if (neg)
		tmp[len++] = '-';

	/* Reverse into buf */
	{
		int i, j;
		i = len;
		j = 0;
		while (i > 0) {
			i--;
			buf[j] = tmp[i];
			j++;
		}
		buf[j] = '\0';
	}

	return buf;
}
