struct entry {
	int id;
	int val;
};

struct entry arr[4];

int
main()
{
	struct entry tmp;
	int i;

	for (i = 0; i < 4; i = i + 1) {
		arr[i].id = i + 1;
		arr[i].val = (i + 1) * 100;
	}

	tmp = arr[2];
	if (tmp.id != 3) return 1;
	if (tmp.val != 300) return 2;

	arr[0] = arr[3];
	if (arr[0].id != 4) return 3;
	if (arr[0].val != 400) return 4;
	if (arr[3].id != 4) return 5;

	return 21;
}
