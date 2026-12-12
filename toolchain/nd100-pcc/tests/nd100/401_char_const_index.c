/* Constant-index global char array access.
 * g[0], g[1] etc with literal indices on global char arrays.
 *
 * Currently XFAIL: code gen uses word loads (lda i [.word _g+N])
 * instead of byte pointer access (lbyt). With packed data
 * (2 chars/word), word loads read wrong values.
 */

char g[8];

int test_const_index()
{
	char *p;

	/* Write via charptr (known working) */
	p = g;
	p[0] = 10;
	p[1] = 20;
	p[2] = 30;
	p[3] = 40;
	p[4] = 50;
	p[5] = 60;
	p[6] = 70;
	p[7] = 80;

	/* Read back via constant index on global array */
	if (g[0] != 10) return 1;
	if (g[1] != 20) return 2;
	if (g[2] != 30) return 3;
	if (g[3] != 40) return 4;
	if (g[4] != 50) return 5;
	if (g[5] != 60) return 6;
	if (g[6] != 70) return 7;
	if (g[7] != 80) return 8;

	return 0;
}

main()
{
	return test_const_index();
}
