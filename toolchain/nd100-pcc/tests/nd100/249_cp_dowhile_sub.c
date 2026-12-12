/* charptr subtraction + DIV in do-while (qsort partition loop) */
/* Stresses CLASSB with charptr add + DIV + charptr subtract */
int partition(base, max, qsz)
char *base, *max;
int qsz;
{
	char *i, *j, *mid;
	unsigned lo;
	int count;

	lo = max - base;
	count = 0;
	do {
		mid = base + qsz * ((lo / qsz) >> 1);
		i = mid + qsz;
		j = mid;
		lo = j - base;
		count = count + 1;
		if (count > 20) return 99;
	} while (lo >= qsz);
	return count;
}

int main()
{
	char buf[20];
	char *p;
	int r;

	p = buf;
	r = partition(p, p + 10, 3);
	if (r < 1 || r > 20) return 1;

	r = partition(p, p + 6, 2);
	if (r < 1 || r > 20) return 2;

	return 0;
}
