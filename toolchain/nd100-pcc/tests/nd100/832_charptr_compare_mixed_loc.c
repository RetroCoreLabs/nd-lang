/*
 * Relational comparison of char pointers held in different storage
 * locations: global vs stack local, local vs local, and computed
 * (register) operands.  Exercises both the chpcomp (memory operand)
 * and twolcomp (register/register) paths, including the case where
 * exactly one operand is a global (single NRES load).  Returns 0 on
 * success, else the first failing check number.
 */

char buf[64];
char *g;

main()
{
	char *a;
	char *b;
	int i, j;

	/* Local vs local (both stack OREG). */
	a = buf + 3;
	b = buf + 1;
	if (!(a > b))  return 1;
	if (a <= b)    return 2;
	if (a == b)    return 3;

	/* Global vs local (one NRES load, one OREG). */
	g = buf + 2;
	a = buf + 5;
	if (!(a > g))  return 4;
	if (!(g < a))  return 5;
	if (g == a)    return 6;

	/* Local vs global, reversed operand order. */
	a = buf + 1;
	g = buf + 7;
	if (!(a < g))  return 7;
	if (a >= g)    return 8;

	/* Computed operands (register path, twolcomp). */
	i = 6;
	j = 2;
	if (!(buf + i > buf + j)) return 9;
	if (buf + j > buf + i)    return 10;
	if (buf + i == buf + j)   return 11;

	/* Computed vs global. */
	g = buf + 4;
	i = 9;
	if (!(buf + i > g)) return 12;
	if (buf + i <= g)   return 13;

	/* Equal computed operands. */
	i = 5;
	j = 5;
	if (buf + i != buf + j)   return 14;
	if (!(buf + i == buf + j)) return 15;

	return 0;
}
