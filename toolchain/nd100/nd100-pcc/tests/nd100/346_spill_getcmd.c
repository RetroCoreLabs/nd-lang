/*
 * Bug report: ps.c getcmd pattern
 * Large frame with int array + char array + char pointer ops.
 *
 * int abuf[512] causes massive frame overflow.
 * Combined with char b[82] and char pointer operations,
 * triggers multiple spill-path failures.
 *
 * Reproducer from: ps.c:861 getcmd() function
 */

int test(pid)
int pid;
{
	int abuf[512];
	char b[82];
	char *bp;
	int i, sum;

	abuf[0] = pid;
	abuf[1] = pid + 1;
	bp = b;
	for (i = 0; i < 10; i++)
		*bp++ = (i + 48);
	*bp = 0;

	sum = 0;
	bp = b;
	for (i = 0; i < 10; i++) {
		sum = sum + *bp;
		bp++;
	}

	return sum + abuf[0] + abuf[1];
}

int main()
{
	int r;
	r = test(5);
	/* chars: 48+49+50+51+52+53+54+55+56+57 = 525 */
	/* abuf[0]=5, abuf[1]=6, total = 536 */
	if (r != 536) return 1;
	return 0;
}
