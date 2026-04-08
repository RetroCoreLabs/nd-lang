int ga;
int gb;

int
main()
{
	int r;

	ga = 5;
	gb = 7;
	r = ga * gb + 10;
	if (r != 45) return 1;

	r = ga * gb - 5;
	if (r != 30) return 2;

	r = (ga + 1) * gb;
	if (r != 42) return 3;

	r = ga * (gb - 2);
	if (r != 25) return 4;

	r = ga * gb * 2;
	if (r != 70) return 5;

	return 21;
}
