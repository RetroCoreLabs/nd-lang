/* Bug #105: Frame size overflow with large locals + many args */
/* NNN (frame size) doesn't account for argument staging area. */
/* Arguments written past frame boundary corrupt caller's frame. */

int callee(a1, a2, a3, a4, a5, a6, a7, a8)
	int a1;
	int *a2;
	char *a3;
	int a4;
	long a5;
	int a6;
	int a7;
	int *a8;
{
	return a1 + a4 + a6 + a7;
}

int large_caller(ip)
	int *ip;
{
	int localbuf[40];
	int i, err;
	long off;

	for (i = 0; i < 40; i++)
		localbuf[i] = 0;
	off = 0;
	err = callee(1, ip, (char *)localbuf, 64, off, 2, 3, &i);
	return err;
}

main()
{
	int dummy;
	int result;

	dummy = 42;
	result = large_caller(&dummy);
	/* callee returns 1 + 64 + 2 + 3 = 70 */
	if (result != 70)
		return 1;
	/* verify dummy wasn't corrupted by frame overflow */
	if (dummy != 42)
		return 2;
	return 0;
}
