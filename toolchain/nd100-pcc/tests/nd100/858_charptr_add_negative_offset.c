/*
 * char * plus a NEGATIVE run-time offset: q[-i], gb[-i+8], q + m with
 * m < 0, and q - m with m < 0, from both an even and an odd byte
 * position.
 *
 * Found by the char-access edge sweep while fixing BSD port bugs
 * #106/#107: lib/nd100/cptr_add.s computed delta = X + amount and
 * halved it with a logical shift (sha zin -1), assuming delta >= 0.
 * A negative amount gave a huge positive word offset and read the
 * wrong byte.  cptr_sub had a matching overflow when amount = -32768.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char gb[16];
char *q;
int r;

neg_idx(i)
int i;
{
	return (q[-i]);
}

neg_plus(i)
int i;
{
	return (gb[-i + 8]);
}

add_m(m)
int m;
{
	char *p;

	p = q + m;
	return (*p);
}

sub_m(m)
int m;
{
	char *p;

	p = q - m;
	return (*p);
}

st_neg(i, v)
int i, v;
{
	q[-i] = v;
}

main()
{
	int k;

	for (k = 0; k < 16; k++)
		gb[k] = 'a' + k;

	q = &gb[8];
	if (neg_idx(3) != 'a' + 5)
		return 1;
	if (neg_idx(4) != 'a' + 4)
		return 2;
	if (neg_plus(3) != 'a' + 5)
		return 3;
	if (add_m(-1) != 'a' + 7)
		return 4;
	if (add_m(-8) != 'a')
		return 5;
	if (sub_m(-2) != 'a' + 10)
		return 6;

	q = &gb[9];
	if (neg_idx(3) != 'a' + 6)
		return 7;
	if (neg_idx(4) != 'a' + 5)
		return 8;
	if (add_m(-1) != 'a' + 8)
		return 9;
	if (add_m(-9) != 'a')
		return 10;
	if (sub_m(-3) != 'a' + 12)
		return 11;
	if (add_m(5) != 'a' + 14)
		return 12;

	st_neg(2, 'Q');
	if (gb[7] != 'Q' || gb[6] != 'a' + 6 || gb[8] != 'a' + 8)
		return 13;
	q = &gb[8];
	st_neg(5, 'R');
	if (gb[3] != 'R' || gb[2] != 'a' + 2 || gb[4] != 'a' + 4)
		return 14;
	return 0;
}
