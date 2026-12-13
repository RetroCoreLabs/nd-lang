/* Char array initialization: verify initialized globals
 * are laid out correctly. Each pair of chars should pack
 * into one word. Tests the initializer (ninval) output.
 *
 * Currently XFAIL: ninval emits .word per char instead
 * of .byte, so initialized arrays are 2x too large.
 * The charptr runtime access reads wrong locations.
 */

char g2[2] = { 65, 66 };
char g4[4] = { 65, 66, 67, 68 };
char g_hello[6] = "Hello";

int test_init_g2()
{
	char *p;
	p = g2;
	if (p[0] != 65) return 1;
	if (p[1] != 66) return 2;
	return 0;
}

int test_init_g4()
{
	char *p;
	p = g4;
	if (p[0] != 65) return 3;
	if (p[1] != 66) return 4;
	if (p[2] != 67) return 5;
	if (p[3] != 68) return 6;
	return 0;
}

int test_init_string()
{
	char *p;
	p = g_hello;
	if (p[0] != 72) return 7;
	if (p[1] != 101) return 8;
	if (p[4] != 111) return 9;
	if (p[5] != 0) return 10;
	return 0;
}

main()
{
	int r;
	r = test_init_g2();
	if (r) return r;
	r = test_init_g4();
	if (r) return r;
	r = test_init_string();
	if (r) return r;
	return 0;
}
