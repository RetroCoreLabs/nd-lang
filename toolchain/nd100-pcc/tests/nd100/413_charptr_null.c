/* Charptr null: (char *)0 must be T=0,X=0.
 * Comparison with NULL, assignment from NULL.
 */
char *gp;

int test_null()
{
	char *p;

	p = (char *)0;
	if (p != (char *)0) return 1;
	if (p) return 2;

	gp = (char *)0;
	if (gp != (char *)0) return 3;
	if (gp) return 4;

	return 0;
}

int test_null_after_use()
{
	char *p;
	char buf[4];

	p = buf;
	p[0] = 42;
	p = (char *)0;
	if (p != (char *)0) return 10;
	return 0;
}

main()
{
	int r;
	r = test_null();
	if (r) return r;
	r = test_null_after_use();
	if (r) return r;
	return 0;
}
