/* Test: shift operations must not generate shx instruction */
/* Bug 017: struct member * 8 needs sha, not shx */
struct proc { struct proc *p_nxt; int p_cpu; int p_nice; };
struct proc procs[2];
struct proc *allproc;
test()
{
	register struct proc *p;
	register int a;
	for (p = allproc; p != 0; p = p->p_nxt) {
		a = (p->p_cpu & 0377) * 8 / 10 + p->p_nice;
		if (a < 0) a = 0;
		if (a > 255) a = 255;
		p->p_cpu = a;
	}
	return 0;
}
int main()
{
	procs[0].p_nxt = 0;
	procs[0].p_cpu = 200;
	procs[0].p_nice = 5;
	allproc = &procs[0];
	test();
	/* (200 & 0377) * 8 / 10 + 5 = 1600/10+5 = 165 */
	if (procs[0].p_cpu != 165) return 1;
	return 0;
}
