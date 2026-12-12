int
test_lt_gt()
{
	int a, b;

	a = 5;
	b = 10;
	if (a >= b) return 1;
	if (a > b) return 2;

	a = 10;
	b = 5;
	if (!(a >= b)) return 3;
	if (!(a > b)) return 4;

	a = 10;
	b = 10;
	if (a > b) return 5;
	if (a < b) return 6;

	return 0;
}

int
test_le_ge()
{
	int a, b;

	a = 5;
	b = 10;
	if (!(a <= b)) return 1;
	if (!(a < b)) return 2;

	a = 10;
	b = 5;
	if (a <= b) return 3;
	if (a < b) return 4;

	a = 10;
	b = 10;
	if (!(a >= b)) return 5;
	if (!(a <= b)) return 6;

	return 0;
}

int
test_signed()
{
	int a, b;

	a = -1;
	b = 0;
	if (!(a < b)) return 1;
	if (a >= b) return 2;

	a = -100;
	b = 100;
	if (!(a < b)) return 3;
	if (a > b) return 4;

	a = 32767;
	b = -32768;
	if (!(a > b)) return 5;

	return 0;
}

int
main()
{
	int r;

	r = test_lt_gt();
	if (r) return r;

	r = test_le_ge();
	if (r) return r + 10;

	r = test_signed();
	if (r) return r + 20;

	return 0;
}
