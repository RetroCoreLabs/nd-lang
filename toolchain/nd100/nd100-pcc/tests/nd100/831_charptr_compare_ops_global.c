/*
 * Exhaustive relational operator coverage for two GLOBAL char pointers.
 * Global operands stay in memory, so the comparison exercises the
 * chpcomp (memory right operand) path.  Returns 0 on success, else the
 * number of the first failing check (1..N).
 */

char buf[64];
char *p;
char *q;

main()
{
	/* Case 1: p above q by word address (different words). */
	p = buf + 4;
	q = buf + 0;
	if (!(p > q))  return 1;
	if (!(p >= q)) return 2;
	if (p < q)     return 3;
	if (p <= q)    return 4;
	if (p == q)    return 5;
	if (!(p != q)) return 6;

	/* Case 2: symmetric, q above p. */
	p = buf + 0;
	q = buf + 8;
	if (p > q)     return 7;
	if (p >= q)    return 8;
	if (!(p < q))  return 9;
	if (!(p <= q)) return 10;
	if (p == q)    return 11;
	if (!(p != q)) return 12;

	/* Case 3: equal pointers. */
	p = buf + 6;
	q = buf + 6;
	if (p > q)     return 13;
	if (!(p >= q)) return 14;
	if (p < q)     return 15;
	if (!(p <= q)) return 16;
	if (!(p == q)) return 17;
	if (p != q)    return 18;

	/* Case 4: byte-offset tiebreak, SAME word address. */
	p = buf + 1;
	q = buf + 0;
	if (!(p > q))  return 19;
	if (!(p >= q)) return 20;
	if (p < q)     return 21;
	if (p <= q)    return 22;
	if (p == q)    return 23;
	if (!(p != q)) return 24;

	/* Case 5: byte-offset tiebreak, same word, higher word index. */
	p = buf + 5;
	q = buf + 4;
	if (!(p > q))  return 25;
	if (p <= q)    return 26;

	/* Case 6: crossing a word boundary by one byte. */
	p = buf + 2;
	q = buf + 1;
	if (!(p > q))  return 27;
	if (p < q)     return 28;

	return 0;
}
