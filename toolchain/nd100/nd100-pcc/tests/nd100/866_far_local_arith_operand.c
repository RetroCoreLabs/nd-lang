/*
 * Arithmetic whose memory operand is a FAR local (frame > 127 words):
 * mpy, add, sub, and, ora, long add/sub, char, float, and stores of T
 * and X while A holds a live value.
 *
 * Found through port bug pcc-bug-b-relative-overflow: adrput() printed
 * the mnemonic first and completed it as "<op> ,b -3", which EXECUTES,
 * before computing the far address.  For loads and stores that was
 * harmless; "mpy ,b -3" multiplied A by the scratch slot, so
 * a[i] = i * 3 + k stored garbage.  expand() now holds the line and the
 * address is computed before the instruction.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

int g0, g1, g2, g3, g4, g5, g6;
long gl0, gl1;
float gf;

arith(k)
int k;
{
	int a[200], b[200];
	int i, m, n, o, q;
	long la, lb;
	float fa;

	for (i = 0; i < 200; i++)
		a[i] = i * 3 + k;
	for (i = 0; i < 200; i++)
		b[i] = a[i];
	g0 = b[199];
	m = 0133;
	n = 07;
	o = 040;
	q = k;
	g1 = k * m;
	g2 = k + m - n;
	g3 = (k & m) | o;
	g4 = q - n + o;
	la = 70000L;
	lb = 3L;
	gl0 = la + lb;
	gl1 = la - lb * k;
	fa = 2.5;
	gf = fa * k;
	return 0;
}

main()
{
	arith(5);
	if (g0 != 602)
		return 1;
	if (g1 != 5 * 0133)
		return 2;
	if (g2 != 5 + 0133 - 7)
		return 3;
	if (g3 != ((5 & 0133) | 040))
		return 4;
	if (g4 != 5 - 7 + 040)
		return 5;
	if (gl0 != 70003L)
		return 6;
	if (gl1 != 69985L)
		return 7;
	if (gf != 12.5)
		return 8;
	return 0;
}
