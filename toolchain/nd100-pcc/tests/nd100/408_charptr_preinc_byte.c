/* Charptr pre-increment: ++p must advance by 1 byte.
 * Tests word boundary crossing and read-after-increment.
 */
char g[6];

int test_preinc()
{
	char *p;
	p = g;
	p[0] = 65;
	p[1] = 66;
	p[2] = 67;
	p[3] = 68;
	p[4] = 69;

	p = g;
	if (*++p != 66) return 1;
	if (*++p != 67) return 2;
	if (*++p != 68) return 3;
	if (*++p != 69) return 4;
	return 0;
}

main()
{
	return test_preinc();
}
