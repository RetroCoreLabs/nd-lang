/* Test: sprintf into local buffer, then verify contents.
 * Exercises _doprnt in IOSTRG mode writing into a frame
 * with large locals. Also tests that sprintf return does
 * not corrupt caller's locals. */
extern int sprintf();
extern int strcmp();
extern int exit();

int
test_sprintf()
{
	char buf[40];
	int arr[50];
	int i;
	/* fill arr to detect corruption */
	for (i = 0; i < 50; i = i + 1)
		arr[i] = i + 1000;
	sprintf(buf, "v=%d", 42);
	/* verify arr was not corrupted by sprintf */
	if (arr[0] != 1000)
		return 1;
	if (arr[49] != 1049)
		return 2;
	/* verify sprintf result */
	if (strcmp(buf, "v=42") != 0)
		return 3;
	return 0;
}

int
main()
{
	int r;
	r = test_sprintf();
	exit(r);
}
