/*
 * Bug #119 regression: the realistic Bourne shell idiom that motivated
 * the report -- a comma operator in a while condition whose left
 * operand reads through a char pointer and advances it.  This also
 * guards the interaction with the charptr CLASSB machinery
 * (Fix #114/#117/#118).  main() returns the number of FAILED sub-tests.
 */

char g_src[8];

/* count characters until the terminator, c = *p++ in the comma left */
int
c1()
{
	char *p;
	int c, n;

	g_src[0] = 'a';
	g_src[1] = 'b';
	g_src[2] = 'c';
	g_src[3] = 'd';
	g_src[4] = 'e';
	g_src[5] = 0;

	p = g_src;
	n = 0;
	c = -1;
	while (c = *p++, c != 0) {
		n++;
		if (n > 50)
			break;
	}
	/* 5 non-null chars consumed, then c==0 stops -> n==5, c==0 */
	if (n == 5 && c == 0)
		return 0;
	return 1;
}

int
main()
{
	return c1();
}
