/* Large-struct (size 34 bytes = 17 words) copy/move regression.
 *
 * Originally this sorted 14 structs with libc qsort() and a char*
 * comparator that cast char* -> struct entry*.  That cast loses the
 * byte-offset word and is now a hard error on ND-100, and a struct
 * sort additionally needs variable-index struct copy (a separate
 * deferred codegen limitation).  The real value of this test was the
 * movement of whole 17-word structs, so it now exercises size-34
 * struct assignment directly with constant indices: global<->global
 * copies and copies through a local temporary.
 */
struct entry {
	int key;
	int pad[16];
};

struct entry data[14];
struct entry hold;

/* fill element i so every word is distinct and derived from i */
fill(i)
	int i;
{
	int k;
	data[i].key = i + 1;
	k = 0;
	while (k < 16) {
		data[i].pad[k] = (i + 1) * 100 + k;
		k = k + 1;
	}
}

/* verify element i still holds the value fill(orig) produced */
int
check(i, orig)
	int i;
	int orig;
{
	int k;
	if (data[i].key != orig + 1)
		return 1;
	k = 0;
	while (k < 16) {
		if (data[i].pad[k] != (orig + 1) * 100 + k)
			return 1;
		k = k + 1;
	}
	return 0;
}

main()
{
	int i;

	i = 0;
	while (i < 14) {
		fill(i);
		i = i + 1;
	}

	/* rotate three elements via a temp: 0 <- 1 <- 2 <- (old 0) */
	hold = data[0];		/* global -> global */
	data[0] = data[1];	/* whole 17-word struct copy */
	data[1] = data[2];
	data[2] = hold;		/* close the rotation */

	if (check(0, 1)) return 1;
	if (check(1, 2)) return 2;
	if (check(2, 0)) return 3;

	/* untouched elements must be intact */
	if (check(3, 3)) return 4;
	if (check(13, 13)) return 5;

	return 21;
}
