/* Bug: cannot color graph - COLORMAP() bug
 * Pattern: icvt() from od.c - converts long to string with given radix.
 * Two char * locals (b, d) for CLASSB register pairs + heavy long arithmetic
 * (long division, multiplication) using CLASSA registers (A,D for 32-bit ops).
 * The combination of 2 CLASSB char pointers and many long operations
 * exhausts the ND100 register file (only 2 CLASSB pairs: AD and TX).
 * From od.c line 787 (icvt function).
 */
static char _digit[] = "0123456789abcdef";
static char _icv_buf[33];
static long _mask = 0x7fffffff;

char *
icvt(value, radix, xsigned, ndigits)
long value;
int radix;
int xsigned;
int ndigits;
{
	long val, rad;
	char *b, *d;
	long tmp1, tmp2;
	long rem, kludge;
	int sign;

	val = value;
	rad = radix;
	b = &_icv_buf[32];
	d = _digit;

	if (val == 0) {
		*--b = '0';
		sign = 0;
		goto done;
	}

	if (xsigned && (sign = (val < 0))) {
		tmp1 = val / rad;
		*--b = d[(tmp1 * rad) - val];
		val = -tmp1;
	} else {
		sign = 0;
		if (val < 0) {
			kludge = _mask - (rad - 1);
			val &= _mask;
			tmp1 = kludge / rad;
			tmp2 = val / rad;
			rem = (kludge - (tmp1 * rad)) + (val - (tmp2 * rad));
			val = ++tmp1 + tmp2;
			tmp1 = rem / rad;
			val += tmp1;
			*--b = d[rem - (tmp1 * rad)];
		}
	}

	while (val) {
		tmp1 = val / rad;
		*--b = d[val - (tmp1 * rad)];
		val = tmp1;
	}

done:
	if (sign)
		*--b = '-';
	tmp1 = ndigits - (&_icv_buf[32] - b);
	tmp2 = xsigned? ' ':'0';
	while (tmp1 > 0) {
		*--b = tmp2;
		tmp1--;
	}
	return(b);
}

main()
{
	return 0;
}
