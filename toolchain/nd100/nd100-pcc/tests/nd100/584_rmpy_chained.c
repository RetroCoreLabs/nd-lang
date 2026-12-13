int ga;
int gb;
int gc;

int
mul3()
{
	return ga * gb * gc;
}

int
main()
{
	ga = 2;
	gb = 3;
	gc = 5;
	if (mul3() != 30) return 1;

	ga = 10;
	gb = 10;
	gc = 1;
	if (mul3() != 100) return 2;

	ga = -2;
	gb = 3;
	gc = -4;
	if (mul3() != 24) return 3;

	ga = 7;
	gb = 0;
	gc = 100;
	if (mul3() != 0) return 4;

	return 21;
}
