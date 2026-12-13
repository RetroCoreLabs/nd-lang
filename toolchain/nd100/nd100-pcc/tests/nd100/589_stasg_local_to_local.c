struct point {
	int x;
	int y;
	int z;
};

int
main()
{
	struct point a;
	struct point b;

	a.x = 100;
	a.y = 200;
	a.z = 300;

	b = a;

	if (b.x != 100) return 1;
	if (b.y != 200) return 2;
	if (b.z != 300) return 3;

	a.x = 999;
	if (b.x != 100) return 4;

	return 21;
}
