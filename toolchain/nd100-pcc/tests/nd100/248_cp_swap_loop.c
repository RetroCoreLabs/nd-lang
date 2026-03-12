/* charptr swap loop with post-increment (qsort swap pattern) */
char buf1[10];
char buf2[10];

void myswap(a, b, n)
char *a, *b;
int n;
{
	char c;
	int ii;
	ii = n;
	do {
		c = *a;
		*a++ = *b;
		*b++ = c;
	} while (--ii);
}

int main()
{
	char *p, *q;
	p = buf1; q = buf2;

	*p = 65; *(p+1) = 66; *(p+2) = 67;
	*q = 88; *(q+1) = 89; *(q+2) = 90;

	myswap(buf1, buf2, 3);

	p = buf1; q = buf2;
	if (*p != 88) return 1;
	if (*(p+1) != 89) return 2;
	if (*(p+2) != 90) return 3;
	if (*q != 65) return 4;
	if (*(q+1) != 66) return 5;
	if (*(q+2) != 67) return 6;
	return 0;
}
