/* Regression test for grep COLORMAP fix:
 * Dual char pointer copy with postincrement.
 * Pattern: *s++ = *p++ (from grep yflag toupper loop)
 * Tests classb_reduce: ASSIGN(UMUL(charptr_s),
 *   SCONV(UMUL(charptr_p))) with two CLASSB pairs.
 */
char ybuf[64];

toupper_copy(dst, src)
register char *dst, *src;
{
	while (*src) {
		if (*src >= 'a' && *src <= 'z')
			*dst++ = (*src++) - 'a' + 'A';
		else
			*dst++ = *src++;
	}
	*dst = 0;
}

streq(a, b)
char *a, *b;
{
	while (*a && *b) {
		if (*a != *b)
			return 0;
		a++;
		b++;
	}
	return (*a == *b);
}

main()
{
	char src[16];

	src[0] = 'h';
	src[1] = 'e';
	src[2] = 'l';
	src[3] = 'l';
	src[4] = 'o';
	src[5] = 0;

	toupper_copy(ybuf, src);
	if (!streq(ybuf, "HELLO")) return 1;

	src[0] = 'A';
	src[1] = 'b';
	src[2] = '3';
	src[3] = 0;

	toupper_copy(ybuf, src);
	if (!streq(ybuf, "AB3")) return 2;

	return 0;
}
