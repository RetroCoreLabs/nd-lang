/*
 * Test 687: ICON 0 null in static initializer for non-charptr pointer.
 * Regression test for Bug #046.
 *
 * Plain 0 used as the null pointer to initialize struct pointer fields.
 * PCC must emit a 1-word zero for non-charptr pointer targets in static
 * initializers.  (A (char*)0 cast is NOT used: char* -> struct* loses
 * the byte-offset word and is a hard error on ND-100.)
 *
 * Checks:
 *  1 - namlft not null
 *  2 - namrgt not null
 *  3 - namid wrong
 *  4 - second struct namlft not null
 *  5 - second struct namrgt not null
 * 21 - all pass
 */

struct namnod {
	struct namnod *namlft;
	struct namnod *namrgt;
	char *namid;
};

char hello[] = "hi";
char world[] = "wo";

struct namnod n1 = { 0, 0, hello };
struct namnod n2 = { 0, &n1, world };

main()
{
	if (n1.namlft != 0) return 1;
	if (n1.namrgt != 0) return 2;
	if (n1.namid != hello) return 3;
	if (n2.namlft != 0) return 4;
	if (n2.namrgt != &n1) return 5;
	return 21;
}
