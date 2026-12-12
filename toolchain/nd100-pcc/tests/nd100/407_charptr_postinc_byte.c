/* Charptr post-increment: p++ must advance by 1 byte,
 * crossing word boundaries correctly.
 * T=word addr, X=byte offset. When X goes from 1 to 2,
 * T must increment and X must wrap to 0.
 */
char g[8];

int test_postinc()
{
	char *p;
	p = g;
	*p++ = 10;
	*p++ = 20;
	*p++ = 30;
	*p++ = 40;
	*p++ = 50;

	p = g;
	if (*p++ != 10) return 1;
	if (*p++ != 20) return 2;
	if (*p++ != 30) return 3;
	if (*p++ != 40) return 4;
	if (*p++ != 50) return 5;
	return 0;
}

main()
{
	return test_postinc();
}
