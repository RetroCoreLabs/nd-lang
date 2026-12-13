struct foo { int val; struct foo *next; };
struct foo a;
struct foo b;
f(x) int x; { return ((struct foo *)x)->val; }
int main() {
	int result;
	a.val = 42;
	a.next = &b;
	b.val = 99;
	b.next = 0;
	result = f(&a);
	if (result != 42) return 1;
	result = f(&b);
	if (result != 99) return 2;
	return 0;
}
