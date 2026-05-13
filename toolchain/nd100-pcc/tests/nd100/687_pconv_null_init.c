/*
 * Test 687: PCONV(ICON 0) in static initializer for non-charptr pointer.
 * Regression test for Bug #046.
 *
 * (char*)0 used as generic null pointer to initialize struct pointer
 * fields. PCC must fold PCONV(ICON 0) to a 1-word zero for non-charptr
 * pointer targets in static initializers.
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

struct namnod n1 = { (char *)0, (char *)0, hello };
struct namnod n2 = { (char *)0, &n1, world };

main()
{
	if (n1.namlft != 0) return 1;
	if (n1.namrgt != 0) return 2;
	if (n1.namid != hello) return 3;
	if (n2.namlft != 0) return 4;
	if (n2.namrgt != &n1) return 5;
	return 21;
}
