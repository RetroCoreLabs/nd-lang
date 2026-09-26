/*
 * A long compared with 0 (x >= 0, 0 > x) when the long is in the TX
 * pair, not AD.
 *
 * The "long >= 0" template (arch/nd100/table.c) tested "bskp one 0170
 * da" whatever register the long was in; with the value in TX it
 * tested an unrelated A.  Found by the depth-4 random expression sweep;
 * wrong in HEAD bfa9f06 and the Jul 2026 compiler.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

unsigned gu0, gu1;
char luc;
int r, t;

main()
{
	gu0 = 1;
	gu1 = 7;
	luc = 0;
	t = (((char)255) < ((unsigned long)3L)) >
	    ((((unsigned)7) & ((signed char)127)) - (2147483647L & gu0));
	if (t != 0)
		return 1;
	t = ((-(gu1)) >> 7) & (~(0 < luc));
	if (t != 511)
		return 2;
	r = (((((char)255) < ((unsigned long)3L)) >
	    ((((unsigned)7) & ((signed char)127)) - (2147483647L & gu0))) -
	    (((-(gu1)) >> 7) & (~(0 < luc))));
	if (r != -511)
		return 3;
	return 0;
}
