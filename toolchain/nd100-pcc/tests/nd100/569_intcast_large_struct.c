struct big {
	int	pad[140];
	char	c0;
	char	c1;
	char	c2;
	char	c3;
};

struct big s;

int
main()
{
	int b0, b1, b2, b3;

	b0 = (int)&s.c0;
	b1 = (int)&s.c1;
	b2 = (int)&s.c2;
	b3 = (int)&s.c3;

	/*
	 * (int)&s.cN returns the WORD address of the member.
	 * With ALCHAR=8, chars pack 2 per word:
	 *   c0,c1 in word 140; c2,c3 in word 141.
	 * (int) cast drops byte offset, so c0==c1, c2==c3.
	 */
	if (b1 - b0 != 0) return 1;
	if (b2 - b0 != 1) return 2;
	if (b3 - b0 != 1) return 3;
	if (b3 - b1 != 1) return 4;

	return 21;
}
