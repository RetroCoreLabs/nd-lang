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
	 * Each standalone char occupies 1 word (ALCHAR=16),
	 * so the word offset between adjacent chars is 1.
	 */
	if (b1 - b0 != 1) return 1;
	if (b2 - b0 != 2) return 2;
	if (b3 - b0 != 3) return 3;
	if (b3 - b1 != 2) return 4;

	return 21;
}
