/* SCONV long->int regression: function return value patterns.
 * Tests long->int conversion in return statements and from function calls.
 */
long ga;

int long_to_int(la)
long la;
{
	return (int)la;
}

int long_to_int_implicit(la)
long la;
{
	return la;
}

int get_lsw_100() {
	ga = 100L;
	return (int)ga;
}

int main() {
	int r;

	/* test1: explicit cast in return */
	r = long_to_int(42L);
	if (r != 42) return 1;

	/* test2: implicit conversion in return */
	r = long_to_int_implicit(99L);
	if (r != 99) return 2;

	/* test3: return from global */
	r = get_lsw_100();
	if (r != 100) return 3;

	/* test4: negative via return */
	r = long_to_int(-5L);
	if (r != -5) return 4;

	/* test5: return + use in comparison */
	if (long_to_int(1L) != 1) return 5;

	/* test6: return + use in arithmetic */
	r = long_to_int(10L) + 5;
	if (r != 15) return 6;

	return 21;
}
