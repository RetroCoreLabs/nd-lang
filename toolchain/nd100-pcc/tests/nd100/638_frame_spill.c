/* Test: Frame exceeding 127-word limit triggers spill. */
/* Verifies static spill mechanism for very large frames. */

int g_check;

int big_call(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)
	int a1; int a2; int a3; int a4; int a5;
	int a6; int a7; int a8; int a9; int a10;
{
	return a1 + a5 + a10;
}

int spill_frame(n)
	int n;
{
	int a[110];
	int i, sum, err;
	long lv1, lv2;

	for (i = 0; i < 110; i++)
		a[i] = i + n;
	lv1 = (long)a[0] + (long)a[55];
	lv2 = lv1 + (long)a[109];
	sum = (int)lv2;
	err = big_call(a[0], a[10], a[20], a[30], a[40],
	               a[50], a[60], a[70], a[80], a[90]);
	g_check = sum + err;
	return g_check;
}

main()
{
	int r;

	r = spill_frame(1);
	/* a[i] = i+1. lv1=1+56=57, lv2=57+110=167, sum=167 */
	/* big_call: a[0]+a[40]+a[90] = 1+41+91 = 133 */
	/* g_check = 167 + 133 = 300 */
	if (r != 300)
		return 1;
	return 0;
}
