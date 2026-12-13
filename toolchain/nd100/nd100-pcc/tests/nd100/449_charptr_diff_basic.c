/* Bug 029: char* - char* should return int byte difference.
 * PCC calls cptr_sub (adjusts pointer) instead of cptr_diff (returns int).
 */
char buf[100];

main()
{
	char *base, *ptr;
	int diff;

	base = buf;
	ptr = base;
	ptr++;
	ptr++;
	ptr++;
	diff = ptr - base;
	if (diff != 3) return 1;

	ptr++;
	ptr++;
	diff = ptr - base;
	if (diff != 5) return 2;

	return 0;
}
