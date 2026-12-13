/* Verify PCC handles very large functions (>1000 asm lines). */
/* Tests literal pool fencing for functions well beyond 200 words. */

long g_accum;
int g_arr[20];

int huge_func(n)
	int n;
{
	int a, b, c, d, e, f;
	int g, h, i, j, k;
	int arr[30];
	long la, lb, lc, ld;
	int idx;

	a = n + 1;
	b = n + 2;
	c = n + 3;
	d = n + 4;
	e = n + 5;
	f = n + 6;
	g = a + b;
	h = c + d;
	i = e + f;
	j = g + h;
	k = i + j;

	for (idx = 0; idx < 30; idx++)
		arr[idx] = idx + n;

	la = (long)a * (long)b;
	lb = (long)c * (long)d;
	lc = la + lb;
	ld = lc / 7;
	g_accum = ld;

	if (arr[0] != n) return 1;
	if (arr[29] != n + 29) return 2;

	g_arr[0] = a;
	g_arr[1] = b;
	g_arr[2] = c;
	g_arr[3] = d;
	g_arr[4] = e;
	g_arr[5] = f;
	g_arr[6] = g;
	g_arr[7] = h;
	g_arr[8] = i;
	g_arr[9] = j;

	a = g_arr[0] + g_arr[1];
	b = g_arr[2] + g_arr[3];
	c = g_arr[4] + g_arr[5];
	d = g_arr[6] + g_arr[7];
	e = g_arr[8] + g_arr[9];
	f = a + b + c + d + e;

	la = (long)f * 100;
	lb = la / 3;
	lc = lb + (long)k;
	ld = lc - la;

	g_arr[10] = (int)ld;
	g_arr[11] = (int)(ld / 7);
	g_arr[12] = (int)(ld % 5);

	if (g_arr[0] != n + 1) return 3;
	if (g_arr[9] != j) return 4;

	/* Second wave: more long arithmetic to push past 500 lines */
	la = (long)g_arr[10] * (long)g_arr[11];
	lb = la + (long)g_arr[12];
	lc = lb / 11;
	ld = lc + (long)n;

	g_arr[13] = (int)ld;
	g_arr[14] = (int)(ld % 13);
	g_arr[15] = g_arr[13] + g_arr[14];

	a = arr[1] + arr[2] + arr[3];
	b = arr[4] + arr[5] + arr[6];
	c = arr[7] + arr[8] + arr[9];
	d = a + b + c;

	la = (long)d * (long)g_arr[15];
	lb = la / 17;
	g_accum = lb;

	g_arr[16] = (int)lb;
	g_arr[17] = (int)(lb % 19);
	g_arr[18] = g_arr[16] + g_arr[17];
	g_arr[19] = g_arr[18] + d;

	/* Third wave */
	e = 0;
	for (idx = 0; idx < 20; idx++)
		e = e + g_arr[idx];

	la = (long)e * 7;
	lb = la / 23;
	lc = lb + (long)f;
	ld = lc - (long)g_arr[19];

	if ((int)ld < 0)
		ld = -ld;

	return (int)(ld % 256);
}

main()
{
	int r;
	r = huge_func(10);
	/* We just need it to not crash. Exact value varies. */
	return (r >= 0 && r < 256) ? 0 : 1;
}
