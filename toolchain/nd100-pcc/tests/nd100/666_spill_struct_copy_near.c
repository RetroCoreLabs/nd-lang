/*
 * Test 651: Struct copy (STASG) in spill mode with near-zone sentinels.
 *
 * Tests that struct assignment (Zk/ZV copy loops) in the far zone
 * don't overflow into near-zone variables. Multiple struct copies
 * of different sizes.
 */

struct small { int a; int b; };
struct medium { int x; int y; int z; int w; };

struct small g_sm = { 42, 84 };
struct medium g_md = { 10, 20, 30, 40 };

int
test_struct_copy(n)
	int n;
{
	int pad[112];
	struct small s1;
	struct medium m1;
	int sent1, sent2, sent3;
	int i;

	sent1 = 0xAA;
	sent2 = 0xBB;
	sent3 = 0xCC;

	/* Fill far-zone pad */
	i = 0;
	while (i < 112) {
		pad[i] = i;
		i = i + 1;
	}

	/* Struct copy from global (STASG Zk path) */
	s1 = g_sm;

	/* Check sentinels after small struct copy */
	if (sent1 != 0xAA) return 1;
	if (sent2 != 0xBB) return 2;

	/* Verify struct contents */
	if (s1.a != 42) return 3;
	if (s1.b != 84) return 4;

	/* Medium struct copy */
	m1 = g_md;

	/* Check sentinels after medium struct copy */
	if (sent1 != 0xAA) return 5;
	if (sent2 != 0xBB) return 6;
	if (sent3 != 0xCC) return 7;

	/* Verify medium struct */
	if (m1.x != 10) return 8;
	if (m1.y != 20) return 9;
	if (m1.z != 30) return 10;
	if (m1.w != 40) return 11;

	/* Modify struct, verify pad unaffected */
	s1.a = 99;
	s1.b = 88;
	m1.x = 77;

	if (pad[0] != 0) return 12;
	if (pad[111] != 111) return 13;

	/* Verify sentinels one final time */
	if (sent1 != 0xAA) return 14;

	return 0;
}

main()
{
	return test_struct_copy(1);
}
