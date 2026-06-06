struct entry {
	int key;
	int pad[16];
};

struct entry data[14];

int ecmp(a, b)
	char *a, *b;
{
	struct entry *ea, *eb;
	ea = (struct entry *)a;
	eb = (struct entry *)b;
	if (ea->key < eb->key) return -1;
	if (ea->key > eb->key) return 1;
	return 0;
}

main()
{
	int i;
	data[0].key = 14;
	data[1].key = 7;
	data[2].key = 3;
	data[3].key = 11;
	data[4].key = 1;
	data[5].key = 9;
	data[6].key = 5;
	data[7].key = 13;
	data[8].key = 2;
	data[9].key = 8;
	data[10].key = 4;
	data[11].key = 12;
	data[12].key = 6;
	data[13].key = 10;
	qsort((char *)data, 14, 34, ecmp);
	i = 0;
	while (i < 14) {
		if (data[i].key != i + 1) return i + 1;
		i = i + 1;
	}
	return 21;
}
