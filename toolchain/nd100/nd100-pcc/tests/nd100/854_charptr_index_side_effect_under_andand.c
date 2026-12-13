/*
 * A char * index with a side effect, inside the right operand of
 * && || or ?:.  The side effect must only happen when that operand is
 * evaluated.
 *
 * Found while fixing BSD port bugs #106/#107: classb_reduce() Level 1
 * moves the int index of charptr arithmetic to a TEMP via ecomp(),
 * which emits it before the whole statement, so i++ ran even when
 * the && short-circuited.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char buf[16];
char *q;
int c, i, j, calls;

nxt()
{
	calls++;
	return 1;
}

and_inc()
{
	if (c && q[i++ + j])
		c = 2;
}

or_inc()
{
	if (c || q[i++ + j])
		c = 3;
}

quest_inc()
{
	return (c ? q[i++ + j] : 0);
}

and_call()
{
	if (c && q[nxt() + j])
		c = 4;
}

and_asg()
{
	if (c && q[(i = 7) + j])
		c = 5;
}

main()
{
	int k, r;

	for (k = 0; k < 16; k++)
		buf[k] = 'a' + k;
	q = buf;
	j = 1;

	c = 0; i = 2;
	and_inc();
	if (i != 2 || c != 0)
		return 1;
	c = 1; i = 2;
	and_inc();
	if (i != 3 || c != 2)
		return 2;

	c = 1; i = 2;
	or_inc();
	if (i != 2 || c != 3)
		return 3;
	c = 0; i = 2;
	or_inc();
	if (i != 3 || c != 3)
		return 4;

	c = 0; i = 2;
	r = quest_inc();
	if (i != 2 || r != 0)
		return 5;
	c = 1; i = 2;
	r = quest_inc();
	if (i != 3 || r != 'a' + 3)
		return 6;

	c = 0; calls = 0;
	and_call();
	if (calls != 0 || c != 0)
		return 7;
	c = 1; calls = 0;
	and_call();
	if (calls != 1 || c != 4)
		return 8;

	c = 0; i = 2;
	and_asg();
	if (i != 2 || c != 0)
		return 9;
	c = 1; i = 2;
	and_asg();
	if (i != 7 || c != 5)
		return 10;

	return 0;
}
