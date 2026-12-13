/*
 * Bug #119 regression: nested loops, each with a comma operator in its
 * controlling expression.  Verifies the inner loop's comma side effect
 * is re-armed on every outer iteration and not hoisted.
 * main() returns the number of FAILED sub-tests.
 */

int
n1()
{
	int oi, ii, total, oc, ic;

	total = 0;
	oi = 0;
	while (oc = oi, oc < 3) {
		ii = 0;
		while (ic = ii, ic < 4) {
			total++;
			ii++;
		}
		oi++;
	}
	/* outer 3 times, inner 4 times each -> total == 12 */
	if (total == 12)
		return 0;
	return 1;
}

int
main()
{
	return n1();
}
