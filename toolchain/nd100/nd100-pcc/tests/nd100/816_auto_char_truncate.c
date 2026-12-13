/*
 * Bug #121: assigning an int to a char must truncate to 8 bits for
 * EVERY storage class (automatic / register / static), not just for
 * statics.  The int-to-char mask was built with a set-immediate
 * instruction (saa/sat 0377) whose 8-bit field SIGN-EXTENDS: 0377 has
 * bit 7 set, so it loaded 0xFFFF and the AND preserved bits 8..15 --
 * no truncation.  The static/global path masked correctly because it
 * stores through the byte machinery (sbyt).  Fixed by loading the
 * mask from the literal pool: ld [.word 0377] == 0x00FF.
 *
 * This blocked the 2.11BSD Bourne shell: readc() does
 *   register char c; c = peekc;
 * where peekc carries a sentinel bit MARK = 0100000 that char
 * truncation is supposed to strip on readback.
 *
 * main() returns the number of FAILED sub-tests (exit 0 == all pass).
 */

char g_c;
long g_l;
char g_buf[4];

/* 0100012 = bit15 | 012 ; (unsigned char)0100012 == 012 */
int
regfn(p)
	int p;
{
	register char c;
	c = p;
	return (c & 0177777);
}

int
locfn(p)
	int p;
{
	char c;
	c = p;
	return (c & 0177777);
}

int
glbfn(p)
	int p;
{
	g_c = p;
	return (g_c & 0177777);
}

/* the exact Bourne shell sentinel-strip pattern: MARK must not survive */
int
markfn(peekc)
	int peekc;
{
	register char c;
	c = peekc;		/* MARK (0100000) must be stripped */
	return (c & 0177777);
}

/* char assigned from a long in memory (template: long mem -> char) */
int
longfn()
{
	char c;
	g_l = 0x340A;		/* low byte 0x0A == 012, higher bits set */
	c = g_l;
	return (c & 0177777);
}

int
main()
{
	int fails;

	fails = 0;

	if (regfn(0100012) != 012)
		fails++;
	if (locfn(0100012) != 012)
		fails++;
	if (glbfn(0100012) != 012)
		fails++;
	if (markfn(012 | 0100000) != 012)
		fails++;
	if (longfn() != 012)
		fails++;

	return fails;
}
