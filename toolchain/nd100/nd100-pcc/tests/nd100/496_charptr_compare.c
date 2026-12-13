int data[4];

int
main()
{
	char *base, *p, *q;

	base = (char *)data;
	p = base + 2;
	q = base + 5;

	if (p == q) return 1;
	if (!(p != q)) return 2;
	if (!(p < q)) return 3;
	if (!(p <= q)) return 4;
	if (p > q) return 5;
	if (p >= q) return 6;

	q = base + 2;
	if (p != q) return 7;
	if (!(p == q)) return 8;
	if (!(p <= q)) return 9;
	if (!(p >= q)) return 10;
	if (p < q) return 11;
	if (p > q) return 12;

	q = base + 1;
	if (p == q) return 13;
	if (p < q) return 14;
	if (p <= q) return 15;
	if (!(p > q)) return 16;
	if (!(p >= q)) return 17;

	return 21;
}
