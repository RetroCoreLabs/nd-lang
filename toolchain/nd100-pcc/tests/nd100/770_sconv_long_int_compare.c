/* SCONV long->int regression: comparison patterns.
 * Tests long->int in if/while conditions and relational operators.
 */
long ga;

int main() {
	long la;
	int r;

	/* test1: (int)long == constant */
	la = 42L;
	if ((int)la != 42) return 1;

	/* test2: (int)long > constant */
	la = 100L;
	if ((int)la <= 99) return 2;

	/* test3: (int)long < constant */
	la = 5L;
	if ((int)la >= 6) return 3;

	/* test4: (int)long == 0 */
	la = 0L;
	if ((int)la != 0) return 4;

	/* test5: (int)long in else-if chain */
	la = 3L;
	r = (int)la;
	if (r == 1)
		return 5;
	else if (r == 2)
		return 5;
	else if (r == 3)
		r = 21;
	else
		return 5;

	/* test6: comparison with global */
	ga = 77L;
	if ((int)ga != 77) return 6;

	/* test7: comparison between two sconv results */
	la = 10L;
	ga = 10L;
	if ((int)la != (int)ga) return 7;

	return r;
}
