/* Test: SCONV long <-> double conversion */

double g;

ltod(x) long x; { g = x; }

int main()
{
	/* long 1000L -> double 1000.0 */
	ltod(1000L);
	if (g < 1000.0) return 1;
	if (g > 1000.0) return 2;

	/* long 100000L -> double 100000.0 (exceeds 16-bit) */
	ltod(100000L);
	if (g < 100000.0) return 3;
	if (g > 100000.0) return 4;

	/* negative long -500L -> double -500.0 */
	ltod(-500L);
	if (g < -500.0) return 5;
	if (g > -500.0) return 6;

	/* long 0L -> double 0.0 */
	ltod(0L);
	if (g < 0.0) return 7;
	if (g > 0.0) return 8;

	/* long 1L -> double 1.0 */
	ltod(1L);
	if (g < 1.0) return 9;
	if (g > 1.0) return 10;

	return 0;
}
