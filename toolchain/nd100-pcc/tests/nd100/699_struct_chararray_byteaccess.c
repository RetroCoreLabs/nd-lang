/*
 * Test 699: byte-packed char array in struct accessed via char pointer.
 * Verifies that struct char arrays are byte-packed (2 per word)
 * and accessible via lbyt/sbyt through char pointers.
 *
 * This test catches regressions where struct layout changes
 * break the byte-packing model that the runtime depends on.
 *
 * Checks:
 *  1 - byte write via pointer failed
 *  2 - byte read via pointer failed
 *  3 - second char wrong
 *  4 - string copy into struct failed
 *  5 - struct field after char array at wrong offset
 * 21 - all pass
 */

struct rec {
	int id;
	char name[6];
	int flags;
};

copy(dst, src)
	char *dst, *src;
{
	while (*src) {
		*dst = *src;
		dst++;
		src++;
	}
	*dst = 0;
}

main()
{
	struct rec r;
	char *p;

	r.id = 42;
	r.flags = 99;

	p = r.name;
	*p = 65;
	if (*p != 65) return 1;

	p++;
	*p = 66;
	if (r.name[0] != 65) return 2;
	if (r.name[1] != 66) return 3;

	copy(r.name, "HELLO");
	if (r.name[0] != 72) return 4;

	if (r.flags != 99) return 5;

	return 21;
}
