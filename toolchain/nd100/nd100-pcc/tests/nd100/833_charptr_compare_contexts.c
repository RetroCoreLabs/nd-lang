/*
 * Char pointer comparisons used in non-branch contexts: as an assigned
 * value, inside a ternary, inside loop conditions, and combined with
 * && / ||.  These force the comparison into forms other than a bare
 * if-branch and exercise value materialization of the boolean result.
 * Returns 0 on success, else the first failing check number.
 */

char buf[64];
char *p;
char *q;

main()
{
	int r;
	int count;
	char *s;

	/* Comparison result assigned to an int. */
	p = buf + 4;
	q = buf + 1;
	r = (p > q);
	if (r != 1) return 1;
	r = (p < q);
	if (r != 0) return 2;
	r = (p == q);
	if (r != 0) return 3;
	r = (q < p);
	if (r != 1) return 4;

	/* Comparison in a ternary. */
	p = buf + 2;
	q = buf + 5;
	r = (p < q) ? 10 : 20;
	if (r != 10) return 5;
	r = (p > q) ? 10 : 20;
	if (r != 20) return 6;

	/* Comparison driving a while loop that walks a pointer. */
	count = 0;
	s = buf;
	q = buf + 7;
	while (s < q) {
		count = count + 1;
		s = s + 1;
	}
	if (count != 7) return 7;

	/* Comparison driving a for loop, global bound. */
	count = 0;
	q = buf + 5;
	for (s = buf; s < q; s = s + 1)
		count = count + 1;
	if (count != 5) return 8;

	/* Combined with && and ||. */
	p = buf + 3;
	q = buf + 6;
	if (!(p < q && q > p)) return 9;
	if (!(p > q || q > p)) return 10;
	if (p > q && q > p)    return 11;

	return 0;
}
