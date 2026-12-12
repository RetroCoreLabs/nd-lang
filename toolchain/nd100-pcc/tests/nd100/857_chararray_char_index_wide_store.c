/*
 * char element indexed by a char variable (gb[cc]) or by cc+1, with a
 * value wider than char stored, and with += / ++ / -- on the element.
 * Global array, local array, global char * and local char * bases.
 *
 * Found by the char-access edge sweep while fixing BSD port bugs
 * #106/#107.  Before the fix each function below stopped ccom with
 * "cannot color graph - COLORMAP() bug?": reading the char index is a
 * byte load that needs TX, and so does the store.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char gb[16];
char *gq;
char cg;
int iv, gi2;

g_int(cc, v)
char cc;
int v;
{
	gb[cc] = v;
}

g_glob()
{
	gb[cg] = iv;
}

g_pleq(cc)
char cc;
{
	gb[cc] += 2;
}

g_inc(cc)
char cc;
{
	gb[cc]++;
}

g_dec1(cc)
char cc;
{
	gb[cc + 1]--;
}

q_int(cc, v)
char cc;
int v;
{
	gq[cc] = v;
}

q_plus1(cc, v)
char cc;
short v;
{
	gq[cc + 1] = v;
}

l_arr(cc, v)
char cc;
long v;
{
	char buf[16];
	int k;

	for (k = 0; k < 16; k++)
		buf[k] = '.';
	buf[cc] = v;
	buf[cc + 1] += 1;
	return (buf[cc] == 'L' && buf[cc + 1] == '.' + 1 &&
	    buf[cc - 1] == '.' && buf[cc + 2] == '.');
}

l_ptr(cc, v)
unsigned char cc;
int v;
{
	char *p;

	p = gb;
	p[cc] = v;
}

main()
{
	int k;

	for (k = 0; k < 16; k++)
		gb[k] = 'a' + k;
	gq = gb;

	g_int(3, 'X');
	if (gb[3] != 'X' || gb[2] != 'c' || gb[4] != 'e')
		return 1;
	cg = 5;
	iv = 'Y';
	g_glob();
	if (gb[5] != 'Y')
		return 2;
	g_pleq(6);
	if (gb[6] != 'g' + 2)
		return 3;
	g_inc(7);
	if (gb[7] != 'h' + 1)
		return 4;
	g_dec1(7);
	if (gb[8] != 'i' - 1)
		return 5;
	q_int(9, 'Z');
	if (gb[9] != 'Z' || gb[10] != 'k')
		return 6;
	q_plus1(10, 'W');
	if (gb[11] != 'W' || gb[10] != 'k' || gb[12] != 'm')
		return 7;
	if (!l_arr(4, 0x1004cL))
		return 8;
	if (!l_arr(9, 0x1004cL))
		return 9;
	l_ptr(12, 'V');
	if (gb[12] != 'V' || gb[13] != 'n')
		return 10;
	return 0;
}
