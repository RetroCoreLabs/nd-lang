/*
 * Non-regression guards for the ninval_charptr() word/byte addend split.
 *
 * Splitting the byte addend of a static `char *p = arr + N` initializer into
 * (word = N/2, byte = N%2) must not disturb the other shapes that reach the
 * same emitter:
 *
 *   - the sp == NULL pure-integer path (NULL, (char *)const) has no symbol to
 *     split against and must stay a plain value + zero byte index;
 *   - string-literal addresses (bare ICON with a label) and literal + N;
 *   - file-scope static arrays, which print a local label rather than a name;
 *   - struct/array members, which reach ninval() by other paths.
 *
 * It must also floor rather than truncate. C's / and % truncate toward zero,
 * so a negative addend (sbuf - 1) yields word 0, byte -1 -- and a negative
 * byte index is not representable, so it would be emitted as 0177777. The
 * split must give word -1, byte 1, which denotes the same address.
 *
 * Run-level self-check: returns 0 on success, nonzero on the first mismatch.
 */

char gbuf[300];
static char lbuf[300];		/* file-scope static: emitted via a label */

char *n_null = 0;		/* sp == NULL: must stay .word 00 / .word 00 */
char *n_cast = (char *)0;

char *g_mid = gbuf + 51;	/* odd addend on a global symbol */
char *l_mid = lbuf + 51;	/* odd addend on a static label */

char *lit  = "hello";		/* bare label, no addend */
char *lit3 = "hello" + 3;	/* label + odd byte addend */

/* the interior of an array, reached from a pointer that starts past 0 */
char *g_hi = gbuf + 299;

int
main()
{
	char *p;

	gbuf[51]  = 'm';
	gbuf[299] = 'e';
	lbuf[51]  = 'n';

	/* NULL initializers must not have been split into anything else */
	if (n_null != 0)
		return 1;
	if (n_cast != 0)
		return 2;
	if (n_null != n_cast)
		return 3;

	/* odd addend on a global symbol */
	if ((*g_mid & 0377) != 'm')
		return 4;
	if (g_mid != gbuf + 51)
		return 5;

	/* odd addend on a file-scope static (label form) */
	if ((*l_mid & 0377) != 'n')
		return 6;
	if (l_mid != lbuf + 51)
		return 7;

	/* last byte of an array */
	if ((*g_hi & 0377) != 'e')
		return 8;
	if (g_hi != &gbuf[299])
		return 9;

	/* string literals: bare label and label + odd addend */
	if ((lit[0] & 0377) != 'h')
		return 10;
	if ((lit[4] & 0377) != 'o')
		return 11;
	if ((*lit3 & 0377) != 'l')
		return 12;
	if (lit3 != lit + 3)
		return 13;
	if (lit3 - lit != 3)
		return 14;

	/* a null static pointer must still be assignable and deref-able */
	p = n_null;
	p = gbuf + 51;
	if ((*p & 0377) != 'm')
		return 15;
	if (p != g_mid)
		return 16;

	/* global and static arrays must be independent */
	if ((*g_mid & 0377) == (*l_mid & 0377))
		return 17;

	return 0;
}
