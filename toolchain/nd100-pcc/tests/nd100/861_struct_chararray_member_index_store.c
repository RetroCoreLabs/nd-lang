/*
 * Store into a char array that is a struct member (local struct, and
 * reached through a pointer returned by a function), with the array
 * at an even and at an odd byte offset, and indexes i+j, i%5, i&7, i.
 *
 * Regression found by the char-access edge sweep after fixes #133-#138:
 * the address of such an array is PCONV(PTR ARY char, ...), which
 * needs_classb() does not count as a char pointer, so classb_reduce()
 * took the array ADDRESS for an int index and moved it into a word
 * TEMP, losing the byte offset; the store landed in the wrong byte.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct E {
	short x;
	char arr[12];
};

struct O {
	char c;
	char arr[12];
};

struct O go;
int calls;

struct O *
getp()
{
	calls++;
	return (&go);
}

chk(a, n, at, v)
char *a;
int n, at, v;
{
	int k;

	for (k = 0; k < n; k++)
		if (a[k] != (k == at ? v : 'a' + k))
			return 0;
	return 1;
}

loc_e(i, j, v)
int i, j, v;
{
	struct E ls;
	int k;

	for (k = 0; k < 12; k++)
		ls.arr[k] = 'a' + k;
	ls.arr[i + j] = v;
	if (!chk(ls.arr, 12, i + j, v))
		return 0;
	for (k = 0; k < 12; k++)
		ls.arr[k] = 'a' + k;
	ls.arr[i % 5] = v;
	if (!chk(ls.arr, 12, i % 5, v))
		return 0;
	for (k = 0; k < 12; k++)
		ls.arr[k] = 'a' + k;
	ls.arr[i & 7] += 1;
	return (chk(ls.arr, 12, i & 7, 'a' + (i & 7) + 1));
}

loc_o(i, j, v)
int i, j, v;
{
	struct O ls;
	int k;

	for (k = 0; k < 12; k++)
		ls.arr[k] = 'a' + k;
	ls.c = 'Z';
	ls.arr[i + j] = v;
	if (ls.c != 'Z')
		return 0;
	return (chk(ls.arr, 12, i + j, v));
}

fn_o(i, v)
int i, v;
{
	int k;

	for (k = 0; k < 12; k++)
		go.arr[k] = 'a' + k;
	go.c = 'Y';
	getp()->arr[i] = v;
	if (go.c != 'Y' || calls != 1)
		return 0;
	getp()->arr[i + 1] = v + 1;
	if (calls != 2)
		return 0;
	if (go.arr[i] != v || go.arr[i + 1] != v + 1)
		return 0;
	return (go.arr[i - 1] == 'a' + i - 1 && go.arr[i + 2] == 'a' + i + 2);
}

main()
{
	if (!loc_e(3, 2, 'K'))
		return 1;
	if (!loc_e(4, 3, 'L'))
		return 2;
	if (!loc_o(3, 2, 'M'))
		return 3;
	if (!loc_o(2, 2, 'N'))
		return 4;
	if (!fn_o(4, 'P'))
		return 5;
	return 0;
}
