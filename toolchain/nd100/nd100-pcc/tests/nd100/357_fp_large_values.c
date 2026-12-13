/* Test: FP with large values and powers of 2 */
/* Verify arithmetic works across magnitude ranges */

double a, b, c;

int main()
{
	/* 1024.0 * 256.0 = 262144.0 */
	a = 1024.0;
	b = 256.0;
	c = a * b;
	if (c < 262144.0) return 1;
	if (c > 262144.0) return 2;

	/* 262144.0 / 512.0 = 512.0 */
	c = c / 512.0;
	if (c < 512.0) return 3;
	if (c > 512.0) return 4;

	/* 32768.0 + 32768.0 = 65536.0 */
	a = 32768.0;
	c = a + a;
	if (c < 65536.0) return 5;
	if (c > 65536.0) return 6;

	/* 1000000.0 - 999999.0 = 1.0 */
	a = 1000000.0;
	b = 999999.0;
	c = a - b;
	if (c < 1.0) return 7;
	if (c > 1.0) return 8;

	return 0;
}
