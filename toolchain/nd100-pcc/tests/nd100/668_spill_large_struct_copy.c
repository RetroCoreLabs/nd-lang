/*
 * Test 668: Large struct copy through pointers with spill active.
 *
 * Bug #107: struct copy two-phase scratch at stkcallpos overflows
 * into near-zone locals when struct size > argsz words (typically 8).
 * This test copies a 20-word struct through pointers in a function
 * with a large frame (spill active), then verifies that near-zone
 * sentinel variables are not corrupted.
 *
 * The struct is deliberately larger than 8 words to trigger the
 * overflow path.  Without the fix, sentinels at B-1..B-8 would
 * be clobbered by the scratch buffer.
 */

struct big {
	int a; int b; int c; int d;
	int e; int f; int g; int h;
	int i; int j; int k; int l;
	int m; int n; int o; int p;
	int q; int r; int s; int t;
};

struct big g_src = { 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20 };

int
test_large_copy(src, dst)
	struct big *src;
	struct big *dst;
{
	int pad[115];
	int sent1, sent2, sent3;
	int i;

	sent1 = 0x1234;
	sent2 = 0x5678;
	sent3 = 0x9ABC;

	i = 0;
	while (i < 115) {
		pad[i] = i;
		i = i + 1;
	}

	/* Verify sentinels before copy */
	if (sent1 != 0x1234) return 1;

	/* Large struct copy through pointers (triggers Bug #107) */
	*dst = *src;

	/* Verify sentinels after copy */
	if (sent1 != 0x1234) return 2;
	if (sent2 != 0x5678) return 3;
	if (sent3 != 0x9ABC) return 4;

	/* Verify struct was copied correctly */
	if (dst->a != 1) return 5;
	if (dst->j != 10) return 6;
	if (dst->t != 20) return 7;

	/* Verify pad survived */
	if (pad[0] != 0) return 8;
	if (pad[114] != 114) return 9;

	return 0;
}

struct big g_dst;

main()
{
	return test_large_copy(&g_src, &g_dst);
}
