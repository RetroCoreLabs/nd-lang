struct big {
	int	buf[140];
	int	id;
	int	flag;
};

struct big arr[4];

int
main()
{
	struct big *p;
	int i;
	int f;

	for (i = 0; i < 4; i = i + 1)
		arr[i].buf[0] = 0xBB;

	for (i = 0; i < 4; i = i + 1) {
		p = &arr[i];
		f = i + 1;
		p->id = f;
		f = f + f;
		p->flag = f;
	}

	if (arr[0].id != 1) return 1;
	if (arr[0].flag != 2) return 2;
	if (arr[1].id != 2) return 3;
	if (arr[1].flag != 4) return 4;
	if (arr[2].id != 3) return 5;
	if (arr[2].flag != 6) return 6;
	if (arr[3].id != 4) return 7;
	if (arr[3].flag != 8) return 8;

	for (i = 0; i < 4; i = i + 1)
		if (arr[i].buf[0] != 0xBB)
			return 9;

	return 21;
}
