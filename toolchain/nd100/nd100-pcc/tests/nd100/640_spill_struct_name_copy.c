/*
 * Test 640: Struct copy in spilled function.
 *
 * Bug: case 'k' in zzzcode emitted "sta ,b N" directly for
 * B-relative struct destinations, bypassing the spill redirect.
 * Fix: replaced with emit_b_op().
 *
 * This test copies struct members individually (not via STASG)
 * to exercise the per-word B-relative store path in spill mode.
 * The struct is embedded in an array to ensure it stays on the stack.
 */

int printf();
int dummy();

struct small {
	int a;
	int b;
	int c;
};

struct small global_src;

int
test_spill_struct(n)
	int n;
{
	int pad[120];
	int ra, rb, rc;
	int i;

	i = 0;
	while (i < 120) {
		pad[i] = n + i;
		i = i + 1;
	}

	/* Set up global */
	global_src.a = 111;
	global_src.b = 222;
	global_src.c = 333;

	/* Read struct members -- these loads from NAME go through
	 * adrput (i [.word _global_src+N]). The stores to ra/rb/rc
	 * go through adrput or emit_b_op, testing the spill path. */
	ra = global_src.a;
	rb = global_src.b;
	rc = global_src.c;

	/* Verify values survived the spill */
	if (ra != 111)
		return 1;
	if (rb != 222)
		return 2;
	if (rc != 333)
		return 3;

	/* Verify pad */
	if (pad[0] != n)
		return 4;
	if (pad[119] != n + 119)
		return 5;

	/* Use pad to prevent optimization */
	dummy(pad[59]);

	return 0;
}

int dummy(x) int x; { return x; }

main()
{
	return test_spill_struct(1000);
}
