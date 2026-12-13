struct big {
	int	buf[140];
	int	a;
	int	b;
};

struct big arr[3];

int
main()
{
	int i;

	for (i = 0; i < 3; i = i + 1) {
		arr[i].a = i * 100 + 1;
		arr[i].b = i * 100 + 2;
	}

	if (arr[0].a != 1) return 1;
	if (arr[0].b != 2) return 2;
	if (arr[1].a != 101) return 3;
	if (arr[1].b != 102) return 4;
	if (arr[2].a != 201) return 5;
	if (arr[2].b != 202) return 6;

	return 21;
}
