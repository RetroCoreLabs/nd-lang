/*
 * Test 650: Interleaved reads/writes between near and far zones.
 *
 * Alternates operations between near-zone and far-zone variables
 * to detect if the spill redirect mechanism corrupts state when
 * switching between direct B-relative and _ovf addressing.
 */

int g_acc;

int
accumulate(v) int v; { g_acc = g_acc + v; return g_acc; }

int
test_interleave(n)
	int n;
{
	int arr[118];
	int na, nb, nc;
	int i;

	na = 10;
	nb = 20;
	nc = 30;
	g_acc = 0;

	/* Interleave: write far, read near, write far, read near */
	i = 0;
	while (i < 118) {
		arr[i] = na + i;     /* far write using near read */
		nb = nb + 1;         /* near write */
		arr[i] = arr[i] + nb; /* far read + far write */
		i = i + 1;
	}

	/* Verify near after interleaved loop */
	if (na != 10) return 1;
	/* nb = 20 + 118 iterations = 138 */
	if (nb != 138) return 2;
	if (nc != 30) return 3;

	/* Accumulate from alternating zones */
	accumulate(na);          /* near */
	accumulate(arr[0]);      /* far: 10+0+21 = 31 */
	accumulate(nb);          /* near */
	accumulate(arr[117]);    /* far: 10+117+138 = 265 */
	accumulate(nc);          /* near */

	/* g_acc = 10 + 31 + 138 + 265 + 30 = 474 */
	if (g_acc != 474) return 4;

	/* Cross-zone assignment */
	na = arr[50];            /* far -> near */
	arr[0] = nc;             /* near -> far */

	if (arr[0] != 30) return 5;
	/* arr[50] = 10+50+(20+51) = 131 */
	if (na != 131) return 6;

	return 0;
}

main()
{
	return test_interleave(1);
}
