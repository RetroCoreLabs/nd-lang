/* Charptr compare with parameter arithmetic */
int test(p, q, n)
char *p;
char *q;
int n;
{
	if (p >= q + n)
		return 1;
	return 0;
}

int main()
{
	char buf[10];
	if (test(&buf[6], &buf[0], 3) != 1) return 1;
	if (test(&buf[2], &buf[0], 3) != 0) return 2;
	if (test(&buf[3], &buf[0], 3) != 1) return 3;
	return 0;
}
