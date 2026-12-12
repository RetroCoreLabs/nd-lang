/*
 * Copy of a char-aligned struct with an ODD byte size (13 and 3
 * bytes): global = global, local = global, global = local, a nested
 * odd-size struct at offset 0 whose next byte belongs to another
 * member, pass by value, and return by value.
 *
 * Found by the char-access edge sweep after fixes #133-#138: the word
 * copy used size_in_bytes / 2 words, so the last byte of an odd-size
 * struct was never copied.  The Jul 2026 compiler has the same fault.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct O {
	char c;
	char arr[12];
};

struct t3 {
	char a, b, c;
};

struct holder {
	struct t3 x;
	char tail;
};

struct O gO, gA;
struct t3 g3;
struct holder gh;

fill(p)
struct O *p;
{
	int k;

	p->c = 'Z';
	for (k = 0; k < 12; k++)
		p->arr[k] = 'a' + k;
}

ok(p)
struct O *p;
{
	int k;

	if (p->c != 'Z')
		return 0;
	for (k = 0; k < 12; k++)
		if (p->arr[k] != 'a' + k)
			return 0;
	return 1;
}

byval(o)
struct O o;
{
	return (ok(&o));
}

struct O
retval()
{
	struct O r;

	fill(&r);
	return (r);
}

main()
{
	struct O l;
	struct holder lh;

	fill(&gA);
	gO = gA;
	if (!ok(&gO))
		return 1;
	l = gA;
	if (!ok(&l))
		return 2;
	gO.arr[11] = 0;
	gO = l;
	if (!ok(&gO))
		return 3;

	g3.a = 1; g3.b = 2; g3.c = 3;
	gh.tail = 077;
	gh.x = g3;
	if (gh.x.a != 1 || gh.x.b != 2 || gh.x.c != 3 || gh.tail != 077)
		return 4;
	lh.tail = 066;
	lh.x = g3;
	if (lh.x.c != 3 || lh.tail != 066)
		return 5;

	if (!byval(gA))
		return 6;
	gO.arr[11] = 0;
	gO = retval();
	if (!ok(&gO))
		return 7;
	return 0;
}
