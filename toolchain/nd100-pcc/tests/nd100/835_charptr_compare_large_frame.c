/*
 * Char pointer comparison with LOCAL operands in a LARGE stack frame,
 * so their B-relative offsets fall in the far zone (> 127 words) and
 * upput must redirect the LSW read through the overflow area.  chpcomp
 * reads the right operand's two words via "lda AR" / "lda UR"; this
 * checks that the far-zone LSW address is computed correctly.
 * Returns 0 on success, else the first failing check number.
 */

char buf[64];

main()
{
	char pad[400];
	char *a;
	char *b;
	int i;

	/* Touch pad so it is not optimized away and frame stays large. */
	for (i = 0; i < 400; i = i + 1)
		pad[i] = 0;

	a = buf + 6;
	b = buf + 2;
	if (!(a > b))  return 1;
	if (a <= b)    return 2;
	if (a == b)    return 3;
	if (!(a != b)) return 4;

	a = buf + 1;
	b = buf + 9;
	if (!(a < b))  return 5;
	if (a >= b)    return 6;

	/* Byte-offset tiebreak in the far frame. */
	a = buf + 3;
	b = buf + 2;
	if (!(a > b))  return 7;
	if (a < b)     return 8;

	a = buf + 4;
	b = buf + 4;
	if (!(a == b)) return 9;
	if (a != b)    return 10;

	return 0;
}
