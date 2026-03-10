/* Test struct pointer return - address */
struct bar { int x; int y; };
struct bar g;
struct bar *getbar() { return &g; }
int main() {
	struct bar *p;
	g.x = 42;
	p = getbar();
	if (p->x != 42) return 1;
	return 0;
}
