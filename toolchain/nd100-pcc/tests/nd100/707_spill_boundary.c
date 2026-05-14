/*
 * Test 707: Locals at exactly the near/far zone boundary.
 * With spill_near_limit = N, offset -(N+1) is the first
 * far-zone offset. Test locals on both sides.
 *
 * With 120 locals and argsz=8:
 *   NNN = 128, spill_near_limit = 127 - 8 = 119
 *   Near zone: B-1 to B-119
 *   Far zone: B-120 to B-128
 *
 * We put variables at boundary positions and verify
 * both near and far accesses work.
 *
 * Checks:
 *  1 - near boundary local wrong
 *  2 - far boundary local wrong
 *  3 - deep far local wrong
 *  4 - boundary computation wrong
 * 21 - all pass
 */

int dummy(x)
	int x;
{
	return x;
}

int boundary_test()
{
	int a0, a1, a2, a3, a4, a5, a6, a7;
	int b0, b1, b2, b3, b4, b5, b6, b7;
	int c0, c1, c2, c3, c4, c5, c6, c7;
	int d0, d1, d2, d3, d4, d5, d6, d7;
	int e0, e1, e2, e3, e4, e5, e6, e7;
	int f0, f1, f2, f3, f4, f5, f6, f7;
	int g0, g1, g2, g3, g4, g5, g6, g7;
	int h0, h1, h2, h3, h4, h5, h6, h7;
	int i0, i1, i2, i3, i4, i5, i6, i7;
	int j0, j1, j2, j3, j4, j5, j6, j7;
	int k0, k1, k2, k3, k4, k5, k6, k7;
	int m0, m1, m2, m3, m4, m5, m6, m7;
	int n0, n1, n2, n3, n4, n5, n6, n7;
	int p0, p1, p2, p3, p4, p5, p6, p7;
	int q0, q1, q2, q3, q4, q5, q6, q7;
	/* 120 locals */

	/* initialize first and last */
	a0 = 100;
	a1 = 101;
	q6 = 996;
	q7 = 997;

	/* mid-range */
	h0 = 500;

	dummy(a0);

	if (a0 != 100) return 1;
	if (q7 != 997) return 2;
	if (h0 != 500) return 3;
	if (a0 + q7 + h0 != 100 + 997 + 500) return 4;

	return 21;
}

main()
{
	return boundary_test();
}
