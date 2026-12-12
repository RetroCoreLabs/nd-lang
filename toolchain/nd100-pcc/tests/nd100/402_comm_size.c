/* BSS allocation (.comm) sizing for char arrays.
 * .comm N should be in words on nd100-as.
 * defzero divides tsize by SZCHAR giving bytes, but
 * assembler reads words. char[10]=10 bytes=5 words,
 * but .comm emits 10 (=10 words, 2x too large).
 *
 * Test: write to last valid byte of a char array,
 * then verify adjacent global is not clobbered.
 * If .comm allocates too much space, the overlap
 * test passes but wastes memory. If too little,
 * the write would clobber the adjacent global.
 */

char arr[10];
int sentinel = 12345;

main()
{
	char *p;
	p = arr;

	/* Fill the array */
	p[0] = 1;
	p[9] = 99;

	/* Verify sentinel is not clobbered */
	if (sentinel != 12345) return 1;

	/* Verify array contents */
	if (p[0] != 1) return 2;
	if (p[9] != 99) return 3;

	return 0;
}
