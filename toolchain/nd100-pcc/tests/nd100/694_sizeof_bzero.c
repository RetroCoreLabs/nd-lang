/* sizeof audit: bzero consistency with sizeof
 * Verify bzero(ptr, sizeof(x)) zeroes exactly the right memory.
 * Needs libc: .preprocess + .linklibs
 */
struct rec {
	int a;
	long b;
	int c;
};

bzero(s, n)
char *s;
int n;
{
	while (n > 0) {
		*s = 0;
		s++;
		n--;
	}
}

int
main()
{
	long arr[4];
	int sentinel;
	struct rec r;
	int sent2;
	int i;
	int *wp;

	/* Fill arr with known pattern via word pointer */
	wp = (int *)arr;
	i = 0;
	while (i < 8) {
		wp[i] = 0x5555;
		i++;
	}
	sentinel = 0x1234;

	/* bzero with sizeof - should zero 16 bytes = 8 words */
	bzero((char *)arr, sizeof(arr));

	/* Verify all words are zero */
	wp = (int *)arr;
	i = 0;
	while (i < 8) {
		if (wp[i] != 0) return 1;
		i++;
	}

	/* Verify sentinel is untouched */
	if (sentinel != 0x1234) return 2;

	/* Test struct bzero */
	r.a = 0x1111;
	r.b = 0x22223333;
	r.c = 0x4444;
	sent2 = 0xABCD;

	bzero((char *)&r, sizeof(r));

	if (r.a != 0) return 3;
	if (r.c != 0) return 4;
	if (sent2 != 0xABCD) return 5;

	return 0;
}
