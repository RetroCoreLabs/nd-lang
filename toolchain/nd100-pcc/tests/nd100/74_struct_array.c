struct item {
	int id;
	int val;
};

int
sum_vals(struct item arr[], int n)
{
	int i, s;

	s = 0;
	for (i = 0; i != n; i++)
		s += arr[i].val;
	return s;
}

int
main()
{
	struct item items[3];

	items[0].id = 1;
	items[0].val = 10;
	items[1].id = 2;
	items[1].val = 20;
	items[2].id = 3;
	items[2].val = 30;
	return sum_vals(items, 3);
}
