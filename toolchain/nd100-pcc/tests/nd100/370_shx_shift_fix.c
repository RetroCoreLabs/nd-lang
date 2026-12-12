/* Test: shift must not generate shx instruction */
/* Bug: NOLEFT(RegX) was weak, allocator could put value in X */
struct p { struct p *next; int cpu; int nice; };
struct p procs[1];
struct p *all;
test()
{
	register struct p *p;
	register int a;
	for (p = all; p != 0; p = p->next) {
		a = (p->cpu & 0377) * 8 / 10 + p->nice;
		if (a < 0) a = 0;
		if (a > 255) a = 255;
		p->cpu = a;
	}
	return 0;
}
int main()
{
	procs[0].next = 0;
	procs[0].cpu = 200;
	procs[0].nice = 5;
	all = &procs[0];
	test();
	if (procs[0].cpu != 165) return 1;
	return 0;
}
