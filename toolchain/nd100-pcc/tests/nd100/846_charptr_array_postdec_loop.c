/*
 * The original field-report context: in-place post-decrement of a
 * char *[] element inside a loop whose condition contains a function
 * call, followed by a read of the same element (the /bin/pr pattern).
 * The decrement store-back must be observed by the following read.
 * Returns 0 on success, else the first failing check.
 */

char buffer[16];
char *colp[4];
int ncol;
int calls;

feed()
{
	return (calls++ < 3);
}

main()
{
	ncol = 0;
	colp[ncol] = &buffer[10];
	while (feed()) {
		colp[ncol]--;
		if (colp[ncol] < buffer)
			colp[ncol] = &buffer[15];
	}
	/* three decrements from buffer+10 -> buffer+7 */
	return (colp[ncol] - buffer);
}
