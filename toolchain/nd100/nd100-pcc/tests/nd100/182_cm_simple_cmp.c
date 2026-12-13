/* Simple charptr comparison - baseline */
int test(p, q)
char *p;
char *q;
{
	if (p >= q)
		return 1;
	return 0;
}

int main()
{
	char buf[10];
	char *lo, *hi;
	lo = &buf[1];
	hi = &buf[5];
	if (test(lo, hi) != 0) return 1;
	if (test(hi, lo) != 1) return 2;
	if (test(hi, hi) != 1) return 3;
	return 0;
}
