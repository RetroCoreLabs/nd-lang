/* Test: printf called from function with large locals.
 * Exercises frame convention: caller has NNN >> 62,
 * printf/doprnt must read correct NNN from B-1 to
 * find outgoing args. */
extern int printf();
extern int exit();

int
test_large()
{
	int buf[100];
	int i;
	for (i = 0; i < 100; i = i + 1)
		buf[i] = i;
	/* printf reads args from B-(NNN+1) where NNN > 100 */
	printf("val=%d\n", buf[99]);
	return buf[0] + buf[99];
}

int
main()
{
	int r;
	r = test_large();
	/* buf[0]=0, buf[99]=99, sum=99 */
	if (r != 99)
		exit(1);
	exit(0);
}
