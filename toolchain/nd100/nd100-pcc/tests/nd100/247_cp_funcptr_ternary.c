/* function pointer call result in charptr ternary (qsort comparator) */
int mycmp(a, b) char *a, *b; { return *a - *b; }

char *pick(base, i, cmp)
char *base, *i;
int (*cmp)();
{
	char *jj;
	jj = base;
	return (cmp(jj, i) > 0 ? jj : i);
}

int main()
{
	char a, b;
	char *p;

	a = 5; b = 3;
	p = pick(&a, &b, mycmp);
	if (*p != 5) return 1;

	a = 2; b = 7;
	p = pick(&a, &b, mycmp);
	if (*p != 7) return 2;

	return 0;
}
