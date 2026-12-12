/*
 * char * plus an int that comes from a function call: q[f()],
 * q + f(), f() + q, gbuf[f()], and the forms used as load, store,
 * compound assignment and increment.
 *
 * Found by the char-access edge sweep while fixing BSD port bugs
 * #106/#107.  Before the fix every function below stopped ccom with
 * "cannot color graph - COLORMAP() bug?": the char * was loaded into
 * TX first and had to stay live across the call.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char buf[16];
char gb[16];
char *q;
char *r;
int c, calls;

idxf()
{
	calls++;
	return 2;
}

rd()
{
	c = q[idxf()];
}

add()
{
	r = q + idxf();
}

radd()
{
	r = idxf() + q;
}

garr()
{
	c = gb[idxf()];
}

st()
{
	q[idxf()] = 'Q';
}

pleq()
{
	q[idxf()] += 3;
}

inc()
{
	gb[idxf()]++;
}

lcl()
{
	char *p;

	p = q;
	return (p[idxf() + 1]);
}

main()
{
	int k;

	for (k = 0; k < 16; k++) {
		buf[k] = 'a' + k;
		gb[k] = 'A' + k;
	}
	q = &buf[3];
	calls = 0;

	rd();
	if (c != 'a' + 5 || calls != 1)
		return 1;
	add();
	if (r != &buf[5] || calls != 2)
		return 2;
	radd();
	if (r != &buf[5] || calls != 3)
		return 3;
	garr();
	if (c != 'A' + 2 || calls != 4)
		return 4;
	st();
	if (buf[5] != 'Q' || buf[4] != 'a' + 4 || buf[6] != 'a' + 6)
		return 5;
	pleq();
	if (buf[5] != 'Q' + 3 || calls != 6)
		return 6;
	inc();
	if (gb[2] != 'A' + 3 || gb[1] != 'A' + 1 || calls != 7)
		return 7;
	if (lcl() != 'a' + 6 || calls != 8)
		return 8;
	return 0;
}
