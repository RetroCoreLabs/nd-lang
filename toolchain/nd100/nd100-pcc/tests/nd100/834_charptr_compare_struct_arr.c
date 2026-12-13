/*
 * Char pointer comparisons where an operand is a struct member or an
 * array element.  These present the right operand as a memory node with
 * a NONZERO offset (SNAME+off for globals, SOREG+off for locals), which
 * chpcomp reads via "lda AR" / "lda UR"; the LSW read must land on
 * offset+1.  Also covers char pointers passed as function parameters.
 * Returns 0 on success, else the first failing check number.
 */

char buf[64];

struct pair {
	char *lo;
	char *hi;
};

struct pair gp;

int
cmp_params(a, b)
char *a;
char *b;
{
	if (a < b)
		return -1;
	if (a > b)
		return 1;
	return 0;
}

main()
{
	struct pair lp;
	char *cpa[4];
	int i;

	/* Global struct members. */
	gp.lo = buf + 1;
	gp.hi = buf + 9;
	if (!(gp.lo < gp.hi)) return 1;
	if (gp.lo >= gp.hi)   return 2;
	if (gp.lo == gp.hi)   return 3;
	if (!(gp.hi > gp.lo)) return 4;

	/* Local struct members (stack, nonzero offset). */
	lp.lo = buf + 2;
	lp.hi = buf + 6;
	if (!(lp.lo < lp.hi)) return 5;
	if (lp.hi <= lp.lo)   return 6;

	/* Mix: local member vs global member. */
	if (!(lp.lo < gp.hi)) return 7;
	if (gp.hi <= lp.lo)   return 8;

	/* Array of char pointers. */
	cpa[0] = buf + 0;
	cpa[1] = buf + 3;
	cpa[2] = buf + 3;
	cpa[3] = buf + 7;
	if (!(cpa[0] < cpa[1])) return 9;
	if (!(cpa[1] == cpa[2])) return 10;
	if (!(cpa[3] > cpa[2])) return 11;
	if (cpa[3] < cpa[0])    return 12;

	/* Char pointers as function parameters. */
	if (cmp_params(buf + 1, buf + 4) != -1) return 13;
	if (cmp_params(buf + 8, buf + 2) != 1)  return 14;
	if (cmp_params(buf + 5, buf + 5) != 0)  return 15;

	/* do-while condition walking a pointer. */
	i = 0;
	{
		char *s;
		s = buf;
		do {
			i = i + 1;
			s = s + 1;
		} while (s < buf + 4);
	}
	if (i != 4) return 16;

	return 0;
}
