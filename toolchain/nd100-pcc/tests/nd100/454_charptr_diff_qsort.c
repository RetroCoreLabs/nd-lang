char arr[100];

int partition(base, max)
	char *base, *max;
{
	int diff;
	char *j;
	j = base;
	j++;
	j++;
	j++;
	diff = max - base;
	if (diff != 10) return 1;
	diff = j - base;
	if (diff != 3) return 2;
	return 0;
}

main()
{
	char *b, *m;
	b = arr;
	m = b;
	m++; m++; m++; m++; m++;
	m++; m++; m++; m++; m++;
	return partition(b, m);
}
