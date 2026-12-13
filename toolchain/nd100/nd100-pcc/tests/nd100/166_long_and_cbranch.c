struct proc { int x; long p_sigignore; };
long mask;
f(p) struct proc *p; {
	if (p->p_sigignore & mask)
		return 1;
	return 0;
}
int main() {
	struct proc pr;
	pr.x = 0;
	pr.p_sigignore = 12345;
	mask = 12345;
	if (f(&pr) != 1) return 1;
	mask = 0;
	if (f(&pr) != 0) return 2;
	pr.p_sigignore = 0;
	mask = 12345;
	if (f(&pr) != 0) return 3;
	return 0;
}
