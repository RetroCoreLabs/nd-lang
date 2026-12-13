/* Charptr decrement across word boundaries.
 * Start at end of array, walk backwards with --p.
 */
char g[10];

int test_reverse_walk()
{
	char *p;
	int i;

	p = g;
	for (i = 0; i < 10; i++)
		p[i] = 10 - i;

	p = g;
	p = p + 9;

	for (i = 9; i >= 0; i--) {
		if (*p != 10 - i) return i + 1;
		p = p - 1;
	}
	return 0;
}

main()
{
	return test_reverse_walk();
}
