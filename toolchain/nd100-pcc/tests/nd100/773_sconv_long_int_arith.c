/* SCONV long->int regression: arithmetic result patterns.
 * Tests long->int after long arithmetic (add/sub/div/mod/mul).
 * These operations may leave results in different register pairs.
 */
int main() {
	long la, lb;
	int r;

	/* test1: long addition then truncate */
	la = 10L;
	lb = 20L;
	r = (int)(la + lb);
	if (r != 30) return 1;

	/* test2: long subtraction then truncate */
	la = 100L;
	lb = 37L;
	r = (int)(la - lb);
	if (r != 63) return 2;

	/* test3: long multiply then truncate */
	la = 6L;
	lb = 7L;
	r = (int)(la * lb);
	if (r != 42) return 3;

	/* test4: long divide then truncate */
	la = 100L;
	lb = 10L;
	r = (int)(la / lb);
	if (r != 10) return 4;

	/* test5: long modulo then truncate */
	la = 100L;
	lb = 7L;
	r = (int)(la % lb);
	if (r != 2) return 5;

	/* test6: result used in further int arithmetic */
	la = 50L;
	lb = 3L;
	r = (int)(la / lb) + 4;
	if (r != 20) return 6;

	/* test7: chained operations */
	la = 1000L;
	lb = 10L;
	r = (int)((la / lb) + lb);
	if (r != 110) return 7;

	return 21;
}
