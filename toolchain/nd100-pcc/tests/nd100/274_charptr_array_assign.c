/* Test: char *a[] element assignment from char * variable (Fix #76) */
/* From execvp.c - a[0] = b where a is local char*[] */

int
main()
{
	char *a[2];
	char *b;

	b = "hello";
	a[0] = b;
	a[1] = "world";

	if (*a[0] != 'h')
		return 1;
	if (*a[1] != 'w')
		return 2;
	return 0;
}
