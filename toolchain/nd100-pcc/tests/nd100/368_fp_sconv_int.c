/* Test: SCONV int <-> double conversion */
/* Uses NLZ (int->double) and DNZ (double->int) */

double glob_d;
int glob_i;

test_itod(i) int i; { glob_d = i; }
test_dtoi(d) double d; { glob_i = d; }

int main()
{
	/* int 42 -> double 42.0 */
	test_itod(42);
	if (glob_d < 42.0) return 1;
	if (glob_d > 42.0) return 2;

	/* double 7.0 -> int 7 */
	test_dtoi(7.0);
	if (glob_i != 7) return 3;

	/* negative: int -10 -> double -10.0 */
	test_itod(-10);
	if (glob_d < -10.0) return 4;
	if (glob_d > -10.0) return 5;

	/* double 99.0 -> int 99 */
	test_dtoi(99.0);
	if (glob_i != 99) return 6;

	return 0;
}
