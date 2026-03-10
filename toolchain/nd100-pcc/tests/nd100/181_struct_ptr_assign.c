/* Test struct pointer assignment */
struct foo { int a; };
struct foo g;
int main() {
	struct foo *p;
	p = 0;
	if (p != 0) return 1;
	p = &g;
	g.a = 99;
	if (p->a != 99) return 2;
	return 0;
}
