/* charptr + MOD: index with modular arithmetic */
/* Verifies CLASSB extraction of MOD in charptr arithmetic */
char buf[20];

int f(base, n, b)
char *base;
unsigned n;
int b;
{
	char *p;
	p = base + n % b;
	return *p;
}

int main()
{
	char *p;
	int r;

	p = buf;
	*p = 10; *(p+1) = 20; *(p+2) = 30;
	*(p+3) = 40; *(p+4) = 50;

	r = f(buf, 19, 5);
	if (r != 50) return 1;
	r = f(buf, 16, 16);
	if (r != 10) return 2;
	r = f(buf, 7, 3);
	if (r != 20) return 3;
	return 0;
}
