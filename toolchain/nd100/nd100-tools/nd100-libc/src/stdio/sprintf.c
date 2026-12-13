/*
 * sprintf.c - Formatted output to string buffer
 *
 * Supports: %d, %u, %x, %o, %s, %c, %%
 * Modifiers: field width, zero-pad
 *
 * Uses word address + byte index to track output position,
 * avoiding global char pointers (compiler limitation).
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

static int _sp_waddr;
static int _sp_bidx;

static void
sp_putc(c)
	int c;
{
	char *p;
	int *dst;

	dst = (int *)&p;
	dst[0] = _sp_waddr;
	dst[1] = _sp_bidx;
	*p = c;
	/* Advance byte index */
	_sp_bidx = _sp_bidx + 1;
	if (_sp_bidx > 1) {
		_sp_bidx = 0;
		_sp_waddr = _sp_waddr + 1;
	}
}

static void
sp_pnum(n, base, width, zpad)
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
		sp_putc(buf[--i]);
}

static void
sp_pdec(n, width, zpad)
	int n;
	int width;
	int zpad;
{
	if (n < 0) {
		sp_putc('-');
		if (width > 0)
			width--;
		sp_pnum(-n, 10, width, zpad);
	} else {
		sp_pnum(n, 10, width, zpad);
	}
}

static void
sp_pstr(ap)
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
		sp_putc(*s++);
}

static int
sp_dofmt(c, ap, width, zpad)
	int c;
	int *ap;
	int width;
	int zpad;
{
	if (c == 'd') {
		sp_pdec(*ap, width, zpad);
		return 1;
	}
	if (c == 'u') {
		sp_pnum(*ap, 10, width, zpad);
		return 1;
	}
	if (c == 'x') {
		sp_pnum(*ap, 16, width, zpad);
		return 1;
	}
	if (c == 'o') {
		sp_pnum(*ap, 8, width, zpad);
		return 1;
	}
	if (c == 's') {
		sp_pstr(ap);
		return 2;
	}
	if (c == 'c') {
		sp_putc(*ap);
		return 1;
	}
	if (c == '%') {
		sp_putc('%');
		return 0;
	}
	sp_putc('%');
	sp_putc(c);
	return 0;
}

int
sprintf(buf, fmt)
	char *buf;
	char *fmt;
{
	int *ap;
	int *binfo;
	int c;
	int width;
	int zpad;
	int start_w;
	int start_b;

	/* Extract word address and byte index from char pointer */
	binfo = (int *)&buf;
	_sp_waddr = binfo[0];
	_sp_bidx = binfo[1];
	start_w = _sp_waddr;
	start_b = _sp_bidx;

	ap = (int *)&fmt + 2;

	while ((c = *fmt++) != 0) {
		if (c != '%') {
			sp_putc(c);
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
		ap += sp_dofmt(c, ap, width, zpad);
	}

	/* Null-terminate */
	sp_putc(0);

	/* Return length (byte count) */
	return (_sp_waddr * 2 + _sp_bidx) - (start_w * 2 + start_b) - 1;
}
