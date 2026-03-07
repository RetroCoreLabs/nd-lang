static int
classify(n)
	int n;
{
	switch (n) {
	case -2: return 10;
	case -1: return 20;
	case 0:  return 30;
	case 1:  return 40;
	default: return 99;
	}
}

int
main()
{
	if (classify(-2) != 10) return 1;
	if (classify(-1) != 20) return 2;
	if (classify(0)  != 30) return 3;
	if (classify(1)  != 40) return 4;
	if (classify(5)  != 99) return 5;
	return 0;
}
