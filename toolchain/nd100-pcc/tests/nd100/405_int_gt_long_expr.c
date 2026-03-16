/* Bug: Cannot generate code for int > (long * const)
 * Pattern from tar.c: nwant > (blocks * TBLOCK)
 * where nwant is int and blocks is long.
 * The inlined long multiply in the comparison
 * exceeds register pressure.
 */
long blocks;
int nwant;

test()
{
	blocks = 10;
	nwant = 6000;
	if (nwant > (blocks * 512))
		nwant = blocks * 512;
}

main()
{
	test();
	if (nwant != 5120) return 1;
	return 0;
}
