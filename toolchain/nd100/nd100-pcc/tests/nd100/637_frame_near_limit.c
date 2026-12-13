/* Test: Frame near 127-word B-relative limit. */
/* Verifies ,b offsets work up to -128. */

int g_check;

int big_call(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)
	int a1; int a2; int a3; int a4; int a5;
	int a6; int a7; int a8; int a9; int a10;
{
	return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10;
}

int huge_locals(n)
	int n;
{
	int a[100];
	int i, sum, err;
	long lv1, lv2;

	for (i = 0; i < 100; i++)
		a[i] = i + n;
	lv1 = (long)a[0] + (long)a[50];
	lv2 = lv1 + (long)a[99];
	sum = (int)lv2;
	err = big_call(a[0], a[10], a[20], a[30], a[40],
	               a[50], a[60], a[70], a[80], a[90]);
	g_check = sum + err;
	return g_check;
}

main()
{
	int r;

	r = huge_locals(1);
	/* a[i] = i+1. lv1=1+51=52, lv2=52+100=152, sum=152 */
	/* big_call: 1+11+21+31+41+51+61+71+81+91 = 460 */
	/* g_check = 152 + 460 = 612 */
	if (r != 612)
		return 1;
	return 0;
}
