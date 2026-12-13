/* SCONV long->int regression: argument passing patterns.
 * Tests long->int conversion when passing to functions.
 */

int check_val(v, expect)
int v;
int expect;
{
	if (v != expect) return 0;
	return 1;
}

int add_two(a, b)
int a;
int b;
{
	return a + b;
}

int main() {
	long la;

	/* test1: explicit cast in argument */
	la = 42L;
	if (check_val((int)la, 42) != 1) return 1;

	/* test2: explicit cast in argument (K&R needs cast) */
	la = 99L;
	if (check_val((int)la, 99) != 1) return 2;

	/* test3: two long->int args */
	la = 10L;
	if (add_two((int)la, (int)la) != 20) return 3;

	/* test4: mixed long->int and int args */
	la = 7L;
	if (add_two((int)la, 3) != 10) return 4;

	/* test5: negative long as arg */
	la = -1L;
	if (check_val((int)la, -1) != 1) return 5;

	/* test6: expression result as arg */
	la = 100L;
	if (check_val((int)(la + 1L), 101) != 1) return 6;

	return 21;
}
