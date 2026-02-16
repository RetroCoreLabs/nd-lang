/*
 * test_fputs.c - Test fputs (bare-metal console stub)
 */

int puts();
int fputs();

int
main()
{
	fputs("Hello ", 0);
	fputs("World", 0);
	puts("");
	fputs("OK", 0);
	puts("");
	return 0;
}
