/* SCONV long->int regression: mixed patterns in real-world code.
 * Combines multiple SCONV uses like syscall returns, struct fields,
 * array indexing, and loop conditions.
 */
long gresult;

struct info {
	long offset;
	int count;
};

int extract_count(sp)
struct info *sp;
{
	return (int)sp->offset;
}

int loop_with_sconv(n)
long n;
{
	int sum;
	int i;
	int limit;

	sum = 0;
	limit = (int)n;
	i = 0;
	while (i < limit) {
		sum = sum + 1;
		i = i + 1;
	}
	return sum;
}

int main() {
	struct info si;
	int arr[4];
	long idx;
	int r;

	/* test1: struct field long->int */
	si.offset = 42L;
	si.count = 0;
	r = extract_count(&si);
	if (r != 42) return 1;

	/* test2: long as array index */
	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;
	arr[3] = 40;
	idx = 2L;
	r = arr[(int)idx];
	if (r != 30) return 2;

	/* test3: long in loop condition */
	r = loop_with_sconv(5L);
	if (r != 5) return 3;

	/* test4: global long -> int */
	gresult = 77L;
	r = (int)gresult;
	if (r != 77) return 4;

	/* test5: long->int in switch */
	idx = 2L;
	r = 0;
	switch ((int)idx) {
	case 1: r = 10; break;
	case 2: r = 21; break;
	case 3: r = 30; break;
	default: r = 99; break;
	}
	if (r != 21) return 5;

	return r;
}
