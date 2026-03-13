/*
 * Bug report: large frame + charptr comparison
 * Far-zone B-relative offsets (e.g., B-558) can't become OREGs
 * because notoff() rejects offsets outside [-128,127].
 *
 * Minimal reproducer: int abuf[512]; char b[82]; char *bp;
 *   bp = b; if (bp < b + 64) ...
 *
 * This is a spill mechanism bug: word-type spill variables
 * are handled but char array access has PCONV between REG B
 * and the offset, so the spill pattern doesn't match.
 *
 * Reproducer from: ps.c getcmd pattern
 */

int result;

int test(n)
int n;
{
	int abuf[512];
	char b[82];
	char *bp;
	int i;

	abuf[0] = n;
	bp = b;
	for (i = 0; i < 10; i++)
		*bp++ = i + 65;
	*bp = 0;

	bp = b;
	if (bp < b + 64)
		result = 1;
	else
		result = 0;

	return result + abuf[0];
}

int main()
{
	int r;
	r = test(100);
	/* result should be 1 (bp < b+64), plus abuf[0]=100 */
	if (r != 101) return 1;
	return 0;
}
