/* Bug 042: long vs double SCONV.
 * l = arg2 (long = double) then if (l != arg2).
 * Long uses AD pair, double uses TAD triple.
 * They share A and D registers -> COLORMAP.
 * From pow.c and awk/tran.c patterns.
 */
double glob_d;
long glob_l;

int truncates_exact(arg2)
double arg2;
{
	long l;
	l = arg2;
	glob_l = l;
	glob_d = arg2;
	return (l == (long)glob_d);
}

main()
{
	if (truncates_exact(5.0) != 1) return 1;
	if (glob_l != 5) return 2;
	return 0;
}
