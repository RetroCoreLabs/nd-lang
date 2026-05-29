/* Bug #113: SCONV long->int after OR reads D instead of X.
 * (int)(long_mant | (int_exp << 13)) returns exp<<13, not the OR result.
 * RORA puts result in X but SCONV reads D.
 */
int main() {
	long mant;
	int exp;
	int r;

	/* test1: mant=1, exp=0 => result 1 */
	mant = 1L;
	exp = 0;
	r = (int)(mant | (exp << 13));
	if (r != 1) return 1;

	/* test2: mant=100, exp=0 => result 100 */
	mant = 100L;
	exp = 0;
	r = (int)(mant | (exp << 13));
	if (r != 100) return 2;

	/* test3: mant=1024, exp=1 => 1024|8192 = 9216 */
	mant = 1024L;
	exp = 1;
	r = (int)(mant | (exp << 13));
	if (r != 9216) return 3;

	/* test4: different shift, mant=42, exp=0 => 42 */
	mant = 42L;
	exp = 0;
	r = (int)(mant | (exp << 8));
	if (r != 42) return 4;

	return 21;
}
