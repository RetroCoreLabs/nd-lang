/* Bug 023: register char* post-increment uses MIN without
 * byte offset normalization. After 2+ increments, byte
 * offset exceeds 1 and lbyt reads wrong memory.
 * On ND100, char* = (T=word_addr, X=byte_offset) where
 * X must be 0 or 1. Incrementing must normalize: when
 * X goes from 1 to 2, T must increment and X reset to 0.
 */

char g[10];

int test_postinc_loop()
{
	register char *s;
	int sum;

	s = g;
	s[0] = 1;
	s[1] = 2;
	s[2] = 3;
	s[3] = 4;
	s[4] = 5;

	s = g;
	sum = 0;
	sum = sum + *s++;
	sum = sum + *s++;
	sum = sum + *s++;
	sum = sum + *s++;
	sum = sum + *s++;

	return sum;
}

main()
{
	int r;
	r = test_postinc_loop();
	if (r != 15) return r;
	return 0;
}
