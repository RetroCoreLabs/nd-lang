/*
 * printf.c - Formatted output to console
 *
 * Supports: %d, %u, %x, %o, %s, %c, %%
 * Modifiers: field width, zero-pad
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int putchar();

static void
pnum(n, base, width, zpad)
	unsigned int n;
	int base;
	int width;
	int zpad;
{
	char buf[8];
	int i;
	int d;

	i = 0;
	do {
		d = n % base;
		if (d < 10)
			buf[i] = d + '0';
		else
			buf[i] = d - 10 + 'a';
		i++;
		n = n / base;
	} while (n != 0);

	while (i < width)
		buf[i++] = zpad ? '0' : ' ';

	while (i > 0)
		putchar(buf[--i]);
}

static void
pdec(n, width, zpad)
	int n;
	int width;
	int zpad;
{
	if (n < 0) {
		putchar('-');
		if (width > 0)
			width--;
		pnum(-n, 10, width, zpad);
	} else {
		pnum(n, 10, width, zpad);
	}
}

static void
pstr(ap)
	int *ap;
{
	char *s;
	int *dst;
	int hi;
	int lo;

	hi = ap[0];
	lo = ap[1];
	dst = (int *)&s;
	dst[0] = hi;
	dst[1] = lo;

	while (*s)
		putchar(*s++);
}

/*
 * Handle one format specifier, return number of
 * arg words consumed.
 */
static int
dofmt(c, ap, width, zpad)
	int c;
	int *ap;
	int width;
	int zpad;
{
	if (c == 'd') {
		pdec(*ap, width, zpad);
		return 1;
	}
	if (c == 'u') {
		pnum(*ap, 10, width, zpad);
		return 1;
	}
	if (c == 'x') {
		pnum(*ap, 16, width, zpad);
		return 1;
	}
	if (c == 'o') {
		pnum(*ap, 8, width, zpad);
		return 1;
	}
	if (c == 's') {
		pstr(ap);
		return 2;
	}
	if (c == 'c') {
		putchar(*ap);
		return 1;
	}
	if (c == '%') {
		putchar('%');
		return 0;
	}
	putchar('%');
	putchar(c);
	return 0;
}

int
printf(fmt)
	char *fmt;
{
	int *ap;
	int c;
	int width;
	int zpad;

	ap = (int *)&fmt + 2;

	while ((c = *fmt++) != 0) {
		if (c != '%') {
			putchar(c);
			continue;
		}
		zpad = 0;
		if (*fmt == '0') {
			zpad = 1;
			fmt++;
		}
		width = 0;
		while (*fmt >= '0' && *fmt <= '9') {
			width = width * 10 + (*fmt - '0');
			fmt++;
		}
		c = *fmt++;
		ap += dofmt(c, ap, width, zpad);
	}
	return 0;
}
