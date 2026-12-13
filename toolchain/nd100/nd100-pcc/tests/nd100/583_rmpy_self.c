int gv;

int
square(x)
int x;
{
	gv = x;
	return gv * gv;
}

int
main()
{
	if (square(0) != 0) return 1;
	if (square(1) != 1) return 2;
	if (square(2) != 4) return 3;
	if (square(7) != 49) return 4;
	if (square(100) != 10000) return 5;
	if (square(-3) != 9) return 6;
	if (square(-10) != 100) return 7;
	return 21;
}
