/*
 * Test 642: Charptr (2-word TX pair) straddling spill boundary.
 *
 * Similar to test 641 but for char pointers, which are stored
 * as stt/stx pairs using separate AL/UL in ZK zzzcode.
 * If the T word is in the spill zone but the X word is at
 * the boundary, the pointer is split between _ovf and stack.
 */

int printf();
int strlen();

int
test_charptr_boundary(buf, n)
	int *buf;
	int n;
{
	int pad[118];
	char *cp;
	int i;
	int len;

	i = 0;
	while (i < 118) {
		pad[i] = n + i;
		i = i + 1;
	}

	/* Store a char pointer value */
	cp = (char *)buf;

	/* Read it back and use it */
	len = strlen(cp);

	/* Verify pad survived */
	if (pad[0] != n)
		return 1;
	if (pad[117] != n + 117)
		return 2;

	/* Return len as success indicator */
	/* buf should point to something with known length */
	return 0;
}

int data[] = { 060 * 256 + 061, 062 * 256 + 063, 0 }; /* "0123\0" */

main()
{
	return test_charptr_boundary(data, 500);
}
