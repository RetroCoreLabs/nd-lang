char buf[64];
char *bp = buf;
char *base = buf;

main()
{
	int r1, r2;

	bp = buf + 4;		/* bp > base */
	r1 = (bp > base);	/* expect 1 */
	bp = buf;
	r2 = (bp > base);	/* expect 0 */
	if (r1 == 1 && r2 == 0)
		return 0;
	return 1;
}
