/* Reproducer for kernel test 60 readwrite pattern.
 * verify_write_read(char *path, int *wbuf, int nbytes, char *testname)
 * 4 calls with different wbuf pointers.
 */

int wbuf_val;

verify_write_read(path, wbuf, nbytes, testname)
char *path;
int *wbuf;
int nbytes;
char *testname;
{
	wbuf_val = wbuf[0];
}

int pat_alpha[4];
int pat_zeros[4];
int pat_ones[4];

main()
{
	int stk_buf[4];

	pat_alpha[0] = 100;
	pat_zeros[0] = 200;
	pat_ones[0] = 300;
	stk_buf[0] = 400;

	verify_write_read("/tmp/a", pat_alpha, 8, "alpha");
	if (wbuf_val != 100)
		return 1;

	verify_write_read("/tmp/b", pat_zeros, 8, "zeros");
	if (wbuf_val != 200)
		return 2;

	verify_write_read("/tmp/c", pat_ones, 8, "ones");
	if (wbuf_val != 300)
		return 3;

	verify_write_read("/tmp/d", stk_buf, 8, "stack");
	if (wbuf_val != 400)
		return 4;

	return 21;
}
