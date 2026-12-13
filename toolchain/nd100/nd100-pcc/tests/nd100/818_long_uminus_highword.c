/*
 * Bug #123: 32-bit unary minus -(long) generated a wrong high word.
 * The high-word two's-complement negate was emitted without `cld`, so it
 * computed A + ~A + carry (= 0xFFFF + carry, independent of A) instead of
 * 0 + ~A + carry. Negating any long with a non-zero high word was wrong.
 * Fix: emit `radd cm1 cld adc sa da` for the high-word negate, matching the
 * low-word instruction.
 */

int hi(v) long v; { int *p; p = (int *)&v; return p[0] & 0177777; }
int lo(v) long v; { int *p; p = (int *)&v; return p[1] & 0177777; }

int
main()
{
	long a, b, c;

	a = 86400L;	/* 0x00015180 ; -a = 0xFFFEAE80 */
	b = 65536L;	/* 0x00010000 ; -b = 0xFFFF0000 */
	c = 3L;		/* 0x00000003 ; -c = 0xFFFFFFFD */

	if (hi(-a) != 0177776 || lo(-a) != 0127200)
		return 1;
	if (hi(-b) != 0177777 || lo(-b) != 0)
		return 2;
	if (hi(-c) != 0177777 || lo(-c) != 0177775)
		return 3;
	return 0;
}
