/*
 * Difference of two char pointers compared with 0.
 *
 * clocal() (arch/nd100/local.c) lowers a char pointer difference to
 * MINUS int(long TEMP, long TEMP), which only the Zr template matches.
 * For == 0 / != 0 pass 2 first tries the MINUS for condition codes;
 * the failed match made setbin() (arch/nd100/order.c) rewrite it to
 * PLUS int(long, UMINUS long), which matches nothing: "Cannot generate
 * code, op +".  The TEMP assignments also warned "illegal combination
 * of pointer and integer" for every char pointer difference.  2.11BSD
 * port Bug #037 (usr.bin/dc/dc.c length(p) == 0).
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char buf[100];

struct blk {
	char *rd;
	char *wt;
	char *beg;
};

struct blk gb;

length(p)
struct blk *p;
{
	return (p->wt - p->beg);
}

main()
{
	char *a, *b;
	int z;
	struct blk *p;

	a = buf;
	b = buf + 3;
	z = (a - b) == 0;
	if (z != 0) return 1;
	z = (a - b) != 0;
	if (z != 1) return 2;
	if ((a - b) == 0) return 3;
	if (!(a - b)) return 4;
	b = a;
	if ((a - b) != 0) return 5;
	if (0 != (a - b)) return 6;
	z = (b - a) == 0;
	if (z != 1) return 7;
	b = buf + 1;
	if ((b - a) == 0) return 8;
	if ((b - a) != 1) return 9;

	p = &gb;
	p->beg = p->wt = buf + 5;
	if (!(p->wt - p->beg == 0)) return 10;
	p->wt = buf + 6;
	if (p->wt - p->beg == 0) return 11;
	if (length(p) != 1) return 12;
	return 0;
}
