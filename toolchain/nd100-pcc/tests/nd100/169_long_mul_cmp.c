long a;
long b;
f() {
	if (a > 600 * b)
		return 1;
	return 0;
}
int main() {
	a = 100;
	b = 1;
	if (f() != 0) return 1;
	a = 700;
	if (f() != 1) return 2;
	a = 600;
	if (f() != 0) return 3;
	b = 2;
	a = 1201;
	if (f() != 1) return 4;
	a = 1200;
	if (f() != 0) return 5;
	return 0;
}
