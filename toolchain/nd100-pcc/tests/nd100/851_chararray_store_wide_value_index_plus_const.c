/*
 * Store a value wider than char into a local char array at a
 * variable-plus-constant index (BSD port bug #107).
 *
 * Before the fix each of the store functions below stopped ccom with
 * "cannot color graph - COLORMAP() bug?".  The failing matrix from
 * the report: index n+1 AND a stored value wider than char.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

int ok;

/* int n, int v */
st_ii(n, v)
int n, v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = v;
	return (desc[n] == '.' && desc[n+1] == v && desc[n+2] == '.');
}

/* short n, short v */
st_ss(n, v)
short n, v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = v;
	return (desc[n] == '.' && desc[n+1] == v && desc[n+2] == '.');
}

/* short n, int v */
st_si(n, v)
short n;
int v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = v;
	return (desc[n] == '.' && desc[n+1] == v && desc[n+2] == '.');
}

/* int n, short v */
st_is(n, v)
int n;
short v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n+1] = v;
	return (desc[n] == '.' && desc[n+1] == v && desc[n+2] == '.');
}

/* n-1 and n+2 */
st_minus_plus2(n, v)
int n, v;
{
	char desc[16];
	int i;

	for (i = 0; i < 16; i++)
		desc[i] = '.';
	desc[n-1] = v;
	desc[n+2] = v + 1;
	return (desc[n-1] == v && desc[n] == '.' && desc[n+1] == '.' &&
	    desc[n+2] == v + 1 && desc[n+3] == '.');
}

main()
{
	/* even and odd n, so the byte lands in both halves of a word */
	if (!st_ii(4, 'x'))
		return 1;
	if (!st_ii(5, 'y'))
		return 2;
	if (!st_ss(6, 'a'))
		return 3;
	if (!st_ss(3, 'b'))
		return 4;
	if (!st_si(8, 'c'))
		return 5;
	if (!st_is(9, 'd'))
		return 6;
	if (!st_minus_plus2(4, 'k'))
		return 7;
	if (!st_minus_plus2(7, 'm'))
		return 8;
	return 0;
}
