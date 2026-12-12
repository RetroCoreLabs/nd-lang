/* Mini qsort: funcptr ternary + swap + charptr DIV (compile test) */
/* Verifies all qsort CLASSB patterns compile without COLORMAP error */
int mycmp(a, b) char *a, *b; { return *a - *b; }

static int qsz;
static int (*qcmp)();

void qst(base, max)
char *base, *max;
{
	char *i, *j, *jj;
	int ii;
	char c;
	char *mid;
	unsigned lo;

	lo = 10;
	mid = i = base + qsz * ((lo / qsz) >> 1);

	j = (qcmp((jj = base), i) > 0 ? jj : i);

	if (j != i) {
		ii = qsz;
		do {
			c = *i;
			*i++ = *j;
			*j++ = c;
		} while (--ii);
	}
}

int main()
{
	qsz = 1;
	qcmp = mycmp;
	return 0;
}
