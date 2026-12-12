/* SCONV long->int regression: simple assignment patterns.
 * Ensures the AD pair path (no-op SCONV) is correct.
 */
long ga;

int main() {
	long la;
	int r;

	/* test1: simple local long -> int */
	la = 42L;
	r = (int)la;
	if (r != 42) return 1;

	/* test2: global long -> int */
	ga = 99L;
	r = (int)ga;
	if (r != 99) return 2;

	/* test3: negative long -> int */
	la = -1L;
	r = (int)la;
	if (r != -1) return 3;

	/* test4: long with MSW bits set, LSW = 7 */
	la = 65543L;
	r = (int)la;
	if (r != 7) return 4;

	/* test5: zero */
	la = 0L;
	r = (int)la;
	if (r != 0) return 5;

	/* test6: max positive int in long */
	la = 32767L;
	r = (int)la;
	if (r != 32767) return 6;

	/* test7: assignment without explicit cast */
	la = 100L;
	r = la;
	if (r != 100) return 7;

	return 21;
}
