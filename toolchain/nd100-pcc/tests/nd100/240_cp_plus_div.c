/* charptr + DIV: qsort pattern - base + (lo / qsz) */
/* Verifies CLASSB extraction of DIV in charptr arithmetic */
char buf[20];

int f(base, lo, qsz)
char *base;
unsigned lo;
int qsz;
{
	char *p;
	p = base + lo / qsz;
	return *p;
}

int main()
{
	char *p;
	int r;

	p = buf;
	*p = 10; *(p+1) = 20; *(p+2) = 30;
	*(p+3) = 40; *(p+4) = 50;

	r = f(buf, 10, 5);
	if (r != 30) return 1;
	r = f(buf, 0, 7);
	if (r != 10) return 2;
	r = f(buf, 15, 5);
	if (r != 40) return 3;
	return 0;
}
