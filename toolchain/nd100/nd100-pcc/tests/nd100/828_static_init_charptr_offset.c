/*
 * Static-init `char *p = arr + N` applied the BYTE addend to a WORD-address
 * symbol.
 *
 * A module-scope initializer `char *p = arr + N` (or `&arr[N]`) folds to an
 * ICON carrying the base symbol plus a byte addend. ninval_charptr() emitted
 * that addend straight into `.word _arr+N`, but _arr is a WORD address, so
 * the pointer landed N words -- 2N bytes -- past the base. The char*'s second
 * word (the byte index) was hardcoded to 0, so an odd byte offset was dropped
 * entirely.
 *
 *   char *p = sbuf + 100;   emitted  .word _sbuf+100 / .word 00
 *                           -> *p read sbuf[200], not sbuf[100]
 *
 * The addend must be split the way the &struct.char_member path already does:
 * word addend = N/2, byte index = N%2.
 *
 *   sbuf + 100   ->  .word _sbuf+50   / .word 00
 *   sbuf + 4095  ->  .word _sbuf+2047 / .word 01
 *
 * Only the static-initializer path was wrong; the runtime `p = arr + N` form
 * (via cptr_add) was always correct, so this test carries runtime and array
 * controls to prove the two agree.
 *
 * Run-level self-check: returns 0 on success, nonzero on the first mismatch.
 */

char sbuf[4100];

/* the bug: static initializers with a byte addend on a word-address symbol */
char *s_zero = sbuf;		/* offset 0: word 0, byte 0 */
char *s_one  = sbuf + 1;	/* odd:      word 0, byte 1 */
char *s_two  = sbuf + 2;	/* even:     word 1, byte 0 */
char *s_sml  = sbuf + 100;	/* even:     word 50, byte 0 */
char *s_amp  = &sbuf[101];	/* odd, &arr[N] spelling: word 50, byte 1 */
char *s_odd  = sbuf + 4095;	/* odd, high: word 2047, byte 1 */
char *s_end  = sbuf + 4096;	/* even, high: word 2048, byte 0 */

int
main()
{
	char *r;

	/* distinct markers, so a 2x overshoot cannot read the right value */
	sbuf[0]    = 'A';
	sbuf[1]    = 'B';
	sbuf[2]    = 'C';
	sbuf[100]  = 'j';
	sbuf[101]  = 'k';
	sbuf[200]  = 'X';	/* where the buggy sbuf+100 used to land */
	sbuf[202]  = 'Y';	/* where the buggy &sbuf[101] used to land */
	sbuf[4095] = 'z';
	sbuf[4096] = 'w';

	/* each static init must deref its own byte */
	if ((*s_zero & 0377) != 'A')
		return 1;
	if ((*s_one & 0377) != 'B')
		return 2;
	if ((*s_two & 0377) != 'C')
		return 3;
	if ((*s_sml & 0377) != 'j')
		return 4;
	if ((*s_amp & 0377) != 'k')
		return 5;
	if ((*s_odd & 0377) != 'z')
		return 6;
	if ((*s_end & 0377) != 'w')
		return 7;

	/* control: the runtime form was never broken -- both must agree */
	r = sbuf;
	r = r + 100;
	if ((*r & 0377) != 'j')
		return 8;
	if (r != s_sml)
		return 9;

	r = sbuf;
	r = r + 4095;
	if ((*r & 0377) != 'z')
		return 10;
	if (r != s_odd)
		return 11;

	/* control: array indexing agrees with the static pointer */
	if ((sbuf[100] & 0377) != (*s_sml & 0377))
		return 12;

	/* pointer identity: the word/byte split must normalize, not just read */
	if (s_zero != sbuf)
		return 13;
	if (s_amp != &sbuf[101])
		return 14;
	if (s_one != sbuf + 1)
		return 15;

	/* stores through the static pointer must hit the same byte */
	*s_sml = 'q';
	if ((sbuf[100] & 0377) != 'q')
		return 16;
	*s_odd = 'p';
	if ((sbuf[4095] & 0377) != 'p')
		return 17;

	/* an odd store must not bleed into its word neighbour */
	if ((sbuf[4094] & 0377) != 0)
		return 18;

	/* pointer difference must be in bytes, not words */
	if (s_sml - s_zero != 100)
		return 19;
	if (s_amp - s_zero != 101)
		return 20;
	if (s_odd - s_zero != 4095)
		return 21;

	return 0;
}
