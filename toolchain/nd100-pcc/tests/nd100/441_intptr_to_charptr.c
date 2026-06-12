/* Cast int* to char*: widens from 1 word to 2 words.
 * Word address kept in T, byte offset set to 0 in X.
 * Always safe -- no information lost.
 */
int arr[4];
char gbuf[10];

int test_intptr_to_charptr()
{
	int *ip;
	char *cp;

	ip = arr;
	ip[0] = 0x0064;		/* low byte 0x64 = 100, high byte 0 */

	/* int* -> char* is the safe widening direction; verify the
	 * bytes are reachable through the char* view (no reverse cast,
	 * which would lose the byte offset). */
	cp = (char *)ip;
	if (cp[0] != 0) return 1;
	if (cp[1] != 0x64) return 2;
	return 0;
}

int test_intptr_to_charptr_read()
{
	int *ip;
	char *cp;

	ip = arr;
	ip[0] = 0x4142;

	cp = (char *)ip;
	if (cp[0] != 0x41) return 2;
	if (cp[1] != 0x42) return 3;
	return 0;
}

int test_struct_to_charptr()
{
	struct thing { int a; int b; };
	struct thing s;
	char *cp;

	s.a = 55;
	s.b = 66;

	cp = (char *)&s;
	if (cp[0] != 0) return 4;
	return 0;
}

main()
{
	int r;
	r = test_intptr_to_charptr();
	if (r) return r;
	r = test_intptr_to_charptr_read();
	if (r) return r;
	r = test_struct_to_charptr();
	if (r) return r;
	return 0;
}
