/*
 * char * plus/minus an int read through a GLOBAL pointer
 * (BSD port bug #106, reduced form).
 *
 * The int operand is UMUL(NAME ip): the pointer value must be loaded
 * into X to address *ip, while the char * already occupies the TX
 * pair.  Before the fix every function below stopped ccom with
 * "cannot color graph - COLORMAP() bug?".
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char buf[16];
char *q;
char *r;
short vals[4];
short *ip;
int c;

f1()
{
	r = q + *ip;
}

f2()
{
	c = q[*ip];
}

f3()
{
	c = q[ip[3]];
}

f4()
{
	c = *(q - *ip);
}

f5()
{
	r = *ip + q;
}

f6()
{
	c = q[*ip + 1];
}

main()
{
	int i;

	for (i = 0; i < 16; i++)
		buf[i] = 'a' + i;
	vals[0] = 5;
	vals[1] = 1;
	vals[2] = 2;
	vals[3] = 9;
	ip = vals;

	q = &buf[2];
	r = 0;
	f1();
	if (r != &buf[7])
		return 1;

	c = 0;
	f2();
	if (c != 'a' + 7)
		return 2;

	c = 0;
	f3();
	if (c != 'a' + 11)
		return 3;

	q = &buf[12];
	c = 0;
	f4();
	if (c != 'a' + 7)
		return 4;

	q = &buf[1];
	r = 0;
	f5();
	if (r != &buf[6])
		return 5;

	/* odd start offset: q[*ip + 1] crosses a word boundary */
	q = &buf[3];
	c = 0;
	f6();
	if (c != 'a' + 9)
		return 6;

	return 0;
}
