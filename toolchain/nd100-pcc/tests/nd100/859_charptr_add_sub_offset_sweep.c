/*
 * cptr_add / cptr_sub over every offset -60..60, from an even and an
 * odd start byte: q + m, q - m, q[m] and a store through q + m must
 * all hit gb[base + m] (or gb[base - m]).
 *
 * Added with the fix for negative offsets in lib/nd100/cptr_add.s
 * (found by the char-access edge sweep during BSD port bugs #106/#107).
 *
 * Returns 0 on success, else 1..4 for the first failing form.
 */

char gb[128];

add(q, m)
char *q;
int m;
{
	return (*(q + m));
}

sub(q, m)
char *q;
int m;
{
	return (*(q - m));
}

idx(q, m)
char *q;
int m;
{
	return (q[m]);
}

st(q, m, v)
char *q;
int m, v;
{
	*(q + m) = v;
}

fill()
{
	int k;

	for (k = 0; k < 128; k++)
		gb[k] = k;
}

main()
{
	int base, m;
	char *q;

	fill();
	for (base = 63; base <= 64; base++) {
		q = &gb[base];
		for (m = -60; m <= 60; m++) {
			if (add(q, m) != base + m)
				return 1;
			if (sub(q, m) != base - m)
				return 2;
			if (idx(q, m) != base + m)
				return 3;
			st(q, m, 0200);
			if ((gb[base + m] & 0377) != 0200)
				return 4;
			gb[base + m] = base + m;
		}
	}
	return 0;
}
