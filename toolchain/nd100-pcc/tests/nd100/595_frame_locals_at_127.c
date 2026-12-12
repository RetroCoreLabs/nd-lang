int
big_locals()
{
	int a, b, c, d, e, f, g, h;
	int i, j, k, l, m, n, o, p;
	int q, r, s, t, u, v, w, x;
	int y, z, aa, bb, cc, dd, ee, ff;
	int gg, hh, ii, jj, kk, ll, mm, nn;
	int oo, pp, qq, rr, ss, tt, uu, vv;
	int ww, xx, yy, zz;
	int total;

	a = 1;
	b = 2;
	c = 3;
	d = 4;
	yy = 100;
	zz = 200;

	total = a + b + c + d + yy + zz;
	return total;
}

int
main()
{
	if (big_locals() != 310) return 1;
	return 21;
}
