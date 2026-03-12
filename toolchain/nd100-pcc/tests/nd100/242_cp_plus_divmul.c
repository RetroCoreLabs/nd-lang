/* charptr + DIV*MUL: qsort midpoint - base + qsz * ((lo / qsz) >> 1) */
/* Verifies complex CLASSB extraction with multiple operations */
char buf[20];

int midval(base, lo, qsz)
char *base;
unsigned lo;
int qsz;
{
	char *p;
	p = base + qsz * ((lo / qsz) >> 1);
	return *p;
}

int main()
{
	char *p;
	int r;

	p = buf;
	*p = 10; *(p+1) = 20; *(p+2) = 30;
	*(p+3) = 40; *(p+4) = 50;
	*(p+5) = 60;

	r = midval(buf, 10, 2);
	if (r != 50) return 1;
	r = midval(buf, 9, 3);
	if (r != 40) return 2;
	r = midval(buf, 6, 1);
	if (r != 40) return 3;
	return 0;
}
