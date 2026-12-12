/* Bug: Cannot generate code, op TEMP
 * Pattern: a = ep - (char *)lspace
 * char * subtraction from int * cast to char * creates a CLASSB TEMP
 * that the code generator cannot handle.
 * The while loop with char * function call is required to trigger it.
 * From sort.c line 429.
 */
int *lspace;
char *
somefunc(ep)
char *ep;
{
	return ep;
}

int
test_charptr_sub()
{
	int a;
	char *ep;

	while((int)somefunc(ep) == -1)
		ep -= 512;
	a = ep - (char *)lspace;
	return a;
}

main()
{
	return 0;
}
