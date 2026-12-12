/*
 * A local struct whose members are all char (char-aligned) must live
 * in its own frame slot: member stores under register pressure, &ls
 * passed as a struct pointer, word and byte-loop struct copies in and
 * out, and a nested char struct at an odd byte.
 *
 * Found by the char-access edge sweep after fixes #133-#138: offcon()
 * gives a BYTE offset for a pointer to a char-aligned struct (Bug
 * #126), but the frame address was formed as B - off WORDS, twice as
 * far down as allocated, so pass2 spill slots overlapped the struct
 * and overwrote ls.c.  The Jul 2026 compiler has the same fault.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct O {
	char c;
	char arr[12];
};

struct in2 {
	char e, k, i, q;
};

struct out2 {
	char a, b, c;
	struct in2 ch;
	char tail;
};

struct O gO;
struct in2 gI;

fillp(p, base)
struct O *p;
int base;
{
	int k;

	p->c = 'Z';
	for (k = 0; k < 12; k++)
		p->arr[k] = base + k;
}

sump(p)
struct O *p;
{
	int k, s;

	s = p->c;
	for (k = 0; k < 12; k++)
		s += p->arr[k];
	return s;
}

press(i, j, v)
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
	for (k = 0; k < 12; k++)
		if (ls.arr[k] != (k == i + j ? v : 'a' + k))
			return 0;
	return 1;
}

addr()
{
	struct O ls;
	int guard;

	guard = 12345;
	fillp(&ls, 'A');
	if (ls.c != 'Z' || ls.arr[0] != 'A' || ls.arr[11] != 'A' + 11)
		return 0;
	if (sump(&ls) != 'Z' + 12 * 'A' + 66)
		return 0;
	return (guard == 12345);
}

copies()
{
	struct O a, b;
	struct out2 L;

	fillp(&a, 'a');
	b = a;
	if (b.c != 'Z' || b.arr[5] != 'f')
		return 0;
	gO = b;
	if (gO.arr[11] != 'l')
		return 0;
	gI.e = 1; gI.k = 2; gI.i = 3; gI.q = 4;
	L.tail = 077;
	L.a = 055;
	L.ch = gI;
	if (L.ch.e != 1 || L.ch.k != 2 || L.ch.i != 3 || L.ch.q != 4)
		return 0;
	if (L.tail != 077 || L.a != 055)
		return 0;
	L.ch.k = 9;
	gI = L.ch;
	return (gI.k == 9 && gI.q == 4);
}

main()
{
	if (!press(3, 2, 'M'))
		return 1;
	if (!press(4, 4, 'N'))
		return 2;
	if (!addr())
		return 3;
	if (!copies())
		return 4;
	return 0;
}
