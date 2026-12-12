/* Bug: *bp-- = *ep-- struct assign stores to B[0]/B[1] (frame header) */
struct mapent { int m_size; int m_addr; };

static struct mapent map[4];

void
test(start, end)
	struct mapent *start, *end;
{
	struct mapent *bp, *ep;
	bp = end;
	ep = end - 1;
	for (; ep >= start; *bp-- = *ep--)
		;
}

int
main()
{
	map[0].m_size = 10;
	map[0].m_addr = 100;
	map[1].m_size = 20;
	map[1].m_addr = 200;
	map[2].m_size = 30;
	map[2].m_addr = 300;
	map[3].m_size = 0;
	map[3].m_addr = 0;

	/* shift entries [0..2] right by one: map[1..3] = map[0..2] */
	test(&map[0], &map[3]);

	/* after shift: map[1] should have old map[0] values */
	if (map[1].m_size != 10)
		return 1;
	if (map[1].m_addr != 100)
		return 2;
	if (map[2].m_size != 20)
		return 3;
	if (map[2].m_addr != 200)
		return 4;
	if (map[3].m_size != 30)
		return 5;
	if (map[3].m_addr != 300)
		return 6;
	return 21;
}
