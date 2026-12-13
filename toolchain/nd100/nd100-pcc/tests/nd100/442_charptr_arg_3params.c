/* Bug 047 variant: 3rd argument corrupted by short char* push.
 * Without a prototype, int* args push 1 word instead of 2 for
 * char* params, shifting all subsequent arguments down.
 * KNOWN FAILURE: .rc=1 documents the limitation. Fix: use explicit
 * (char*) cast at call site, or add a prototype declaration.
 */

check_args(s, d, len) char *s, *d; int len; {
	if (len != 42) return 1;
	return 0;
}

static int a, b;

main()
{
	a = 1;
	b = 2;
	return check_args(&a, &b, 42);
}
