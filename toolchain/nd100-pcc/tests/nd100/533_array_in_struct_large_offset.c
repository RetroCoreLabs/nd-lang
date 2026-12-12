struct big {
	int	pad[140];
	int	arr[8];
	int	tail;
};

struct big s;

int
fill(p)
struct big *p;
{
	int i;
	for (i = 0; i < 8; i = i + 1)
		p->arr[i] = i * 10;
	return 0;
}

int
main()
{
	struct big *p;
	int i;

	s.tail = 0x7777;
	s.pad[0] = 0x8888;

	p = &s;
	fill(p);

	for (i = 0; i < 8; i = i + 1)
		if (s.arr[i] != i * 10)
			return i + 1;
	if (s.tail != 0x7777) return 9;
	if (s.pad[0] != 0x8888) return 10;

	return 21;
}
