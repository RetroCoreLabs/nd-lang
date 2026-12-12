struct foo { int x; long y; };
f(p, v) struct foo *p; long v; { p->y = v; }
int main() {
	struct foo s;
	long val;
	s.x = 10;
	s.y = 0;
	val = 12345;
	f(&s, val);
	if (s.x != 10) return 1;
	if (s.y != 12345) return 2;
	return 0;
}
