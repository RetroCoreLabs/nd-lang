/* Bug 031: recursive function with frame > 127 words
 * putfile() in tar.c is recursive with a 372-word frame.
 * PCC previously rejected this with an error; now emits a
 * warning and compiles (static spill may corrupt on re-entry).
 * Test: recursive function with large local array (256 words).
 */
int depth;
int result;

void
recurse(n)
int n;
{
	char buf[512];
	int i;

	depth = n;
	for (i = 0; i < 512; i++)
		buf[i] = n;
	if (n > 0)
		recurse(n - 1);
	if (buf[0] != n)
		result = 1;
}

main()
{
	result = 0;
	recurse(0);
	return result;
}
