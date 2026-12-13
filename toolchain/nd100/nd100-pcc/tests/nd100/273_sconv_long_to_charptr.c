/* Test: SCONV long-to-char through pointer dereference (Fix #78) */
/* From disklabel.c - long f(); *p = f() fails with missing SCONV */

long getval()
{
	return 42;
}

int
main()
{
	char buf[4];
	char *p;

	p = buf;
	*p = getval();
	if (buf[0] != 42)
		return 1;
	return 0;
}
