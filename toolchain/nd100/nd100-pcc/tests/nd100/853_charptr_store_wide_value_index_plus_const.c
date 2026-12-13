/*
 * Store a value wider than char at a variable-plus-constant index
 * through a local char pointer, and with RHS forms other than a plain
 * variable: v + 1, (char)v and a long (BSD port bug #107 variants).
 * Also the store under && and ?:, where the extracted index must not
 * move a side effect out of the condition.
 *
 * Before the fix each store below stopped ccom with
 * "cannot color graph - COLORMAP() bug?".
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char buf[16];
int cnt;

clr()
{
	int i;

	for (i = 0; i < 16; i++)
		buf[i] = '.';
}

st_ptr(n, v)
int n, v;
{
	char *desc;

	desc = buf;
	desc[n+1] = v;
}

st_expr(n, v)
int n, v;
{
	char *desc;

	desc = buf;
	desc[n+1] = v + 1;
}

st_cast(n, v)
int n, v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = (char)v;
	for (i = 0; i < 16; i++)
		buf[i] = desc[i];
}

st_long(n, v)
int n;
long v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = v;
	for (i = 0; i < 16; i++)
		buf[i] = desc[i];
}

st_andand(f, n, v)
int f, n, v;
{
	char *desc;

	desc = buf;
	if (f && (desc[n+1] = v))
		cnt++;
}

st_quest(f, n, v)
int f, n, v;
{
	char *desc;

	desc = buf;
	return (f ? (desc[n+1] = v) : 0);
}

main()
{
	clr();
	st_ptr(4, 'p');
	if (buf[5] != 'p' || buf[4] != '.' || buf[6] != '.')
		return 1;

	clr();
	st_ptr(6, 'r');
	if (buf[7] != 'r' || buf[6] != '.' || buf[8] != '.')
		return 2;

	clr();
	st_expr(2, 'a');
	if (buf[3] != 'b' || buf[2] != '.' || buf[4] != '.')
		return 3;

	clr();
	st_cast(9, 'z');
	if (buf[10] != 'z' || buf[9] != '.' || buf[11] != '.')
		return 4;

	clr();
	st_long(1, 0x10043L);
	if (buf[2] != 'C' || buf[1] != '.' || buf[3] != '.')
		return 5;

	clr();
	cnt = 0;
	st_andand(0, 3, 'w');
	if (buf[4] != '.' || cnt != 0)
		return 6;
	st_andand(1, 3, 'w');
	if (buf[4] != 'w' || cnt != 1)
		return 7;

	clr();
	if (st_quest(0, 8, 'e') != 0 || buf[9] != '.')
		return 8;
	if (st_quest(1, 8, 'e') != 'e' || buf[9] != 'e')
		return 9;
	return 0;
}
